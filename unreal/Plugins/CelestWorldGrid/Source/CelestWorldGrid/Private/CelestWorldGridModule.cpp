#include "CelestWorldGridCoordinates.h"

#include "CanvasItem.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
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
#include "LevelEditorViewport.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/ConfigCacheIni.h"
#include "Modules/ModuleManager.h"
#include "SceneView.h"
#include "Styling/AppStyle.h"
#include "ToolMenus.h"
#include "UObject/StrongObjectPtr.h"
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
constexpr double WallLabelHeight = 1100.0;
constexpr double GroundSampleSpacing = 500.0;
const TCHAR* WallMaterialPath = TEXT("/Engine/EngineDebugMaterials/M_SimpleUnlitTranslucent.M_SimpleUnlitTranslucent");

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
    bool operator==(const FWall&) const = default;
};

class FGridMode final : public FEdMode
{
public:
    bool IsCompatibleWith(FEditorModeID OtherMode) const override { return true; }
    void Exit() override;
    void Tick(FEditorViewportClient* ViewportClient, float DeltaTime) override;
    void Render(const FSceneView* View, FViewport* Viewport, FPrimitiveDrawInterface* PDI) override;
    void DrawHUD(FEditorViewportClient* ViewportClient, FViewport* Viewport, const FSceneView* View, FCanvas* Canvas) override;

private:
    TWeakObjectPtr<UWorld> CachedWorld;
    double NextRefresh = 0.0;
    TArray<FBox> LoadedRegions;
    TArray<TWeakObjectPtr<ALandscape>> Landscapes;
    TStrongObjectPtr<UDynamicMeshComponent> WallGeometry;
    TStrongObjectPtr<UMaterialInstanceDynamic> WallMaterial;
    TArray<FWall> WallSegments;
    double NextWallRefresh = 0.0;
    float AppliedOpacity = -1.0f;
    FIntPoint LastCameraField = FIntPoint(-1, -1);
    int32 WallMeters = 0;
    TStrongObjectPtr<UTextRenderComponent> WallLabels[4][2];
    FString LabelAddress;
    int32 LabelMeters = 0;

    bool CanDraw();
    TSet<FIntPoint> VisibleFields(const FGrid& Grid, const FVector& Camera) const;
    TArray<FWall> VisibleWalls(const FGrid& Grid, const TSet<FIntPoint>& Fields) const;
    void UpdateWalls(const FGrid& Grid, const FVector& Camera, FIntPoint Field);
    void ClearWalls();
    TOptional<FVector> GroundPoint(FVector Position) const;
    void UpdateWallLabels(const FGrid& Grid, FIntPoint Field, const FString& Address);
    void ClearWallLabels();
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

TArray<FWall> FGridMode::VisibleWalls(const FGrid& Grid, const TSet<FIntPoint>& Fields) const
{
    TArray<FWall> Walls;
    for (const FIntPoint Field : Fields)
    {
        const int32 Col = Field.X;
        const int32 Row = Field.Y;
        const FIntPoint SouthField(Col, Row + 1);
        const FIntPoint EastField(Col + 1, Row);
        const double X0 = Grid.X(Row);
        const double X1 = Grid.X(Row + 1);
        const double Y0 = Grid.Y(Col);
        const double Y1 = Grid.Y(Col + 1);
        Walls.Add({FVector(X0, Y0, 0), FVector(X0, Y1, 0)});
        Walls.Add({FVector(X0, Y0, 0), FVector(X1, Y0, 0)});
        if (!Fields.Contains(SouthField))
        {
            Walls.Add({FVector(X1, Y0, 0), FVector(X1, Y1, 0)});
        }
        if (!Fields.Contains(EastField))
        {
            Walls.Add({FVector(X0, Y1, 0), FVector(X1, Y1, 0)});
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
    if (PDI->IsHitTesting() || !CanDraw() || !WallGeometry.IsValid() || WallGeometry->GetWorld() != GetWorld())
    {
        return;
    }

    const FLinearColor LineColor(0.35f, 0.83f, 1.0f, 0.85f);
    const FVector Height(0, 0, WallHalfHeight);
    for (const FWall& Segment : WallSegments)
    {
        PDI->DrawLine(Segment.A, Segment.B, LineColor, SDPG_World, 1.5f);
        if (View->IsPerspectiveProjection())
        {
            PDI->DrawLine(Segment.A + Height, Segment.B + Height, LineColor, SDPG_World, 1.0f);
            PDI->DrawLine(Segment.A - Height, Segment.B - Height, LineColor, SDPG_World, 1.0f);
        }
    }
}

void FGridMode::UpdateWalls(const FGrid& Grid, const FVector& Camera, FIntPoint Field)
{
    UWorld* World = GetWorld();
    if (WallGeometry.IsValid() && WallGeometry->GetWorld() != World)
    {
        ClearWalls();
    }
    const bool bNewGeometry = !WallGeometry.IsValid();
    if (bNewGeometry)
    {
        WallGeometry.Reset(NewObject<UDynamicMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient));
        WallGeometry->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        WallGeometry->SetCastShadow(false);
        WallGeometry->SetAffectDistanceFieldLighting(false);
        WallGeometry->SetAffectDynamicIndirectLighting(false);
        WallGeometry->SetVisibleInRayTracing(false);
        WallGeometry->SetHiddenInGame(true);
        if (UMaterial* Material = LoadObject<UMaterial>(nullptr, WallMaterialPath))
        {
            WallMaterial.Reset(UMaterialInstanceDynamic::Create(Material, WallGeometry.Get()));
            WallGeometry->SetMaterial(0, WallMaterial.Get());
        }
    }
    if (WallMaterial.IsValid() && AppliedOpacity != Options.Opacity)
    {
        WallMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.36f, 0.43f, 0.52f, Options.Opacity));
        AppliedOpacity = Options.Opacity;
    }
    WallGeometry->SetVisibility(WallMaterial.IsValid() && Options.Opacity > 0.0f);

    const double Now = FPlatformTime::Seconds();
    if (!bNewGeometry && Grid.Meters == WallMeters && Field == LastCameraField && Now < NextWallRefresh)
    {
        return;
    }
    NextWallRefresh = Now + 0.25;
    LastCameraField = Field;
    WallMeters = Grid.Meters;

    TArray<FWall> NewSegments;
    const TArray<FWall> Walls = VisibleWalls(Grid, VisibleFields(Grid, Camera));
    for (const FWall& Wall : Walls)
    {
        const int32 Count = FMath::CeilToInt32(FVector::DistXY(Wall.A, Wall.B) / GroundSampleSpacing);
        TOptional<FVector> Previous = GroundPoint(Wall.A);
        for (int32 Index = 1; Index <= Count; ++Index)
        {
            const FVector XY = FMath::Lerp(Wall.A, Wall.B, static_cast<double>(Index) / Count);
            const TOptional<FVector> Next = GroundPoint(XY);
            if (Previous.IsSet() && Next.IsSet())
            {
                NewSegments.Add({Previous.GetValue(), Next.GetValue()});
            }
            Previous = Next;
        }
    }
    if (bNewGeometry || NewSegments != WallSegments)
    {
        WallSegments = MoveTemp(NewSegments);
        UE::Geometry::FDynamicMesh3 Mesh;
        const FVector Height(0, 0, WallHalfHeight);
        for (const FWall& Segment : WallSegments)
        {
            // Each side uses its own winding so regular depth-tested rendering works from either field.
            for (const double Sign : {1.0, -1.0})
            {
                const FVector Start = Sign > 0.0 ? Segment.A : Segment.B;
                const FVector End = Sign > 0.0 ? Segment.B : Segment.A;
                const int32 A = Mesh.AppendVertex(Start - Height);
                const int32 B = Mesh.AppendVertex(End - Height);
                const int32 C = Mesh.AppendVertex(End + Height);
                const int32 D = Mesh.AppendVertex(Start + Height);
                Mesh.AppendTriangle(A, B, C);
                Mesh.AppendTriangle(A, C, D);
            }
        }
        WallGeometry->SetMesh(MoveTemp(Mesh));
    }
    if (bNewGeometry)
    {
        WallGeometry->RegisterComponentWithWorld(World);
    }
}

void FGridMode::ClearWalls()
{
    if (WallGeometry.IsValid())
    {
        WallGeometry->DestroyComponent();
        WallGeometry.Reset();
        WallMaterial.Reset();
    }
    WallSegments.Reset();
    AppliedOpacity = -1.0f;
}

void FGridMode::Exit()
{
    ClearWallLabels();
    ClearWalls();
    FEdMode::Exit();
}

void FGridMode::Tick(FEditorViewportClient* ViewportClient, float DeltaTime)
{
    FEdMode::Tick(ViewportClient, DeltaTime);
    if (GCurrentLevelEditingViewportClient && ViewportClient != GCurrentLevelEditingViewportClient)
    {
        return;
    }
    if (!CanDraw() || LoadedRegions.IsEmpty())
    {
        ClearWallLabels();
        ClearWalls();
        return;
    }

    const FGrid Grid(Options.Meters);
    const FVector Camera = ViewportClient->GetViewLocation();
    const FIntPoint Field = Grid.ContainsPosition(Camera) ? Grid.FieldAt(Camera) : FIntPoint(-1, -1);
    UpdateWalls(Grid, Camera, Field);
    const FString Address = Grid.Address(Field);
    if (!ViewportClient->IsPerspective() || Address.IsEmpty())
    {
        ClearWallLabels();
        return;
    }
    UpdateWallLabels(Grid, Field, Address);
}

void FGridMode::UpdateWallLabels(const FGrid& Grid, FIntPoint Field, const FString& Address)
{
    const double X0 = Grid.X(Field.Y);
    const double X1 = Grid.X(Field.Y + 1);
    const double Y0 = Grid.Y(Field.X);
    const double Y1 = Grid.Y(Field.X + 1);
    const double MidX = (X0 + X1) * 0.5;
    const double MidY = (Y0 + Y1) * 0.5;
    const FVector WallCenters[] = {{X0, MidY, 0}, {X1, MidY, 0}, {MidX, Y0, 0}, {MidX, Y1, 0}};
    const FVector InwardNormals[] = {{1, 0, 0}, {-1, 0, 0}, {0, -1, 0}, {0, 1, 0}};
    const bool bAddressChanged = Address != LabelAddress || Grid.Meters != LabelMeters;
    UWorld* World = GetWorld();

    for (int32 Side = 0; Side < UE_ARRAY_COUNT(WallCenters); ++Side)
    {
        const TOptional<FVector> Ground = GroundPoint(WallCenters[Side]);
        const FVector Normal = InwardNormals[Side];
        const FRotator Rotation = Normal.Rotation();
        for (int32 Tier = 0; Tier < 2; ++Tier)
        {
            auto& Label = WallLabels[Side][Tier];
            if (Label.IsValid() && Label->GetWorld() != World)
            {
                Label->DestroyComponent();
                Label.Reset();
            }
            if (!Ground.IsSet())
            {
                if (Label.IsValid())
                {
                    Label->SetVisibility(false);
                }
                continue;
            }

            // Offset just inside the field so the letters sit on its side of the wall.
            const double Height = Tier == 0 ? WallLabelHeight : -WallLabelHeight;
            const FVector Position = Ground.GetValue() + Normal * 3.0 + FVector(0, 0, Height);
            const bool bNewLabel = !Label.IsValid();
            if (bNewLabel)
            {
                Label.Reset(NewObject<UTextRenderComponent>(GetTransientPackage(), NAME_None, RF_Transient));
                Label->SetHorizontalAlignment(EHTA_Center);
                Label->SetVerticalAlignment(EVRTA_TextCenter);
                Label->SetCastShadow(false);
                Label->SetHiddenInGame(true);
                Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            }
            if (bNewLabel || bAddressChanged)
            {
                Label->SetText(FText::FromString(Address));
                Label->SetWorldSize(static_cast<float>(Grid.Size * 0.038));
            }
            if (!Label->GetComponentLocation().Equals(Position) || !Label->GetComponentRotation().Equals(Rotation))
            {
                Label->SetWorldLocationAndRotation(Position, Rotation);
            }
            Label->SetVisibility(true);
            if (bNewLabel)
            {
                Label->RegisterComponentWithWorld(World);
            }
        }
    }
    LabelAddress = Address;
    LabelMeters = Grid.Meters;
}

void FGridMode::ClearWallLabels()
{
    for (auto& Side : WallLabels)
    {
        for (auto& Label : Side)
        {
            if (Label.IsValid())
            {
                Label->DestroyComponent();
                Label.Reset();
            }
        }
    }
    LabelAddress.Reset();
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
