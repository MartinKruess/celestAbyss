#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestCombatRange.h"
#include "CelestSkills.h"
#include "CelestCombatSource.h"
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
    inline bool IsCrossbowClass(const FString& Key){return Key.Equals(TEXT("summoner"),ESearchCase::IgnoreCase)||Key.Equals(TEXT("soulseeker"),ESearchCase::IgnoreCase);}
    inline bool IsAutoAttackClass(const FString& Key){return IsClass(Key)||IsCrossbowClass(Key);}
    inline bool IsSkill(int32 N){return N==37||N==51||N==86||N==88||N==97||N==121;}
    inline bool CanUseSkill(const FString& Key,int32 N){return (IsClass(Key)&&IsSkill(N))||((IsCrossbowClass(Key)||Key.Equals(TEXT("soulseeker"),ESearchCase::IgnoreCase))&&(N==24||N==47||N==51));}
}

UCLASS()
class CELESTFRONTENDAPI_API ACelestArrowProjectile : public AActor
{
    GENERATED_BODY()
public:
    bool HasImpacted()const{return bStuck;}
    bool bGroundAnchor=false,bBoundTargetHit=false;
    double FlightSpeed=CelestArrow::Speed;
    void LaunchAnchor(FVector Point);
    void AimAtLowestVisible(AActor* Target);

    FCelestArrowEffects Effects;
    FCelestSingleHitEffects HitEffects;
    UPROPERTY() TArray<FCelestDebuffSpec> DebuffEffects;
    int32 SourceSkillNumber=0;
    uint32 SoulSession=0; // Dedicated-only fence against late arrows from previous marks/lives.
    UPROPERTY(ReplicatedUsing=OnRep_SoulArrow) bool bSoulArrow=false;
    UFUNCTION() void OnRep_SoulArrow();
    uint64 PassiveActionId=0;
    TWeakObjectPtr<class ACelestPlayerState> PassiveSource;
    bool bBasicAttack=false,bTriggeredArrow=false;
    double ExplosionDamage=0,ExplosionDelay=0; // Dedicated-only launch snapshot.
    UPROPERTY(Replicated) bool bVanishOnHit=false;
    ACelestArrowProjectile();
    virtual void BeginPlay() override;
    virtual void Tick(float Seconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    void Launch(AActor* Target,double Damage,int32 Sequence,bool bFire=false,uint8 Style=0);
    static FVector ChooseAim(AActor* Target,FVector From,int32 Sequence);
    bool GetReleasePlane(FVector& Origin,FVector& Normal)const;
private:
    FCelestCombatSource CombatSource;
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestSoulCollectionTest;
    friend class FCelestSpecialMechanicsTest;
    friend class FCelestHunterEffectsTest;
    friend class FCelestArrowTest;
    friend class FCelestCrossbowAutoAttackTest;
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
