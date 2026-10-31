#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestCombatDamage.h"
#include "CelestDebuffs.h"
#include "CelestCreature.generated.h"
DECLARE_MULTICAST_DELEGATE(FCelestCreatureChanged);

// Reusable gameplay creature base. Appearance, AI and loot presentation are supplied by variants.
// Rewards are resolved only by the authority after the single alive -> dead transition.
UCLASS(Blueprintable)
class CELESTFRONTENDAPI_API ACelestCreature : public AActor
{
    GENERATED_BODY()
public:
    UPROPERTY(ReplicatedUsing=OnRep_Debuffs) TArray<FCelestCreatureDebuff> Debuffs;
    bool ApplyDebuff(int32 Number,AController* Source,double Seconds,double DamagePerTick=0,double AttackSlow=0,double MovementSlow=0,bool bStun=false);
    void ApplyLandedDebuffs(const FDamageEvent& Event,AController* Source,AActor* Causer);
    bool ApplyDebuffEffect(int32 Number,AActor* Source,AController* SourceController,const FCelestDebuffSpec& Spec);
    bool IsStunned() const;
    double GetMovementMultiplier() const;
    double GetAttackSpeedMultiplier() const;
    void ProcessDebuffs();
    UPROPERTY(EditAnywhere,Category="Celest|Combat") bool bBoss=false;
    UPROPERTY(EditAnywhere,Category="Celest|Combat",meta=(ClampMin="0")) double Accuracy=0;
    UPROPERTY(EditAnywhere,Category="Celest|Combat",meta=(ClampMin="0")) double Dodge=0;
    UPROPERTY(EditAnywhere,Category="Celest|Combat",meta=(ClampMin="0")) double Block=0;
    UPROPERTY(EditAnywhere,Category="Celest|Combat",meta=(ClampMin="0")) double Penetration=0;
    UPROPERTY(EditAnywhere,Category="Celest|Combat",meta=(ClampMin="0")) double CritChanceRating=0;
    UPROPERTY(EditAnywhere,Category="Celest|Combat",meta=(ClampMin="0")) double CriticalDamageBonus=.8;
    UPROPERTY(EditAnywhere,Category="Celest|Combat",meta=(ClampMin="0",ClampMax="1")) double AdditionalBlockChance=0;
    CelestCombat::FRatings GetCombatRatings() const;
    double AttackPlayer(class ACelestPlayerState* Target,const CelestCombat::FDamageParts& Damage,const CelestCombat::FHitRules& Rules={},int32 SkillNumber=0,const TArray<FCelestDebuffSpec>& Effects={});
    // Optional local-space anchor for exceptionally large variants; otherwise use mesh bounds.
    UPROPERTY(EditAnywhere,Category="Celest|Damage numbers") bool bOverrideDamageAnchor=false;
    UPROPERTY(EditAnywhere,Category="Celest|Damage numbers") FVector DamageAnchorOffset=FVector(0,0,100);
    FVector GetDamageNumberAnchor() const;
    void ReportDamageNumber(double Applied,const FDamageEvent& Event,AController* EventInstigator,bool bCritical=false);
    // Only synthetic preview fixtures may display unattributed damage to nearby players.
    bool bDamageNumberPreview=false;
    // Existing development targets deliberately remain unarmored until configured.
    UPROPERTY(EditAnywhere,Category="Celest|Defense") bool bUseMonsterArmor=false;
    UPROPERTY(EditAnywhere,Category="Celest|Defense",meta=(ClampMin="0")) double PhysicalDefense=0;
    UPROPERTY(EditAnywhere,Category="Celest|Defense",meta=(ClampMin="0")) double MagicalDefense=0;
    UPROPERTY(EditAnywhere,Category="Celest|Defense",meta=(ClampMin="0",ClampMax="1")) double DamageReduction=0;
    UPROPERTY(EditAnywhere,Category="Celest|Defense") bool bDamageImmune=false;
    double ResolveIncomingDamage(double Damage,const FDamageEvent& Event,AController* EventInstigator,CelestCombat::FHitOutcome* Outcome=nullptr) const;
    ACelestCreature();
    virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    UPROPERTY(ReplicatedUsing=RefreshCreature, BlueprintReadOnly, Category="Celest|Creature") int32 Level = 1;
    UPROPERTY(ReplicatedUsing=RefreshCreature, BlueprintReadOnly, Category="Celest|Creature") double MaxHealth = 80;
    UPROPERTY(ReplicatedUsing=RefreshCreature, BlueprintReadOnly, Category="Celest|Creature") double Health = 80;
    UPROPERTY(ReplicatedUsing=RefreshCreature, BlueprintReadOnly, Category="Celest|Creature") bool bDead = false;
    UPROPERTY(ReplicatedUsing=RefreshCreature) bool bCorpseHidden=false;
    UPROPERTY(EditDefaultsOnly,Category="Celest|Respawn") bool bRespawnEnabled=true;
    UPROPERTY(EditDefaultsOnly,Category="Celest|Respawn",meta=(ClampMin="0")) float CorpseSeconds=5;
    UPROPERTY(EditDefaultsOnly,Category="Celest|Respawn",meta=(ClampMin="1")) float RespawnSeconds=30;
    virtual void RespawnCreature();
    void DespawnCorpse();
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY(ReplicatedUsing=RefreshCreature) int32 TargetNumber=1;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Celest|Rewards") int64 GoldReward = 100;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Celest|Rewards") int64 ExperienceReward = 25;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Celest|Rewards") FString ItemRewardDefinition;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Celest|Rewards",meta=(ClampMin="1",ClampMax="1000000")) int32 ItemRewardAmount = 1;
    UFUNCTION(BlueprintPure, Category="Celest|Creature") bool IsAlive() const { return !bDead && Health > 0; }
    // Call while configuring a newly spawned variant, before admitting attacks.
    bool InitializeCreature(int32 InLevel, double InMaximumHealth, int64 InGold, int64 InExperience);
    virtual void SetSelected(bool Value);
    void SetTargetNumber(int32 Number);
    virtual void Tick(float Seconds) override;
    virtual void BeginPlay() override;
    FCelestCreatureChanged Changed;
protected:
    UFUNCTION() void OnRep_Debuffs();
    FTimerHandle DebuffTimer;
    void RemoveEmbeddedArrows();
    virtual void Defeated(AController* EventInstigator, AActor* Causer);
    UFUNCTION() virtual void RefreshCreature();
    UPROPERTY() TObjectPtr<class UTextRenderComponent> CreatureLabel;
    bool bSelected=false;
    FTransform HomeTransform;
    FTimerHandle CorpseTimer,RespawnTimer;
};
