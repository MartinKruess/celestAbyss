#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestArrowProjectile.h"
#include "CelestCombatDamage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

void FCelestBoundShotPair::Record(ACelestCreature* HitTarget,uint8 Shot,double Applied,AController* Controller)
{
 auto* S=Source.Get();if(bRootApplied||Shot>1||!S||!S->bCharacterLoaded||S->bDead||S->CombatLifeId!=LifeId||!Target.IsValid()||Target->bDead||HitTarget!=Target.Get()||!FMath::IsFinite(Applied)||Applied<=0)return;
 HitMask|=uint8(1<<Shot);if(HitMask!=3)return;bRootApplied=true;
 for(const auto& E:RootEffects)Target->ApplyDebuffEffect(53,S,Controller,E);
}
void ACelestCharacter::StartBoundShot(const FCelestSkillSummary& Skill,const FCelestProjectileRank& Rank,ACelestCreature* Target)
{
 auto* S=GetPlayerState<ACelestPlayerState>();if(!HasAuthority()||!S||S->IsRooted()||!ValidateSkillTarget(Target,Rank.RangeCentimeters))return;
 const FVector Forward=(Target->GetActorLocation()-GetActorLocation()).GetSafeNormal2D();const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward);
 BoundRollGoal=GetActorLocation()+Right*Rank.BoundRollCentimeters;if(!ShieldPathSafe(BoundRollGoal))return;
 CancelHealingAura();CancelMeleeAutoAttack();CastingSkill=53;CastingRank=Rank;SkillTarget=Target;bBoundFirstReleased=false;
 BoundPair=MakeShared<FCelestBoundShotPair>();BoundPair->Target=Target;BoundPair->Source=S;BoundPair->LifeId=S->CombatLifeId;BoundPair->RootEffects=Rank.Debuffs;
 BeginSkillAction(Rank.CastSeconds+Rank.BoundRollSeconds);MulticastArrowFacing(Target->GetActorLocation());
 if(Rank.CastSeconds<=0)ReleaseBoundShot();else GetWorldTimerManager().SetTimer(SkillCastTimer,this,&ACelestCharacter::ReleaseBoundShot,Rank.CastSeconds,false);
}
void ACelestCharacter::ReleaseBoundShot()
{
 auto* S=GetPlayerState<ACelestPlayerState>();auto* T=SkillTarget.Get();const auto* Skill=S?S->Skills.FindByPredicate([](const auto& V){return V.Number==53;}):nullptr;
 if(!HasAuthority()||CastingSkill!=53||bBoundFirstReleased||!S||!Skill||Skill->LearnedLevel<1||!S->bCharacterLoaded||S->bDead||S->Health.Current<=0||!BoundPair.IsValid()||BoundPair->LifeId!=S->CombatLifeId||!S->CanUseSkill(*Skill)||S->IsRooted()||!ValidateSkillTarget(T,CastingRank.RangeCentimeters)||!ShieldPathSafe(BoundRollGoal)||GetCharacterMovement()->IsFalling()||GetVelocity().SizeSquared2D()>25||S->SkillCooldownRemaining(53,GetWorld()->GetTimeSeconds())>0){CancelSkillCast();return;}
 const auto Mod=S->SkillModifiers(53);CelestCombat::FDamageParts Raw;double Cost,Multiplier;
 if(!CelestCombat::BuildAttack({CastingRank.BaseDamage,0},{S->CombatStat(TEXT("physicalAttack")),0},{1,0},{S->BuffSkillDamageBonus(53,true)+Mod.FlatPhysical,0},Raw)||!S->AttackSkillModifier(Cost,Multiplier)||!S->CanPayAttackSkill(CastingRank.Mana)){CancelSkillCast();return;}
 BoundShotDamage=Raw.Total()*.5*Multiplier*S->TargetPassiveSkillMultiplier(53)*Mod.PhysicalMultiplier;
 if(!FMath::IsFinite(BoundShotDamage)||BoundShotDamage<=0){CancelSkillCast();return;}
 auto* Arrow=SpawnArrow(T,BoundShotDamage);if(!Arrow){CancelSkillCast();return;}
 if(!S->PayAttackSkill(CastingRank.Mana)){Arrow->Destroy();CancelSkillCast();return;}
 BoundShotActionId=S->BeginTargetPassiveAction(53);Arrow->BoundPair=BoundPair;Arrow->BoundShotIndex=0;Arrow->SourceSkillNumber=53;Arrow->HitEffects=CastingRank.HitEffects;Arrow->PassiveSource=S;Arrow->PassiveActionId=BoundShotActionId;
 bBoundFirstReleased=true;GetWorldTimerManager().ClearTimer(SkillCastTimer);const double Now=GetWorld()->GetTimeSeconds();
 S->SkillCooldowns.RemoveAll([=](const auto& C){return C.Number==53||C.Until<=Now;});FCelestSkillCooldown CD;CD.Number=53;CD.Duration=S->EffectiveSkillCooldown(CastingRank.CooldownSeconds,53);CD.Until=Now+CD.Duration;S->SkillCooldowns.Add(CD);S->StatsChanged.Broadcast();S->ForceNetUpdate();S->TriggerOwnAttackPassives();
 const FVector Direction=(BoundRollGoal-GetActorLocation()).GetSafeNormal2D();MulticastBoundRoll(Direction);StartDashMotion(BoundRollGoal,CastingRank.BoundRollSeconds);
}
void ACelestCharacter::FinishBoundShotRoll()
{
 auto* S=GetPlayerState<ACelestPlayerState>();auto* T=SkillTarget.Get();const auto* Skill=S?S->Skills.FindByPredicate([](const auto& V){return V.Number==53;}):nullptr;
 if(CastingSkill!=53||!bBoundFirstReleased||!BoundPair.IsValid()||!S||!S->bCharacterLoaded||S->bDead||S->Health.Current<=0||S->CombatLifeId!=BoundPair->LifeId||!Skill||Skill->LearnedLevel<1||!S->CanUseSkill(*Skill)||S->IsRooted()||!ValidateSkillTarget(T,CastingRank.RangeCentimeters)||FVector::Dist2D(GetActorLocation(),BoundRollGoal)>15){CancelSkillCast();return;}
 MulticastArrowFacing(T->GetActorLocation());auto* Arrow=SpawnArrow(T,BoundShotDamage);
 if(Arrow){Arrow->BoundPair=BoundPair;Arrow->BoundShotIndex=1;Arrow->SourceSkillNumber=53;Arrow->HitEffects=CastingRank.HitEffects;Arrow->PassiveSource=S;Arrow->PassiveActionId=BoundShotActionId;}
 // Already released arrows keep their own pair state; cancellation never refunds the first shot.
 ResetBoundShot();CastingSkill=0;SkillTarget.Reset();
}
void ACelestCharacter::ResetBoundShot()
{
 if(bDashActive)CancelDash(false);BoundPair.Reset();bBoundFirstReleased=false;BoundShotDamage=0;BoundShotActionId=0;BoundRollGoal=FVector::ZeroVector;
}
void ACelestCharacter::MulticastBoundRoll_Implementation(FVector Direction)
{
 SetActorRotation(Direction.Rotation());if(GetNetMode()==NM_DedicatedServer)return;
 if(auto* Clip=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Combat/Animations/Prototypes/A_BoundShot_Roll_InPlace.A_BoundShot_Roll_InPlace")))if(auto* Instance=GetMesh()->GetAnimInstance())AttackMontage=Instance->PlaySlotAnimationAsDynamicMontage(Clip,TEXT("DefaultSlot"),.03f,.06f,1.f);
}
