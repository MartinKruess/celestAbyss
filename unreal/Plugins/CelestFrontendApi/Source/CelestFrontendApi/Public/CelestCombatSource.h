#pragma once
#include "CoreMinimal.h"
#include "CelestCombatDamage.h"

// Dedicated-only launch snapshot; never resolves a new participation as the attacker.
struct FCelestCombatSource
{
    TWeakObjectPtr<class ACelestPlayerState> State;
    TWeakObjectPtr<class AController> Controller;
    uint64 LifeId=0;
    int32 Level=1;
    bool bHasRatings=false;
    CelestCombat::FRatings Ratings;
    void Capture(class APawn* Pawn);
    bool IsParticipationActive() const;
    AController* ActiveController() const;
    void Apply(struct FCelestDamageEvent& Event) const;
};
