#include "CelestCharacter.h"
#include "CelestHerbalistVisual.h"
#include "CelestDruidSkillVisual.h"
#include "CelestDruidPresentation.h"
#include "CelestDevMap.h"
#include "CelestRoguePresentation.h"
#include "CelestRogueExecution.h"
#include "CelestButcherPresentation.h"
#include "CelestAdventurerExecution.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestTrainingTarget.h"
#include "CelestMagicProjectile.h"
#include "CelestIceLanceV2Visual.h"
#include "CelestWaterSphereVisual.h"
#include "CelestHealerSkillVisual.h"
#include "CelestArrowProjectile.h"
#include "CelestCombatRange.h"
#include "CelestSkillDamage.h"
#include "CelestCombatHit.h"
#include "CelestShieldAnimation.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"

bool ACelestCharacter::ValidateSkillTarget(ACelestCreature *Target, double Range) const
{
    const auto *S = GetPlayerState<ACelestPlayerState>();
    return !CelestDevMap::IsInTown(this) && !CelestDevMap::IsInTown(Target) && (!S || !S->ForcedAttackTarget() || S->ForcedAttackTarget() == Target) && IsValid(Target) && !Target->bDead &&
           CelestCombatRange::VisibleWithin(const_cast<ACelestCharacter *>(this), Target,
                                            Range > 0 ? Range
                                            : S       ? CelestCombatRange::ForClass(S->Character.ClassKey)
                                                      : CelestCombatRange::Magic);
}
void ACelestCharacter::ServerCastToolbarSkill_Implementation(int32 Bar, int32 Index, ACelestCreature *Target)
{
    auto *State = GetPlayerState<ACelestPlayerState>();
    auto *PC = Cast<ACelestPlayerController>(GetController());
    if (bDashActive || !HasAuthority() || !State || !State->bCharacterLoaded || State->Health.Current <= 0 ||
        CastingSkill != 0 || GetWorldTimerManager().IsTimerActive(ArrowWaveTimer))
        return;
    const auto *Binding =
        State->Progress.ToolbarSkills.FindByPredicate([=](const auto &B) { return B.Bar == Bar && B.Index == Index; });
    if (!Binding)
        return;
    const auto *Skill = State->Skills.FindByPredicate([&](const auto &S) { return S.Number == Binding->Number; });
    auto Notice = [&](const TCHAR *Message) {
        if (PC)
            PC->ClientInventoryNotice(Message);
    };
    if (!Skill || !Skill->bLearnedLevelKnown || Skill->LearnedLevel < 1)
        return;
    if (Skill->Type == TEXT("passive"))
    {
        Notice(TEXT("Passive Faehigkeiten werden automatisch ausgeloest."));
        return;
    }
    if (!State->CanUseSkill(*Skill))
    {
        Notice(TEXT("Durch Debuff gerade nicht einsetzbar."));
        return;
    }
    if (Skill->Number == 133)
    {
        StartTamingCast(*Skill, Target);
        return;
    }
    if (Skill->Number == 136 || Skill->Number == 137)
    {
        StartCompanionCast(*Skill);
        return;
    }
    if (Skill->Number == 150)
    {
        StartCompanionBuff(*Skill);
        return;
    }
    if (Skill->Number == 250) return;
    if (!Skill->DashRanks.IsEmpty())
    {
        StartDash(*Skill);
        return;
    }
    if (!Skill->HealingRanks.IsEmpty())
    {
        StartHealingCast(*Skill);
        return;
    }
    if (!Skill->MovementBuffRanks.IsEmpty())
    {
        StartMovementBuffCast(*Skill, Target);
        return;
    }
    if (!Skill->BuffUnavailableReason.IsEmpty())
    {
        Notice(*Skill->BuffUnavailableReason);
        return;
    }
    if (Target && Skill->ProjectileRanks.IsValidIndex(Skill->LearnedLevel-1) &&
        State->CanAffordSkillMana(Skill->ProjectileRanks[Skill->LearnedLevel-1].Mana,Skill->Number) &&
        State->SkillCooldownRemaining(Skill->Number,GetWorld()->GetTimeSeconds())<=0.)
        ServerOrderCompanionAttack_Implementation(Target);
    if (CelestArrow::CanUseSkill(State->Character.ClassKey, Skill->Number))
    {
        StartArrowSkillCast(*Skill, Target);
        return;
    }
    if (!Skill->ProjectileRanks.IsValidIndex(Skill->LearnedLevel - 1))
    {
        Notice(TEXT("Dieser Skill hat noch keine Spielausfuehrung."));
        return;
    }
    auto Rank = Skill->ProjectileRanks[Skill->LearnedLevel - 1];
    Rank.Mana = State->EffectiveSkillMana(Rank.Mana, Skill->Number);
    Rank.CastSeconds = Skill->Number == 186 ? 0. : State->EffectiveSkillCast(Rank.CastSeconds, Skill->Number);
    if (Skill->Number == 185 || Skill->Number == 186)
    {
        StartSoulCast(*Skill, Rank, Target);
        return;
    }
    const double Now = GetWorld()->GetTimeSeconds();
    if (Rank.BurstWindowSeconds > 0 ? !State->CanUseKunai(Rank, Now)
                                    : State->SkillCooldownRemaining(Skill->Number, Now) > 0)
    {
        Notice(TEXT("Skill ist noch in der Abklingzeit."));
        return;
    }
    if (Rank.bRequiresStealth && !State->IsStealthed())
    {
        Notice(TEXT("Dieser Angriff braucht aktive Tarnung."));
        return;
    }
    if (!Rank.AreaExecutionJson.IsEmpty())
    {
        StartBatchArea(*Skill, Rank, Target);
        return;
    }
    if (Skill->Number == 230)
    {
        StartBreakthrough(*Skill, Rank);
        return;
    }
    if (Rank.AreaRadiusCentimeters > 0)
    {
        StartPhysicalArea(*Skill, Rank);
        return;
    }
    if (Rank.DanceHitCount > 0)
    {
        StartDeadlyDance(*Skill, Rank, Target);
        return;
    }
    const bool bLuminos = Skill->Number == ACelestMagicProjectile::LuminosSkill;
    const bool bFreeLuminos = bLuminos && !Target && !State->ForcedAttackTarget() &&
        !CelestDevMap::IsInTown(this);
    if (!bFreeLuminos && !ValidateSkillTarget(Target, Rank.RangeCentimeters))
    {
        Notice(Rank.bPhysicalDirect
                   ? TEXT("Nahkampfangriff: lebendes Ziel, freie Sicht und hoechstens 2 Meter bis zur Zieloberflaeche "
                          "erforderlich.")
                   : TEXT("Skill: lebendes Ziel, freie Sicht und hoechstens 10 Meter Abstand erforderlich."));
        return;
    }
    if ((!bLuminos && GetVelocity().SizeSquared2D() > 25) || GetCharacterMovement()->IsFalling())
    {
        Notice(TEXT("Zum Zaubern bitte stehen bleiben."));
        return;
    }
    if (!State->Mana.bReady || State->Mana.Current + 1e-9 < Rank.Mana)
    {
        Notice(TEXT("Nicht genug Mana."));
        return;
    }
    if (!State->CanPayAttackSkill(Rank.Mana))
    {
        Notice(TEXT("Nicht genug Leben fuer Opfergabe."));
        return;
    }
    if (Skill->Number == 53)
    {
        StartBoundShot(*Skill, Rank, Target);
        return;
    }
    if (Rank.ShadowChargeMinSeconds > 0)
    {
        StartShadowCharge(*Skill, Rank, Target);
        return;
    }
    if (Rank.bPhysicalDirect && (Skill->Number == 19 || Skill->Number == 55 || Skill->Number == 94 ||
                                 Skill->Number == 23 || Skill->Number == 95))
    {
        StartShieldSkillCast(*Skill, Rank, Target);
        return;
    }
    if (Skill->Number == 249 && State->IsRooted())
        return;
    if (Skill->Number == 248 || Skill->Number == 249)
        StopAutoAttack();
    // No payment or cooldown yet. The server revalidates on successful release.
    if (CelestRogue::IsClass(State->Character.ClassKey) && CelestRogueExecution::HasTimedContacts(Skill->Number))
    {
        StartRogueTimedStrike(*Skill, Rank, Target);
        return;
    }
    CancelHealingAura();
    CastingSkill = Skill->Number;
    CastAction.AttackRank = Rank;
    CastAction.Target = Target;
    if (Skill->Number == CelestIceLanceV2::Skill)
    {
        CastAction.IceLanceGround = CelestIceLanceV2::ResolveGround(*GetWorld(), *Target, *this);
        CastAction.IceLanceVisual = ACelestIceLanceV2Visual::StartCast(
            *GetWorld(), CastAction.IceLanceGround, *this, Rank.CastSeconds);
    }
    if (!bLuminos)
        bWantsToRun = false;
    const bool bCrossStrike = Skill->Number == 248;
    const bool bPackAttack = Skill->Number == 249;
    const double PackApproach = CelestAdventurerExecution::Seconds(.85);
    const double CrossInterval = CelestAdventurerExecution::Seconds(.24);
    const bool bButcherDirectStrike = Rank.bPhysicalDirect &&
        CelestButcher::UsesDirectStrikePresentation(Skill->Number) && CelestButcher::IsClass(State->Character.ClassKey);
    const bool bSkullsplitterJump = bButcherDirectStrike && Skill->Number == CelestButcher::SkullsplitterSkill;
    const bool bChargedStrike = bButcherDirectStrike && Skill->Number == CelestButcher::ChargedStrikeSkill;
    const double FirstContact = (bChargedStrike ? CelestButcher::ChargedStrikeContact :
        bSkullsplitterJump ? CelestButcher::GroundSlamReleaseSeconds : Rank.CastSeconds) +
        (bCrossStrike ? CelestAdventurerExecution::Seconds(FMath::Max(0., .55 - Rank.CastSeconds)) : 0.);
    BeginSkillAction(FirstContact + (bCrossStrike ? CrossInterval : bPackAttack ? PackApproach : 0.));
    if (Rank.bPhysicalDirect || Rank.bPhysicalProjectile)
        MulticastArrowFacing(Target->GetActorLocation());
    else if (Skill->Number == CelestDruidVisual::WindSlasher)
        MulticastWindSlasherWindup(Target->GetActorLocation(), float(Rank.CastSeconds));
    else if (Target && (Skill->Number == 57 || Skill->Number == 69))
        MulticastHerbalistWindup(Target->GetActorLocation(), float(Rank.CastSeconds), Skill->Number == 69);
    else if (Target)
        MulticastSkillWindup(Target->GetActorLocation(), float(Rank.CastSeconds), Skill->Number == CelestHealerIce::WaterSphereSkill);
    else if (bFreeLuminos)
        MulticastSkillWindup(GetActorLocation() + GetActorForwardVector() * 100., float(Rank.CastSeconds), false);
    if (Skill->Number == 215 && Rank.CastSeconds > 0.)
        DruidGathering = ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::HolyCrossGather,
            GetActorLocation(), Rank.CastSeconds, this);
    if (bButcherDirectStrike)
        MulticastButcherShockwaveStart(Skill->Number, float(FirstContact));
    if (bPackAttack)
    {
        auto Advance = [this, PackApproach]()
        {
            auto* Target = CastAction.Target.Get();
            const auto* State = GetPlayerState<ACelestPlayerState>();
            FVector Surface;
            if (CastingSkill != 249 || !State || State->bDead || State->IsRooted() ||
                GetCharacterMovement()->IsFalling() || GetVelocity().SizeSquared2D() > 25 ||
                !ValidateSkillTarget(Target, CastAction.AttackRank.RangeCentimeters) ||
                !CelestCombatRange::FacingSurface(Target, GetActorLocation(), Surface))
            {
                CancelSkillCast();
                return;
            }

            const FVector From = GetActorLocation();
            const FVector Direction = (Surface - From).GetSafeNormal2D();
            const double StopDistance = GetCapsuleComponent()->GetScaledCapsuleRadius() + 25.;
            double Travel = FMath::Clamp(FVector::Dist2D(From, Surface) - StopDistance, 0., 336.6);
            if (Travel > 1. && !ShieldPathSafe(From + Direction * Travel))
            {
                // Keep the attack and use only the reachable part of its approach.
                double Clear = 0.;
                double Blocked = Travel;
                while (Blocked - Clear > 1.)
                {
                    const double Probe = (Clear + Blocked) * .5;
                    if (ShieldPathSafe(From + Direction * Probe))
                        Clear = Probe;
                    else
                        Blocked = Probe;
                }
                Travel = Clear;
            }
            if (!Direction.IsNearlyZero())
                SetActorRotation(Direction.Rotation());
            if (Travel > 1.)
                StartDashMotion(From + Direction * Travel, PackApproach);
            else
                GetWorldTimerManager().SetTimer(CastAction.Timer, this, &ACelestCharacter::CompleteSkillCast, PackApproach, false);
        };
        if (FirstContact <= 0.)
            Advance();
        else
            GetWorldTimerManager().SetTimer(CastAction.Timer, FTimerDelegate::CreateWeakLambda(this, Advance), FirstContact, false);
    }
    else if (FirstContact <= 0.)
        CompleteSkillCast();
    else
        GetWorldTimerManager().SetTimer(CastAction.Timer, this, &ACelestCharacter::CompleteSkillCast, FirstContact, false);
}
void ACelestCharacter::MulticastSkillWindup_Implementation(FVector Aim, float CastSeconds, bool bWaterSphere)
{
    FRotator Facing = (Aim - GetActorLocation()).Rotation();
    Facing.Pitch = 0;
    Facing.Roll = 0;
    SetActorRotation(Facing);
    if (bWaterSphere)
    {
        if (auto* Current = WaterSphereGathering.Get())
            Current->Destroy();
        WaterSphereGathering = ACelestWaterSphereVisual::Gather(*this, CastSeconds);
    }
    // BeginSkillAction already started the selected Rogue gesture. The generic
    // orb windup must not replace it for magical/status-based dagger skills.
    const auto* State = GetPlayerState<ACelestPlayerState>();
    // The multicast can arrive before the replicated CastingSkill update.
    if (State && CelestRogue::IsClass(State->Character.ClassKey) &&
        (CelestRogue::SkillClip(CastingSkill) || IsSkillMontagePlaying()))
        return;
    // Reuse the approved orb gesture without editing its asset. Frame 39 releases.
    if (auto *Animation = LoadObject<UAnimSequence>(
            nullptr, TEXT("/Game/Combat/Animations/Prototypes/A_OrbPalmDrive_Draft.A_OrbPalmDrive_Draft")))
        AttackMontage = PlayCombatMontage(Animation, .01f, .06f, .65f / FMath::Max(.01f, CastSeconds));
}

void ACelestCharacter::MulticastWindSlasherWindup_Implementation(FVector Aim, float CastSeconds)
{
    MulticastSkillWindup_Implementation(Aim, CastSeconds, false);
    if (auto* Previous = WindSlasherGathering.Get())
        Previous->StopCast();
    WindSlasherGathering = ACelestDruidSkillVisual::WindCast(*this, CastSeconds, Aim - GetActorLocation());
}

void ACelestCharacter::MulticastHerbalistWindup_Implementation(FVector Aim, float CastSeconds, bool bBall)
{
    SetActorRotation((Aim - GetActorLocation()).GetSafeNormal2D().Rotation());
    if (auto* Animation = LoadObject<UAnimSequence>(nullptr,
            TEXT("/Game/Combat/Animations/A_UnarmedMagicThrowLeft.A_UnarmedMagicThrowLeft")))
        AttackMontage = PlayCombatMontage(Animation, .01f, .06f, .50f / FMath::Max(.01f, CastSeconds));
    if (auto* Current = HerbalistGathering.Get())
        Current->Destroy();
    HerbalistGathering = ACelestHerbalistVisual::Show(*GetWorld(),
        bBall ? EHerbalistLook::BallCast : EHerbalistLook::TargetedCast, GetActorLocation(), CastSeconds, this,
        FVector::ZeroVector, false);
}

void ACelestCharacter::CancelSkillCast()
{
    if (bBatchEnergyActive)
    {
        auto *State = GetPlayerState<ACelestPlayerState>();
        if (State && State->Health.Current > 0 && !State->bDead)
            return;
        bBatchEnergyActive = false;
    }
    if (CastingSkill == 249 && bDashActive)
        CancelDash(false);
    if (CastingSkill == 230)
    {
        ResetBreakthrough();
        if (bDashActive)
            CancelDash(false);
    }
    ResetAreaHitSequence();
    if (CastingSkill == 113)
        ResetDeadlyDance();
    if (CastingSkill == 53)
        ResetBoundShot();
    if (CastingSkill == 90)
    {
        bShadowChargeAuthorized = false;
        ShadowChargeLifeId = 0;
        if (bDashActive)
            CancelDash(false);
    }
    if (Shield.bActive && (CastingSkill == 19 || CastingSkill == 55))
        MulticastShieldSkill(FVector::ZeroVector, 24, 0);
    ResetShieldSkill();
    if (!CastingSkill)
    {
        FinishSkillAction(false);
        return;
    }
    if (CelestArrow::IsSkill(CastingSkill))
        MulticastArrowCharge(0, false);
    if (HasAuthority() && CastingSkill == 133)
        MulticastTamingVisual(nullptr, FVector::ZeroVector, 0.f, uint8(ECelestTamingVisualPhase::Cancel));
    FinishSkillAction(false);
    AutoAttack.SkillUntil = GetWorld()->GetTimeSeconds() + CelestMagic::SkillRecoverySeconds;
    MulticastCancelMagicWindup();
}
void ACelestCharacter::CompleteSkillCast()
{
    if (CastAction.TimedStrike.bActive) return; // Only the scheduled contact may release these strikes.
    if (CastingSkill == 150)
    {
        CompleteCompanionBuff();
        return;
    }
    if (CastingSkill == 250) return;
    if (CastingSkill == 133)
    {
        CompleteTamingCast();
        return;
    }
    if (CastingSkill == 136 || CastingSkill == 137)
    {
        CompleteCompanionCast();
        return;
    }
    // These casts have their own rank data. Never dispatch them using a previous attack.
    if (CastAction.Kind == ECelestCastKind::Healing)
    {
        CompleteHealingCast();
        return;
    }
    if (CastAction.Kind == ECelestCastKind::Buff)
    {
        CompleteMovementBuffCast();
        return;
    }
    if (Shield.ComboNext > 0)
        return; // Only the scheduled contacts continue a paid breaker.
    if (CastingSkill == 185 || CastingSkill == 186)
    {
        CompleteSoulCast();
        return;
    }
    if (!CastAction.AttackRank.AreaExecutionJson.IsEmpty() && CastingSkill)
    {
        CompleteBatchArea();
        return;
    }
    if (CastingSkill == 113 || CastingSkill == 230)
        return;
    if (CastingSkill && CastAction.AttackRank.AreaRadiusCentimeters > 0)
    {
        CompletePhysicalArea();
        return;
    }
    if (CastingSkill == 53)
        return; // Only the authorized shot/roll sequence releases these arrows.
    if (CastingSkill == 90 && (!bShadowChargeAuthorized || bDashActive))
        return;
    if (auto *S = GetPlayerState<ACelestPlayerState>())
        if (CelestArrow::CanUseSkill(S->Character.ClassKey, CastingSkill))
        {
            CompleteArrowSkillCast();
            return;
        }
    const int32 Number = CastingSkill;
    const auto Rank = CastAction.AttackRank;
    const bool bIceLance = Number == CelestIceLanceV2::Skill;
    auto *Target = CastAction.Target.Get();
    auto *State = GetPlayerState<ACelestPlayerState>();
    const auto *Skill =
        State ? State->Skills.FindByPredicate([=](const auto &S) { return S.Number == Number; }) : nullptr;
    const bool bLuminos = Number == ACelestMagicProjectile::LuminosSkill;
    const bool bFreeLuminos = bLuminos && !Target && State && !State->ForcedAttackTarget() &&
        !CelestDevMap::IsInTown(this);
    if (!Number || !State || !State->bCharacterLoaded || State->Health.Current <= 0 || !Skill ||
        Skill->LearnedLevel < 1 || !State->CanUseSkill(*Skill) ||
        (!bIceLance && !bFreeLuminos && !ValidateSkillTarget(Target, Number == 249 ? 130. : Rank.RangeCentimeters)) ||
        (!bLuminos && GetVelocity().SizeSquared2D() > 25) || GetCharacterMovement()->IsFalling())
    {
        CancelSkillCast();
        return;
    }
    if (Rank.bRequiresStealth && !State->IsStealthed() &&
        !(Number == 90 && bShadowChargeAuthorized && ShadowChargeLifeId == State->CombatLifeId))
    {
        CancelSkillCast();
        return;
    }
    if (!State->Mana.bReady || State->Mana.Current + 1e-9 < Rank.Mana)
    {
        if (auto *PC = Cast<ACelestPlayerController>(GetController()))
            PC->ClientInventoryNotice(TEXT("Zauber abgebrochen: nicht genug Mana."));
        CancelSkillCast();
        return;
    }
    if (Rank.bStatusOnly)
    {
        CompleteStatusAttack(Rank, Target, Number);
        return;
    }
    CelestCombat::FDamageParts Raw;
    if (Rank.BurstWindowSeconds > 0 && !State->CanUseKunai(Rank, GetWorld()->GetTimeSeconds()))
    {
        CancelSkillCast();
        return;
    }
    const double TargetHealthFraction = IsValid(Target) ? Target->Health / Target->MaxHealth : 0.;
    const bool LowKunai = Rank.BurstWindowSeconds > 0 && TargetHealthFraction < Rank.BurstThreshold;
    const bool Physical = Rank.bPhysicalDirect || Rank.bPhysicalProjectile;
    const bool bIceVines = Number == 30; // The vines themselves make the magical contact at the target.
    const double Attack = State->CombatStat(Physical ? TEXT("physicalAttack") : TEXT("magicalAttack"));
    // Kreuzhieb's two approved rank curves grow equally. Their difference stays 81.
    const double FirstBase = Number == 248 ? (Rank.BaseDamage - 81.) / 2. : Rank.BaseDamage;
    double DamageMultiplier;
    if (!State->CanPayAttackSkill(Rank.Mana) ||
        !CelestSkillDamage::Channel(State, Number, FirstBase, Attack, Physical, Raw, DamageMultiplier,
                                   LowKunai ? Rank.BurstMultiplier : 1.))
    {
        CancelSkillCast();
        return;
    }
    auto Debuffs = Rank.Debuffs;
    const bool bThornedIceVines = bIceVines && State->Skills.ContainsByPredicate([](const FCelestSkillSummary& Skill)
    {
        return Skill.Number == 261 && Skill.bLearnedLevelKnown && Skill.LearnedLevel > 0;
    });
    for (auto &Effect : Debuffs)
    {
        if (Effect.Kind == TEXT("dot"))
            Effect.Value *= DamageMultiplier;
        else if (Effect.Kind == TEXT("root"))
            Effect.bThornedIceVines = bThornedIceVines;
    }
    const double Damage = Raw.Total();
    if (!FMath::IsFinite(Damage) || Damage <= 0)
    {
        CancelSkillCast();
        return;
    }
    const bool bIceLanceHit = bIceLance && ValidateSkillTarget(Target, Rank.RangeCentimeters) &&
        CelestIceLanceV2::OverlapsEruption(CastAction.IceLanceGround, *Target);
    FVector Aim = bIceLance ? CastAction.IceLanceGround : bFreeLuminos ?
        GetActorLocation() + GetActorForwardVector() * 300. : Target->GetActorLocation();
    FVector Origin = Number == CelestDruidVisual::WindSlasher
        ? ACelestDruidSkillVisual::WindReleaseOrigin(*this, Aim - GetActorLocation())
        : GetMesh()->DoesSocketExist(TEXT("hand_r")) ? GetMesh()->GetSocketLocation(TEXT("hand_r"))
                                                    : GetActorLocation() + FVector(0, 0, 30);
    if (Number == 57 || Number == 69)
        Origin = CelestHerbalist::Hand(*this) + (Aim - GetActorLocation()).GetSafeNormal2D() * (Number == 69 ? 14. : 3.);
    if (Number == CelestDruidVisual::WindShackles)
    {
        const FVector AimOffset = Aim - GetActorLocation();
        const FVector Start = ACelestDruidPresentation::Ground(*this) +
            AimOffset.GetSafeNormal2D() * FMath::Min(100., AimOffset.Size2D() * .55);
        Origin = Start + FVector(0., 0., 26.);
    }
    if (bLuminos)
        Origin = GetActorLocation() + FVector(0., 0., 32.);
    if (Number == 215)
    {
        const FVector Offset = Aim - GetActorLocation();
        Origin = GetActorLocation() + Offset.GetSafeNormal2D() * FMath::Min(78., Offset.Size2D() * .35) +
                 FVector(0., 0., 8.);
    }
    if (!bIceLance && Target)
        CelestCombatRange::FacingSurface(Target, Origin, Aim);
    FActorSpawnParameters Params;
    Params.Owner = this;
    Params.Instigator = this;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const bool bMagicProjectile = !Physical && !bIceVines && !bIceLance;
    auto *Projectile = bMagicProjectile
        ? GetWorld()->SpawnActor<ACelestSkillProjectile>(Origin, (Aim - Origin).Rotation(), Params) : nullptr;
    auto *Arrow = Rank.bPhysicalProjectile ? SpawnArrow(Target, Damage) : nullptr;
    if ((bMagicProjectile && !Projectile) || (Rank.bPhysicalProjectile && !Arrow))
    {
        CancelSkillCast();
        return;
    }
    if (!State->PayAttackSkill(Rank.Mana))
    {
        if (Projectile)
            Projectile->Destroy();
        if (Arrow)
            Arrow->Destroy();
        CancelSkillCast();
        return;
    }
    if (auto* Visual = CastAction.IceLanceVisual.Get())
        Visual->Erupt();
    if (Target && Rank.ActivationThreat > 0 && (!bIceLance || bIceLanceHit))
        Target->AddThreat(GetController(), Rank.ActivationThreat, false);
    const uint64 PassiveId = State->BeginTargetPassiveAction(Number);
    const double Now = GetWorld()->GetTimeSeconds();
    if (Rank.BurstWindowSeconds > 0)
        State->CommitKunai(Rank, TargetHealthFraction, Now);
    else
    {
        State->RecordSkillCooldown(Number, State->EffectiveSkillCooldown(Rank.CooldownSeconds, Number), Now);
        State->StatsChanged.Broadcast();
        State->ForceNetUpdate();
    }
    // The shield combo and cross strike keep the same action through their final contact.
    const bool bMoreContacts=Physical && ((Number==19 && Shield.bActive) || Number==248);
    if (!bMoreContacts) FinishSkillAction();
    if (Rank.bPhysicalDirect && CelestButcher::UsesDirectStrikePresentation(Number) &&
        CelestButcher::IsClass(State->Character.ClassKey))
        MulticastButcherShockwaveRelease();
    if (Arrow)
    {
        Arrow->SourceSkillNumber = Number;
        Arrow->HitEffects = Rank.HitEffects;
        Arrow->DebuffEffects = Debuffs;
        Arrow->PassiveSource = State;
        Arrow->PassiveActionId = PassiveId;
        State->TriggerOwnAttackPassives();
        return;
    }
    if (bIceLance && !bIceLanceHit)
    {
        State->TriggerOwnAttackPassives();
        return;
    }
    if (Physical || bIceVines || bIceLance)
    {
        auto Event = CelestCombat::HitEvent(Raw, State->Progress.Level);
        Event.SkillNumber = Number;
        Event.Debuffs = Debuffs;
        Event.HitEffects = Rank.HitEffects;
        if (bIceVines || bIceLance)
            Event.HitEffects.CreatureBonusBase *= DamageMultiplier;
        else
            Event.HitEffects.ArmorIgnoreFraction = LowKunai ? Rank.BurstArmorIgnore : 0;
        Event.PassiveSource = State;
        Event.PassiveActionId = PassiveId;
        if (Number == 19 && Shield.bActive)
        {
            Shield.ComboHit = Event;
            Shield.ComboNext = 1;
            Shield.ComboLife = State->CombatLifeId;
            CastingSkill = Number;
            CastAction.Kind = ECelestCastKind::Attack;
            CastAction.AttackRank = Rank;
            CastAction.Target = Target;
            ReleaseShieldComboHit();
            State->TriggerOwnAttackPassives();
            return;
        }
        if (Number == 55 && Shield.bActive)
            MulticastShieldSkill(Target->GetActorLocation(), 23, 0);
        if (Number == 248)
        {
            CastingSkill = Number;
            CastAction.Kind = ECelestCastKind::Attack;
            CastAction.AttackRank = Rank;
            CastAction.Target = Target;
            const uint64 Life = State->CombatLifeId;
            GetWorldTimerManager().SetTimer(CastAction.Timer, FTimerDelegate::CreateWeakLambda(this, [this, Life, PassiveId]()
            {
                auto* State = GetPlayerState<ACelestPlayerState>();
                auto* Target = CastAction.Target.Get();
                const auto* Skill = State ? State->Skills.FindByPredicate([](const auto& V) { return V.Number == 248; }) : nullptr;
                if (CastingSkill != 248 || !State || State->bDead || State->Health.Current <= 0 || State->CombatLifeId != Life ||
                    !Skill || Skill->LearnedLevel < 1 || !State->CanUseSkill(*Skill) ||
                    !ValidateSkillTarget(Target, CastAction.AttackRank.RangeCentimeters) ||
                    GetVelocity().SizeSquared2D() > 25 || GetCharacterMovement()->IsFalling())
                {
                    CancelSkillCast();
                    return;
                }

                auto SecondRank = CastAction.AttackRank;
                SecondRank.BaseDamage = (SecondRank.BaseDamage + 81.) / 2.;
                FinishSkillAction();
                CelestCombat::FDamageParts Second;
                if (!CelestSkillDamage::Physical(State, SecondRank, 248, Second))
                    return;
                auto Hit = CelestCombat::HitEvent(Second, State->Progress.Level);
                Hit.SkillNumber = 248;
                Hit.PassiveSource = State;
                Hit.PassiveActionId = PassiveId;
                Target->TakeDamage(float(Second.Total()), Hit, GetController(), this);
                UE_LOG(LogTemp, Display, TEXT("[CelestSkill] Kreuzhieb second contact damage=%.3f"), Second.Total());
            }), CelestAdventurerExecution::Seconds(.24), false);
        }
        const FVector TargetCenter = Target->GetComponentsBoundingBox().GetCenter();
        const float AppliedDamage = Target->TakeDamage(float(Damage), Event, GetController(), this);
        if (Number == CelestButcher::ChargedStrikeSkill && AppliedDamage > 0.f && CelestButcher::IsClass(State->Character.ClassKey))
            MulticastMeleeContactCut(TargetCenter, false, true);
        State->TriggerOwnAttackPassives();
        UE_LOG(LogTemp, Display, TEXT("[CelestSkill] %s nr=%d damage=%.3f mana=%.3f range=%.0fcm"),
               Physical ? TEXT("direct physical") : TEXT("direct magic"), Number,
               Damage, Rank.Mana, Rank.RangeCentimeters);
        return;
    }
    const uint8 Style = CelestMagic::SkillCometStyle(Number, State->Character.ClassKey);
    Projectile->HitEffects = Rank.HitEffects;
    Projectile->HitEffects.CreatureBonusBase *= DamageMultiplier;
    Projectile->SourceSkillNumber = Number;
    Projectile->DebuffEffects = Debuffs;
    Projectile->PassiveSource = State;
    Projectile->PassiveActionId = PassiveId;
    if (bLuminos)
        Projectile->LaunchLuminos(bFreeLuminos ? GetActorForwardVector() : Aim - Origin, Target, Damage);
    else if (Number == 215)
        Projectile->LaunchHolyCross(Aim, Damage);
    else
        Projectile->LaunchHoming(Aim, Target, Damage, CelestMagic::AttackRange, 0, FVector::ZeroVector, Style);
    if (Number == CelestDruidVisual::WindShackles)
        ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::ShacklesGust, Origin,
            Projectile->GetLifeSpan(), Projectile);
    State->TriggerOwnAttackPassives();
    if (auto *Training = Cast<ACelestTrainingTarget>(Target))
        Training->OnProjectileLaunchedFrom(GetActorLocation());
    UE_LOG(LogTemp, Display, TEXT("[CelestSkill] released nr=%d damage=%.3f mana=%.3f cooldown=%.3f cast=%.3f"), Number,
           Damage, Rank.Mana, Rank.CooldownSeconds, Rank.CastSeconds);
}

void ACelestCharacter::FinishSkillAction(bool bCompleted)
{
    if (auto* Visual = DruidGathering.Get())
        Visual->Destroy();
    DruidGathering.Reset();
    if (!bCompleted)
        if (auto* Visual = CastAction.IceLanceVisual.Get())
            Visual->Destroy();
    auto* Target=CastAction.FollowUpTarget.Get();
    auto* State=GetPlayerState<ACelestPlayerState>();
    if (bCompleted && CastAction.Kind==ECelestCastKind::Attack && IsValid(Target) && Target->IsAlive() &&
        State && State->bCharacterLoaded && !State->bDead && State->Health.Current>0 &&
        !CelestDevMap::IsInTown(this) && !CelestDevMap::IsInTown(Target))
    {
        const double Now=GetWorld()->GetTimeSeconds();
        AutoAttack.bEnabled=true;
        AutoAttackTarget=Target;
        AutoAttack.SkillUntil=FMath::Max(AutoAttack.SkillUntil,Now+CelestMagic::SkillRecoverySeconds);
        if (CastingSkill==70 && State->KunaiUses<State->KunaiAllowedUses)
            AutoAttack.SkillUntil=FMath::Max(AutoAttack.SkillUntil,State->KunaiWindowUntil+1e-6);
    }
    GetWorldTimerManager().ClearTimer(CastAction.Timer);
    CastingSkill = 0;
    CastAction = FCelestCastContext{};
}
