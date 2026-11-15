#include "CelestCharacter.h"
#include "CelestPlayerState.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"

namespace
{
UAnimSequence* SittingClip(const TCHAR* Phase)
{
    const FString Path = FString::Printf(
        TEXT("/Game/SimpleGreatSwordAnim/Animations/Sit/AS_GS_Sit_%s.AS_GS_Sit_%s"), Phase, Phase);
    return LoadObject<UAnimSequence>(nullptr, *Path);
}

const FName SittingSlot(TEXT("DefaultSlot"));
}

void ACelestCharacter::ServerToggleSitting_Implementation()
{
    const auto* State = GetPlayerState<ACelestPlayerState>();
    if (!HasAuthority() || !State || !State->bCharacterLoaded || State->bDead || State->Health.Current <= 0)
        return;
    if (!bSitting && (CastingSkill || bDashActive || AutoAttack.bEnabled ||
                      GetWorldTimerManager().IsTimerActive(ArrowWaveTimer) ||
                      !GetCharacterMovement()->IsMovingOnGround() || GetVelocity().SizeSquared2D() > 25.))
        return;
    SetSitting(!bSitting);
}

void ACelestCharacter::SetSitting(bool bNewSitting)
{
    if (bSitting == bNewSitting)
        return;
    bSitting = bNewSitting;
    OnRep_Sitting();
    ForceNetUpdate();
}

void ACelestCharacter::OnRep_Sitting()
{
    if (GetNetMode() == NM_DedicatedServer)
        return;
    auto* Instance = GetMesh()->GetAnimInstance();
    if (!Instance)
        return;

    auto* Previous = SittingMontage.Get();
    const bool bWasPlaying = Previous && Instance->Montage_IsPlaying(Previous);
    SittingMontage.Reset();

    if (bSitting)
    {
        if (auto* Clip = SittingClip(TEXT("Start")))
        {
            auto* Montage = Instance->PlaySlotAnimationAsDynamicMontage(Clip, SittingSlot, .15f, .10f);
            if (Montage)
            {
                SittingMontage = Montage;
                FOnMontageEnded Ended;
                Ended.BindWeakLambda(this, [this](UAnimMontage* Finished, bool bInterrupted)
                {
                    if (!bInterrupted && bSitting && SittingMontage.Get() == Finished)
                        PlaySittingLoop();
                });
                Instance->Montage_SetEndDelegate(Ended, Montage);
            }
        }
        return;
    }
    if (!bWasPlaying)
        return;
    Instance->Montage_Stop(.10f, Previous);
    const auto* State = GetPlayerState<ACelestPlayerState>();
    if (!State || State->bDead || State->Health.Current <= 0 || CastingSkill || bDashActive ||
        GetVelocity().SizeSquared2D() > 25. || !GetCharacterMovement()->IsMovingOnGround())
        return;
    if (auto* Clip = SittingClip(TEXT("End")))
        SittingMontage = Instance->PlaySlotAnimationAsDynamicMontage(Clip, SittingSlot, .12f, .15f);
}

void ACelestCharacter::PlaySittingLoop()
{
    auto* Instance = GetMesh()->GetAnimInstance();
    if (auto* Clip = SittingClip(TEXT("Loop")); Instance && Clip)
        SittingMontage = Instance->PlaySlotAnimationAsDynamicMontage(
            Clip, SittingSlot, .10f, .10f, 1.f, MAX_int32);
}
