#include "CelestCharacter.h"
#include "CelestSpatialTargets.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestCombatRange.h"
#include "CelestSkillDamage.h"
#include "CelestCombatHit.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
constexpr double DanceHopSeconds = 16.0 / 60.0;

double DanceHopDuration(const FCelestProjectileRank& Rank)
{
    return FMath::Max(DanceHopSeconds, Rank.DanceSeconds / FMath::Max(1, Rank.DanceHitCount));
}

bool DanceWithin(ACelestCharacter *C, ACelestCreature *T, double Range)
{
    if (!IsValid(T) || T->bDead)
        return false;
    FVector Surface;
    const FVector From = C->GetActorLocation();
    if (!CelestCombatRange::FacingSurface(T, From, Surface) ||
        FVector::DistSquared(From, Surface) > FMath::Square(Range))
        return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(CelestDanceSight), false, C);
    CelestSpatialTargets::IgnoreCombatants(C->GetWorld(), From, Surface, FVector(1), Q);
    FHitResult Hit;
    return !C->GetWorld()->LineTraceSingleByChannel(Hit, From, Surface, ECC_Visibility, Q);
}
} // namespace
bool ACelestCharacter::PlanDanceLanding(ACelestCreature *Target, FVector &Goal) const
{
    const auto *Body = Target ? Cast<UPrimitiveComponent>(Target->GetRootComponent()) : nullptr;
    if (!Body)
        return false;

    const FVector From = GetActorLocation();
    FVector Center = Body->Bounds.Origin;
    Center.Z = From.Z;
    FVector Approach = (From - Center).GetSafeNormal2D();
    if (Approach.IsNearlyZero())
        Approach = -GetActorForwardVector().GetSafeNormal2D();

    const bool bSameTarget = Dance.HitsDone > 0 && CastAction.Target.Get() == Target;
    const bool bLastWithOneTarget = Dance.HitsDone == CastAction.AttackRank.DanceHitCount - 1 &&
                                    Dance.HitCounts.Num() == 1 && Dance.HitCounts.Contains(Target);
    const auto Nearby = Dance.HitsDone == 0 && CastAction.AttackRank.DanceHitCount % 2 != 0
                            ? CelestSpatialTargets::Gather(GetWorld(), From, CastAction.AttackRank.RangeCentimeters)
                            : TArray<ACelestCreature *>{};
    const bool bStartAcross = !Nearby.IsEmpty() && !Nearby.ContainsByPredicate([&](ACelestCreature *Other) {
        return Other != Target && DanceWithin(const_cast<ACelestCharacter *>(this), Other,
                                              CastAction.AttackRank.RangeCentimeters);
    });
    const FVector OppositeStart = (Center - Dance.Start).GetSafeNormal2D();
    const FVector PreferredSide = bLastWithOneTarget && !OppositeStart.IsNearlyZero()
                                      ? OppositeStart : (bSameTarget || bStartAcross) ? -Approach : Approach;
    const double CapsuleRadius = GetCapsuleComponent()->GetScaledCapsuleRadius();
    const double ProbeRadius = FVector2D(Body->Bounds.BoxExtent.X, Body->Bounds.BoxExtent.Y).Size() +
                               CapsuleRadius + 24.;
    for (double Angle : {0., 45., -45., 85., -85., 135., -135., 180.})
    {
        if ((bSameTarget || bLastWithOneTarget) && FMath::Abs(Angle) >= 90.)
            break;
        const FVector Side = PreferredSide.RotateAngleAxis(Angle, FVector::UpVector);
        FVector Surface;
        if (!CelestCombatRange::FacingSurface(Target, Center + Side * ProbeRadius, Surface))
            continue;
        FVector Landing = Surface + Side * (CapsuleRadius + 14.);
        Landing.Z = From.Z;
        if (!CreaturePassageLandingClear(Landing) || !MovementPathSafe(From, Landing, true))
            continue;
        if (FVector::DistSquared2D(From, Landing) < FMath::Square(30.) && Dance.HitsDone > 0 && !bSameTarget)
            continue;
        Goal = Landing;
        return true;
    }
    return false;
}
void ACelestCharacter::StartDeadlyDance(const FCelestSkillSummary &Skill, const FCelestProjectileRank &Rank,
                                        ACelestCreature *Target)
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    if (!HasAuthority() || !S || S->IsRooted() || !DanceWithin(this, Target, Rank.RangeCentimeters) ||
        !S->CanPayAttackSkill(Rank.Mana) || GetVelocity().SizeSquared2D() > 25 || GetCharacterMovement()->IsFalling())
        return;
    ResetDeadlyDance();
    CancelHealingAura();
    CancelMeleeAutoAttack();
    CastingSkill = Skill.Number;
    CastAction.AttackRank = Rank;
    CastAction.Target = Target;
    Dance.LifeId = S->CombatLifeId;
    Dance.Start = GetActorLocation();
    bWantsToRun = false;
    BeginSkillAction(Rank.CastSeconds + DanceHopDuration(Rank) * Rank.DanceHitCount);
    if (Rank.CastSeconds <= 0)
        BeginDanceHop();
    else
        GetWorldTimerManager().SetTimer(CastAction.Timer, this, &ACelestCharacter::BeginDanceHop, Rank.CastSeconds,
                                        false);
}
void ACelestCharacter::BeginDanceHop()
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    const auto *Skill = S ? S->Skills.FindByPredicate([](const auto &V) { return V.Number == 113; }) : nullptr;
    if (!HasAuthority() || CastingSkill != 113 || !S || !S->bCharacterLoaded || S->bDead || S->Health.Current <= 0 ||
        S->CombatLifeId != Dance.LifeId || !Skill || Skill->LearnedLevel < 1 || !S->CanUseSkill(*Skill) ||
        S->IsRooted() || GetCharacterMovement()->IsFalling() || Dance.HitsDone >= CastAction.AttackRank.DanceHitCount)
    {
        CancelSkillCast();
        return;
    }
    TArray<ACelestCreature *> Candidates;
    if (!Dance.bPaid)
    {
        auto *First = CastAction.Target.Get();
        if (!DanceWithin(this, First, CastAction.AttackRank.RangeCentimeters))
        {
            CancelSkillCast();
            return;
        }
        Candidates.Add(First);
    }
    else
        for (auto *Target :
             CelestSpatialTargets::Gather(GetWorld(), GetActorLocation(), CastAction.AttackRank.RangeCentimeters))
            if (DanceWithin(this, Target, CastAction.AttackRank.RangeCentimeters))
                Candidates.Add(Target);
    // Break ties once per hop, then try the least-hit targets with a safe path first.
    for (int32 Index = Candidates.Num() - 1; Index > 0; --Index)
        Candidates.Swap(Index, FMath::RandRange(0, Index));
    Candidates.StableSort([&](const auto &A, const auto &B) {
        const int32 HA = Dance.HitCounts.FindRef(const_cast<ACelestCreature *>(&A)),
                    HB = Dance.HitCounts.FindRef(const_cast<ACelestCreature *>(&B));
        return HA < HB;
    });
    ACelestCreature *Chosen = nullptr;
    for (auto *T : Candidates)
    {
        if (PlanDanceLanding(T, Dance.Goal))
        {
            Chosen = T;
            break;
        }
    }
    if (!Chosen)
    {
        CancelSkillCast();
        return;
    }
    if (!Dance.bPaid)
    {
        if (S->SkillCooldownRemaining(113, GetWorld()->GetTimeSeconds()) > 0 ||
            !S->PayAttackSkill(CastAction.AttackRank.Mana))
        {
            CancelSkillCast();
            return;
        }
        Dance.bPaid = true;
        Dance.ActionId = S->BeginTargetPassiveAction(113);
        const double Now = GetWorld()->GetTimeSeconds();
        S->RecordSkillCooldown(113, S->EffectiveSkillCooldown(CastAction.AttackRank.CooldownSeconds, 113), Now);
        S->StatsChanged.Broadcast();
        S->ForceNetUpdate();
        S->TriggerOwnAttackPassives();
    }
    CastAction.Target = Chosen;
    GetWorldTimerManager().ClearTimer(CastAction.Timer);
    const double HopSeconds = DanceHopDuration(CastAction.AttackRank);
    Dance.HitAt = GetWorld()->GetTimeSeconds() + HopSeconds;
    Dance.DashStart = GetActorLocation();
    const double Distance = FVector::Dist2D(Dance.DashStart, Dance.Goal);
    MulticastDanceHop(float(HopSeconds));
    if (Distance <= 15.)
    {
        MulticastArrowFacing(Chosen->GetActorLocation());
        GetWorldTimerManager().SetTimer(CastAction.Timer, this, &ACelestCharacter::CompleteDanceHit, HopSeconds, false);
        return;
    }

    MulticastBreakthroughPassage(true, Dance.Goal);
    MulticastArrowFacing(Dance.Goal);
    const double TravelSeconds = FMath::GetMappedRangeValueClamped(FVector2D(100., 350.),
                                                                  FVector2D(.10, .17), Distance);
    StartDashMotion(Dance.Goal, TravelSeconds);
}

void ACelestCharacter::FinishDanceDash()
{
    if (CastingSkill != 113)
        return;
    if (FVector::Dist2D(GetActorLocation(), Dance.Goal) > 15. || !CreaturePassageLandingClear(GetActorLocation()))
    {
        CancelSkillCast();
        return;
    }
    if (auto *Target = CastAction.Target.Get())
        MulticastArrowFacing(Target->GetActorLocation());
    const double Remaining = Dance.HitAt - GetWorld()->GetTimeSeconds();
    if (Remaining > 0.)
        GetWorldTimerManager().SetTimer(CastAction.Timer, this, &ACelestCharacter::CompleteDanceHit, Remaining, false);
    else
        CompleteDanceHit();
}

void ACelestCharacter::MulticastDanceHop_Implementation(float Seconds)
{
    if (GetNetMode() == NM_DedicatedServer)
        return;
    constexpr TCHAR ClipPath[] =
        TEXT("/Game/Combat/Animations/Rogue/Skills/A_Rogue_DeadlyDanceHop.A_Rogue_DeadlyDanceHop");
    if (auto* Clip = LoadObject<UAnimSequence>(nullptr, ClipPath, nullptr, LOAD_NoWarn))
        AttackMontage = PlayCombatMontage(Clip, .02f, .04f, Clip->GetPlayLength() / Seconds, 1, 0.f);
}
void ACelestCharacter::CompleteDanceHit()
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    const auto *Skill = S ? S->Skills.FindByPredicate([](const auto &V) { return V.Number == 113; }) : nullptr;
    if (!HasAuthority() || CastingSkill != 113 || !Dance.bPaid || bDashActive || !S || !S->bCharacterLoaded ||
        S->bDead || S->Health.Current <= 0 || S->CombatLifeId != Dance.LifeId || !Skill || Skill->LearnedLevel < 1 ||
        !S->CanUseSkill(*Skill) || S->IsRooted() || GetCharacterMovement()->IsFalling() ||
        !CreaturePassageLandingClear(GetActorLocation()))
    {
        CancelSkillCast();
        return;
    }
    auto *T = CastAction.Target.Get();
    if (DanceWithin(this, T, 200))
    {
        CelestCombat::FDamageParts Raw;
        if (!CelestSkillDamage::Physical(S, CastAction.AttackRank, 113, Raw))
        {
            CancelSkillCast();
            return;
        }
        auto Event = CelestCombat::HitEvent(Raw, S->Progress.Level);
        Event.SkillNumber = 113;
        Event.HitEffects = CastAction.AttackRank.HitEffects;
        Event.Debuffs = CastAction.AttackRank.Debuffs;
        Event.PassiveSource = S;
        Event.PassiveActionId = Dance.ActionId;
        MulticastArrowFacing(T->GetActorLocation());
        T->TakeDamage(float(Raw.Total()), Event, GetController(), this);
        Dance.HitCounts.FindOrAdd(T)++;
    }
    ++Dance.HitsDone;
    GetWorldTimerManager().ClearTimer(CastAction.Timer);
    if (Dance.HitsDone >= CastAction.AttackRank.DanceHitCount)
    {
        ResetDeadlyDance();
        FinishSkillAction();
        return;
    }
    BeginDanceHop();
}
void ACelestCharacter::ResetDeadlyDance()
{
    if (CastingSkill == 113 && bDashActive)
        CancelDash(false);
    Dance = {};
}
