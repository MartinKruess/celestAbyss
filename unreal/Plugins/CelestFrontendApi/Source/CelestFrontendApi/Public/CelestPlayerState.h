#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "CelestPlayTypes.h"
#include "CelestPlayerState.generated.h"
DECLARE_MULTICAST_DELEGATE(FCelestStatsChanged);

UCLASS()
class CELESTFRONTENDAPI_API ACelestPlayerState : public APlayerState
{
    GENERATED_BODY()
public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Character") FCelestCharacterSummary Character;
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Character") FCelestPlayState Progress;
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Character") bool bCharacterLoaded = false;
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Stats") FCelestStatsSnapshot Stats;
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Stats") FCelestVitalState Health;
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Stats") FCelestVitalState Mana;
    FCelestStatsChanged StatsChanged;
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Skills") TArray<FCelestSkillSummary> Skills;
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Skills") bool bSkillsLoaded = false;
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Skills") int32 SkillCatalogCount = -1;
    UFUNCTION(BlueprintPure, Category="Celest|Diagnostics") FString CharacterDataReport() const;
    void Load(const FCelestAdmission& Admission);
    FCelestPlayState Snapshot() const;
    bool GrantExperience(int64 Amount);
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Celest|Stats") bool SetStatSource(FName SourceID, ECelestBonusSource Kind, const TArray<FCelestStatBonus>& Bonuses);
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Celest|Stats") void RemoveStatSource(FName SourceID);
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Celest|Stats") void ChangeHealth(double Amount);
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Celest|Stats") bool SpendMana(double Amount);
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Celest|Stats") void RestoreMana(double Amount);
private:
    FCelestStatProfile Profile;
    TMap<FName, TArray<FCelestStatBonus>> Sources;
    TMap<FName, ECelestBonusSource> SourceKinds;
    TArray<FCelestSkillSummary> PendingSkills; // Server-only; hidden definitions never replicate.
    void RevealSkills();
    bool Recalculate();
    UFUNCTION() void OnStatsChanged();
};
