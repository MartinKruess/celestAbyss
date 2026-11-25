#pragma once

#include "GameFramework/Actor.h"
#include "Engine/NetSerialization.h"
#include "CelestCombatDamage.h"
#include "CelestCompanionState.h"
#include "CelestCompanionActor.generated.h"

UCLASS()
class ACelestCompanionActor : public AActor
{
    GENERATED_BODY()
public:
    ACelestCompanionActor();
    void Configure(const struct FCelestCompanionRecord& Record, class ACelestCharacter* Pawn,int32 Index);
    FString PetId;
    void UpdateLevel(int32 NewLevel);
    void SetOrderedTarget(class ACelestCreature* Target);
    void AssistAgainst(class ACelestCreature* Target);
    class ACelestCreature* GetAssistTarget() const;
    int32 GetHudFormationSlot() const { return HudFormationSlot; }
    float GetHealthFraction() const { return HealthFraction; }
    bool IsRecalling() const { return RecallStartedAt>=0.; }
    bool IsAlive() const { return !IsRecalling() && (HasAuthority() ? CurrentHealth>0. : HealthFraction>0.f) && !IsActorBeingDestroyed(); }
    uint8 GetBuffMask() const { return (SupportRanks&15 ? 1 : 0) | (SupportRanks>>4 ? 2 : 0); }
    CelestCompanions::FSupportBonus SupportForHud(int32 Number, double& EndsAt) const;
    CelestCompanions::FSupportBonus SupportBonus() const;
    void ApplySupportBuff(int32 Number,int32 Rank,double Duration);
    void ReceiveMonsterHit(class ACelestCreature& Source, const CelestCombat::FDamageParts& Damage);
    void Heal(double Amount);
    bool UsesFirstSide() const { return Side==1; }
    virtual void Tick(float Seconds) override;
    virtual void EndPlay(EEndPlayReason::Type Reason) override;
    void UpdateCareClock();
    void ConfirmFeeding();
    void RejectFeeding();
    bool StartPortalSummon(const FVector& Forward);
    bool StartPortalRecall();
    FTransform PortalSummonTransform() const;
    class UCelestSummonProfile* GetSummonProfile() const { return SummonProfile; }
    double GetSummonStartedAt() const { return SummonStartedAt; }
    float GetSummonSize() const;
    void AttachSummonPortal(class ACelestCompanionPortal* Portal);
private:
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestInventorySliceTest;
    friend class FCelestPortalSummonTest;
#endif
    void Step();
    void UpdateVisualMotion(float Seconds);
    UPROPERTY() TObjectPtr<class USceneComponent> VisualRoot;
    // Local presentation only; the replicated actor remains the authoritative position.
    bool bVisualMotionInitialized=false;
    FVector DisplayLocation=FVector::ZeroVector,VisualFromLocation=FVector::ZeroVector,VisualTargetLocation=FVector::ZeroVector;
    FQuat DisplayRotation=FQuat::Identity,VisualFromRotation=FQuat::Identity,VisualTargetRotation=FQuat::Identity;
    double VisualMotionElapsed=.1;
    void MoveAlongGround(class ACelestCharacter& Pawn,class ACelestCreature* Target,const FVector& Follow,double Speed);
    double LocomotionSpeed(const class ACelestCharacter& Pawn,bool bCombat,const FVector& Follow);
    double CurrentFollowSpeed=0.; // Authority-local smoothing; movement already replicates.
    void SetHealth(double Value);
    void RefreshCombatHealth(int32 Trust);
    void RefreshSupport(int32 Trust);
    uint8 ActiveSupportRanks() const;
    UPROPERTY(ReplicatedUsing=RefreshOwnerHud) uint8 SupportRanks=0;
    UPROPERTY(ReplicatedUsing=RefreshOwnerHud) float BodySupportEndsAt=0.f;
    UPROPERTY(ReplicatedUsing=RefreshOwnerHud) float PetSupportEndsAt=0.f;
    struct FSupportBuff { int32 Rank=0; double EndsAt=0.; };
    FSupportBuff BodyBuff,PetBuff;
    UPROPERTY(ReplicatedUsing=RefreshOwnerHud) float HealthFraction=1.f;
    double CurrentHealth=0.;
    double MaxHealth=0.;
    UPROPERTY(ReplicatedUsing=RefreshOwnerHud) int32 HudFormationSlot=INDEX_NONE;
    UFUNCTION() void RefreshOwnerHud();
    virtual void OnRep_Owner() override;
    UPROPERTY() TObjectPtr<class UTextRenderComponent> Label;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> SlimeBody;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> SlimePigments;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> SlimeAir;
    UPROPERTY() TObjectPtr<class UMaterialInterface> BlueSlimeTemplate;
    UPROPERTY() TObjectPtr<class UMaterialInterface> PoisonSlimeTemplate;
    UPROPERTY() TObjectPtr<class UMaterialInterface> MetalSlimeTemplate;
    UPROPERTY() TObjectPtr<class UMaterialInterface> WaterSlimeTemplate;
    UPROPERTY() TObjectPtr<class UMaterialInterface> PoisonAirTemplate;
    UPROPERTY() TObjectPtr<class UMaterialInterface> WaterAirTemplate;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> SlimeHeadScutes;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> SlimePigmentMaterial;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> SlimeAirMaterial;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> WolfBody;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> SlimeMaterial;
    // Remote clients need only the body style and synchronized attack phase.
    UPROPERTY(ReplicatedUsing=RefreshSize) bool bSlimePresentation=false;
    UPROPERTY(Replicated) double SlimeAttackStartedAt=-1;
    UPROPERTY(Replicated) double SlimeAttackDuration=0;
    UPROPERTY(ReplicatedUsing=RefreshSlimeEvolution) uint8 SlimeEvolution=0;
    // Final presentation result only: friendly / combat / happy / uncomfortable.
    UPROPERTY(Replicated) uint8 SlimeFaceExpression=0;
    void UpdateSlimeExpression(bool bCombat);
    double HappyUntil=-1.,UncomfortableUntil=-1.;
    bool bLevelInitialized=false;
    uint8 VisualSlimeStyle=255;
    float MetalCombatAlpha=0.f;
    UFUNCTION() void RefreshSlimeEvolution();
    bool bPoisonMaterial=false;
    int32 VisualSlimeAppearance=INDEX_NONE;
    double EvolutionStartedAt=-1.;
    void RefreshSlimeInclusions();
    TWeakObjectPtr<class ACelestCreature> SlimeAttackTarget;
    bool bSlimeContactResolved=true;
    FVector LastVisualPosition=FVector::ZeroVector;
    double HopStartedAt=-1,LastMovedAt=-1;
    double MovementHopSeconds=.8,VisualMovementSpeed=0.,ObservedMovementSpeed=0.;
    double MovementSampleSeconds=0.,MovementSampleDistance=0.;
    // Local mesh transition only: initial replication never replays growth.
    int32 VisualLevel=0;
    double GrowthStartedAt=-1.,GrowthFromSize=1.;
    void UpdateSlimeVisual(float Seconds=0.f);
    void UpdatePortalSummon();
    void ClearPortalMask();
    void UpdatePortalRecall();
    // Every viewer consumes the shared cosmetic profile, server time and fixed portal point.
    UPROPERTY(Replicated) TObjectPtr<class UCelestRecallProfile> RecallProfile;
    UPROPERTY(Replicated) double RecallStartedAt=-1.;
    UPROPERTY(Replicated) FVector_NetQuantize10 RecallPortalPosition=FVector::ZeroVector;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> RecallFragments;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> RecallMembrane;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> RecallVolume;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> RecallBeam;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> RecallMembraneMaterial;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> RecallVolumeMaterial;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> RecallBeamMaterial;
    TArray<FVector> RecallFragmentStarts;
    bool bRecallVisualsInitialized=false;
    double RecallVisualEpoch=-1.,RecallVisualInitialAge=0.;

    // All viewers consume only this confirmed presentation, not care/skill execution data.
    UPROPERTY(Replicated) TObjectPtr<class UCelestSummonProfile> SummonProfile;
    UPROPERTY(Replicated) double SummonStartedAt=-1.;
    UPROPERTY(Replicated) FVector_NetQuantize10 SummonPlaneGround=FVector::ZeroVector;
    UPROPERTY(Replicated) float SummonYaw=0.f;
    UPROPERTY() TObjectPtr<class ACelestCompanionPortal> ActiveSummonPortal;
    UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> SummonMaskedMaterials;
    bool bPortalMaskActive=false;
    void CancelSlimeAttack();
    // Clients consume only the start of an idle gesture, never the care counters.
    UPROPERTY(Replicated) double HungerHintStartedAt=-1;
    // All viewers need only the confirmed feeding reaction's start time.
    UPROPERTY(Replicated) double FeedingStartedAt=-1;
    FLinearColor SlimeTint() const;
    double LastCareAt=0.,LastHungerHintAt=-1.,NextCareDebugAt=0.;
    bool bCareClockStarted=false;
    void UpdateHungerHint(bool bIdle);
    double HungerHopOffset(double Now) const;
    UPROPERTY(ReplicatedUsing=RefreshName) FString DisplayName;
    UFUNCTION() void RefreshName();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    TWeakObjectPtr<class ACelestCharacter> OwnerPawn;
    FString Variant;
    FTimerHandle StepTimer;
    UPROPERTY(ReplicatedUsing=RefreshSize) int32 Level=1;
    UFUNCTION() void RefreshSize();
    int32 Side=1;
    TArray<FVector> WalkingRoute;
    int32 WalkingWaypoint=0;
    FVector RouteGoal=FVector::ZeroVector;
    TWeakObjectPtr<class ACelestCreature> RouteTarget;
    bool bRouteForCombat=false;
    double NextPathSearch=0.;
    int32 FailedPathSearches=0;
    TWeakObjectPtr<class ACelestCreature> UnreachableTarget;
    FVector UnreachableTargetLocation=FVector::ZeroVector;
    double RetryUnreachableAt=0.;
    double LastCloseToOwner=0.;
    double NextAttack=0.;
    bool bHasOwnerOrder=false;
    TWeakObjectPtr<class ACelestCreature> AssistTarget;
};

UCLASS()
class ACelestCompanionPortal : public AActor
{
    GENERATED_BODY()
public:
    ACelestCompanionPortal();
    void Initialize(bool bIsRecall,class UCelestSummonProfile* Profile=nullptr,double StartedAt=-1.,float Size=1.f);
    virtual void Tick(float Seconds) override;
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
private:
    void AddLayer(const TCHAR* Shape,const TCHAR* Material,const FVector& Location,
        const FRotator& Rotation,const FVector& Scale,int32 SortPriority);
    UPROPERTY(Replicated) bool bRecall=false;
    UPROPERTY(Replicated) TObjectPtr<class UCelestSummonProfile> ExitProfile;
    UPROPERTY(Replicated) double StartedAt=-1.;
    UPROPERTY(Replicated) float ProfileSize=1.f;
    UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> PortalMaterials;
    float VisualAge=0.f;
};
