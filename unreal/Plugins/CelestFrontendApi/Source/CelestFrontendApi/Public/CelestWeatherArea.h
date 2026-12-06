#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestWeatherArea.generated.h"

class UMaterialParameterCollection;
class UMeshComponent;
class UTextRenderComponent;

UENUM(BlueprintType)
enum class ECelestWeatherSeason : uint8 { Summer, Autumn, Winter, Spring };

UENUM(BlueprintType)
enum class ECelestPrecipitation : uint8 { None, Rain, Snow };

USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestWeatherSnapshot
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FString BiomeName;
    UPROPERTY(BlueprintReadOnly) FString Date;
    UPROPERTY(BlueprintReadOnly) ECelestWeatherSeason Season = ECelestWeatherSeason::Summer;
    UPROPERTY(BlueprintReadOnly) ECelestPrecipitation Precipitation = ECelestPrecipitation::None;
    UPROPERTY(BlueprintReadOnly) float SeasonProgress = 0;
    UPROPERTY(BlueprintReadOnly) float Temperature = 0;
    UPROPERTY(BlueprintReadOnly) uint8 SnowLayers = 0;
    UPROPERTY(BlueprintReadOnly) bool bThawing = false;
};

UCLASS(Blueprintable)
class CELESTFRONTENDAPI_API ACelestWeatherArea : public AActor
{
    GENERATED_BODY()
public:
    ACelestWeatherArea();
    void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UFUNCTION(BlueprintPure, Category="Weather")
    FCelestWeatherSnapshot GetWeather() const { return Weather; }

protected:
    void BeginPlay() override;
    void EndPlay(const EEndPlayReason::Type Reason) override;

    UPROPERTY(EditAnywhere, Category="Weather") FString BiomeKey = TEXT("forest");
    UPROPERTY(EditAnywhere, Category="Weather") FString RegionKey;
    UPROPERTY(EditAnywhere, Category="Weather|Visuals") TObjectPtr<UMeshComponent> Rain;
    UPROPERTY(EditAnywhere, Category="Weather|Visuals") TObjectPtr<UMeshComponent> Snowfall;
    UPROPERTY(EditAnywhere, Category="Weather|Visuals") TObjectPtr<UMeshComponent> ShallowSnow;
    UPROPERTY(EditAnywhere, Category="Weather|Visuals") TObjectPtr<UMeshComponent> DeepSnow;
    UPROPERTY(EditAnywhere, Category="Weather|Visuals") TObjectPtr<UMaterialParameterCollection> SeasonalMaterials;
    UPROPERTY(VisibleAnywhere, Category="Weather|Visuals") TObjectPtr<UTextRenderComponent> WeatherLabel;
    UPROPERTY(EditAnywhere, Category="Weather|Visuals") bool bShowWeatherLabel = false;

private:
    UPROPERTY(ReplicatedUsing=OnRep_Weather) FCelestWeatherSnapshot Weather;
    UFUNCTION() void OnRep_Weather();
    void RefreshWeather();

    FTimerHandle RefreshTimer;
    bool bRequestPending = false;
    bool bReportedFailure = false;
};

UCLASS(NotBlueprintable)
class ACelestWeatherTestField : public ACelestWeatherArea
{
    GENERATED_BODY()

protected:
    void BeginPlay() override;
};
