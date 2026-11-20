#include "CelestCharacter.h"
#include "CelestRogueExecution.h"
#include "CelestRoguePresentation.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestSkillDamage.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

void ACelestCharacter::StartRogueTimedStrike(const FCelestSkillSummary& Skill,
    const FCelestProjectileRank& Rank, ACelestCreature* Target)
{
    auto* State = GetPlayerState<ACelestPlayerState>();
    if (!HasAuthority() || !State || !CelestRogue::IsClass(State->Character.ClassKey) ||
        !CelestRogueExecution::HasTimedContacts(Skill.Number)) return;
    CancelHealingAura();
    CancelMeleeAutoAttack();
    CastAction = FCelestCastContext{};
    CastingSkill = Skill.Number;
    CastAction.AttackRank = Rank;
    CastAction.Target = Target;
    auto& Strike = CastAction.TimedStrike;
    Strike.bActive = true;
    Strike.LifeId = State->CombatLifeId;
    Strike.StartedAt = GetWorld()->GetTimeSeconds();
    Strike.ContactAt = Strike.StartedAt + FMath::Max(Rank.CastSeconds, CelestRogueExecution::ContactSeconds(Skill.Number));
    bWantsToRun = false;
    const double LastContact = FMath::Max(Rank.CastSeconds, CelestRogueExecution::ContactSeconds(
        Skill.Number, CelestRogueExecution::ContactCount(Skill.Number) - 1));
    BeginSkillAction(LastContact);
    MulticastArrowFacing(Target->GetActorLocation());
    GetWorldTimerManager().SetTimer(CastAction.Timer, this, &ACelestCharacter::ReleaseRogueTimedStrike,
        float(Strike.ContactAt - Strike.StartedAt), false);
}

void ACelestCharacter::ReleaseRogueTimedStrike()
{
    const int32 Number = CastingSkill;
    auto* State = GetPlayerState<ACelestPlayerState>();
    auto* Target = CastAction.Target.Get();
    if (!HasAuthority() || !CelestRogueExecution::HasTimedContacts(Number) || !CastAction.TimedStrike.bActive) return;
    const double Now = GetWorld()->GetTimeSeconds();
    if (Now + 1.e-5 < CastAction.TimedStrike.ContactAt) return;
    const auto Rank = CastAction.AttackRank;
    const auto* Skill = State ? State->Skills.FindByPredicate([=](const auto& Value) { return Value.Number == Number; }) : nullptr;
    const auto Before = CastAction.TimedStrike;
    if (!State || !State->bCharacterLoaded || State->bDead || State->Health.Current <= 0 ||
        State->CombatLifeId != Before.LifeId || !Skill || Skill->LearnedLevel < 1 || !State->CanUseSkill(*Skill) ||
        !ValidateSkillTarget(Target, Rank.RangeCentimeters) || GetCharacterMovement()->IsFalling() ||
        GetVelocity().SizeSquared2D() > 25 || !GetCharacterMovement()->GetCurrentAcceleration().IsNearlyZero() ||
        (Rank.bRequiresStealth && !State->IsStealthed()) ||
        (!Before.bPaid && (State->SkillCooldownRemaining(Number, Now) > 0 || !State->CanPayAttackSkill(Rank.Mana))))
    {
        CancelSkillCast();
        return;
    }
    CelestCombat::FDamageParts Raw;
    if (!CelestSkillDamage::Physical(State, Rank, Number, Raw)) { CancelSkillCast(); return; }
    GetWorldTimerManager().ClearTimer(CastAction.Timer);
    if (!Before.bPaid)
    {
        if (!State->PayAttackSkill(Rank.Mana)) { CancelSkillCast(); return; }
        CastAction.TimedStrike.bPaid = true;
        State->RecordSkillCooldown(Number, State->EffectiveSkillCooldown(Rank.CooldownSeconds, Number), Now);
        CastAction.TimedStrike.ActionId = State->BeginTargetPassiveAction(Number);
        State->StatsChanged.Broadcast();
        State->ForceNetUpdate();
    }
    auto Event = CelestCombat::HitEvent(Raw, State->Progress.Level);
    Event.SkillNumber = Number;
    Event.HitEffects = Rank.HitEffects;
    Event.Debuffs = Rank.Debuffs;
    Event.PassiveSource = State;
    Event.PassiveActionId = CastAction.TimedStrike.ActionId;
    Event.bGuaranteedCritical = Before.HitsDone == 1 && Before.bForceSecondCritical;
    Event.ResolvedOutcome = MakeShared<CelestCombat::FHitOutcome>();
    const int32 HitIndex = ++CastAction.TimedStrike.HitsDone; // Fence reentrant/duplicate callbacks.
    const bool bLast = HitIndex == CelestRogueExecution::ContactCount(Number);
    if (bLast) FinishSkillAction();
    else CastAction.TimedStrike.ContactAt = Before.StartedAt + FMath::Max(Rank.CastSeconds,
        CelestRogueExecution::ContactSeconds(Number, HitIndex));
    const double Applied = Target->TakeDamage(float(Raw.Total()), Event, GetController(), this);
    if (!Before.bPaid) State->TriggerOwnAttackPassives();
    UE_LOG(LogTemp, Display, TEXT("[CelestRogueStrike] skill=%d contact=%d applied=%.3f critical=%d"),
        Number, HitIndex, Applied, Event.ResolvedOutcome->bCritical);
    if (bLast || CastingSkill != Number || !CastAction.TimedStrike.bActive ||
        CastAction.TimedStrike.LifeId != Before.LifeId) return;
    // A landed noncritical first strike grants the approved second-hit bonus.
    // A miss has no landed critical outcome; retain a normal second roll in that still-open case.
    const auto& Outcome = *Event.ResolvedOutcome;
    const bool bLanded = !Outcome.bMissed && (Applied > 0 || Outcome.bBlocked);
    CastAction.TimedStrike.bForceSecondCritical = bLanded && !Outcome.bCritical;
    const double Delay = FMath::Max(.001, CastAction.TimedStrike.ContactAt - GetWorld()->GetTimeSeconds());
    GetWorldTimerManager().SetTimer(CastAction.Timer, this, &ACelestCharacter::ReleaseRogueTimedStrike, float(Delay), false);
}
