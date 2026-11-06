#include "CelestSpatialTargets.h"
#include "CelestCharacter.h"
#include "CelestCreature.h"
#include "CelestPlayerState.h"
#include "CelestCombatRange.h"
#include "CelestCombatHit.h"
#include "CelestSkillDamage.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

namespace
{
bool BreakthroughLandingClear(ACelestCharacter *C, const FVector &Goal)
{
    const auto *Capsule = C->GetCapsuleComponent();
    FCollisionQueryParams Q(SCENE_QUERY_STAT(CelestBreakthroughLanding), false, C);
    return !C->GetWorld()->OverlapBlockingTestByChannel(
        Goal, FQuat::Identity, ECC_Pawn,
        FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(), Capsule->GetScaledCapsuleHalfHeight() - 2), Q);
}
} // namespace

TArray<ACelestCreature *> ACelestCharacter::BreakthroughTargets(const FVector &Center, int32 Maximum,
                                                                bool ExcludeFirst) const
{
    TArray<ACelestCreature *> Result;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(CelestBreakthrough), false, this);
    const auto Nearby = CelestSpatialTargets::Gather(GetWorld(), Center, CastAction.AttackRank.RangeCentimeters);
    for (auto *T : Nearby)
        Q.AddIgnoredActor(T);
    for (auto *T : Nearby)
    {
        if (T->bDead || (ExcludeFirst && T == Breakthrough.First.Get()) ||
            FVector::DotProduct((T->GetActorLocation() - Center).GetSafeNormal2D(), Breakthrough.Forward) < 0)
            continue;
        FVector Surface;
        if (!CelestCombatRange::FacingSurface(T, Center, Surface) ||
            FVector::DistSquared(Center, Surface) > FMath::Square(CastAction.AttackRank.RangeCentimeters))
            continue;
        FHitResult Hit;
        if (!GetWorld()->LineTraceSingleByChannel(Hit, Center, Surface, ECC_Visibility, Q))
            Result.Add(T);
    }
    Result.Sort([&](const ACelestCreature &A, const ACelestCreature &B) {
        FVector PA, PB;
        CelestCombatRange::FacingSurface(const_cast<ACelestCreature *>(&A), Center, PA);
        CelestCombatRange::FacingSurface(const_cast<ACelestCreature *>(&B), Center, PB);
        const double DA = FVector::DistSquared(Center, PA), DB = FVector::DistSquared(Center, PB);
        return DA == DB ? A.GetUniqueID() < B.GetUniqueID() : DA < DB;
    });
    if (Result.Num() > Maximum)
        Result.SetNum(Maximum);
    return Result;
}
void ACelestCharacter::StartBreakthrough(const FCelestSkillSummary &Skill, const FCelestProjectileRank &Rank)
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    if (!HasAuthority() || !S || S->IsRooted() || GetCharacterMovement()->IsFalling() ||
        GetVelocity().SizeSquared2D() > 25 || !S->CanPayAttackSkill(Rank.Mana))
        return;
    StopAutoAttack();
    CancelHealingAura();
    CastingSkill = 230;
    CastAction.AttackRank = Rank;
    Breakthrough.Life = S->CombatLifeId;
    Breakthrough.Forward = GetActorForwardVector().GetSafeNormal2D();
    Breakthrough.Goal = GetActorLocation() + Breakthrough.Forward * Rank.AdvanceCentimeters;
    Breakthrough.First.Reset();
    Breakthrough.bPaid = false;
    if (BreakthroughTargets(GetActorLocation(), 1, false).IsEmpty() ||
        (!MovementPathSafe(GetActorLocation(), Breakthrough.Goal, true) ||
         !BreakthroughLandingClear(this, Breakthrough.Goal)))
    {
        CancelSkillCast();
        return;
    }
    bWantsToRun = false;
    BeginSkillAction(Rank.CastSeconds + Rank.AdvanceSeconds);
    if (Rank.CastSeconds <= 0)
        ReleaseBreakthrough();
    else
        GetWorldTimerManager().SetTimer(CastAction.Timer, this, &ACelestCharacter::ReleaseBreakthrough,
                                        Rank.CastSeconds, false);
}
bool ACelestCharacter::BreakthroughHit(ACelestCreature *T, double Fraction)
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    if (!S || !IsValid(T) || T->bDead)
        return false;
    auto R = CastAction.AttackRank;
    R.BaseDamage *= Fraction;
    CelestCombat::FDamageParts Raw;
    if (!CelestSkillDamage::Physical(S, R, 230, Raw))
        return false;
    auto E = CelestCombat::HitEvent(Raw, S->Progress.Level);
    E.SkillNumber = 230;
    E.HitEffects = R.HitEffects;
    E.Debuffs = R.Debuffs;
    E.PassiveSource = S;
    E.PassiveActionId = Breakthrough.Action;
    return T->TakeDamage(float(Raw.Total()), E, GetController(), this) > 0;
}
void ACelestCharacter::ReleaseBreakthrough()
{
    if (CastingSkill == 230 && Breakthrough.bPaid)
        return;
    auto *S = GetPlayerState<ACelestPlayerState>();
    const auto *Skill = S ? S->Skills.FindByPredicate([](const auto &V) { return V.Number == 230; }) : nullptr;
    if (CastingSkill != 230 || Breakthrough.bPaid || !S || !S->bCharacterLoaded || S->bDead ||
        S->CombatLifeId != Breakthrough.Life || S->IsRooted() || !Skill || Skill->LearnedLevel < 1 ||
        !S->CanUseSkill(*Skill) || GetCharacterMovement()->IsFalling() || GetVelocity().SizeSquared2D() > 25)
    {
        CancelSkillCast();
        return;
    }
    Breakthrough.Goal = GetActorLocation() + Breakthrough.Forward * CastAction.AttackRank.AdvanceCentimeters;
    const auto First = BreakthroughTargets(GetActorLocation(), 1, false);
    if (First.IsEmpty() ||
        (!MovementPathSafe(GetActorLocation(), Breakthrough.Goal, true) ||
         !BreakthroughLandingClear(this, Breakthrough.Goal)) ||
        !S->PayAttackSkill(CastAction.AttackRank.Mana))
    {
        CancelSkillCast();
        return;
    }
    Breakthrough.bPaid = true;
    Breakthrough.First = First[0];
    Breakthrough.Action = S->BeginTargetPassiveAction(230);
    const double Now = GetWorld()->GetTimeSeconds();
    S->RecordSkillCooldown(230, S->EffectiveSkillCooldown(CastAction.AttackRank.CooldownSeconds, 230), Now);
    GetWorldTimerManager().ClearTimer(CastAction.Timer);
    BreakthroughHit(First[0], 1. / 3.);
    S->TriggerOwnAttackPassives();
    S->StatsChanged.Broadcast();
    S->ForceNetUpdate();
    MulticastBreakthroughPassage(true, Breakthrough.Goal);
    SetActorRotation(Breakthrough.Forward.Rotation());
    StartDashMotion(Breakthrough.Goal, CastAction.AttackRank.AdvanceSeconds);
}
void ACelestCharacter::FinishBreakthrough()
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    if (CastingSkill != 230 || !Breakthrough.bPaid || !S || S->bDead || !S->bCharacterLoaded ||
        S->CombatLifeId != Breakthrough.Life || S->IsRooted() ||
        FVector::Dist2D(GetActorLocation(), Breakthrough.Goal) > 15)
    {
        CancelSkillCast();
        return;
    }
    const auto Targets = BreakthroughTargets(GetActorLocation(), 3, true);
    for (auto *T : Targets)
        BreakthroughHit(T, 2. / 3.);
    SetActorRotation(Breakthrough.Forward.Rotation());
    ResetBreakthrough();
    FinishSkillAction();
}
void ACelestCharacter::ResetBreakthrough()
{
    if (HasAuthority())
        MulticastBreakthroughPassage(false);
    Breakthrough = {};
}
void ACelestCharacter::MulticastBreakthroughPassage_Implementation(bool Enabled, FVector Goal)
{
    if (!Enabled)
    {
        for (auto Weak : Breakthrough.Ignored)
            if (auto *Actor = Weak.Get())
                GetCapsuleComponent()->IgnoreActorWhenMoving(Actor, false);
        Breakthrough.Ignored.Reset();
        return;
    }
    const FVector From = GetActorLocation();
    const double Radius = FVector::Dist2D(From, Goal) * .5 + GetCapsuleComponent()->GetScaledCapsuleRadius();
    for (auto *Target : CelestSpatialTargets::Gather(GetWorld(), (From + Goal) * .5, Radius,
                                                     FMath::Abs(Goal.Z - From.Z) * .5 +
                                                         GetCapsuleComponent()->GetScaledCapsuleHalfHeight()))
        if (!GetCapsuleComponent()->GetMoveIgnoreActors().Contains(Target))
        {
            GetCapsuleComponent()->IgnoreActorWhenMoving(Target, true);
            Breakthrough.Ignored.Add(Target);
        }
}
