#include "CelestPhysicalArea.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestCombatDamage.h"
#include "CelestCombatHit.h"
#include "CelestCombatRange.h"
#include "CelestPhysicalSkillDamage.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

void ACelestCharacter::StartPhysicalArea(const FCelestSkillSummary& Skill,const FCelestProjectileRank& Rank)
{
 auto* S=GetPlayerState<ACelestPlayerState>();if(!HasAuthority()||!S||!S->CanUseSkill(Skill)||!S->CanPayAttackSkill(Rank.Mana,S->Health.Maximum*Rank.HealthCostFraction)||GetVelocity().SizeSquared2D()>25||GetCharacterMovement()->IsFalling())return;
 CancelHealingAura();CancelMeleeAutoAttack();CastingSkill=Skill.Number;CastingRank=Rank;SkillTarget.Reset();bWantsToRun=false;BeginSkillAction(Rank.CastSeconds);
 if(Rank.CastSeconds<=0)CompletePhysicalArea();else GetWorldTimerManager().SetTimer(SkillCastTimer,this,&ACelestCharacter::CompletePhysicalArea,Rank.CastSeconds,false);
}
void ACelestCharacter::CompletePhysicalArea()
{
 if(bAreaSequencePaid)return;
 auto* S=GetPlayerState<ACelestPlayerState>();const int32 Number=CastingSkill;const auto Rank=CastingRank;
 const auto* Skill=S?S->Skills.FindByPredicate([=](const auto& V){return V.Number==Number;}):nullptr;
 if(!HasAuthority()||!Number||Rank.AreaRadiusCentimeters<=0||!S||!Skill||Skill->LearnedLevel<1||!S->bCharacterLoaded||S->bDead||S->Health.Current<=0||!S->CanUseSkill(*Skill)||S->SkillCooldownRemaining(Number,GetWorld()->GetTimeSeconds())>0||GetVelocity().SizeSquared2D()>25||GetCharacterMovement()->IsFalling()){CancelSkillCast();return;}
 if(Rank.AreaHitSlots>0){StartAreaHitSequence();return;}
 CelestCombat::FDamageParts Raw;if(!CelestSkillDamage::Physical(S,Rank,Number,Raw)){CancelSkillCast();return;}
 // Resolve the pulse's recipients once at impact. Creature bodies do not shield
 // other recipients; world obstacles retain the existing visibility requirement.
 FCollisionQueryParams Query(SCENE_QUERY_STAT(CelestPhysicalArea),false);Query.AddIgnoredActor(this);for(TActorIterator<ACelestCharacter> It(GetWorld());It;++It)Query.AddIgnoredActor(*It);
 TArray<ACelestCreature*> Creatures;for(TActorIterator<ACelestCreature> It(GetWorld());It;++It){Query.AddIgnoredActor(*It);if(!It->bDead)Creatures.Add(*It);}
 const FVector Center=GetActorLocation();TArray<TWeakObjectPtr<ACelestCreature>> Targets;
 for(auto* Target:Creatures)
 {
  FVector Surface;if(!CelestCombatRange::FacingSurface(Target,Center,Surface)||FVector::DistSquared(Center,Surface)>FMath::Square(Rank.AreaRadiusCentimeters))continue;
  if(Rank.AreaLengthCentimeters>0&&Rank.AreaRayAngles.IsEmpty()){const auto* Body=Cast<UPrimitiveComponent>(Target->GetRootComponent());if(!Body||!CelestPhysicalArea::TrapezoidOverlapsBounds(Center,GetActorForwardVector(),Body->Bounds.GetBox(),Rank.AreaLengthCentimeters,Rank.AreaNearWidthCentimeters,Rank.AreaFarWidthCentimeters))continue;}
  FHitResult Hit;if(GetWorld()->LineTraceSingleByChannel(Hit,Center,Surface,ECC_Visibility,Query))continue;
  Targets.Add(Target);
 }
 auto Distance=[&](const TWeakObjectPtr<ACelestCreature>& T){FVector P;return CelestCombatRange::FacingSurface(T.Get(),Center,P)?FVector::DistSquared(Center,P):MAX_dbl;};
 auto Nearest=[&](const auto& A,const auto& B){const double DA=Distance(A),DB=Distance(B);return DA==DB?A->GetUniqueID()<B->GetUniqueID():DA<DB;};
 if(!Rank.AreaRayAngles.IsEmpty())
 {
  const auto Candidates=Targets;Targets.Reset();
  for(double Angle:Rank.AreaRayAngles)
  {
   const FVector Forward=GetActorForwardVector().RotateAngleAxis(Angle,FVector::UpVector);TArray<TWeakObjectPtr<ACelestCreature>> RayTargets;
   for(auto Weak:Candidates)if(auto* Target=Weak.Get())if(const auto* Body=Cast<UPrimitiveComponent>(Target->GetRootComponent()))if(CelestPhysicalArea::TrapezoidOverlapsBounds(Center,Forward,Body->Bounds.GetBox(),Rank.AreaLengthCentimeters,Rank.AreaRayWidthCentimeters,Rank.AreaRayWidthCentimeters))RayTargets.Add(Target);
   RayTargets.Sort(Nearest);if(RayTargets.Num()>Rank.AreaTargetsPerRay)RayTargets.SetNum(Rank.AreaTargetsPerRay);
   for(auto Target:RayTargets){if(Rank.bAreaRepeatTargetAcrossRays)Targets.Add(Target);else Targets.AddUnique(Target);}
  }
 }
 else if(Rank.AreaMaxTargets>0&&Targets.Num()>Rank.AreaMaxTargets){Targets.Sort(Nearest);Targets.SetNum(Rank.AreaMaxTargets);}
 if(!S->PayAttackSkill(Rank.Mana,S->Health.Maximum*Rank.HealthCostFraction)){CancelSkillCast();return;}
 const double Now=GetWorld()->GetTimeSeconds();S->SkillCooldowns.RemoveAll([=](const auto& CD){return CD.Number==Number||CD.Until<=Now;});FCelestSkillCooldown CD;CD.Number=Number;CD.Duration=S->EffectiveSkillCooldown(Rank.CooldownSeconds,Number);CD.Until=Now+CD.Duration;S->SkillCooldowns.Add(CD);
 const uint64 Action=S->BeginTargetPassiveAction(Number);CastingSkill=0;SkillTarget.Reset();GetWorldTimerManager().ClearTimer(SkillCastTimer);S->StatsChanged.Broadcast();S->ForceNetUpdate();
 for(auto Weak:Targets)if(auto* Target=Weak.Get())if(!Target->bDead)
 {
  auto Event=CelestCombat::HitEvent(Raw,S->Progress.Level);Event.SkillNumber=Number;Event.HitEffects=Rank.HitEffects;Event.Debuffs=Rank.Debuffs;Event.PassiveSource=S;Event.PassiveActionId=Action;
  const double Applied=Target->TakeDamage(float(Raw.Total()),Event,GetController(),this);
  if(Applied>0&&Rank.KnockbackCentimeters>0)Target->ApplyKnockback(Center,Rank.KnockbackCentimeters);
 }
 S->TriggerOwnAttackPassives();UE_LOG(LogTemp,Display,TEXT("[CelestArea] nr=%d recipients=%d radius=%.0fcm"),Number,Targets.Num(),Rank.AreaRadiusCentimeters);
}
