#pragma once
#include "CoreMinimal.h"
#include "CelestSingleHitEffects.h"
#include "GameFramework/Actor.h"
#include "CelestMagicFlight.h"
#include "CelestDebuffs.h"
#include "CelestCombatSource.h"
#include "CelestMagicProjectile.generated.h"

USTRUCT()
struct FCelestMagicLaunch
{
    GENERATED_BODY()
    UPROPERTY() FVector Origin=FVector::ZeroVector;
    UPROPERTY() FVector End=FVector::ZeroVector;
    UPROPERTY() FVector SurfaceNormal=FVector::ZeroVector;
    UPROPERTY() double ServerTime=0;
    UPROPERTY() uint8 Variant=0;
    UPROPERTY() uint8 VisualStyle=0;
    UPROPERTY() bool bActive=false;
    UPROPERTY() TObjectPtr<AActor> HomingTarget;
    UPROPERTY() double MaximumTravel=0; // zero retains the fixed-point flight path
};

UCLASS()
class CELESTFRONTENDAPI_API ACelestMagicProjectile : public AActor
{
    GENERATED_BODY()
public:
    static constexpr int32 LuminosSkill = 231;
    int32 SourceSkillNumber=0;
    FCelestSingleHitEffects HitEffects;
    uint64 PassiveActionId=0;
    TWeakObjectPtr<class ACelestPlayerState> PassiveSource;
    UPROPERTY() TArray<FCelestDebuffSpec> DebuffEffects;
    ACelestMagicProjectile();
    virtual void BeginPlay() override;
    virtual void Tick(float Seconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    void Launch(const FVector& AimPoint,double Damage,uint8 Variant=0,FVector SurfaceNormal=FVector::ZeroVector);
    void LaunchHoming(const FVector& AimPoint,AActor* Target,double Damage,double AttackRange,uint8 Variant=0,FVector SurfaceNormal=FVector::ZeroVector,uint8 VisualStyle=0);
    void LaunchLuminos(FVector Direction, AActor* Target, double Damage);
    void LaunchHolyCross(FVector AimPoint, double Damage);
    UFUNCTION() void Impact(const FHitResult& Hit);
protected:
    virtual double FlightSpeed() const { return CelestMagic::FlightSpeed; }
    double SpecializedSkillSpeed(double Fallback) const;
    // Constructor only: all dimensions must be set before components register.
    void ConfigureLargeSkillVisual();
private:
    FCelestCombatSource CombatSource;
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestCatalogModifierTest;
    friend class FCelestTargetPassivesTest;
    friend class FCelestAttackSkillPassivesTest;
    friend class FCelestMovingTargetTest;
    friend class FCelestProjectileSkillTest;
#endif
    void AdvanceHoming(double EndAge);
    void AdvanceLuminos(double EndAge);
    void SetupLuminosVisual();
    void RenderLuminos(float DeltaSeconds);
    bool MoveFlight(const FVector& Destination);
    UPROPERTY() TObjectPtr<class USphereComponent> Sphere;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> WaterCrystal;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> Orb;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> CometHalo;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> CometTail;
    TWeakObjectPtr<class ACelestDruidSkillVisual> WindSlasherFlight;
    TWeakObjectPtr<class ACelestHerbalistVisual> HerbalistFlight;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> CometSparks;
    FVector PreviousVisualLocation=FVector::ZeroVector,VisualDirection=FVector::ForwardVector;
    void UpdateCometVisual();
    void ApplyCometPalette();
    UPROPERTY(ReplicatedUsing=ApplyLaunch) FCelestMagicLaunch Flight;
    UFUNCTION() void ApplyLaunch();
    CelestMagic::FFlightPath Path;
    double SimulatedAge=0;
    double Travelled=0,DepartureProgress=0;
    FVector LastHomingDirection=FVector::ForwardVector;
    double DamageSnapshot=0,LaunchTime=0;
    int32 AttackerLevelSnapshot=1;
    FVector LaunchOrigin=FVector::ZeroVector;
    bool bImpacted=false;
    double VisualScale=1;
    double NextLuminosSearch=0.;
    FVector LuminosHeading=FVector::ForwardVector;
    double LuminosAvoidWallUntil=0.;
    FVector LuminosWallHeading=FVector::ForwardVector;
    TWeakObjectPtr<class ACelestCreature> LuminosTarget;
    FRotator LuminosVisualRotation;
    double LuminosBank=0.;
    double LuminosFlapWeight=1.;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> LuminosParts;
    UPROPERTY() TObjectPtr<class UPointLightComponent> LuminosLight;
};

UCLASS()
class CELESTFRONTENDAPI_API ACelestSkillProjectile : public ACelestMagicProjectile
{
    GENERATED_BODY()
public:
    ACelestSkillProjectile();
protected:
    virtual double FlightSpeed() const override { return SpecializedSkillSpeed(800.); }
};
