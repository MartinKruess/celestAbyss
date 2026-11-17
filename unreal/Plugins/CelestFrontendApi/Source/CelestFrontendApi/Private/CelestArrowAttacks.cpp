#include "CelestButcherPresentation.h"
#include "CelestRoguePresentation.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestArrowProjectile.h"
#include "CelestArrowSkillVisual.h"
#include "CelestArrowFacing.h"
#include "CelestAttackSpeed.h"
#include "CelestSkillDamage.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

void ACelestCharacter::MulticastArrowFacing_Implementation(FVector Aim)
{
    const FVector Direction = Aim - GetActorLocation();
    if (Direction.ContainsNaN() || Direction.IsNearlyZero() || Direction.SizeSquared2D() < 1.)
        return;
    ArrowFacingYaw = Direction.Rotation().Yaw;
    bArrowFacingActive = true;
    if (HasAuthority())
        BowReadyUntil = GetWorld()->GetTimeSeconds() + 5.;
}
void ACelestCharacter::ServerSetBowReady_Implementation(bool Selected)
{
    if (const auto *S = GetPlayerState<ACelestPlayerState>();
        S && S->bCharacterLoaded &&
        (CelestArrow::IsAutoAttackClass(S->Character.ClassKey) ||
         S->Character.ClassKey.Equals(TEXT("knight"), ESearchCase::IgnoreCase) ||
         S->Character.ClassKey.Equals(TEXT("adventurer"), ESearchCase::IgnoreCase) ||
         CelestRogue::IsClass(S->Character.ClassKey) ||
         CelestButcher::IsClass(S->Character.ClassKey)))
    {
        if (bBowTargetSelected != Selected || Selected)
            BowReadyUntil = GetWorld()->GetTimeSeconds() + 5.;
        bBowTargetSelected = Selected;
    }
}
void ACelestCharacter::MulticastArrowCharge_Implementation(uint8 Style, bool bStart)
{
    if (GetNetMode() == NM_DedicatedServer)
        return;
    if (IsValid(ArrowChargeVisual))
    {
        ArrowChargeVisual->Destroy();
        ArrowChargeVisual = nullptr;
    }
    if (bStart && Style >= 1 && Style <= 3)
    {
        ArrowChargeVisual = GetWorld()->SpawnActor<ACelestArrowSkillVisual>();
        if (ArrowChargeVisual)
            ArrowChargeVisual->FollowCast(this, Style);
    }
}
ACelestArrowProjectile *ACelestCharacter::SpawnArrow(ACelestCreature *Target, double Damage, bool bFire, uint8 Style)
{
    if (!HasAuthority() || !IsValid(Target))
        return nullptr;
    const auto *ShooterState = GetPlayerState<ACelestPlayerState>();
    const bool Crossbow = ShooterState && CelestArrow::IsCrossbowClass(ShooterState->Character.ClassKey);
    const FVector Forward = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
    const FVector Origin = GetActorLocation() + FVector(0, 0, 25) + Forward * 45;
    FActorSpawnParameters P;
    P.Owner = this;
    P.Instigator = this;
    P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto *Arrow =
        GetWorld()->SpawnActor<ACelestArrowProjectile>(Origin, (Target->GetActorLocation() - Origin).Rotation(), P);
    if (Arrow)
    {
        ArrowShotSequence = (ArrowShotSequence + 1) % 1000000;
        Arrow->Launch(Target, Damage, ArrowShotSequence, bFire, Style);
        BowShotUntil = GetWorld()->GetTimeSeconds() + (Crossbow ? .533333 : .25);
        BowReadyUntil = GetWorld()->GetTimeSeconds() + 5.;
        BowPresentation = (CastingSkill != 0 || GetWorldTimerManager().IsTimerActive(ArrowWaveTimer)) ? 4 : 3;
        ForceNetUpdate();
    }
    return Arrow;
}
bool ACelestCharacter::TryArrowAutoAttack(ACelestCreature *Target, bool bSilent)
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    if (!CanStartAutoAttack() || !CelestArrow::IsAutoAttackClass(S->Character.ClassKey))
        return false;
    const double Now = GetWorld()->GetTimeSeconds();
    // Preserve the enabled toggle, but never insert a basic shot into soul collection.
    if (bSoulMarkPending || (IsValid(SoulMarkedTarget) && Now < SoulMarkUntil))
        return false;
    if (!ValidateSkillTarget(Target))
        return false;
    const double Damage = S->CombatStat(TEXT("physicalAttack"));
    if (!FMath::IsFinite(Damage) || Damage <= 0)
        return false;
    auto *BasicArrow = SpawnArrow(Target, Damage);
    if (!BasicArrow)
        return false;
    BasicArrow->bBasicAttack = true;
    CancelHealingAura();
    if (ExplosiveShotsRemaining > 0)
    {
        BasicArrow->ExplosionDamage = ExplosiveShotDamage;
        BasicArrow->ExplosionDelay = ExplosiveShotDelay;
        --ExplosiveShotsRemaining;
    }
    BasicArrow->PassiveSource = S;
    BasicArrow->PassiveActionId = S->BeginTargetPassiveAction(0);
    const double Speed = S->Stats.Values.ContainsByPredicate([](const auto &V) { return V.Key == TEXT("attackSpeed"); })
                             ? S->Stats.Get(TEXT("attackSpeed"))
                             : 1.;
    AutoAttack.Started(Now, CelestAttackSpeed::Interval(Speed, CelestMagic::AutoAttacksPerSecond) /
                                FMath::Max(.001, S->DebuffAttackMultiplier()));
    MulticastArrowFacing(Target->GetActorLocation());
    bWantsToRun = false;
    S->TriggerOwnAttackPassives();
    S->TriggerBasicAttackResourceGains();
    return true;
}
void ACelestCharacter::StartArrowSkillCast(const FCelestSkillSummary &Skill, ACelestCreature *Target)
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    auto *PC = Cast<ACelestPlayerController>(GetController());
    auto Notice = [&](const TCHAR *M) {
        if (PC)
            PC->ClientInventoryNotice(M);
    };
    if (!S || !S->CanUseSkill(Skill) || !Skill.ProjectileRanks.IsValidIndex(Skill.LearnedLevel - 1))
        return;
    if (S->SkillCooldownRemaining(Skill.Number, GetWorld()->GetTimeSeconds()) > 0)
    {
        Notice(TEXT("Skill ist noch in der Abklingzeit."));
        return;
    }
    if (!ValidateSkillTarget(Target))
    {
        Notice(TEXT("Schuss: lebendes Ziel in Reichweite und freie Sicht erforderlich."));
        return;
    }
    if (GetVelocity().SizeSquared2D() > 25 || GetCharacterMovement()->IsFalling())
    {
        Notice(TEXT("Zum Schiessen bitte stehen bleiben."));
        return;
    }
    auto R = Skill.ProjectileRanks[Skill.LearnedLevel - 1];
    R.Mana = S->EffectiveSkillMana(R.Mana, Skill.Number);
    R.CastSeconds = S->EffectiveSkillCast(R.CastSeconds, Skill.Number);
    if (R.ArrowWaves.IsEmpty() || !S->Mana.bReady || S->Mana.Current < R.Mana)
    {
        Notice(TEXT("Nicht genug Mana oder Schussdaten fehlen."));
        return;
    }
    if (!S->CanPayAttackSkill(R.Mana))
    {
        Notice(TEXT("Nicht genug Leben fuer Opfergabe."));
        return;
    }
    CancelHealingAura();
    CastingSkill = Skill.Number;
    CastAction.AttackRank = R;
    CastAction.Target = Target;
    bWantsToRun = false;
    BeginSkillAction(R.CastSeconds + (R.ArrowWaves.Num() - 1) * CelestArrow::WaveSpacing);
    if (IsValid(Target))
        MulticastArrowFacing(Target->GetActorLocation());
    if (R.CastSeconds > 0)
        MulticastArrowCharge(CelestArrowStyle::ForSkill(Skill.Number), true);
    if (R.CastSeconds <= 0)
        CompleteSkillCast();
    else
        GetWorldTimerManager().SetTimer(CastAction.Timer, this, &ACelestCharacter::CompleteSkillCast, R.CastSeconds,
                                        false);
}
void ACelestCharacter::CompleteArrowSkillCast()
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    auto *T = CastAction.Target.Get();
    const int32 Number = CastingSkill;
    const auto *Definition = S ? S->Skills.FindByPredicate([=](const auto &V) { return V.Number == Number; }) : nullptr;
    if (!HasAuthority() || !S || !S->bCharacterLoaded || S->Health.Current <= 0 || !Definition ||
        Definition->LearnedLevel < 1 || !S->CanUseSkill(*Definition) ||
        !Definition->ProjectileRanks.IsValidIndex(Definition->LearnedLevel - 1) || !ValidateSkillTarget(T) ||
        GetVelocity().SizeSquared2D() > 25 || GetCharacterMovement()->IsFalling() ||
        S->SkillCooldownRemaining(Number, GetWorld()->GetTimeSeconds()) > 0)
    {
        CancelSkillCast();
        return;
    }
    auto R = Definition->ProjectileRanks[Definition->LearnedLevel - 1];
    R.Mana = S->EffectiveSkillMana(R.Mana, Number);
    R.CastSeconds = S->EffectiveSkillCast(R.CastSeconds, Number);
    if (R.ArrowWaves.IsEmpty() || !S->Mana.bReady || S->Mana.Current < R.Mana)
    {
        CancelSkillCast();
        return;
    }
    CelestCombat::FDamageParts Raw;
    double DamageMultiplier;
    if (!S->CanPayAttackSkill(R.Mana) ||
        !CelestSkillDamage::Channel(S, Number, R.BaseDamage, S->CombatStat(TEXT("physicalAttack")), true, Raw, DamageMultiplier))
    {
        CancelSkillCast();
        return;
    }
    const double Damage = Raw.Total();
    if (!FMath::IsFinite(Damage) || Damage <= 0)
    {
        CancelSkillCast();
        return;
    }
    if (Number == 47 && (R.ExplosiveShots != 3 || R.ExplosionDelay != 2.))
    {
        CancelSkillCast();
        return;
    }
    // Allocate first wave before paying. No projectile advances until the next tick.
    ArrowDistributionCursor = 0;
    ArrowAreaCenter = T->GetActorLocation();
    auto Effects = R.ArrowEffects;
    Effects.PoisonDamage *= DamageMultiplier;
    TArray<ACelestArrowProjectile *> First = SpawnArrowWave(T, R.ArrowWaves[0], Damage, Number, Effects);
    if (First.Num() != R.ArrowWaves[0] || !S->PayAttackSkill(R.Mana))
    {
        for (auto *A : First)
            A->Destroy();
        CancelSkillCast();
        return;
    }
    // The activation projectile is separate from the three empowered basics.
    if (Number == 47)
    {
        ExplosiveShotsRemaining = R.ExplosiveShots;
        ExplosiveShotDamage = Damage;
        ExplosiveShotDelay = R.ExplosionDelay;
    }
    ArrowWavePassiveActionId = S->BeginTargetPassiveAction(Number);
    for (auto *A : First)
    {
        A->PassiveSource = S;
        A->PassiveActionId = ArrowWavePassiveActionId;
    }
    const double Now = GetWorld()->GetTimeSeconds();
    S->RecordSkillCooldown(Number, S->EffectiveSkillCooldown(R.CooldownSeconds, Number), Now);
    PendingArrowWaves = R.ArrowWaves;
    ArrowWaveIndex = 1;
    ArrowWaveTarget = T;
    ArrowWaveDamage = Damage;
    ArrowWaveEffects = Effects;
    ArrowWaveSkillNumber = Number;
    MulticastArrowCharge(0, false);
    FinishSkillAction();
    if (ArrowWaveIndex < PendingArrowWaves.Num())
        GetWorldTimerManager().SetTimer(ArrowWaveTimer, this, &ACelestCharacter::ReleaseArrowWave,
                                        CelestArrow::WaveSpacing, true);
    else
    {
        PendingArrowWaves.Reset();
        ArrowWaveTarget.Reset();
    }
    S->StatsChanged.Broadcast();
    S->ForceNetUpdate();
    S->TriggerOwnAttackPassives();
    UE_LOG(LogTemp, Display, TEXT("[CelestArrowSkill] nr=%d damagePerArrow=%.3f mana=%.3f cooldown=%.3f"), Number,
           Damage, R.Mana, R.CooldownSeconds);
}
void ACelestCharacter::ReleaseArrowWave()
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    auto *T = ArrowWaveTarget.Get();
    if (!HasAuthority() || !S || !S->bCharacterLoaded || S->Health.Current <= 0 ||
        (ArrowWaveEffects.AreaRadiusCentimeters <= 0 && !ValidateSkillTarget(T)) ||
        GetVelocity().SizeSquared2D() > 25 || GetCharacterMovement()->IsFalling() ||
        !PendingArrowWaves.IsValidIndex(ArrowWaveIndex))
    {
        GetWorldTimerManager().ClearTimer(ArrowWaveTimer);
        PendingArrowWaves.Reset();
        ArrowWaveTarget.Reset();
        return;
    }
    SpawnArrowWave(T, PendingArrowWaves[ArrowWaveIndex], ArrowWaveDamage, ArrowWaveSkillNumber, ArrowWaveEffects,
                   ArrowWavePassiveActionId);
    ++ArrowWaveIndex;
    if (ArrowWaveIndex >= PendingArrowWaves.Num())
    {
        GetWorldTimerManager().ClearTimer(ArrowWaveTimer);
        PendingArrowWaves.Reset();
        ArrowWaveTarget.Reset();
    }
}
