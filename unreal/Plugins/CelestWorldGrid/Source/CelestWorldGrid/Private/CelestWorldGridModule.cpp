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
#include "Landscape.h"
#include "LandscapeHeightfieldCollisionComponent.h"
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
constexpr double WallHalfHeight = 2400.0;
constexpr double WallLabelHeight = 800.0;
constexpr double ActiveWallSampleSpacing = 500.0;
constexpr double GroundSampleSpacing = 2500.0;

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
    bool bBordersCurrentField;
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
    TArray<TWeakObjectPtr<ALandscape>> Landscapes;

    bool CanDraw();
    TSet<FIntPoint> VisibleFields(const FGrid& Grid, const FVector& Camera) const;
    TArray<FWall> VisibleWalls(const FGrid& Grid, FIntPoint Current, const TSet<FIntPoint>& Fields) const;
    TOptional<FVector> GroundPoint(FVector Position) const;
    void DrawWallLabels(const FGrid& Grid, FIntPoint Field, const FText& Address, const FSceneView* View, FCanvas* Canvas) const;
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
        Landscapes.Reset();
        for (TActorIterator<ALandscape> It(World); It; ++It)
        {
            Landscapes.Add(*It);
        }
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
    return true;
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

TArray<FWall> FGridMode::VisibleWalls(const FGrid& Grid, FIntPoint Current, const TSet<FIntPoint>& Fields) const
{
    TArray<FWall> Walls;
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
        Walls.Add({FVector(X0, Y0, 0), FVector(X0, Y1, 0), Current == Field || Current == NorthField});
        Walls.Add({FVector(X0, Y0, 0), FVector(X1, Y0, 0), Current == Field || Current == WestField});
        if (!Fields.Contains(SouthField))
        {
            Walls.Add({FVector(X1, Y0, 0), FVector(X1, Y1, 0), Current == Field || Current == SouthField});
        }
        if (!Fields.Contains(EastField))
        {
            Walls.Add({FVector(X0, Y1, 0), FVector(X1, Y1, 0), Current == Field || Current == EastField});
        }
    }
    return Walls;
}

TOptional<FVector> FGridMode::GroundPoint(FVector Position) const
{
    // At the outer edge, sample just inside the landscape and keep the original wall XY.
    const FVector Sample(FMath::Clamp(Position.X, North + 1.0, South - 1.0),
        FMath::Clamp(Position.Y, East + 1.0, West - 1.0), 0);
    TOptional<float> Height;
    for (const TWeakObjectPtr<ALandscape>& Landscape : Landscapes)
    {
        if (const ALandscape* Actor = Landscape.Get())
        {
            TOptional<float> Candidate = Actor->GetHeightAtLocation(Sample, EHeightfieldSource::Editor);
            if (!Candidate.IsSet())
            {
                Candidate = Actor->GetHeightAtLocation(Sample);
            }
            if (Candidate.IsSet() && (!Height.IsSet() || Candidate.GetValue() > Height.GetValue()))
            {
                Height = Candidate;
            }
        }
    }
    if (!Height.IsSet())
    {
        return {};
    }
    Position.Z = Height.GetValue() + 10.0;
    return Position;
}

void FGridMode::Render(const FSceneView* View, FViewport* Viewport, FPrimitiveDrawInterface* PDI)
{
    if (PDI->IsHitTesting() || !CanDraw() || LoadedRegions.IsEmpty())
    {
        return;
    }

    const FGrid Grid(Options.Meters);
    const FVector Camera = View->ViewLocation;
    const FIntPoint Current = Grid.ContainsPosition(Camera) ? Grid.FieldAt(Camera) : FIntPoint(-1, -1);
    const TArray<FWall> Walls = VisibleWalls(Grid, Current, VisibleFields(Grid, Camera));

    FDynamicMeshBuilder Mesh(View->GetFeatureLevel());
    const bool bPerspective = View->IsPerspectiveProjection();
    const bool bDrawFaces = bPerspective && Options.Opacity > 0.0f && GEngine->GeomMaterial;
    bool bHasFaces = false;
    const FVector Height(0, 0, WallHalfHeight);
    for (const FWall& Wall : Walls)
    {
        const FLinearColor LineColor = Wall.bBordersCurrentField
            ? FLinearColor(0.35f, 0.83f, 1.0f, 1.0f)
            : FLinearColor(0.58f, 0.63f, 0.70f, 0.55f);
        const float Thickness = Wall.bBordersCurrentField ? 2.0f : 1.0f;
        const double SampleSpacing = Wall.bBordersCurrentField ? ActiveWallSampleSpacing : GroundSampleSpacing;
        const int32 Segments = FMath::CeilToInt32(FVector::DistXY(Wall.A, Wall.B) / SampleSpacing);
        TOptional<FVector> Previous = GroundPoint(Wall.A);
        const FVector3f Tangent((Wall.B - Wall.A).GetSafeNormal());
        const FVector3f Up(0, 0, 1);
        const FVector3f Normal = FVector3f::CrossProduct(Tangent, Up);
        for (int32 Segment = 1; Segment <= Segments; ++Segment)
        {
            const FVector XY = FMath::Lerp(Wall.A, Wall.B, static_cast<double>(Segment) / Segments);
            const TOptional<FVector> Next = GroundPoint(XY);
            if (Previous.IsSet() && Next.IsSet())
            {
                const FVector A = Previous.GetValue();
                const FVector B = Next.GetValue();
                PDI->DrawLine(A, B, LineColor, SDPG_World, Thickness);
                if (bPerspective && Wall.bBordersCurrentField)
                {
                    PDI->DrawLine(A + Height, B + Height, LineColor, SDPG_World, Thickness);
                    PDI->DrawLine(A - Height, B - Height, LineColor, SDPG_World, Thickness);
                    if (bDrawFaces)
                    {
                        const int32 First = Mesh.AddVertex(FVector3f(A - Height), {0, 0}, Tangent, Up, Normal, FColor::White);
                        Mesh.AddVertex(FVector3f(B - Height), {1, 0}, Tangent, Up, Normal, FColor::White);
                        Mesh.AddVertex(FVector3f(B + Height), {1, 1}, Tangent, Up, Normal, FColor::White);
                        Mesh.AddVertex(FVector3f(A + Height), {0, 1}, Tangent, Up, Normal, FColor::White);
                        Mesh.AddTriangle(First, First + 1, First + 2);
                        Mesh.AddTriangle(First, First + 2, First + 3);
                        bHasFaces = true;
                    }
                }
            }
            Previous = Next;
        }
    }
    if (bHasFaces)
    {
        const FColor Color(148, 157, 171, FMath::RoundToInt(Options.Opacity * 255.0f));
        auto* Proxy = new FDynamicColoredMaterialRenderProxy(GEngine->GeomMaterial->GetRenderProxy(), Color);
        PDI->RegisterDynamicResource(Proxy);
        Mesh.Draw(PDI, FMatrix::Identity, Proxy, SDPG_World, true, false);
    }
}

void FGridMode::DrawWallLabels(const FGrid& Grid, FIntPoint Field, const FText& Address,
    const FSceneView* View, FCanvas* Canvas) const
{
    const double X0 = Grid.X(Field.Y);
    const double X1 = Grid.X(Field.Y + 1);
    const double Y0 = Grid.Y(Field.X);
    const double Y1 = Grid.Y(Field.X + 1);
    const double MidX = (X0 + X1) * 0.5;
    const double MidY = (Y0 + Y1) * 0.5;
    const FVector WallCenters[] = {{X0, MidY, 0}, {X1, MidY, 0}, {MidX, Y0, 0}, {MidX, Y1, 0}};

    const TOptional<FVector> GroundAtCamera = GroundPoint(View->ViewLocation);
    const bool bBelowGround = GroundAtCamera.IsSet() && View->ViewLocation.Z < GroundAtCamera.GetValue().Z - 10.0;
    const FVector LabelOffset(0, 0, bBelowGround ? -WallLabelHeight : WallLabelHeight);
    const FIntRect& Rect = View->UnscaledViewRect;
    for (const FVector& Center : WallCenters)
    {
        const TOptional<FVector> Ground = GroundPoint(Center);
        FVector2D Pixel;
        if (!Ground.IsSet() || !View->WorldToPixel(Ground.GetValue() + LabelOffset, Pixel) ||
            !Rect.Contains(FIntPoint(FMath::FloorToInt32(Pixel.X), FMath::FloorToInt32(Pixel.Y))))
        {
            continue;
        }

        FCanvasTextItem Label(Pixel, Address, GEngine->GetLargeFont(), FLinearColor::White);
        Label.Scale = FVector2D(3.0, 3.0);
        Label.bCentreX = true;
        Label.bCentreY = true;
        Label.EnableShadow(FLinearColor::Black, {3, 3});
        Canvas->DrawItem(Label);
    }
}

void FGridMode::DrawHUD(FEditorViewportClient* ViewportClient, FViewport* Viewport, const FSceneView* View, FCanvas* Canvas)
{
    if (!View->IsPerspectiveProjection() || !CanDraw())
    {
        return;
    }

    const FGrid Grid(Options.Meters);
    const FVector Camera = View->ViewLocation;
    const FIntPoint Field = Grid.ContainsPosition(Camera) ? Grid.FieldAt(Camera) : FIntPoint(-1, -1);
    const FString Address = Grid.Address(Field);
    if (!Address.IsEmpty())
    {
        DrawWallLabels(Grid, Field, FText::FromString(Address), View, Canvas);
    }
    const FText Readout = Address.IsEmpty()
        ? LOCTEXT("OutsideGrid", "Außerhalb des Arbeitsrasters")
        : FText::Format(LOCTEXT("CurrentField", "Aktuelles Feld  {0}  ·  {1} m"),
            FText::FromString(Address), FText::AsNumber(Grid.Meters));

    const FVector2D Position(105.0, View->UnscaledViewRect.Height() - 52.0);
    FCanvasTextItem Item(Position, Readout, GEngine->GetLargeFont(), FLinearColor::White);
    Item.EnableShadow(FLinearColor::Black, {2, 2});
    Canvas->DrawItem(Item);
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
                .Text(LOCTEXT("Scope", "Zeigt das aktuelle Feld unten im Perspektivfenster. Feldadressen ohne Größenangabe beziehen sich auf das 200-m-Raster."))
            ]
        ];
    }
};
}

IMPLEMENT_MODULE(CelestWorldGrid::FModule, CelestWorldGrid)

#undef LOCTEXT_NAMESPACE
