#include "CelestCharacter.h"
#include "CelestSpatialTargets.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestCombatRange.h"
#include "CelestSkillDamage.h"
#include "CelestCombatHit.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

namespace
{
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
bool ACelestCharacter::PlanDancePath(ACelestCreature *Target, bool bOpposite, TArray<FVector> &Path) const
{
    const auto *Body = Target ? Cast<UPrimitiveComponent>(Target->GetRootComponent()) : nullptr;
    if (!Body)
        return false;
    if (!bOpposite && DanceWithin(const_cast<ACelestCharacter *>(this), Target, 200) &&
        MovementPathSafe(GetActorLocation(), GetActorLocation()))
    {
        Path.Reset();
        return true;
    }
    FVector Center = Body->Bounds.Origin;
    Center.Z = GetActorLocation().Z;
    const double Radius = (FVector2D(Body->Bounds.BoxExtent.X, Body->Bounds.BoxExtent.Y).Size() +
                           GetCapsuleComponent()->GetScaledCapsuleRadius() + 14) /
                          FMath::Cos(FMath::DegreesToRadians(15.));
    FVector Start = (GetActorLocation() - Center).GetSafeNormal2D();
    if (Start.IsNearlyZero())
        Start = -GetActorForwardVector().GetSafeNormal2D();
    const FVector OriginalStart = Start;
    for (double ApproachAngle : {0., 60., -60., 90., -90., 180.})
    {
        Start = OriginalStart.RotateAngleAxis(ApproachAngle, FVector::UpVector);
        FVector End = bOpposite ? (Center - Dance.Start).GetSafeNormal2D() : Start;
        if (End.IsNearlyZero())
            End = -Start;
        const double Angle =
            FMath::RadiansToDegrees(FMath::Atan2(FVector::CrossProduct(Start, End).Z, FVector::DotProduct(Start, End)));
        for (int32 Side = 0; Side < 2; ++Side)
        {
            Path.Reset();
            FVector From = GetActorLocation();
            const FVector Near = Center + Start * Radius;
            if (FVector::Dist2D(From, Near) > 1)
            {
                if (!MovementPathSafe(From, Near))
                {
                    bool Detour = false;
                    const FVector Right = FVector::CrossProduct(FVector::UpVector, (Near - From).GetSafeNormal2D());
                    for (double Offset : {150., -150., 250., -250.})
                    {
                        const FVector A = From + Right * Offset, B = Near + Right * Offset;
                        if (MovementPathSafe(From, A) && MovementPathSafe(A, B) && MovementPathSafe(B, Near))
                        {
                            Path.Add(A);
                            Path.Add(B);
                            Detour = true;
                            break;
                        }
                    }
                    if (!Detour)
                        continue;
                }
                Path.Add(Near);
                From = Near;
            }
            const double Turn = Side == 0 ? Angle : Angle >= 0 ? Angle - 360 : Angle + 360;
            const int32 Steps = FMath::CeilToInt(FMath::Abs(Turn) / 30.);
            bool Safe = true;
            for (int32 I = 1; I <= Steps; ++I)
            {
                const FVector Goal = Center + Start.RotateAngleAxis(Turn * I / Steps, FVector::UpVector) * Radius;
                if (!MovementPathSafe(From, Goal))
                {
                    Safe = false;
                    break;
                }
                Path.Add(Goal);
                From = Goal;
            }
            if (Safe)
            {
                FVector Surface;
                if (!CelestCombatRange::FacingSurface(Target, From, Surface))
                    continue;
                FVector Close = Surface + (From - Surface).GetSafeNormal2D() *
                                              (GetCapsuleComponent()->GetScaledCapsuleRadius() + 14);
                Close.Z = GetActorLocation().Z;
                if (FVector::Dist2D(From, Close) > 1)
                {
                    if (!MovementPathSafe(From, Close))
                        continue;
                    Path.Add(Close);
                }
                return true;
            }
        }
    }
    Path.Reset();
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
    BeginSkillAction(Rank.CastSeconds + Rank.DanceSeconds);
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
    Candidates.Sort([&](const auto &A, const auto &B) {
        const int32 HA = Dance.HitCounts.FindRef(const_cast<ACelestCreature *>(&A)),
                    HB = Dance.HitCounts.FindRef(const_cast<ACelestCreature *>(&B));
        if (HA != HB)
            return HA < HB;
        const double DA = FVector::DistSquared2D(GetActorLocation(), A.GetActorLocation()),
                     DB = FVector::DistSquared2D(GetActorLocation(), B.GetActorLocation());
        return DA == DB ? A.GetUniqueID() < B.GetUniqueID() : DA < DB;
    });
    ACelestCreature *Chosen = nullptr;
    for (auto *T : Candidates)
    {
        const bool Opposite = Dance.HitsDone == CastAction.AttackRank.DanceHitCount - 1 && Dance.HitCounts.Num() == 1 &&
                              Dance.HitCounts.Contains(T);
        if (PlanDancePath(T, Opposite, Dance.Path))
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
    Dance.LegIndex = 0;
    GetWorldTimerManager().ClearTimer(CastAction.Timer);
    if (Dance.Path.IsEmpty())
        GetWorldTimerManager().SetTimer(CastAction.Timer, this, &ACelestCharacter::CompleteDanceHit,
                                        CastAction.AttackRank.DanceSeconds / CastAction.AttackRank.DanceHitCount,
                                        false);
    else
    {
        MulticastArrowFacing(Dance.Path[0]);
        StartDashMotion(Dance.Path[0],
                        CastAction.AttackRank.DanceSeconds / CastAction.AttackRank.DanceHitCount / Dance.Path.Num());
    }
}
void ACelestCharacter::AdvanceDanceLeg()
{
    if (CastingSkill != 113)
        return;
    if (!Dance.Path.IsValidIndex(Dance.LegIndex) ||
        FVector::Dist2D(GetActorLocation(), Dance.Path[Dance.LegIndex]) > 15)
    {
        CancelSkillCast();
        return;
    }
    ++Dance.LegIndex;
    if (Dance.LegIndex >= Dance.Path.Num())
    {
        CompleteDanceHit();
        return;
    }
    if (!ShieldPathSafe(Dance.Path[Dance.LegIndex]))
    {
        CancelSkillCast();
        return;
    }
    MulticastArrowFacing(Dance.Path[Dance.LegIndex]);
    StartDashMotion(Dance.Path[Dance.LegIndex],
                    CastAction.AttackRank.DanceSeconds / CastAction.AttackRank.DanceHitCount / Dance.Path.Num());
}
void ACelestCharacter::CompleteDanceHit()
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    const auto *Skill = S ? S->Skills.FindByPredicate([](const auto &V) { return V.Number == 113; }) : nullptr;
    if (!HasAuthority() || CastingSkill != 113 || !Dance.bPaid || bDashActive || !S || !S->bCharacterLoaded ||
        S->bDead || S->Health.Current <= 0 || S->CombatLifeId != Dance.LifeId || !Skill || Skill->LearnedLevel < 1 ||
        !S->CanUseSkill(*Skill) || S->IsRooted() || GetCharacterMovement()->IsFalling())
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
