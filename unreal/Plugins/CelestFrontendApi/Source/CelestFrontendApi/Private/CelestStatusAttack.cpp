#include "CelestCreature.h"
#include "CelestCombatHit.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCharacter.h"
#include "Engine/World.h"
#include "TimerManager.h"

bool ACelestCreature::ApplyStatusHit(const FCelestDamageEvent& Event,AController* SourceController,AActor* Causer)
{
    if(!HasAuthority()||bDead||bDamageImmune||!IsValid(Causer)||Causer->GetWorld()!=GetWorld()||!Event.HitEffects.IsValid())return false;
    auto* Source=SourceController?SourceController->GetPlayerState<ACelestPlayerState>():nullptr;
    if(!Source||!Source->bCharacterLoaded||Source->bDead||Source->Health.Current<=0)return false;
    auto Prepared=Event;if(auto* S=Prepared.PassiveSource.Get())S->PrepareTargetPassiveHit(Prepared.PassiveActionId,this,Prepared);
    auto Ratings=Event.bHasAttackerRatings?Event.AttackerRatings:CelestCombat::PlayerRatings(Source->Stats);
    Ratings=CelestCombat::HitRatings(Ratings,Event.HitEffects);CelestCombat::FHitRules Rules;Rules.bGuaranteedHit=Event.HitEffects.bGuaranteedHit;
    CelestCombat::FHitOutcome Outcome;
    if(!CelestCombat::RollHit(Ratings,GetCombatRatings(),Rules,CelestCombat::RandomRoll(),CelestCombat::RandomRoll(),CelestCombat::RandomRoll(),Outcome)||Outcome.DamageMultiplier<=0)return false;
    CelestDebuffs::ApplyHitEffects(this,Source,SourceController,Prepared.SkillNumber,Prepared.Debuffs);
    Source->OnTargetPassiveHit(Prepared.PassiveActionId,this,SourceController,Prepared.SkillNumber);return true;
}
void ACelestCharacter::CompleteStatusAttack(const FCelestProjectileRank& Rank,ACelestCreature* Target,int32 Number)
{
    auto* S=GetPlayerState<ACelestPlayerState>();
    if(!HasAuthority()||!S||!Rank.bStatusOnly||Rank.Debuffs.IsEmpty()||!ValidateSkillTarget(Target,Rank.RangeCentimeters)||!S->CanPayAttackSkill(Rank.Mana)){CancelSkillCast();return;}
    double HealthCost,Multiplier;if(!S->AttackSkillModifier(HealthCost,Multiplier)){CancelSkillCast();return;}
    Multiplier*=S->SkillModifiers(Number).MagicalMultiplier*S->TargetPassiveSkillMultiplier(Number);
    auto Event=CelestCombat::HitEvent({0,0},S->Progress.Level);Event.SkillNumber=Number;Event.HitEffects=Rank.HitEffects;Event.Debuffs=Rank.Debuffs;
    for(auto& E:Event.Debuffs)if(E.Kind==TEXT("dot"))E.Value*=Multiplier;
    if(!S->PayAttackSkill(Rank.Mana)){CancelSkillCast();return;}
    Event.PassiveSource=S;Event.PassiveActionId=S->BeginTargetPassiveAction(Number);
    const double Now=GetWorld()->GetTimeSeconds();S->SkillCooldowns.RemoveAll([=](const auto& C){return C.Number==Number||C.Until<=Now;});
    FCelestSkillCooldown C;C.Number=Number;C.Duration=S->EffectiveSkillCooldown(Rank.CooldownSeconds,Number);C.Until=Now+C.Duration;S->SkillCooldowns.Add(C);
    CastingSkill=0;SkillTarget.Reset();GetWorldTimerManager().ClearTimer(SkillCastTimer);
    Target->ApplyStatusHit(Event,GetController(),this);S->TriggerOwnAttackPassives();S->StatsChanged.Broadcast();S->ForceNetUpdate();
}
