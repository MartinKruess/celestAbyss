#include "CelestWeatherArea.h"
#include "CelestDedicatedApiSubsystem.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

ACelestWeatherArea::ACelestWeatherArea()
{
    bReplicates = true;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    WeatherLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("WeatherLabel"));
    WeatherLabel->SetupAttachment(RootComponent);
    WeatherLabel->SetRelativeLocation(FVector(0, -1140, 190));
    WeatherLabel->SetRelativeRotation(FRotator(0, -90, 0));
    WeatherLabel->SetHorizontalAlignment(EHTA_Center);
    WeatherLabel->SetWorldSize(55);
}

void ACelestWeatherArea::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACelestWeatherArea, Weather);
}

void ACelestWeatherArea::BeginPlay()
{
    Super::BeginPlay();
    OnRep_Weather();
    if (GetNetMode() == NM_DedicatedServer)
    {
        GetWorldTimerManager().SetTimer(RefreshTimer, this, &ACelestWeatherArea::RefreshWeather, 15.f, true, 1.f);
    }
}

void ACelestWeatherArea::EndPlay(const EEndPlayReason::Type Reason)
{
    GetWorldTimerManager().ClearTimer(RefreshTimer);
    Super::EndPlay(Reason);
}

void ACelestWeatherArea::RefreshWeather()
{
    auto* Api = GetGameInstance()->GetSubsystem<UCelestDedicatedApiSubsystem>();
    if (!Api || !Api->IsRuntimeReady() || bRequestPending) return;

    bRequestPending = true;
    Api->FetchWeather(BiomeKey, RegionKey, [Weak = TWeakObjectPtr<ACelestWeatherArea>(this)](
        const FCelestWeatherSnapshot& Snapshot, const FCelestFrontendError& Error)
    {
        auto* Area = Weak.Get();
        if (!Area || !Area->HasActorBegunPlay()) return;
        Area->bRequestPending = false;
        if (!Error.Code.IsEmpty())
        {
            if (!Area->bReportedFailure)
            {
                UE_LOG(LogTemp, Warning, TEXT("[CelestWeather] Weather for %s unavailable (%s)."), *Area->BiomeKey, *Error.Code);
                Area->bReportedFailure = true;
            }
            return;
        }
        if (Area->Weather.Date.IsEmpty() || Area->bReportedFailure)
        {
            UE_LOG(LogTemp, Display, TEXT("[CelestWeather] Received %s weather for %s, %s, %.1f C, snow %d."),
                *Area->BiomeKey, *Snapshot.BiomeName, *Snapshot.Date, Snapshot.Temperature, Snapshot.SnowLayers);
        }
        Area->bReportedFailure = false;
        Area->Weather = Snapshot;
        Area->ForceNetUpdate();
    });
}

void ACelestWeatherArea::OnRep_Weather()
{
    if (GetNetMode() == NM_DedicatedServer) return;
    const bool bHasWeather = !Weather.Date.IsEmpty();
    if (Rain) Rain->SetVisibility(bHasWeather && Weather.Precipitation == ECelestPrecipitation::Rain);
    if (Snowfall) Snowfall->SetVisibility(bHasWeather && Weather.Precipitation == ECelestPrecipitation::Snow);
    if (DeepSnow) DeepSnow->SetVisibility(bHasWeather && Weather.SnowLayers == 2);
    if (ShallowSnow)
    {
        ShallowSnow->SetVisibility(bHasWeather && Weather.SnowLayers == 1);
        if (bHasWeather && Weather.SnowLayers == 1)
            ShallowSnow->SetScalarParameterValueOnMaterials(TEXT("SnowCoverage"), Weather.bThawing ? 0.62f : 1.f);
    }
    if (bHasWeather && SeasonalMaterials)
    {
        auto* Parameters = GetWorld()->GetParameterCollectionInstance(SeasonalMaterials);
        if (Parameters)
        {
            Parameters->SetScalarParameterValue(TEXT("Season"), static_cast<float>(Weather.Season));
            Parameters->SetScalarParameterValue(TEXT("Progress"), Weather.SeasonProgress);
            constexpr float SnowAmount[] = {0.f, 0.42f, 0.85f};
            Parameters->SetScalarParameterValue(TEXT("SnowAmount"), SnowAmount[FMath::Min<int32>(Weather.SnowLayers, 2)]);
        }
    }
    WeatherLabel->SetVisibility(bShowWeatherLabel);
    if (bShowWeatherLabel)
    {
        static const TCHAR* Seasons[] = {TEXT("Sommer"), TEXT("Herbst"), TEXT("Winter"), TEXT("Frühling")};
        const TCHAR* Wet = Weather.Precipitation == ECelestPrecipitation::Snow ? TEXT("Schneefall")
            : Weather.Precipitation == ECelestPrecipitation::Rain ? TEXT("Regen") : TEXT("Trocken");
        WeatherLabel->SetText(bHasWeather
            ? FText::FromString(FString::Printf(TEXT("%s · %s · %s<br>%s · %+.1f °C · Schnee %d/2"), *Weather.BiomeName,
                Seasons[static_cast<uint8>(Weather.Season)], *Weather.Date, Wet, Weather.Temperature, Weather.SnowLayers))
            : NSLOCTEXT("CelestWeather", "Pending", "Warte auf Wetterdaten"));
        if (bHasWeather) UE_LOG(LogTemp, Display, TEXT("[CelestWeather] Client displayed %s on %s."), *Weather.BiomeName, *Weather.Date);
    }
}

namespace
{
template<typename T>
T* LoadFieldAsset(const TCHAR* Name)
{
    const FString Path = FString(TEXT("/Game/Review/SeasonalLeafMaterial/")) + Name + TEXT(".") + Name;
    return LoadObject<T>(nullptr, *Path, nullptr, LOAD_NoWarn);
}
}

void ACelestWeatherTestField::BeginPlay()
{
    bShowWeatherLabel = true;
    if (GetNetMode() != NM_DedicatedServer)
    {
        auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
        auto* SnowMaterial = LoadFieldAsset<UMaterialInterface>(TEXT("M_FieldSnowSurface"));
        for (int32 Layer = 1; Layer <= 2; ++Layer)
        {
            auto* Ground = NewObject<UStaticMeshComponent>(this);
            Ground->SetupAttachment(RootComponent);
            Ground->SetStaticMesh(Cube);
            auto* BasicMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
            Ground->SetMaterial(0, SnowMaterial ? SnowMaterial : BasicMaterial);
            Ground->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(0.9, 0.94, 1));
            Ground->SetRelativeScale3D(FVector(30, 24, 0.06 * Layer));
            Ground->SetRelativeLocation(FVector(0, 0, 3 * Layer));
            Ground->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Ground->SetCastShadow(false);
            Ground->RegisterComponent();
            if (Layer == 1) ShallowSnow = Ground;
            else DeepSnow = Ground;
        }

        auto* ParticleMesh = LoadFieldAsset<UStaticMesh>(TEXT("SM_FieldPrecipitationCross"));
        if (ParticleMesh)
        {
            for (const bool bSnow : { false, true })
            {
                auto* Particles = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
                Particles->SetupAttachment(RootComponent);
                Particles->SetStaticMesh(ParticleMesh);
                Particles->SetMaterial(0, LoadFieldAsset<UMaterialInterface>(bSnow ? TEXT("M_FieldSnowfall") : TEXT("M_FieldRainfall")));
                Particles->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Particles->SetCastShadow(false);
                Particles->RegisterComponent();
                FRandomStream Random(bSnow ? 4861 : 1861);
                const int32 Count = bSnow ? 520 : 230;
                TArray<FTransform> Transforms;
                Transforms.Reserve(Count);
                for (int32 Index = 0; Index < Count; ++Index)
                {
                    const FVector Position(Random.FRandRange(-1430, 1430), Random.FRandRange(-1140, 1140), 0);
                    const float Width = bSnow ? Random.FRandRange(0.045f, 0.115f) : Random.FRandRange(0.028f, 0.048f);
                    const FVector Scale(Width, Width, bSnow ? Width : Random.FRandRange(0.34f, 0.74f));
                    const FRotator Rotation(bSnow ? Random.FRandRange(-20, 20) : 4.f, Random.FRandRange(-14, 14), 0);
                    Transforms.Emplace(Rotation, Position, Scale);
                }
                Particles->AddInstances(Transforms, false, false, false);
                if (bSnow) Snowfall = Particles;
                else Rain = Particles;
            }
        }

        SeasonalMaterials = LoadFieldAsset<UMaterialParameterCollection>(TEXT("MPC_Hornbeam_Trial"));
        const double Heights[] = {480, 420, 145};
        for (int32 Index = 0; Index < 3; ++Index)
        {
            const FString MeshName = FString::Printf(TEXT("SM_FieldVegetation_%d"), Index);
            auto* Mesh = LoadFieldAsset<UStaticMesh>(*MeshName);
            if (!Mesh) continue;
            auto* Plants = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
            Plants->SetupAttachment(RootComponent);
            Plants->SetStaticMesh(Mesh);
            Plants->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Plants->RegisterComponent();
            const FBox Bounds = Mesh->GetBoundingBox();
            const double Scale = Heights[Index] / FMath::Max(1., Bounds.Max.Z - Bounds.Min.Z);
            TArray<FTransform> Transforms;
            Transforms.Reserve(8);
            for (int32 Row = 0; Row < 2; ++Row)
            {
                for (int32 Column = 0; Column < 4; ++Column)
                {
                    const FVector Position(-990 + 640 * Column + Index * 110, -450 + 1100 * Row + Index * 250, -Bounds.Min.Z * Scale);
                    Transforms.Emplace(FRotator(0, 25 * (Column + Row), 0), Position, FVector(Scale));
                }
            }
            Plants->AddInstances(Transforms, false, false, false);
        }
    }
    Super::BeginPlay();
}
