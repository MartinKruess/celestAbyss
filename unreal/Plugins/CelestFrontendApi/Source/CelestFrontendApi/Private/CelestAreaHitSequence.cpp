#include "CelestSpatialTargets.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestCombatRange.h"
#include "CelestCombatHit.h"
#include "CelestSkillDamage.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
bool ACelestCharacter::StartAreaHitSequence()
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    CelestCombat::FDamageParts Raw;
    if (AreaSequence.bPaid)
        return false;
    if (!S || CastAction.AttackRank.AreaHitSlots < 1 ||
        !CelestSkillDamage::Physical(S, CastAction.AttackRank, CastingSkill, Raw))
    {
        CancelSkillCast();
        return false;
    }
    const double Speed = CastAction.AttackRank.bAreaSequenceScalesWithAttackSpeed
                             ? S->Stats.Get(TEXT("attackSpeed")) * S->DebuffAttackMultiplier()
                             : 1;
    if (!FMath::IsFinite(Speed) || Speed <= 0)
    {
        CancelSkillCast();
        return false;
    }
    const double Duration =
        FMath::Clamp(CastAction.AttackRank.AreaSequenceSeconds / Speed, CastAction.AttackRank.AreaSequenceMinSeconds,
                     CastAction.AttackRank.AreaSequenceMaxSeconds);
    if (!S->PayAttackSkill(CastAction.AttackRank.Mana))
    {
        CancelSkillCast();
        return false;
    }
    ResetAreaHitSequence();
    AreaSequence.bPaid = true;
    AreaSequence.LifeId = S->CombatLifeId;
    AreaSequence.Interval = Duration / FMath::Max(1, CastAction.AttackRank.AreaHitSlots - 1);
    AreaSequence.ActionId = S->BeginTargetPassiveAction(CastingSkill);
    const double Now = GetWorld()->GetTimeSeconds();
    const int32 Number = CastingSkill;
    S->RecordSkillCooldown(Number, S->EffectiveSkillCooldown(CastAction.AttackRank.CooldownSeconds, Number), Now);
    S->StatsChanged.Broadcast();
    S->ForceNetUpdate();
    S->TriggerOwnAttackPassives();
    GetWorldTimerManager().ClearTimer(CastAction.Timer);
    BeginSkillAction(Duration);
    TickAreaHitSequence();
    return true;
}
void ACelestCharacter::TickAreaHitSequence()
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    const int32 Number = CastingSkill;
    const auto *Skill = S ? S->Skills.FindByPredicate([=](const auto &V) { return V.Number == Number; }) : nullptr;
    if (!HasAuthority() || !AreaSequence.bPaid || !S || !S->bCharacterLoaded || S->bDead || S->Health.Current <= 0 ||
        S->CombatLifeId != AreaSequence.LifeId || !Skill || Skill->LearnedLevel < 1 || !S->CanUseSkill(*Skill) ||
        GetCharacterMovement()->IsFalling() || GetVelocity().SizeSquared2D() > 25 ||
        AreaSequence.SlotsDone >= CastAction.AttackRank.AreaHitSlots)
    {
        CancelSkillCast();
        return;
    }
    const FVector Center = GetActorLocation();
    FCollisionQueryParams Q(SCENE_QUERY_STAT(CelestAreaSequence), false, this);
    TArray<ACelestCreature *> All;
    for (auto *Target : CelestSpatialTargets::Gather(GetWorld(), Center, CastAction.AttackRank.AreaRadiusCentimeters))
    {
        Q.AddIgnoredActor(Target);
        if (!Target->bDead)
            All.Add(Target);
    }
    CelestSpatialTargets::IgnoreCombatants(GetWorld(), Center, Center,
                                           FVector(CastAction.AttackRank.AreaRadiusCentimeters), Q);
    TArray<ACelestCreature *> Candidates;
    for (auto *T : All)
    {
        if (AreaSequence.Counts.FindRef(T) >= CastAction.AttackRank.AreaMaxHitsPerTarget ||
            (!AreaSequence.Counts.Contains(T) && CastAction.AttackRank.AreaMaxTargets > 0 &&
             AreaSequence.Counts.Num() >= CastAction.AttackRank.AreaMaxTargets))
            continue;
        FVector Surface;
        if (!CelestCombatRange::FacingSurface(T, Center, Surface) ||
            FVector::DistSquared(Center, Surface) > FMath::Square(CastAction.AttackRank.AreaRadiusCentimeters))
            continue;
        FHitResult Hit;
        if (GetWorld()->LineTraceSingleByChannel(Hit, Center, Surface, ECC_Visibility, Q))
            continue;
        Candidates.Add(T);
    }
    Candidates.Sort([&](const auto &A, const auto &B) {
        const int32 HA = AreaSequence.Counts.FindRef(const_cast<ACelestCreature *>(&A)),
                    HB = AreaSequence.Counts.FindRef(const_cast<ACelestCreature *>(&B));
        if (HA != HB)
            return HA < HB;
        const double DA = FVector::DistSquared2D(Center, A.GetActorLocation()),
                     DB = FVector::DistSquared2D(Center, B.GetActorLocation());
        return DA == DB ? A.GetUniqueID() < B.GetUniqueID() : DA < DB;
    });
    ++AreaSequence.SlotsDone;
    if (!Candidates.IsEmpty())
    {
        auto *Target = Candidates[0];
        CelestCombat::FDamageParts Raw;
        if (!CelestSkillDamage::Physical(S, CastAction.AttackRank, Number, Raw))
        {
            CancelSkillCast();
            return;
        }
        AreaSequence.Counts.FindOrAdd(Target)++;
        auto Event = CelestCombat::HitEvent(Raw, S->Progress.Level);
        Event.SkillNumber = Number;
        Event.HitEffects = CastAction.AttackRank.HitEffects;
        Event.Debuffs = CastAction.AttackRank.Debuffs;
        Event.PassiveSource = S;
        Event.PassiveActionId = AreaSequence.ActionId;
        Target->TakeDamage(float(Raw.Total()), Event, GetController(), this);
    }
    if (!AreaSequence.bPaid || CastingSkill != Number)
        return;
    GetWorldTimerManager().ClearTimer(CastAction.Timer);
    if (AreaSequence.SlotsDone >= CastAction.AttackRank.AreaHitSlots)
    {
        ResetAreaHitSequence();
        FinishSkillAction();
        return;
    }
    GetWorldTimerManager().SetTimer(CastAction.Timer, this, &ACelestCharacter::TickAreaHitSequence,
                                    AreaSequence.Interval, false);
}
void ACelestCharacter::ResetAreaHitSequence()
{
    AreaSequence = {};
}
