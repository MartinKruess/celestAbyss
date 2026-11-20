#pragma once
#include "CoreMinimal.h"
#include "CelestCombatHit.h"

// Per-mechanic state; no replicated fields or owning UObject pointers.
struct FCelestTimedStrikeState
{
    uint64 LifeId = 0, ActionId = 0;
    int32 HitsDone = 0;
    bool bActive = false, bPaid = false, bForceSecondCritical = false;
    double StartedAt = 0, ContactAt = 0;
};

struct FCelestDanceState
{
    uint64 LifeId = 0, ActionId = 0;
    int32 HitsDone = 0;
    bool bPaid = false;
    FVector Start = FVector::ZeroVector;
    FVector Goal = FVector::ZeroVector, DashStart = FVector::ZeroVector;
    double HitAt = 0;
    TMap<TWeakObjectPtr<class ACelestCreature>, int32> HitCounts;
};

struct FCelestAreaSequenceState
{
    int32 SlotsDone = 0;
    uint64 LifeId = 0, ActionId = 0;
    double Interval = 0;
    bool bPaid = false;
    TMap<TWeakObjectPtr<class ACelestCreature>, int32> Counts;
};

struct FCelestBreakthroughState
{
    TWeakObjectPtr<class ACelestCreature> First;
    FVector Forward = FVector::ForwardVector, Goal = FVector::ZeroVector;
    uint64 Life = 0, Action = 0;
    bool bPaid = false;
};

struct FCelestShieldState
{
    bool bActive = false;
    uint8 Phase = 0;
    uint16 RootMotionId = 0;
    FVector Goal = FVector::ZeroVector;
    double MoveStarted = 0, MoveDuration = 0;
    FCelestDamageEvent ComboHit;
    int32 ComboNext = 0;
    uint64 ComboLife = 0;
};

struct FCelestBoundShotState
{
    double Damage = 0;
    uint64 ActionId = 0;
    FVector AnchorPoint = FVector::ZeroVector;
    bool bFirstReleased = false;
};
