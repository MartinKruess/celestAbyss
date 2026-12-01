#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CelestMagicFlight.h"
#include "CelestSkills.h"
#include "CelestCombatHit.h"
#include "CelestCombatActionState.h"
#include "CelestCharacter.generated.h"

// One active cast owns its rank snapshot, target and timer. Never replicated.
enum class ECelestCastKind : uint8 { None, Attack, Healing, Buff };
struct FCelestCastContext
{
    ECelestCastKind Kind=ECelestCastKind::None;
    FCelestProjectileRank AttackRank;
    int32 BuffLevel=0;
    int32 HealingLevel=0;
    double TamingChance=0.;
    uint32 TamingTargetLife=0;
    FString CompanionId;
    TWeakObjectPtr<class ACelestCompanionActor> SupportTarget;
    int32 SupportPulses=0;
    TWeakObjectPtr<class ACelestCreature> Target;
    TWeakObjectPtr<class ACelestCreature> FollowUpTarget;
    FVector IceLanceGround = FVector::ZeroVector;
    FVector JudgementGround = FVector::ZeroVector;
    TWeakObjectPtr<class ACelestIceLanceV2Visual> IceLanceVisual;
    FCelestTimedStrikeState TimedStrike;
    FTimerHandle Timer;
};

UCLASS()
class CELESTFRONTENDAPI_API ACelestCharacter : public ACharacter
{
    GENERATED_BODY()
    friend class ACelestBatchArea;
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestBatchAreaTest;
    friend class FCelestStealthTest;
    friend class FCelestBoundShotTest;
    friend class FCelestPhysicalAreaTest;
    friend class FCelestExtendedPhysicalAreaTest;
    friend class FCelestDanceRockTest;
    friend class FCelestRogueAreaTest;
    friend class FCelestRogueTimingTest;
    friend class FCelestBreakthroughTest;
    friend class FCelestInventorySliceTest;
#endif
public:
    // Dedicated-owned environment preference; BowPresentation is the existing
    // replicated result consumed by the owner's and observers' animation layers.
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Celest|Weapons") void SetFieldWeaponsDrawn(bool Drawn);
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Celest|Weapons") void SetWeaponMounted(bool Mounted);
    bool bFieldWeaponsDrawn=true, bFieldWeaponsInitialized=false, bWeaponMounted=false;
    void UpdateWeaponTransition(float Seconds);
    bool IsWeaponEquipped() const { return bLocalWeaponEquipped; }
    UPROPERTY(Transient) TObjectPtr<class UAnimSequence> WeaponTransitionClip;
    double WeaponTransitionPosition=0;
    float WeaponTransitionWeight=0;
    bool bWeaponTransitionActive=false, bWeaponTransitionDrawing=false;
    bool bLocalWeaponEquipped=false, bWeaponTransitionInitialized=false, bPreviousWeaponWanted=false;
    float WeaponTransitionGrip=0;
    bool IsBeforeWeaponDrawGrip() const;
    bool IsWaitingForAdventurerWeaponDraw() const;
    // Owner consumes only these result values. Execution/session data stays on Dedicated.
    UPROPERTY(Replicated) TObjectPtr<class ACelestCreature> SoulMarkedTarget;
    UPROPERTY(Replicated) double SoulMarkUntil=0;
    UPROPERTY(Replicated) uint8 SoulCount=0;
    UPROPERTY(Replicated) bool bSoulWeaponPose=false; // Observer-facing fixed release pose only.
    uint32 SoulSession=0;
    uint64 SoulLifeId=0;
    int32 SoulApplications=0;
    double SoulNextRelease=0;
    bool bSoulMarkPending=false;
    bool bSoulCollectorHeld=false; // Dedicated input state, never replicated.
    int32 SoulHeldBar=1,SoulHeldIndex=0;
    int32 SoulCollectorInputIndex=INDEX_NONE; // Local physical key, never replicated.
    FTimerHandle SoulRepeatTimer;
    UFUNCTION(Server,Reliable) void ServerSetSoulCollectorHeld(int32 Bar,int32 Index,bool bHeld);
    void StartSoulCast(const FCelestSkillSummary& Skill,const FCelestProjectileRank& Rank,class ACelestCreature* Target);
    void CompleteSoulCast();
    bool ConfirmSoulHit(class ACelestCreature* Target,uint32 Session,bool bMark,FVector Position);
    void UpdateSoulPresentation(float Seconds);
    void ResetSoulCollection();
    UFUNCTION(Client,Reliable) void ClientSoulReturned(FVector Position,uint32 Session);
    UFUNCTION(NetMulticast,Unreliable) void MulticastSoulFacing(FVector Aim);
    UPROPERTY(Transient) TObjectPtr<class ACelestSoulVisual> SoulVisual;
    void OnSuccessfulArrow(class ACelestCreature* Target,const FCelestArrowEffects& Effects,int32 SkillNumber,bool bBasic,bool bTriggered);
    TWeakObjectPtr<class ACelestCreature> AncestorTarget;
    UPROPERTY() TObjectPtr<class ACelestAncestorVisual> AncestorVisual;
    ACelestCharacter();
    virtual void Tick(float Seconds) override;
    virtual void BeginPlay() override;
    virtual void OnRep_PlayerState() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    void CastUnarmedMagic(class ACelestCreature* Target);
    UFUNCTION(BlueprintCallable, Category="Celest|Diagnostics") void PreviewWindGesture();
    UFUNCTION(Server,Reliable) void ServerPreviewWindGesture();
    UFUNCTION(NetMulticast,Reliable) void MulticastPreviewWindGesture();
    UFUNCTION(Server,Reliable) void ServerCastUnarmedMagic(class ACelestCreature* Target);
    UFUNCTION(NetMulticast,Unreliable) void MulticastMagicWindup(FVector Aim,uint8 Variant,float PlayRate);
    UFUNCTION(NetMulticast,Reliable) void MulticastCancelMagicWindup();
    void UpdateStealthVisibility();
    void StartShadowCharge(const FCelestSkillSummary& Skill,const FCelestProjectileRank& Rank,class ACelestCreature* Target);
    void BeginShadowCharge();
    void StartDeadlyDance(const FCelestSkillSummary& Skill,const FCelestProjectileRank& Rank,class ACelestCreature* Target);
    void BeginDanceHop();
    void FinishDanceDash();
    void CompleteDanceHit();
    void ResetDeadlyDance();
    UFUNCTION(NetMulticast, Unreliable) void MulticastDanceHop(float Seconds);
    bool PlanDanceLanding(class ACelestCreature* Target,FVector& Goal) const;
    FCelestDanceState Dance;

    bool MovementPathSafe(const FVector& From,const FVector& Goal,bool bIgnoreCreatures=false) const;

    void StartBatchArea(const FCelestSkillSummary& Skill,const FCelestProjectileRank& Rank,class ACelestCreature* Target);
    void CompleteBatchArea();
    bool bBatchEnergyActive=false;
    void StartPhysicalArea(const FCelestSkillSummary& Skill,const FCelestProjectileRank& Rank);
    void CompletePhysicalArea();
    bool StartAreaHitSequence();
    void TickAreaHitSequence();
    void ResetAreaHitSequence();
    FCelestAreaSequenceState AreaSequence;

    void StartBoundShot(const FCelestSkillSummary& Skill,const FCelestProjectileRank& Rank,class ACelestCreature* Target);
    void ReleaseBoundShot();
    void ResetBoundShot();
    UFUNCTION(NetMulticast,Reliable) void MulticastBoundRoll(FVector Direction,float Duration,uint8 Variant=0);
    FCelestBoundShotState BoundShot;

    FVector PendingDashDirection=FVector::ZeroVector;
    void TickOriginalRoll();
    void FinishOriginalRoll();
    void StartRollCamera();
    void RestoreRollCamera();
    TWeakObjectPtr<class USpringArmComponent> RollCameraArm;
    TWeakObjectPtr<class USceneComponent> RollCameraParent;
    FName RollCameraSocket;
    FTransform RollCameraRelative;
    bool bRollCameraLag=false;
    float RollCameraLagSpeed=0,RollCameraLagMaxDistance=0;
    FTimerHandle RollCameraRestoreTimer;
    bool bOriginalRoll=false,bRollPostProcessDisabled=false;
    double OriginalRollStart=0;
    uint8 OriginalRollVariant=0;
    FVector RollMeshLocation=FVector::ZeroVector;
    UPROPERTY(Transient) TSubclassOf<class UAnimInstance> RollAnimClass;

    void StartDashMotion(FVector Goal,double Duration);
    bool bShadowChargeAuthorized=false;
    uint64 ShadowChargeLifeId=0;
    void StartDash(const FCelestSkillSummary& Skill);
    UFUNCTION(Server,Reliable) void ServerCastDodgeRoll(FVector Direction);
    UFUNCTION(Server,Reliable) void ServerCastMovementSkill(int32 Bar,int32 Index,FVector Direction);
    void TickDash();
    void CancelDash(bool bCancelShadow=true);
    bool ShouldHideStealthFrom(AController* Viewer) const;
    UFUNCTION(NetMulticast,Reliable) void MulticastDash(FVector Goal,float Duration);
    bool bDashActive=false;
    double DashUntil=0;
    uint16 DashRootMotionId=0;
    UFUNCTION(Server,Reliable) void ServerToggleAutoAttack(class ACelestCreature* Target);
    UFUNCTION(Server,Reliable) void ServerUpdateAutoAttackTarget(class ACelestCreature* Target);
    // Trusted server-side skill execution hook; duration excludes recovery.
    void BeginSkillAction(double Duration);
    UFUNCTION(NetMulticast, Unreliable) void MulticastAdventurerAttackAnimation(int32 SkillNumber, float PresentationSeconds = 0.f);
    UFUNCTION(NetMulticast, Reliable) void MulticastButcherShockwaveStart(int32 SkillNumber, float WindupSeconds);
    UFUNCTION(NetMulticast, Reliable) void MulticastButcherShockwaveRelease();
    void StopAutoAttack();
    UFUNCTION(Server,Reliable) void ServerOrderCompanionAttack(class ACelestCreature* Target);
    bool IsCastingSkill() const { return CastingSkill!=0; }
    bool IsCastingLifeTransfer() const { return CastingSkill==250; }
    void EnforceDebuffControls();
    UFUNCTION(Server,Reliable) void ServerCancelCombatAction();
    UPROPERTY(Replicated) bool bCombatActionActive=false;
    UPROPERTY(Replicated) bool bAutoAttackActive=false;
    UFUNCTION(Server,Reliable) void ServerCastToolbarSkill(int32 Bar,int32 Index,class ACelestCreature* Target);
    UFUNCTION(Server,Reliable) void ServerCastLifeTransfer(int32 Bar,int32 Index,int32 CompanionSlot);
    UFUNCTION(NetMulticast,Unreliable) void MulticastSkillWindup(FVector Aim,float CastSeconds,bool bWaterSphere);
    UFUNCTION(NetMulticast,Unreliable) void MulticastHerbalistWindup(FVector Aim, float CastSeconds, bool bBall);
    UFUNCTION(NetMulticast,Unreliable) void MulticastWindSlasherWindup(FVector Aim,float CastSeconds);
    UFUNCTION(NetMulticast,Reliable) void MulticastShieldSkill(FVector Aim,uint8 Phase,float PlayRate);
    UFUNCTION(NetMulticast,Unreliable) void MulticastArrowFacing(FVector Aim);
    // Observer-facing weapon/upper-body state only; no execution data.
    UPROPERTY(Replicated) uint8 BowPresentation=0; // idle, ready, prepare, fight
    UFUNCTION(Server,Reliable) void ServerSetBowReady(bool Selected);
    bool bBowTargetSelected=false;
    double BowReadyUntil=0,BowShotUntil=0,BowObservedHealth=-1;
    // Local turn target comes from the existing multicast; no additional replicated data.
    bool bArrowFacingActive=false;
    double ArrowFacingYaw=0;
    UFUNCTION(NetMulticast,Unreliable) void MulticastMeleeWindup(FVector Aim,bool bOffHand,float HitDelay,float CycleSeconds,uint8 SwingIndex);
    UFUNCTION(NetMulticast, Unreliable) void MulticastMeleeContactCut(FVector_NetQuantize TargetCenter, bool bOffHand, bool bChargedStrike = false);
    // Animation family may bind here without owning gameplay hit timing or damage.
    UFUNCTION(BlueprintImplementableEvent,Category="Celest|Animation") void MeleeAutoAttackSwing(bool bOffHand,float HitDelay,float CycleSeconds);
    UFUNCTION(NetMulticast,Reliable) void MulticastArrowCharge(uint8 Style,bool bStart);
    UFUNCTION(NetMulticast,Unreliable) void MulticastMovementBuffActivated();
    UFUNCTION(NetMulticast,Unreliable) void MulticastBodyBuffActivated(uint8 Style);
    UFUNCTION(NetMulticast,Reliable) void MulticastTamingVisual(AActor* Target, FVector_NetQuantize Ground, float Duration, uint8 Phase);
    virtual bool CanJumpInternal_Implementation() const override;
    virtual void OnJumped_Implementation() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    void SetRunning(bool Requested);
    void ApplyDeathState();
    UFUNCTION(Server,Reliable) void ServerSetRunning(bool Requested);
    UFUNCTION(Server,Reliable) void ServerToggleSitting();
private:
    friend void UpdateTwoHandedWeapon(ACelestCharacter*, const ACelestPlayerState*);
    bool bDeathApplied=false;
    bool bSavedDeathPostProcessDisabled=false;
    UPROPERTY(Transient) TSubclassOf<class UAnimInstance> SavedDeathAnimClass;
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestDashTest;
    friend class FCelestRemainingMechanicsTest;
    friend class FCelestDefinedCombatTest;
    friend class FCelestCatalogModifierTest;
    friend class FCelestSpecialMechanicsTest;
    friend class FCelestAttackSkillPassivesTest;
    friend class FCelestPermanentPassivesTest;
    friend class FCelestTriggeredPassivesTest;
    friend class FCelestTargetPassivesTest;
    friend class FCelestHealingTest;
    friend class FCelestHunterEffectsTest;
    friend class FCelestProjectileSkillTest;
    friend class FCelestMovementBuffTest;
    friend class FCelestBuffCatalogTest;
    friend class FCelestBodyBuffActivationTest;
    friend class FCelestArrowTest;
    friend class FCelestCombatRangeTest;
    friend class FCelestTargetingTest;
    friend class FCelestShieldSkillsTest;
    friend class FCelestMeleeAutoAttackTest;
    friend class FCelestCrossbowAutoAttackTest;
#endif
    void StartBreakthrough(const FCelestSkillSummary& Skill,const FCelestProjectileRank& Rank);
    void ReleaseBreakthrough();
    void FinishBreakthrough();
    void ResetBreakthrough();
    TArray<class ACelestCreature*> BreakthroughTargets(const FVector& Center,int32 Maximum,bool bExcludeFirst) const;
    bool BreakthroughHit(class ACelestCreature* Target,double Fraction);
    UFUNCTION(NetMulticast,Reliable) void MulticastBreakthroughPassage(bool bEnabled,FVector Goal=FVector::ZeroVector);
    bool CreaturePassageLandingClear(const FVector& Goal) const;
    TArray<TWeakObjectPtr<AActor>> DashIgnoredCreatures;
    FCelestBreakthroughState Breakthrough;

    FCelestShieldState Shield;

    // Dedicated execution state only; never added to the replicated skill catalog.

    void ReleaseShieldComboHit();
    void StartShieldSkillCast(const FCelestSkillSummary& Skill,const FCelestProjectileRank& Rank,class ACelestCreature* Target);
    void BeginShieldAnimation();
    void BeginShieldCharge();
    void TickShieldCharge();
    void FinishShieldCharge();
    void CompleteShieldImpact();
    void ResetShieldSkill();
    bool ShieldPathSafe(const FVector& Goal) const;
    UPROPERTY(Replicated) int32 CastingSkill=0;
    // The replicated skill number is presentation; this context is Dedicated-only.
    FCelestCastContext CastAction;
    void FinishSkillAction(bool bCompleted=true);
    void StartRogueTimedStrike(const FCelestSkillSummary& Skill, const FCelestProjectileRank& Rank, class ACelestCreature* Target);
    void ReleaseRogueTimedStrike();
    void StartCompanionBuff(const FCelestSkillSummary& Skill);
    void CompleteCompanionBuff();
    void PulseLifeTransfer();
    void BuffActiveCompanions(int32 Number,int32 Rank,double Duration);
    void StartMovementBuffCast(const FCelestSkillSummary& Skill,class ACelestCreature* Target=nullptr);
    void CompleteMovementBuffCast();
    void StartHealingCast(const FCelestSkillSummary& Skill);
    void StartTamingCast(const FCelestSkillSummary& Skill, ACelestCreature* Target);
    UPROPERTY(Transient) TObjectPtr<class ACelestHealerSkillVisual> TamingVisual;
    void CompleteTamingCast();
    void StartCompanionCast(const FCelestSkillSummary& Skill);
    void CompleteCompanionCast();
    void CompleteHealingCast();
    struct FPendingHeal { int32 Number=0; double At=0; double Amount=0; bool bAura=false; };
    TArray<FPendingHeal> PendingHeals;
    FTimerHandle HealingTimer;
    TWeakObjectPtr<class ACelestHealingVisual> RecoveryVisual;
    void ProcessHealing();
    void CancelHealingAura();
    void CompleteStatusAttack(const FCelestProjectileRank& Rank,class ACelestCreature* Target,int32 Number);
    void CompleteSkillCast();
    void CancelSkillCast();
    bool ValidateSkillTarget(class ACelestCreature* Target,double Range=-1) const;
    FTimerHandle ArrowWaveTimer;
    UPROPERTY() TObjectPtr<class ACelestArrowSkillVisual> ArrowChargeVisual;
    TArray<int32> PendingArrowWaves;
    TWeakObjectPtr<class ACelestCreature> ArrowWaveTarget;
    int32 ArrowWaveIndex=0,ArrowShotSequence=0;
    double ArrowWaveDamage=0;
    int32 ExplosiveShotsRemaining=0;
    double ExplosiveShotDamage=0,ExplosiveShotDelay=0;
    FCelestArrowEffects ArrowWaveEffects;
    uint64 ArrowWavePassiveActionId=0,MeleePassiveActionId=0;
    int32 ArrowWaveSkillNumber=0,ArrowDistributionCursor=0;
    FVector ArrowAreaCenter=FVector::ZeroVector;
    TArray<class ACelestCreature*> ArrowCandidates(class ACelestCreature* Main,double Radius) const;
    TArray<class ACelestArrowProjectile*> SpawnArrowWave(class ACelestCreature* Main,int32 Count,double Damage,int32 Number,const FCelestArrowEffects& Effects,uint64 PassiveActionId=0);
    bool TryArrowAutoAttack(class ACelestCreature* Target,bool bSilent);
    void StartArrowSkillCast(const FCelestSkillSummary& Skill,class ACelestCreature* Target);
    void CompleteArrowSkillCast();
    void ReleaseArrowWave();
    class ACelestArrowProjectile* SpawnArrow(class ACelestCreature* Target,double Damage,bool bFire=false,uint8 Style=0);
    UPROPERTY(Replicated) bool bWantsToRun=false;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> ChargeOrb;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> ChargeHalo;
    TWeakObjectPtr<class ACelestCreature> CastTarget;
    FTimerHandle ReleaseTimer,ChargeTimer;
    FTimerHandle MeleeHitTimer;
    TWeakObjectPtr<class ACelestCreature> MeleeHitTarget;
    int32 PendingMeleeHand=INDEX_NONE;
    double MeleeCycleSeconds=0;
    double MeleeComboExpires = 0.;
    uint8 MeleeSwingIndex = 0;
    bool CanStartAutoAttack() const;
    bool TryMeleeAutoAttack(class ACelestCreature* Target,bool bSilent);
    void ReleaseMeleeAutoAttack();
    void CancelMeleeAutoAttack();
    TWeakObjectPtr<class ACelestCreature> SelectedCombatTarget;
    CelestMagic::FAutoAttackTiming AutoAttack;
    TWeakObjectPtr<class ACelestCreature> AutoAttackTarget;
    bool IsSkillMontagePlaying() const;
    uint8 PreviousDrawPresentation = MAX_uint8;
    TWeakObjectPtr<UAnimMontage> WeaponDrawMontage;
    float WeaponDrawGripTime = 0.f;
    UAnimMontage* PlayCombatMontage(class UAnimSequence* Clip, float BlendIn, float BlendOut,
                                   float PlayRate = 1.f, int32 LoopCount = 1, float BlendOutTriggerTime = -1.f,
                                   bool bAutoAttack = false);
    TWeakObjectPtr<UAnimMontage> SkillMontage;
    UPROPERTY(ReplicatedUsing=OnRep_Sitting) bool bSitting = false;
    UFUNCTION() void OnRep_Sitting();
    TWeakObjectPtr<class ACelestWaterSphereVisual> WaterSphereGathering;
    TWeakObjectPtr<class ACelestDruidSkillVisual> WindSlasherGathering;
    TWeakObjectPtr<class ACelestHerbalistVisual> HerbalistGathering;
    TWeakObjectPtr<class ACelestDruidPresentation> DruidGathering;
    void SetSitting(bool bNewSitting);
    void PlaySittingLoop();
    TWeakObjectPtr<UAnimMontage> SittingMontage;
    UPROPERTY(Transient) TObjectPtr<class UAnimMontage> AttackMontage;
    UPROPERTY(Transient) TObjectPtr<class UAnimMontage> ButcherShockwaveMontage;
    UPROPERTY(Transient) TObjectPtr<class ULevelSequence> ButcherShockwaveSequence;
    UPROPERTY(Transient) TMap<FGuid, TObjectPtr<class UStaticMeshComponent>> ButcherShockwaveEffects;
    int32 ButcherGroundAttackSkill = 0;
    FTransform ButcherShockwaveOrigin;
    bool bButcherShockwaveReleased = false;
    void UpdateAdventurerBladeWake();
    int32 AdventurerWakeSkill = 0;
    float AdventurerWakeSampleTime = -1.f;
    FVector AdventurerWakePreviousEdge = FVector::ZeroVector;
    void UpdateButcherShockwave();
    void ClearButcherShockwave();
    UPROPERTY(Transient) TObjectPtr<class UAnimMontage> SelfBuffMontage;
    double ActiveMagicReleaseDelay=0;
    uint8 NextMagicVariant=0,ActiveMagicVariant=0;
    void ReleaseMagicProjectile();
    void HideCharge();
    bool TryUnarmedMagic(class ACelestCreature* Target,bool bSilent);
    void CancelMagicWindup();
    bool ValidateMagicTarget(class ACelestCreature* Target) const;
};
