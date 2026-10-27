#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestMagicFlight.h"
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
    UPROPERTY() bool bActive=false;
};

UCLASS()
class CELESTFRONTENDAPI_API ACelestMagicProjectile : public AActor
{
    GENERATED_BODY()
public:
    ACelestMagicProjectile();
    virtual void BeginPlay() override;
    virtual void Tick(float Seconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    void Launch(const FVector& AimPoint,double Damage,uint8 Variant=0,FVector SurfaceNormal=FVector::ZeroVector);
    UFUNCTION() void Impact(const FHitResult& Hit);
private:
    UPROPERTY() TObjectPtr<class USphereComponent> Sphere;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> Orb;
    UPROPERTY(ReplicatedUsing=ApplyLaunch) FCelestMagicLaunch Flight;
    UFUNCTION() void ApplyLaunch();
    CelestMagic::FFlightPath Path;
    double SimulatedAge=0;
    double DamageSnapshot=0,LaunchTime=0;
    FVector LaunchOrigin=FVector::ZeroVector;
    bool bImpacted=false;
};
