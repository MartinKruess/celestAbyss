#pragma once
#include "CoreMinimal.h"
#include "CelestDebuffs.generated.h"

USTRUCT()
struct FCelestDebuffSpec
{
    GENERATED_BODY()
    UPROPERTY() FName Status;
    UPROPERTY() FName DamageSchool;
    UPROPERTY() FName Key;
    UPROPERTY() FName Kind;
    UPROPERTY() FName Stat;
    UPROPERTY() FName Group;
    UPROPERTY() int32 SourceSkillOverride=0;
    UPROPERTY() double Value=0;
    UPROPERTY() double Seconds=0;
    UPROPERTY() double Chance=1;
    UPROPERTY() double Interval=1;
    UPROPERTY() double FirstTick=1;
    UPROPERTY(NotReplicated) bool bThornedIceVines=false;
    bool IsValid() const;
};

// Shared by creature and player targets. The historical type name is retained
// so existing target widgets and hunter integrations use exactly the same state.
USTRUCT()
struct FCelestCreatureDebuff
{
    GENERATED_BODY()
    UPROPERTY() FName Status;
    UPROPERTY() FName DamageSchool;
    UPROPERTY() int32 Number=0;
    UPROPERTY() TObjectPtr<class ACelestPlayerState> Source=nullptr;
    UPROPERTY() TObjectPtr<AActor> SourceActor=nullptr;
    UPROPERTY() FString SourceName;
    UPROPERTY() FName Key;
    UPROPERTY() FName Kind;
    UPROPERTY() FName Group;
    UPROPERTY() FName Stat;
    UPROPERTY() double Value=0;
    UPROPERTY() double Until=0;
    UPROPERTY() double DamagePerTick=0;
    UPROPERTY() double AttackSlow=0;
    UPROPERTY() double MovementSlow=0;
    UPROPERTY() bool bStun=false;
    UPROPERTY() bool bThornedIceVines=false;
    double NextTick=0;
    // Runtime identity survives array moves, but is never sent to clients.
    uint64 PeriodicId=0;
    double Interval=1;
    int32 SourceLevel=1;
    uint64 SourceLifeId=0;
    TWeakObjectPtr<AController> Instigator;
};

namespace CelestDebuffs
{
    double CurrentRandomDamageBonus(const FCelestCreatureDebuff& Effect);
    // Callback returns false when a hit ended the target's lifecycle.
    bool ProcessPeriodic(TArray<FCelestCreatureDebuff>& List,double Now,
        TFunctionRef<bool(const FCelestCreatureDebuff&)> ApplyTick);
    double Now(const AActor* Actor);
    void TrimDependentEffects(TArray<FCelestCreatureDebuff>& List);
    bool Apply(TArray<FCelestCreatureDebuff>& List,int32 Number,AActor* Source,AController* Instigator,
        const FCelestDebuffSpec& Spec,double Now);
    // Different skills add; duplicate sources of the same skill use the strongest.
    double Reduction(const TArray<FCelestCreatureDebuff>& List,FName Stat,double Now);
    bool Control(const TArray<FCelestCreatureDebuff>& List,FName Kind,double Now);
    bool Stunned(const TArray<FCelestCreatureDebuff>& List,double Now);
    void ApplyHitEffects(AActor* Target,AActor* Source,AController* Instigator,int32 Number,const TArray<FCelestDebuffSpec>& Effects);
}
