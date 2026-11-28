#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestDruidSkillVisual.generated.h"

class ACharacter;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;

namespace CelestDruidVisual
{
    constexpr int32 WaterPower = 193;
    constexpr int32 WindSlasher = 221;
    constexpr uint8 WindProjectileStyle = 8;
    constexpr int32 WindShackles = 125;
    constexpr uint8 ShacklesProjectileStyle = 9;
}

UCLASS()
class ACelestDruidSkillVisual : public AActor
{
    GENERATED_BODY()
public:
    ACelestDruidSkillVisual();
    static void WaterOn(ACharacter& Recipient);
    static ACelestDruidSkillVisual* WindCast(ACharacter& Caster, double Duration, const FVector& Direction);
    static ACelestDruidSkillVisual* WindFlight(AActor& Projectile, const FVector& Direction, double Age);
    static FVector WindReleaseOrigin(const ACharacter& Caster, const FVector& Aim);
    static void WindImpact(UWorld& World, const FVector& Point, const FVector& Direction);
    static bool HasWindMaterial();
    void StopCast();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    enum class EEffect : uint8 { Water, Cast, Flight, Impact };
    EEffect Effect = EEffect::Impact;
    UPROPERTY(Replicated) double ImpactStartedAt = 0.;
    TWeakObjectPtr<AActor> Subject;
    FVector Direction = FVector::ForwardVector;
    FVector LastPosition = FVector::ZeroVector;
    double Clock = 0.;
    double Duration = 0.;
    double FlightTail = 0.;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Parts;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Materials;
    struct FDrop
    {
        double Start, Lifetime, Size, Carry, Drift, Lift;
    };
    TArray<FDrop> Drops;

    static ACelestDruidSkillVisual* Local(UWorld& World, const FVector& At);
    void AddPart(UStaticMesh& Mesh, UMaterialInterface& Material, int32 Mode = 0, int32 Sort = 0);
    void PlaceCard(int32 Index, const FVector& At, double Width, double Height, double Alpha,
                   double Phase, FVector Axis, const FVector& Camera, bool bGround = false);
    void UpdateWater();
    void UpdateCast(const FVector& Feet, const FVector& Camera);
    void UpdateFlight(const FVector& Camera);
    void UpdateImpact(const FVector& Camera);
};
