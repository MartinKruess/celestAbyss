#pragma once
#include "CoreMinimal.h"
#include "Engine/DamageEvents.h"
#include "CelestCombatDamage.h"
#include "CelestDebuffs.h"
#include "CelestSingleHitEffects.h"

// Server-only payload. DamageAmount passed to TakeDamage must equal Parts.Total().
// No network request accepts these values from an attacking client.
struct FCelestDamageEvent : FDamageEvent
{
    static constexpr int32 ClassID=73101;
    bool bPeriodic=false;
    bool bReplay=false;
    bool bActionBonusPrepared=false;
    bool bHasDamageParts=false;
    CelestCombat::FDamageParts Parts;
    int32 AttackerLevel=1;
    bool bHasAttackerRatings=false;
    CelestCombat::FRatings AttackerRatings;
    double BlockableFraction=1;
    bool bGuaranteedCritical=false;
    int32 SkillNumber=0;
    FCelestSingleHitEffects HitEffects;
    uint64 PassiveActionId=0;
    TWeakObjectPtr<class ACelestPlayerState> PassiveSource;
    TArray<FCelestDebuffSpec> Debuffs;
    // Optional server-only receipt for a follow-up that depends on this exact roll.
    // Shared ownership keeps copied events safe; no second hit/crit roll is needed.
    TSharedPtr<CelestCombat::FHitOutcome> ResolvedOutcome;
    virtual int32 GetTypeID() const override { return ClassID; }
    virtual bool IsOfType(int32 ID) const override { return ID==ClassID||FDamageEvent::IsOfType(ID); }
};

namespace CelestCombat
{
    inline FRatings HitRatings(FRatings Ratings,const FCelestSingleHitEffects& Effects)
    {Ratings.Crit+=Effects.CritRatingBonus;Ratings.Penetration+=Effects.PenetrationBonus;return Ratings;}
    inline FCelestDamageEvent HitEvent(const FDamageParts& Parts,int32 Level=1,bool Periodic=false)
    {FCelestDamageEvent Event;Event.bHasDamageParts=true;Event.Parts=Parts;Event.AttackerLevel=Level;Event.bPeriodic=Periodic;return Event;}
}
