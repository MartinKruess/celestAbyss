#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestCombatRange.h"
#include "CelestSkills.h"
#include "CelestArrowProjectile.generated.h"

namespace CelestArrow
{
    constexpr double Range=CelestCombatRange::Bow;
    constexpr double Speed=1600.; // Visible flight for the first calibration pass.
    constexpr double Retention=20.;
    constexpr double Penetration=5.;
    constexpr double Length=80.;
    constexpr double WaveSpacing=.25; // Provisional visual timing, not final Salve tuning.
    inline bool IsClass(const FString& Key){return Key.Equals(TEXT("hunter"),ESearchCase::IgnoreCase);}
    inline bool IsSkill(int32 N){return N==37||N==51||N==86||N==88||N==97||N==121;}
}

// Shared only by the two arrows of one server-authorized activation.
struct FCelestBoundShotPair
{
    TWeakObjectPtr<class ACelestCreature> Target;
    TWeakObjectPtr<class ACelestPlayerState> Source;
    uint64 LifeId=0;
    uint8 HitMask=0;
    bool bRootApplied=false;
    TArray<FCelestDebuffSpec> RootEffects;
    void Record(class ACelestCreature* HitTarget,uint8 Shot,double Applied,AController* Controller);
};

UCLASS()
class CELESTFRONTENDAPI_API ACelestArrowProjectile : public AActor
{
    GENERATED_BODY()
public:
    TSharedPtr<FCelestBoundShotPair> BoundPair;
    uint8 BoundShotIndex=0;
    FCelestArrowEffects Effects;
    FCelestSingleHitEffects HitEffects;
    UPROPERTY() TArray<FCelestDebuffSpec> DebuffEffects;
    int32 SourceSkillNumber=0;
    uint64 PassiveActionId=0;
    TWeakObjectPtr<class ACelestPlayerState> PassiveSource;
    bool bBasicAttack=false,bTriggeredArrow=false;
    UPROPERTY(Replicated) bool bVanishOnHit=false;
    ACelestArrowProjectile();
    virtual void BeginPlay() override;
    virtual void Tick(float Seconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    void Launch(AActor* Target,double Damage,int32 Sequence,bool bFire=false,uint8 Style=0);
    static FVector ChooseAim(AActor* Target,FVector From,int32 Sequence);
    bool GetReleasePlane(FVector& Origin,FVector& Normal)const;
private:
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestSpecialMechanicsTest;
    friend class FCelestHunterEffectsTest;
    friend class FCelestArrowTest;
    friend class FCelestArrowVisualTest;
#endif
    UPROPERTY() TObjectPtr<class USphereComponent> Tip;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> Mesh;
    UPROPERTY(ReplicatedUsing=OnRep_Release) FVector ReleaseOrigin=FVector::ZeroVector;
    UPROPERTY(ReplicatedUsing=OnRep_Release) FVector ReleaseNormal=FVector::ZeroVector;
    UFUNCTION() void OnRep_Release();
    void UpdateMeshReveal();
    UPROPERTY(ReplicatedUsing=OnRep_Stuck) bool bStuck=false;
    UPROPERTY(ReplicatedUsing=OnRep_Fire) bool bFireArrow=false;
    UPROPERTY() TObjectPtr<class ACelestFireArrowVisual> FireVisual;
    UPROPERTY(ReplicatedUsing=OnRep_SkillStyle) uint8 SkillVisualStyle=0;
    UPROPERTY() TObjectPtr<class ACelestArrowSkillVisual> SkillVisual;
    bool bSkillImpactReceived=false;
    UFUNCTION() void OnRep_SkillStyle();
    UFUNCTION(NetMulticast,Reliable) void MulticastSkillImpact(FVector Position,FVector Normal,class UPrimitiveComponent* Surface,FName Bone,uint8 Style);
    UFUNCTION() void OnRep_Fire();
    UFUNCTION(NetMulticast,Reliable) void MulticastFireImpact(FVector Position,FVector Normal);
    UFUNCTION() void OnRep_Stuck();
    TWeakObjectPtr<AActor> TargetActor;
    FVector LocalAim=FVector::ZeroVector,Direction=FVector::ForwardVector;
    double DamageSnapshot=0,Travelled=0;
    int32 AttackerLevelSnapshot=1;
    bool bLaunched=false;
    void Advance(double Seconds);
    void Impact(const FHitResult& Hit);
};
