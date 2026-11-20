#pragma once
#include "Engine/DataAsset.h"
#include "CelestRecallProfile.generated.h"

/** Shared cosmetic recall settings. Only the confirmed start/profile/portal position replicate. */
UCLASS(BlueprintType)
class CELESTFRONTENDAPI_API UCelestRecallProfile : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,BlueprintReadOnly) float FarewellDuration=.65f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) float PortalOpenDuration=.2f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) float BeamDuration=.2f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) float DissolveDuration=.8f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) float FragmentTravelDuration=.6f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) float CloseDuration=.25f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) float PortalHeightOffset=90.f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) int32 ParticleCount=40;
    UPROPERTY(EditAnywhere,BlueprintReadOnly) float LocalCellSize=14.f;
    // Baked, area-weighted samples of the actual body mesh, in mesh-local centimeters.
    UPROPERTY(EditAnywhere,BlueprintReadOnly) TArray<FVector> SurfacePoints;
    bool IsUsable() const;
    double DissolveAt() const { return FarewellDuration+PortalOpenDuration+BeamDuration; }
    double Duration() const { return DissolveAt()+DissolveDuration+FragmentTravelDuration+CloseDuration; }
    double Progress(double Age) const;
    static double CellThreshold(const FVector& LocalPoint,double CellSize);
};
