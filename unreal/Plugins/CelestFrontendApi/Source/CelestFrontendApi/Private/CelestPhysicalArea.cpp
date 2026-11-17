#include "CelestPhysicalArea.h"
#include "CelestButcherPresentation.h"
#include "CelestEarthbreakerGround.h"
#include "CelestSpatialTargets.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestCombatDamage.h"
#include "CelestCombatHit.h"
#include "CelestCombatRange.h"
#include "CelestSkillDamage.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

void ACelestCharacter::StartPhysicalArea(const FCelestSkillSummary &Skill, const FCelestProjectileRank &Rank)
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    if (!HasAuthority() || !S || !S->CanUseSkill(Skill) ||
        !S->CanPayAttackSkill(Rank.Mana, S->Health.Maximum * Rank.HealthCostFraction) ||
        GetVelocity().SizeSquared2D() > 25 || GetCharacterMovement()->IsFalling())
        return;
    CancelHealingAura();
    CancelMeleeAutoAttack();
    CastingSkill = Skill.Number;
    CastAction.AttackRank = Rank;
    CastAction.Target.Reset();
    bWantsToRun = false;
    const bool bButcherSlam = CelestButcher::IsClass(S->Character.ClassKey) && CelestButcher::IsGroundSlam(Skill.Number);
    const double CastSeconds = bButcherSlam ? CelestButcher::GroundSlamReleaseSeconds : Rank.CastSeconds;
    BeginSkillAction(CastSeconds);
    if (bButcherSlam)
        MulticastButcherShockwaveStart(Skill.Number, float(CastSeconds));
    if (CastSeconds <= 0)
        CompletePhysicalArea();
    else
        GetWorldTimerManager().SetTimer(CastAction.Timer, this, &ACelestCharacter::CompletePhysicalArea,
                                        CastSeconds, false);
}
void ACelestCharacter::CompletePhysicalArea()
{
    if (AreaSequence.bPaid)
        return;
    auto *S = GetPlayerState<ACelestPlayerState>();
    const int32 Number = CastingSkill;
    const auto Rank = CastAction.AttackRank;
    const auto *Skill = S ? S->Skills.FindByPredicate([=](const auto &V) { return V.Number == Number; }) : nullptr;
    if (!HasAuthority() || !Number || Rank.AreaRadiusCentimeters <= 0 || !S || !Skill || Skill->LearnedLevel < 1 ||
        !S->bCharacterLoaded || S->bDead || S->Health.Current <= 0 || !S->CanUseSkill(*Skill) ||
        S->SkillCooldownRemaining(Number, GetWorld()->GetTimeSeconds()) > 0 || GetVelocity().SizeSquared2D() > 25 ||
        GetCharacterMovement()->IsFalling())
    {
        CancelSkillCast();
        return;
    }
    if (Rank.AreaHitSlots > 0)
    {
        StartAreaHitSequence();
        return;
    }
    CelestCombat::FDamageParts Raw;
    if (!CelestSkillDamage::Physical(S, Rank, Number, Raw))
    {
        CancelSkillCast();
        return;
    }
    // Resolve the pulse's recipients once at impact. Creature bodies do not shield
    // other recipients; world obstacles retain the existing visibility requirement.
    FCollisionQueryParams Query(SCENE_QUERY_STAT(CelestPhysicalArea), false);
    Query.AddIgnoredActor(this);
    CelestSpatialTargets::IgnoreCombatants(GetWorld(),GetActorLocation(),GetActorLocation(),FVector(Rank.AreaRadiusCentimeters),Query);
    const FVector Center = GetActorLocation();
    TArray<ACelestCreature *> Creatures;
    for (auto *Target : CelestSpatialTargets::Gather(GetWorld(), Center, Rank.AreaRadiusCentimeters))
    {
        Query.AddIgnoredActor(Target);
        if (!Target->bDead)
            Creatures.Add(Target);
    }
    TArray<TWeakObjectPtr<ACelestCreature>> Targets;
    for (auto *Target : Creatures)
    {
        FVector Surface;
        if (!CelestCombatRange::FacingSurface(Target, Center, Surface) ||
            FVector::DistSquared(Center, Surface) > FMath::Square(Rank.AreaRadiusCentimeters))
            continue;
        if (Rank.AreaLengthCentimeters > 0 && Rank.AreaRayAngles.IsEmpty())
        {
            const auto *Body = Cast<UPrimitiveComponent>(Target->GetRootComponent());
            if (!Body || !CelestPhysicalArea::TrapezoidOverlapsBounds(
                             Center, GetActorForwardVector(), Body->Bounds.GetBox(), Rank.AreaLengthCentimeters,
                             Rank.AreaNearWidthCentimeters, Rank.AreaFarWidthCentimeters))
                continue;
        }
        FHitResult Hit;
        if (GetWorld()->LineTraceSingleByChannel(Hit, Center, Surface, ECC_Visibility, Query))
            continue;
        Targets.Add(Target);
    }
    auto Distance = [&](const TWeakObjectPtr<ACelestCreature> &T) {
        FVector P;
        return CelestCombatRange::FacingSurface(T.Get(), Center, P) ? FVector::DistSquared(Center, P) : MAX_dbl;
    };
    auto Nearest = [&](const auto &A, const auto &B) {
        const double DA = Distance(A), DB = Distance(B);
        return DA == DB ? A->GetUniqueID() < B->GetUniqueID() : DA < DB;
    };
    if (!Rank.AreaRayAngles.IsEmpty())
    {
        const auto Candidates = Targets;
        Targets.Reset();
        for (double Angle : Rank.AreaRayAngles)
        {
            const FVector Forward = GetActorForwardVector().RotateAngleAxis(Angle, FVector::UpVector);
            TArray<TWeakObjectPtr<ACelestCreature>> RayTargets;
            for (auto Weak : Candidates)
                if (auto *Target = Weak.Get())
                    if (const auto *Body = Cast<UPrimitiveComponent>(Target->GetRootComponent()))
                        if (CelestPhysicalArea::TrapezoidOverlapsBounds(
                                Center, Forward, Body->Bounds.GetBox(), Rank.AreaLengthCentimeters,
                                Rank.AreaRayWidthCentimeters, Rank.AreaRayWidthCentimeters))
                            RayTargets.Add(Target);
            RayTargets.Sort(Nearest);
            if (RayTargets.Num() > Rank.AreaTargetsPerRay)
                RayTargets.SetNum(Rank.AreaTargetsPerRay);
            for (auto Target : RayTargets)
            {
                if (Rank.bAreaRepeatTargetAcrossRays)
                    Targets.Add(Target);
                else
                    Targets.AddUnique(Target);
            }
        }
    }
    else if (Number == 3 || (Rank.AreaMaxTargets > 0 && Targets.Num() > Rank.AreaMaxTargets))
    {
        Targets.Sort(Nearest);
        if (Rank.AreaMaxTargets > 0 && Targets.Num() > Rank.AreaMaxTargets)
            Targets.SetNum(Rank.AreaMaxTargets);
    }
    if (!S->PayAttackSkill(Rank.Mana, S->Health.Maximum * Rank.HealthCostFraction))
    {
        CancelSkillCast();
        return;
    }
    const double Now = GetWorld()->GetTimeSeconds();
    S->RecordSkillCooldown(Number, S->EffectiveSkillCooldown(Rank.CooldownSeconds, Number), Now);
    const uint64 Action = S->BeginTargetPassiveAction(Number);
    FinishSkillAction();
    if (CelestButcher::IsClass(S->Character.ClassKey) && CelestButcher::IsGroundSlam(Number))
    {
        MulticastButcherShockwaveRelease();
        if (Number == CelestButcher::EarthbreakerSkill)
            ACelestEarthbreakerGround::Spawn(this, Now);
    }
    else if (Number == 15)
        MulticastButcherShockwaveStart(Number, 0.f);
    S->StatsChanged.Broadcast();
    S->ForceNetUpdate();
    bool bSweeperKnockbackPending = Number == 3;
    for (auto Weak : Targets)
        if (auto *Target = Weak.Get())
            if (!Target->bDead)
            {
                auto Event = CelestCombat::HitEvent(Raw, S->Progress.Level);
                Event.SkillNumber = Number;
                Event.HitEffects = Rank.HitEffects;
                Event.Debuffs = Rank.Debuffs;
                Event.PassiveSource = S;
                Event.PassiveActionId = Action;
                const double Applied = Target->TakeDamage(float(Raw.Total()), Event, GetController(), this);
                if (Applied > 0 && bSweeperKnockbackPending)
                {
                    bSweeperKnockbackPending = false;
                    Target->ApplyKnockback(Center, 50.);
                }
                else if (Applied > 0 && Number != 3 && Rank.KnockbackCentimeters > 0)
                    Target->ApplyKnockback(Center, Rank.KnockbackCentimeters);
            }
    S->TriggerOwnAttackPassives();
    UE_LOG(LogTemp, Display, TEXT("[CelestArea] nr=%d recipients=%d radius=%.0fcm"), Number, Targets.Num(),
           Rank.AreaRadiusCentimeters);
}
