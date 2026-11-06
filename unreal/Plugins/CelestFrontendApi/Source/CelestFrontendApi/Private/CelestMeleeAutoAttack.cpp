#include "CelestMeleeAutoAttack.h"
#include "CelestCharacter.h"
#include "CelestCombatRange.h"
#include "CelestCombatHit.h"
#include "CelestCreature.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"

void ACelestCharacter::CancelMeleeAutoAttack()
{
    GetWorldTimerManager().ClearTimer(MeleeHitTimer);
    MeleeHitTarget.Reset();
    PendingMeleeHand = INDEX_NONE;
}
bool ACelestCharacter::TryMeleeAutoAttack(ACelestCreature *Target, bool bSilent)
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    if (!CanStartAutoAttack() || !CelestMeleeAuto::IsClass(S->Character.ClassKey))
        return false;
    if (!ValidateSkillTarget(Target, CelestMeleeAuto::Range))
    {
        if (!bSilent)
            if (auto *PC = Cast<APlayerController>(GetController()))
                if (auto *Viewer = Cast<ACelestPlayerController>(PC))
                    Viewer->ClientInventoryNotice(
                        TEXT("Nahkampf: lebendes Ziel, freie Sicht und hoechstens zwei Meter Abstand erforderlich."));
        return false;
    }
    if (CelestMeleeAuto::Damage(S->CombatStat(TEXT("physicalAttack")), false) <= 0)
        return false;
    const double RawSpeed = S->Stats.Get(TEXT("attackSpeed"));
    MeleeCycleSeconds = CelestMeleeAuto::Cycle(RawSpeed, S->DebuffAttackMultiplier());
    if (!FMath::IsFinite(MeleeCycleSeconds) || MeleeCycleSeconds <= 0)
        return false;
    CancelHealingAura();
    AutoAttack.Started(GetWorld()->GetTimeSeconds(), MeleeCycleSeconds);
    MeleeHitTarget = Target;
    PendingMeleeHand = 0;
    bWantsToRun = false;
    const float Delay = float(MeleeCycleSeconds * CelestMeleeAuto::FirstContactFraction);
    MulticastMeleeWindup(Target->GetActorLocation(), false, Delay, float(MeleeCycleSeconds));
    GetWorldTimerManager().SetTimer(MeleeHitTimer, this, &ACelestCharacter::ReleaseMeleeAutoAttack, Delay, false);
    return true;
}
void ACelestCharacter::ReleaseMeleeAutoAttack()
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    auto *Target = MeleeHitTarget.Get();
    const int32 Hand = PendingMeleeHand;
    GetWorldTimerManager().ClearTimer(MeleeHitTimer);
    if (!HasAuthority() || Hand == INDEX_NONE || !S || !S->bCharacterLoaded || S->bDead || S->Health.Current <= 0 ||
        !CelestMeleeAuto::IsClass(S->Character.ClassKey) || S->IsStunned() || S->DebuffAttackMultiplier() <= 0 ||
        CastingSkill || GetWorldTimerManager().IsTimerActive(ArrowWaveTimer) ||
        GetWorld()->GetTimeSeconds() < AutoAttack.SkillUntil || GetCharacterMovement()->IsFalling() ||
        GetVelocity().SizeSquared2D() > 25 || !ValidateSkillTarget(Target, CelestMeleeAuto::Range) ||
        (AutoAttack.bEnabled && AutoAttackTarget.Get() != Target) ||
        (Hand == 1 && !CelestMeleeAuto::IsDual(S->Character.ClassKey)))
    {
        CancelMeleeAutoAttack();
        return;
    }
    const double Damage = CelestMeleeAuto::Damage(S->CombatStat(TEXT("physicalAttack")), Hand == 1);
    if (!FMath::IsFinite(Damage) || Damage <= 0)
    {
        CancelMeleeAutoAttack();
        return;
    }
    // Each hand is an independent direct physical attack, with its own hit/block/crit roll.
    auto Event = CelestCombat::HitEvent({Damage, 0}, S->Progress.Level);
    if (Hand == 0)
        MeleePassiveActionId = S->BeginTargetPassiveAction(0);
    Event.PassiveSource = S;
    Event.PassiveActionId = MeleePassiveActionId;
    Target->TakeDamage(float(Damage), Event, GetController(), this);
    if (Hand == 0)
    {
        S->TriggerOwnAttackPassives();
        S->TriggerBasicAttackResourceGains();
    }
    UE_LOG(LogTemp, Display, TEXT("[CelestMeleeAuto] hand=%d raw=%.3f cycle=%.3f"), Hand, Damage, MeleeCycleSeconds);
    // TakeDamage can synchronously end combat, kill the target or remove the source.
    if (Hand == 0 && PendingMeleeHand == 0 && IsValid(Target) && !Target->bDead && S->bCharacterLoaded && !S->bDead &&
        CelestMeleeAuto::IsDual(S->Character.ClassKey))
    {
        PendingMeleeHand = 1;
        const float Delay = float(MeleeCycleSeconds * CelestMeleeAuto::OffHandSpacingFraction);
        MulticastMeleeWindup(Target->GetActorLocation(), true, Delay, float(MeleeCycleSeconds));
        GetWorldTimerManager().SetTimer(MeleeHitTimer, this, &ACelestCharacter::ReleaseMeleeAutoAttack, Delay, false);
    }
    else
        CancelMeleeAutoAttack();
}
void ACelestCharacter::MulticastMeleeWindup_Implementation(FVector Aim, bool bOffHand, float HitDelay,
                                                           float CycleSeconds)
{
    FRotator Facing = (Aim - GetActorLocation()).Rotation();
    Facing.Pitch = 0;
    Facing.Roll = 0;
    SetActorRotation(Facing);
    if (GetNetMode() == NM_DedicatedServer)
        return;
    const auto *State = GetPlayerState<ACelestPlayerState>();
    if (State && State->Character.ClassKey.Equals(TEXT("knight"), ESearchCase::IgnoreCase) && !bOffHand)
    {
        if (auto *Instance = GetMesh()->GetAnimInstance())
        {
            // Keep the full three-strike source across three authoritative attack cycles.
            if (AttackMontage && Instance->Montage_IsPlaying(AttackMontage))
                return;
            if (auto *Clip =
                    LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Weapon_Shield_Animations/Animations/Downloads/"
                                                            "A_OneHand_ClubCombo_Quinn.A_OneHand_ClubCombo_Quinn")))
            {
                const float Rate = Clip->GetPlayLength() / FMath::Max(.03f, 3.f * CycleSeconds - .02f);
                AttackMontage =
                    Instance->PlaySlotAnimationAsDynamicMontage(Clip, TEXT("DefaultSlot"), .04f, .04f, Rate);
                if (AttackMontage)
                    return;
            }
        }
    }
    MeleeAutoAttackSwing(bOffHand, HitDelay, CycleSeconds);
}
