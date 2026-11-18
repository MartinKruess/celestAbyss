#pragma once
#include "CoreMinimal.h"
#include "CelestFrontendTypes.h"
#include "CelestCharacterStats.h"
#include "CelestSkills.h"
#include "CelestInventoryTypes.h"
#include "CelestPlayTypes.generated.h"

USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestToolbarSettings
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Celest|HUD") int32 Mode = 0;
    UPROPERTY(BlueprintReadOnly, Category="Celest|HUD") bool bIsLocked = false;
};

USTRUCT()
struct CELESTFRONTENDAPI_API FCelestToolbarSkill
{
    GENERATED_BODY()
    UPROPERTY() int32 Bar=0;
    UPROPERTY() int32 Index=0;
    UPROPERTY() int32 Number=0;
};

USTRUCT()
struct FCelestCompanionRecord
{
    GENERATED_BODY()
    UPROPERTY() FString Id;
    UPROPERTY() FString Variant;
    UPROPERTY() FString Name;
    UPROPERTY() int32 Level=1;
    UPROPERTY() int32 FormationSlot=-1;
    UPROPERTY() int64 Experience=0;
    UPROPERTY() int32 Skillpoints=0;
    UPROPERTY(NotReplicated) bool bSummoned=false;
    UPROPERTY() int32 Trust=0;
    // Persistence and execution only; clients consume Trust and actor presentation.
    UPROPERTY(NotReplicated) int32 CareVersion=0;
    UPROPERTY(NotReplicated) int32 TrustKills=0;
    UPROPERTY(NotReplicated) int32 TrustFeedings=0;
    UPROPERTY(NotReplicated) int32 HungerMilliseconds=0;
    UPROPERTY(NotReplicated) int32 LegacyTrust=0;
    UPROPERTY(NotReplicated) int32 LockedDiet=0;
    UPROPERTY(NotReplicated) int32 BerryFeedings=0;
    UPROPERTY(NotReplicated) int32 IronFeedings=0;
    UPROPERTY(NotReplicated) int32 PoisonFeedings=0;
    // Owner inventory consumes the resulting form, not the hidden diet counters.
    UPROPERTY() int32 Evolution=0;
    UPROPERTY(Transient) int64 ExperienceToNext=0;
};

USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestPlayState
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Celest|Character") FVector Position = FVector::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Character") int32 Level = 1;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Character") int64 Experience = 0;
    UPROPERTY() bool bDead=false;
    UPROPERTY() int32 HighestLevel=1;
    UPROPERTY() bool bHasRespawnPoint=false;
    UPROPERTY() FVector RespawnPoint=FVector::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Character") int32 Skillpoints = 0;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Character") int32 Moral = 0;
    UPROPERTY(BlueprintReadOnly, Category="Celest|HUD") FCelestToolbarSettings ToolbarSettings;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Inventory") FCelestInventoryState Inventory;
    UPROPERTY() TArray<FCelestLearnedSkill> LearnedSkills;
    UPROPERTY() TArray<FCelestToolbarSkill> ToolbarSkills;
    UPROPERTY() TArray<FString> CompletedSkillQuests;
    UPROPERTY() TArray<FCelestActiveBuff> ActiveBuffs;
    UPROPERTY(NotReplicated) TArray<FCelestSkillCooldown> SavedSkillCooldowns; // UTC; runtime SkillCooldowns supplies owner HUD.
    bool bHasVitals = false;
    UPROPERTY() int32 ForgottenSpellTarget=0;
    UPROPERTY() TArray<FCelestCompanionRecord> Companions;
    double UnbrokenCooldownRemaining=0;
    double CurrentHealth = 0;
    double CurrentMana = 0;
};

struct FCelestAdmission
{
    FCelestCharacterSummary Character;
    FCelestPlayState State;
    FCelestStatProfile StatProfile;
    TArray<FCelestSkillSummary> Skills;
    TArray<FCelestSkillSummary> BonusSkills;
    bool bHasSavedPosition = false;
    FString PlaySessionId; // Server-only, not reflected or replicated.
};

namespace CelestPlayProtocol
{
    CELESTFRONTENDAPI_API bool ParseAdmission(const FString& Json, FCelestAdmission& Out);
    CELESTFRONTENDAPI_API bool SaveBody(const FString& Lease, int32 Sequence, const FString& SaveId, bool bRelease, const FCelestPlayState& State, FString& Out);
    CELESTFRONTENDAPI_API bool ParseSave(const FString& Json, int32 Sequence, bool bRelease);
}

namespace CelestToolbarSkills { CELESTFRONTENDAPI_API bool CanUseSlot(const FCelestSkillSummary&,int32 Bar,int32 Index); CELESTFRONTENDAPI_API bool Assign(FCelestPlayState&,const TArray<FCelestSkillSummary>&,int32 Number,int32 Bar,int32 Index); CELESTFRONTENDAPI_API bool Remove(FCelestPlayState&,int32 Bar,int32 Index,int32 Number,const FString& InstanceId); }
