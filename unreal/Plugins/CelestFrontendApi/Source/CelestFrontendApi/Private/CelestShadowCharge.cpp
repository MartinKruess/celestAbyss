#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestCombatRange.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
void ACelestCharacter::StartShadowCharge(const FCelestSkillSummary& Skill,const FCelestProjectileRank& Rank,ACelestCreature* Target)
{
 auto* S=GetPlayerState<ACelestPlayerState>();if(!HasAuthority()||!S||!S->IsStealthed()||S->IsRooted()||!ValidateSkillTarget(Target,Rank.RangeCentimeters))return;
 CancelHealingAura();CancelMeleeAutoAttack();CastingSkill=Skill.Number;CastAction.AttackRank=Rank;CastAction.Target=Target;bShadowChargeAuthorized=false;ShadowChargeLifeId=0;bWantsToRun=false;BeginSkillAction(Rank.CastSeconds+Rank.ShadowChargeMaxSeconds);MulticastArrowFacing(Target->GetActorLocation());
 if(Rank.CastSeconds<=0)BeginShadowCharge();else GetWorldTimerManager().SetTimer(CastAction.Timer,this,&ACelestCharacter::BeginShadowCharge,Rank.CastSeconds,false);
}
void ACelestCharacter::BeginShadowCharge()
{
 auto* S=GetPlayerState<ACelestPlayerState>();auto* Target=CastAction.Target.Get();
 if(CastingSkill!=90||!S||!S->bCharacterLoaded||S->bDead||!S->IsStealthed()||S->IsRooted()||GetCharacterMovement()->IsFalling()||!ValidateSkillTarget(Target,CastAction.AttackRank.RangeCentimeters)){CancelSkillCast();return;}
 FVector Surface;if(!CelestCombatRange::FacingSurface(Target,GetActorLocation(),Surface)){CancelSkillCast();return;}
 const FVector Direction=(Surface-GetActorLocation()).GetSafeNormal2D();const double Gap=FVector::Dist2D(GetActorLocation(),Surface);const FVector Goal=GetActorLocation()+Direction*FMath::Max(0.,Gap-80.);
 if(!ShieldPathSafe(Goal)){CancelSkillCast();return;}
 GetWorldTimerManager().ClearTimer(CastAction.Timer);bShadowChargeAuthorized=true;ShadowChargeLifeId=S->CombatLifeId;S->BreakStealth();
 const double Duration=FMath::Lerp(CastAction.AttackRank.ShadowChargeMinSeconds,CastAction.AttackRank.ShadowChargeMaxSeconds,FMath::Clamp(Gap/CastAction.AttackRank.RangeCentimeters,0.,1.));BeginSkillAction(Duration);StartDashMotion(Goal,Duration);
}
