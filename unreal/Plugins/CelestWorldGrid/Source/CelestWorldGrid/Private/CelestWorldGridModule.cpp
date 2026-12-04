#include "CelestWorldGridCoordinates.h"

#include "CanvasItem.h"
#include "DynamicMeshBuilder.h"
#include "EdMode.h"
#include "Editor.h"
#include "EditorModeManager.h"
#include "EditorModeRegistry.h"
#include "EditorModes.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Framework/Docking/TabManager.h"
#include "LandscapeStreamingProxy.h"
#include "Materials/Material.h"
#include "Materials/MaterialRenderProxy.h"
#include "Misc/ConfigCacheIni.h"
#include "Modules/ModuleManager.h"
#include "SceneView.h"
#include "Styling/AppStyle.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "WorldPartition/WorldPartition.h"

#define LOCTEXT_NAMESPACE "CelestWorldGrid"

namespace CelestWorldGrid
{
const FName ModeId(TEXT("EM_CelestWorldGrid"));
const FName TabId(TEXT("CelestWorldGrid"));
const TCHAR* UserSection = TEXT("CelestWorldGrid");
const TCHAR* MapName = TEXT("/Game/Combat/World/overworld");
constexpr double DrawDistance = 65000.0;
constexpr double MinimumWallZ = -52000.0;
constexpr double MaximumWallZ = 52000.0;

struct FOptions
{
    int32 Meters = 200;
    float Opacity = 0.24f;
    bool bVisible = true;

    void Read()
    {
        GConfig->GetInt(UserSection, TEXT("Meters"), Meters, GEditorPerProjectIni);
        GConfig->GetFloat(UserSection, TEXT("Opacity"), Opacity, GEditorPerProjectIni);
        GConfig->GetBool(UserSection, TEXT("Visible"), bVisible, GEditorPerProjectIni);
        if (Meters != 200 && Meters != 250 && Meters != 500)
        {
            Meters = 200;
        }
        Opacity = FMath::Clamp(Opacity, 0.0f, 1.0f);
    }

    void Save() const
    {
        GConfig->SetInt(UserSection, TEXT("Meters"), Meters, GEditorPerProjectIni);
        GConfig->SetFloat(UserSection, TEXT("Opacity"), Opacity, GEditorPerProjectIni);
        GConfig->SetBool(UserSection, TEXT("Visible"), bVisible, GEditorPerProjectIni);
        GConfig->Flush(false, GEditorPerProjectIni);
        if (GEditor)
        {
            GEditor->RedrawLevelEditingViewports();
        }
    }
};

FOptions Options;

struct FWall
{
    FVector A;
    FVector B;
    FIntPoint Field;
};

class FGridMode final : public FEdMode
{
public:
    bool IsCompatibleWith(FEditorModeID OtherMode) const override { return true; }
    void Render(const FSceneView* View, FViewport* Viewport, FPrimitiveDrawInterface* PDI) override;
    void DrawHUD(FEditorViewportClient* ViewportClient, FViewport* Viewport, const FSceneView* View, FCanvas* Canvas) override;

private:
    TWeakObjectPtr<UWorld> CachedWorld;
    double NextRefresh = 0.0;
    TArray<FBox> LoadedRegions;

    bool CanDraw();
    TSet<FIntPoint> VisibleFields(const FGrid& Grid, const FVector& Camera) const;
    TArray<FWall> VisibleWalls(const FGrid& Grid, const FVector& Camera, const TSet<FIntPoint>& Fields) const;
};

bool FGridMode::CanDraw()
{
    UWorld* World = GetWorld();
    if (!Options.bVisible || !World || World->WorldType != EWorldType::Editor ||
        World->GetOutermost()->GetName() != MapName || !World->GetWorldPartition())
    {
        return false;
    }

    const double Now = FPlatformTime::Seconds();
    if (CachedWorld.Get() != World || Now >= NextRefresh)
    {
        CachedWorld = World;
        NextRefresh = Now + 0.5;
        LoadedRegions = World->GetWorldPartition()->GetUserLoadedEditorRegions();
        // The editor can also load individual proxies (e.g. pinned actors), without a region box.
        for (TActorIterator<ALandscapeStreamingProxy> It(World); It; ++It)
        {
            const FBox Bounds = It->GetComponentsBoundingBox(true);
            if (Bounds.IsValid)
            {
                LoadedRegions.Add(Bounds);
            }
        }
    }
    return !LoadedRegions.IsEmpty();
}

TSet<FIntPoint> FGridMode::VisibleFields(const FGrid& Grid, const FVector& Camera) const
{
    TSet<FIntPoint> Fields;
    const FIntPoint Low = Grid.FieldAt(Camera + FVector(-DrawDistance, DrawDistance, 0));
    const FIntPoint High = Grid.FieldAt(Camera + FVector(DrawDistance, -DrawDistance, 0));
    const int32 Last = Grid.Count() - 1;
    for (int32 Row = FMath::Max(0, Low.Y); Row <= FMath::Min(Last, High.Y); ++Row)
    {
        for (int32 Col = FMath::Max(0, Low.X); Col <= FMath::Min(Last, High.X); ++Col)
        {
            const FBox FieldBounds(FVector(Grid.X(Row), Grid.Y(Col + 1), 0), FVector(Grid.X(Row + 1), Grid.Y(Col), 0));
            const bool bLoaded = LoadedRegions.ContainsByPredicate([&FieldBounds](const FBox& Region)
            {
                return Region.Min.X < FieldBounds.Max.X && Region.Max.X > FieldBounds.Min.X &&
                    Region.Min.Y < FieldBounds.Max.Y && Region.Max.Y > FieldBounds.Min.Y;
            });
            if (bLoaded)
            {
                Fields.Add(FIntPoint(Col, Row));
            }
        }
    }
    return Fields;
}

TArray<FWall> FGridMode::VisibleWalls(const FGrid& Grid, const FVector& Camera, const TSet<FIntPoint>& Fields) const
{
    TArray<FWall> Walls;
    const double Bottom = FMath::Clamp(Camera.Z - 2000.0, MinimumWallZ, MaximumWallZ - 9000.0);
    for (const FIntPoint Field : Fields)
    {
        const int32 Col = Field.X;
        const int32 Row = Field.Y;
        const FIntPoint NorthField(Col, Row - 1);
        const FIntPoint WestField(Col - 1, Row);
        const FIntPoint SouthField(Col, Row + 1);
        const FIntPoint EastField(Col + 1, Row);
        const double X0 = Grid.X(Row);
        const double X1 = Grid.X(Row + 1);
        const double Y0 = Grid.Y(Col);
        const double Y1 = Grid.Y(Col + 1);
        Walls.Add({FVector(X0, Y0, Bottom), FVector(X0, Y1, Bottom), Camera.X >= X0 ? Field : NorthField});
        Walls.Add({FVector(X0, Y0, Bottom), FVector(X1, Y0, Bottom), Camera.Y <= Y0 ? Field : WestField});
        if (!Fields.Contains(SouthField))
        {
            Walls.Add({FVector(X1, Y0, Bottom), FVector(X1, Y1, Bottom), Camera.X < X1 ? Field : SouthField});
        }
        if (!Fields.Contains(EastField))
        {
            Walls.Add({FVector(X0, Y1, Bottom), FVector(X1, Y1, Bottom), Camera.Y > Y1 ? Field : EastField});
        }
    }
    return Walls;
}

void FGridMode::Render(const FSceneView* View, FViewport* Viewport, FPrimitiveDrawInterface* PDI)
{
    if (PDI->IsHitTesting() || !CanDraw())
    {
        return;
    }

    const FGrid Grid(Options.Meters);
    const FVector Camera = View->ViewLocation;
    const TSet<FIntPoint> Fields = VisibleFields(Grid, Camera);
    const TArray<FWall> Walls = VisibleWalls(Grid, Camera, Fields);
    if (Walls.IsEmpty())
    {
        return;
    }

    FDynamicMeshBuilder Mesh(View->GetFeatureLevel());
    const bool bDrawFaces = View->IsPerspectiveProjection() && Options.Opacity > 0.0f && GEngine->GeomMaterial;
    const FVector Height(0, 0, 9000);
    const FLinearColor LineColor(0.58f, 0.63f, 0.70f, 0.8f);
    for (const FWall& Wall : Walls)
    {
        const FVector TopA = Wall.A + Height;
        const FVector TopB = Wall.B + Height;
        PDI->DrawLine(TopA, TopB, LineColor, SDPG_World, 1.5f);
        if (!View->IsPerspectiveProjection())
        {
            continue;
        }
        PDI->DrawLine(Wall.A, TopA, LineColor, SDPG_World, 1.5f);
        PDI->DrawLine(Wall.B, TopB, LineColor, SDPG_World, 1.5f);
        if (!bDrawFaces)
        {
            continue;
        }

        const FVector3f Tangent((Wall.B - Wall.A).GetSafeNormal());
        const FVector3f Up(0, 0, 1);
        const FVector3f Normal = FVector3f::CrossProduct(Tangent, Up);
        const int32 First = Mesh.AddVertex(FVector3f(Wall.A), {0, 0}, Tangent, Up, Normal, FColor::White);
        Mesh.AddVertex(FVector3f(Wall.B), {1, 0}, Tangent, Up, Normal, FColor::White);
        Mesh.AddVertex(FVector3f(TopB), {1, 1}, Tangent, Up, Normal, FColor::White);
        Mesh.AddVertex(FVector3f(TopA), {0, 1}, Tangent, Up, Normal, FColor::White);
        Mesh.AddTriangle(First, First + 1, First + 2);
        Mesh.AddTriangle(First, First + 2, First + 3);
    }
    if (bDrawFaces)
    {
        const FColor Color(148, 157, 171, FMath::RoundToInt(Options.Opacity * 255.0f));
        auto* Proxy = new FDynamicColoredMaterialRenderProxy(GEngine->GeomMaterial->GetRenderProxy(), Color);
        PDI->RegisterDynamicResource(Proxy);
        Mesh.Draw(PDI, FMatrix::Identity, Proxy, SDPG_World, true, false);
    }
}

void FGridMode::DrawHUD(FEditorViewportClient* ViewportClient, FViewport* Viewport, const FSceneView* View, FCanvas* Canvas)
{
    if (!CanDraw())
    {
        return;
    }

    const FGrid Grid(Options.Meters);
    const FVector Camera = View->ViewLocation;
    const TSet<FIntPoint> Fields = VisibleFields(Grid, Camera);
    TArray<FBox2D> DrawnLabels;
    const auto DrawLabel = [Canvas, View, &DrawnLabels](const FVector& World, const FString& Label)
    {
        FVector2D Pixel;
        if (Label.IsEmpty() || !View->WorldToPixel(World, Pixel) ||
            !View->UnscaledViewRect.Contains(FIntPoint(FMath::FloorToInt32(Pixel.X), FMath::FloorToInt32(Pixel.Y))))
        {
            return;
        }
        const FVector2D HalfSize(7.0 + Label.Len() * 4.5, 12.0);
        const FBox2D LabelBounds(Pixel - HalfSize, Pixel + HalfSize);
        if (DrawnLabels.ContainsByPredicate([&LabelBounds](const FBox2D& Other) { return Other.Intersect(LabelBounds); }))
        {
            return;
        }
        DrawnLabels.Add(LabelBounds);
        FCanvasTextItem Item(Pixel, FText::FromString(Label), GEngine->GetLargeFont(), FLinearColor::White);
        Item.bCentreX = true;
        Item.bCentreY = true;
        Item.EnableShadow(FLinearColor::Black, {2, 2});
        Canvas->DrawItem(Item);
    };

    if (View->IsPerspectiveProjection())
    {
        TArray<FWall> Walls = VisibleWalls(Grid, Camera, Fields);
        Walls.Sort([&Camera](const FWall& Left, const FWall& Right)
        {
            return FVector::DistSquaredXY(Camera, (Left.A + Left.B) * 0.5) <
                FVector::DistSquaredXY(Camera, (Right.A + Right.B) * 0.5);
        });
        for (const FWall& Wall : Walls)
        {
            FVector Center = (Wall.A + Wall.B) * 0.5;
            Center.Z = FMath::Clamp(Camera.Z + 210.0, Wall.A.Z + 100.0, Wall.A.Z + 8800.0);
            const FVector Normal = FVector::CrossProduct(Wall.B - Wall.A, FVector::UpVector).GetSafeNormal();
            const FVector Direction = (Camera - Center).GetSafeNormal();
            if (FVector::DistSquaredXY(Camera, Center) <= FMath::Square(DrawDistance) &&
                FMath::Abs(FVector::DotProduct(Normal, Direction)) > 0.20)
            {
                const FString Address = Grid.Address(Wall.Field);
                if (!Address.IsEmpty())
                {
                    DrawLabel(Center, FString::Printf(TEXT("%d m | %s"), Grid.Meters, *Address));
                }
            }
        }
    }
    else
    {
        for (const FIntPoint Field : Fields)
        {
            const FVector Center((Grid.X(Field.Y) + Grid.X(Field.Y + 1)) * 0.5,
                (Grid.Y(Field.X) + Grid.Y(Field.X + 1)) * 0.5, 0);
            DrawLabel(Center, FString::Printf(TEXT("%d m | %s"), Grid.Meters, *Grid.Address(Field)));
        }
    }
}

class FModule final : public IModuleInterface
{
    void StartupModule() override
    {
        Options.Read();
        FEditorModeRegistry::Get().RegisterMode<FGridMode>(ModeId);
        FGlobalTabmanager::Get()->RegisterNomadTabSpawner(TabId, FOnSpawnTab::CreateRaw(this, &FModule::SpawnTab))
            .SetDisplayName(LOCTEXT("Tab", "Celest-Arbeitsraster"))
            .SetMenuType(ETabSpawnerMenuType::Hidden);
        UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FModule::RegisterMenus));
    }

    void ShutdownModule() override
    {
        UToolMenus::UnRegisterStartupCallback(this);
        UToolMenus::UnregisterOwner(this);
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(TabId);
        FEditorModeRegistry::Get().UnregisterMode(ModeId);
    }

    void RegisterMenus()
    {
        const FToolMenuOwnerScoped Owner(this);
        UToolMenu* Menu = UToolMenus::Get()->ExtendMenu(TEXT("LevelEditor.MainMenu.Window"));
        Menu->FindOrAddSection(TEXT("CelestAbyss"), LOCTEXT("Section", "CelestAbyss")).AddMenuEntry(
            TabId, LOCTEXT("Menu", "Celest-Arbeitsraster"), LOCTEXT("Tooltip", "Arbeitsfelder in geladenen Bereichen der Overworld anzeigen."),
            FSlateIcon(), FUIAction(FExecuteAction::CreateLambda([] { FGlobalTabmanager::Get()->TryInvokeTab(TabId); })));
    }

    TSharedRef<SDockTab> SpawnTab(const FSpawnTabArgs& Args)
    {
        GLevelEditorModeTools().ActivateMode(ModeId);
        auto SizeButtons = SNew(SHorizontalBox);
        for (const int32 Size : Sizes)
        {
            SizeButtons->AddSlot().AutoWidth().Padding(0, 0, 12, 0)
            [
                SNew(SCheckBox)
                .Style(FAppStyle::Get(), "RadioButton")
                .IsChecked_Lambda([Size] { return Options.Meters == Size ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
                .OnCheckStateChanged_Lambda([Size](ECheckBoxState State)
                {
                    if (State == ECheckBoxState::Checked)
                    {
                        Options.Meters = Size;
                        Options.Save();
                    }
                })
                [SNew(STextBlock).Text(FText::Format(LOCTEXT("Meters", "{0} m"), FText::AsNumber(Size)))]
            ];
        }

        return SNew(SDockTab).TabRole(ETabRole::NomadTab)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(12)
            [
                SNew(SCheckBox)
                .IsChecked_Lambda([] { return Options.bVisible ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
                .OnCheckStateChanged_Lambda([](ECheckBoxState State)
                {
                    Options.bVisible = State == ECheckBoxState::Checked;
                    if (Options.bVisible)
                    {
                        GLevelEditorModeTools().ActivateMode(ModeId);
                    }
                    Options.Save();
                })
                [SNew(STextBlock).Text(LOCTEXT("Visible", "Arbeitsraster anzeigen"))]
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(12, 0, 12, 8)
            [SizeButtons]
            + SVerticalBox::Slot().AutoHeight().Padding(12, 8)
            [
                SNew(STextBlock)
                .Text_Lambda([] { return FText::Format(LOCTEXT("Opacity", "Wanddeckkraft: {0} %"), FText::AsNumber(FMath::RoundToInt(Options.Opacity * 100))); })
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(12, 0, 12, 8)
            [
                SNew(SSlider)
                .Value_Lambda([] { return Options.Opacity; })
                .OnValueChanged_Lambda([](float Value)
                {
                    Options.Opacity = Value;
                    GEditor->RedrawLevelEditingViewports();
                })
                .OnMouseCaptureEnd_Lambda([] { Options.Save(); })
                .OnControllerCaptureEnd_Lambda([] { Options.Save(); })
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(12)
            [
                SNew(STextBlock).AutoWrapText(true)
                .Text(LOCTEXT("Scope", "Zeigt geladene Bereiche der Overworld in Kameranähe. Feldadressen ohne Größenangabe beziehen sich auf das 200-m-Raster."))
            ]
        ];
    }
};
}

IMPLEMENT_MODULE(CelestWorldGrid::FModule, CelestWorldGrid)

#undef LOCTEXT_NAMESPACE
