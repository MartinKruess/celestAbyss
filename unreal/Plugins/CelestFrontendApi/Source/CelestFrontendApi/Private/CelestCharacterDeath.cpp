#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestArrowSkillVisual.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "TimerManager.h"

void ACelestCharacter::ApplyDeathState()
{
    const auto* PS=GetPlayerState<ACelestPlayerState>();if(!PS||!PS->bCharacterLoaded||PS->bDead==bDeathApplied)return;
    bDeathApplied=PS->bDead;
    if(bDeathApplied)
    {
        if(HasAuthority())
        {
            ExplosiveShotsRemaining=0;ExplosiveShotDamage=0;ExplosiveShotDelay=0;
            PendingHeals.Reset();GetWorldTimerManager().ClearTimer(HealingTimer);
            CancelDash();StopAutoAttack();bWantsToRun=false;GetWorldTimerManager().ClearTimer(ArrowWaveTimer);PendingArrowWaves.Reset();ArrowWaveTarget.Reset();
            if(ArrowChargeVisual)ArrowChargeVisual->Destroy();ArrowChargeVisual=nullptr;
        }
        GetCharacterMovement()->StopMovementImmediately();GetCharacterMovement()->DisableMovement();
        SavedDeathAnimClass=GetMesh()->GetAnimClass();
        bSavedDeathPostProcessDisabled=GetMesh()->GetDisablePostProcessBlueprint();
        GetMesh()->SetDisablePostProcessBlueprint(true);
        if(auto* Instance=GetMesh()->GetAnimInstance())Instance->StopAllMontages(.05f);
        if(auto* Death=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Combat/Animations/Wizard/A_Herby_DieAnim.A_Herby_DieAnim"),nullptr,LOAD_NoWarn))
        {
            GetMesh()->PlayAnimation(Death,false);GetMesh()->SetPlayRate(Death->GetPlayLength()/1.4f);
            if(PS->DeathScreenAt==0){GetMesh()->SetPosition(Death->GetPlayLength()-.001f,false);GetMesh()->SetPlayRate(0);}
        }
    }
    else
    {
        GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
        if(SavedDeathAnimClass)GetMesh()->SetAnimInstanceClass(SavedDeathAnimClass);
        GetMesh()->SetDisablePostProcessBlueprint(bSavedDeathPostProcessDisabled);
        SavedDeathAnimClass=nullptr;
    }
}
