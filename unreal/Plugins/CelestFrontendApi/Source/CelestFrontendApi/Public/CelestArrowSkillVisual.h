#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestArrowSkillVisual.generated.h"

namespace CelestArrowStyle
{
    constexpr uint8 Precision=1,Shock=2,Reinforced=3,Ancestor=4;
    inline uint8 ForSkill(int32 Number){return Number==86?Precision:Number==97?Shock:Number==121?Reinforced:0;}
}

// Instanced three-dimensional filaments. Entirely local cosmetic simulation.
UCLASS()
class CELESTFRONTENDAPI_API ACelestArrowSkillVisual : public AActor
{
    GENERATED_BODY()
public:
    ACelestArrowSkillVisual();
    virtual void Tick(float Seconds)override;
    UFUNCTION(BlueprintCallable) void FollowProjectile(AActor* Projectile,uint8 Style);
    UFUNCTION(BlueprintCallable) void FollowCast(AActor* Caster,uint8 Style);
    UFUNCTION(BlueprintCallable) void StopFlight();
    UFUNCTION(BlueprintCallable) void BurstAtSurface(FVector Position,FVector Normal,UPrimitiveComponent* Surface,uint8 Style,FName Bone=NAME_None);
    UFUNCTION(BlueprintCallable) void AdvanceVisual(float Seconds);
private:
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestArrowVisualTest;
#endif
    struct FMote {FVector Position,Velocity;float Age=0,Life=0;};
    struct FSurfaceArc {TArray<FVector> LocalPoints;};
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Core;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Halo;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> CoreMaterial;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> HaloMaterial;
    TWeakObjectPtr<AActor> Source;
    TWeakObjectPtr<UPrimitiveComponent> SurfaceComponent;
    FName SurfaceBone;
    TArray<FSurfaceArc> SurfaceArcs;
    TArray<FMote> Motes;
    TArray<FTransform> CoreTransforms,HaloTransforms;
    FVector Previous=FVector::ZeroVector,Forward=FVector::ForwardVector,ImpactNormal=FVector::UpVector;
    FVector ReleaseOrigin=FVector::ZeroVector,ReleaseNormal=FVector::ForwardVector;
    bool bClipRelease=false;
    bool bCharging=false;
    FRandomStream Random{14293};
    uint8 VisualStyle=0;
    float Age=0,StoppedAge=0,Emission=0;
    bool bFlying=false,bStopped=false,bImpact=false,bPrevious=false,bReady=false;
    static constexpr int32 Capacity=256;
    void Prepare(uint8 Style);
    void Beam(FVector A,FVector B,double Width,float Strength=1);
    void Ring(FVector Center,FVector X,FVector Y,double Radius,int32 Segments,double Width);
    void Flight(FVector Tip);
    void ImpactVisual();
    void Emit(FVector P,FVector V,float Life);
};
