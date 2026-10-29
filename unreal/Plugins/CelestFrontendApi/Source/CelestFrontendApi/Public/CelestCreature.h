#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestCreature.generated.h"
DECLARE_MULTICAST_DELEGATE(FCelestCreatureChanged);

// Reusable gameplay creature base. Appearance, AI and loot presentation are supplied by variants.
// Rewards are resolved only by the authority after the single alive -> dead transition.
UCLASS(Blueprintable)
class CELESTFRONTENDAPI_API ACelestCreature : public AActor
{
    GENERATED_BODY()
public:
    ACelestCreature();
    virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* Instigator, AActor* Causer) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    UPROPERTY(ReplicatedUsing=RefreshCreature, BlueprintReadOnly, Category="Celest|Creature") int32 Level = 1;
    UPROPERTY(ReplicatedUsing=RefreshCreature, BlueprintReadOnly, Category="Celest|Creature") double MaxHealth = 80;
    UPROPERTY(ReplicatedUsing=RefreshCreature, BlueprintReadOnly, Category="Celest|Creature") double Health = 80;
    UPROPERTY(ReplicatedUsing=RefreshCreature, BlueprintReadOnly, Category="Celest|Creature") bool bDead = false;
    UPROPERTY(ReplicatedUsing=RefreshCreature) bool bCorpseHidden=false;
    UPROPERTY(EditDefaultsOnly,Category="Celest|Respawn") bool bRespawnEnabled=true;
    UPROPERTY(EditDefaultsOnly,Category="Celest|Respawn",meta=(ClampMin="0")) float CorpseSeconds=5;
    UPROPERTY(EditDefaultsOnly,Category="Celest|Respawn",meta=(ClampMin="1")) float RespawnSeconds=30;
    void RespawnCreature();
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
    void RemoveEmbeddedArrows();
    virtual void Defeated(AController* Instigator, AActor* Causer);
    UFUNCTION() virtual void RefreshCreature();
    UPROPERTY() TObjectPtr<class UTextRenderComponent> CreatureLabel;
    bool bSelected=false;
    FTransform HomeTransform;
    FTimerHandle CorpseTimer,RespawnTimer;
};
