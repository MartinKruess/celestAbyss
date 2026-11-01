#include "CelestCharacter.h"
#include "CelestCreature.h"
#include "CelestPlayerState.h"
#include "CelestCombatRange.h"
#include "CelestCombatHit.h"
#include "CelestPhysicalSkillDamage.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

namespace
{
 bool BreakthroughLandingClear(ACelestCharacter* C,const FVector& Goal)
 {
  const auto* Capsule=C->GetCapsuleComponent();FCollisionQueryParams Q(SCENE_QUERY_STAT(CelestBreakthroughLanding),false,C);
  return !C->GetWorld()->OverlapBlockingTestByChannel(Goal,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),Capsule->GetScaledCapsuleHalfHeight()-2),Q);
 }
}

TArray<ACelestCreature*> ACelestCharacter::BreakthroughTargets(const FVector& Center,int32 Maximum,bool ExcludeFirst) const
{
 TArray<ACelestCreature*> Result;FCollisionQueryParams Q(SCENE_QUERY_STAT(CelestBreakthrough),false,this);
 for(TActorIterator<ACelestCreature> It(GetWorld());It;++It)Q.AddIgnoredActor(*It);
 for(TActorIterator<ACelestCreature> It(GetWorld());It;++It)
 {
  auto* T=*It;if(T->bDead||(ExcludeFirst&&T==BreakthroughFirst.Get())||FVector::DotProduct((T->GetActorLocation()-Center).GetSafeNormal2D(),BreakthroughForward)<0)continue;
  FVector Surface;if(!CelestCombatRange::FacingSurface(T,Center,Surface)||FVector::DistSquared(Center,Surface)>FMath::Square(CastingRank.RangeCentimeters))continue;
  FHitResult Hit;if(!GetWorld()->LineTraceSingleByChannel(Hit,Center,Surface,ECC_Visibility,Q))Result.Add(T);
 }
 Result.Sort([&](const ACelestCreature& A,const ACelestCreature& B){FVector PA,PB;CelestCombatRange::FacingSurface(const_cast<ACelestCreature*>(&A),Center,PA);CelestCombatRange::FacingSurface(const_cast<ACelestCreature*>(&B),Center,PB);const double DA=FVector::DistSquared(Center,PA),DB=FVector::DistSquared(Center,PB);return DA==DB?A.GetUniqueID()<B.GetUniqueID():DA<DB;});
 if(Result.Num()>Maximum)Result.SetNum(Maximum);return Result;
}
void ACelestCharacter::StartBreakthrough(const FCelestSkillSummary& Skill,const FCelestProjectileRank& Rank)
{
 auto* S=GetPlayerState<ACelestPlayerState>();if(!HasAuthority()||!S||S->IsRooted()||GetCharacterMovement()->IsFalling()||GetVelocity().SizeSquared2D()>25||!S->CanPayAttackSkill(Rank.Mana))return;
 StopAutoAttack();CancelHealingAura();CastingSkill=230;CastingRank=Rank;BreakthroughLife=S->CombatLifeId;BreakthroughForward=GetActorForwardVector().GetSafeNormal2D();BreakthroughGoal=GetActorLocation()+BreakthroughForward*Rank.AdvanceCentimeters;BreakthroughFirst.Reset();bBreakthroughPaid=false;
 if(BreakthroughTargets(GetActorLocation(),1,false).IsEmpty()||(!MovementPathSafe(GetActorLocation(),BreakthroughGoal,true)||!BreakthroughLandingClear(this,BreakthroughGoal))){CancelSkillCast();return;}
 bWantsToRun=false;BeginSkillAction(Rank.CastSeconds+Rank.AdvanceSeconds);
 if(Rank.CastSeconds<=0)ReleaseBreakthrough();else GetWorldTimerManager().SetTimer(SkillCastTimer,this,&ACelestCharacter::ReleaseBreakthrough,Rank.CastSeconds,false);
}
bool ACelestCharacter::BreakthroughHit(ACelestCreature* T,double Fraction)
{
 auto* S=GetPlayerState<ACelestPlayerState>();if(!S||!IsValid(T)||T->bDead)return false;
 auto R=CastingRank;R.BaseDamage*=Fraction;CelestCombat::FDamageParts Raw;if(!CelestSkillDamage::Physical(S,R,230,Raw))return false;
 auto E=CelestCombat::HitEvent(Raw,S->Progress.Level);E.SkillNumber=230;E.HitEffects=R.HitEffects;E.Debuffs=R.Debuffs;E.PassiveSource=S;E.PassiveActionId=BreakthroughAction;
 return T->TakeDamage(float(Raw.Total()),E,GetController(),this)>0;
}
void ACelestCharacter::ReleaseBreakthrough()
{
 if(CastingSkill==230&&bBreakthroughPaid)return;
 auto* S=GetPlayerState<ACelestPlayerState>();const auto* Skill=S?S->Skills.FindByPredicate([](const auto& V){return V.Number==230;}):nullptr;if(CastingSkill!=230||bBreakthroughPaid||!S||!S->bCharacterLoaded||S->bDead||S->CombatLifeId!=BreakthroughLife||S->IsRooted()||!Skill||Skill->LearnedLevel<1||!S->CanUseSkill(*Skill)||GetCharacterMovement()->IsFalling()||GetVelocity().SizeSquared2D()>25){CancelSkillCast();return;}
 BreakthroughGoal=GetActorLocation()+BreakthroughForward*CastingRank.AdvanceCentimeters;const auto First=BreakthroughTargets(GetActorLocation(),1,false);
 if(First.IsEmpty()||(!MovementPathSafe(GetActorLocation(),BreakthroughGoal,true)||!BreakthroughLandingClear(this,BreakthroughGoal))||!S->PayAttackSkill(CastingRank.Mana)){CancelSkillCast();return;}
 bBreakthroughPaid=true;BreakthroughFirst=First[0];BreakthroughAction=S->BeginTargetPassiveAction(230);
 const double Now=GetWorld()->GetTimeSeconds();S->SkillCooldowns.RemoveAll([=](const auto& Existing){return Existing.Number==230||Existing.Until<=Now;});FCelestSkillCooldown CD;CD.Number=230;CD.Duration=S->EffectiveSkillCooldown(CastingRank.CooldownSeconds,230);CD.Until=Now+CD.Duration;S->SkillCooldowns.Add(CD);GetWorldTimerManager().ClearTimer(SkillCastTimer);
 BreakthroughHit(First[0],1./3.);S->TriggerOwnAttackPassives();S->StatsChanged.Broadcast();S->ForceNetUpdate();
 MulticastBreakthroughPassage(true);SetActorRotation(BreakthroughForward.Rotation());StartDashMotion(BreakthroughGoal,CastingRank.AdvanceSeconds);
}
void ACelestCharacter::FinishBreakthrough()
{
 auto* S=GetPlayerState<ACelestPlayerState>();if(CastingSkill!=230||!bBreakthroughPaid||!S||S->bDead||!S->bCharacterLoaded||S->CombatLifeId!=BreakthroughLife||S->IsRooted()||FVector::Dist2D(GetActorLocation(),BreakthroughGoal)>15){CancelSkillCast();return;}
 const auto Targets=BreakthroughTargets(GetActorLocation(),3,true);for(auto* T:Targets)BreakthroughHit(T,2./3.);
 SetActorRotation(BreakthroughForward.Rotation());ResetBreakthrough();CastingSkill=0;SkillTarget.Reset();
}
void ACelestCharacter::ResetBreakthrough()
{
 if(HasAuthority())MulticastBreakthroughPassage(false);BreakthroughFirst.Reset();BreakthroughLife=BreakthroughAction=0;bBreakthroughPaid=false;
}
void ACelestCharacter::MulticastBreakthroughPassage_Implementation(bool Enabled)
{
 if(!Enabled){for(auto Weak:BreakthroughIgnored)if(auto* Actor=Weak.Get())GetCapsuleComponent()->IgnoreActorWhenMoving(Actor,false);BreakthroughIgnored.Reset();return;}
 for(TActorIterator<ACelestCreature> It(GetWorld());It;++It)if(!GetCapsuleComponent()->GetMoveIgnoreActors().Contains(*It)){GetCapsuleComponent()->IgnoreActorWhenMoving(*It,true);BreakthroughIgnored.Add(*It);}
}
