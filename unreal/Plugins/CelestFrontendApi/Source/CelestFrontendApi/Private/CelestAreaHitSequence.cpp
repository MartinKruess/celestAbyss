#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestCombatRange.h"
#include "CelestCombatHit.h"
#include "CelestPhysicalSkillDamage.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
bool ACelestCharacter::StartAreaHitSequence()
{
 auto* S=GetPlayerState<ACelestPlayerState>();CelestCombat::FDamageParts Raw;
 if(bAreaSequencePaid)return false;
 if(!S||CastingRank.AreaHitSlots<1||!CelestSkillDamage::Physical(S,CastingRank,CastingSkill,Raw)){CancelSkillCast();return false;}
 const double Speed=CastingRank.bAreaSequenceScalesWithAttackSpeed?S->Stats.Get(TEXT("attackSpeed"))*S->DebuffAttackMultiplier():1;
 if(!FMath::IsFinite(Speed)||Speed<=0){CancelSkillCast();return false;}
 const double Duration=FMath::Clamp(CastingRank.AreaSequenceSeconds/Speed,CastingRank.AreaSequenceMinSeconds,CastingRank.AreaSequenceMaxSeconds);
 if(!S->PayAttackSkill(CastingRank.Mana)){CancelSkillCast();return false;}
 ResetAreaHitSequence();bAreaSequencePaid=true;AreaSequenceLifeId=S->CombatLifeId;AreaSequenceInterval=Duration/FMath::Max(1,CastingRank.AreaHitSlots-1);AreaSequenceActionId=S->BeginTargetPassiveAction(CastingSkill);
 const double Now=GetWorld()->GetTimeSeconds();const int32 Number=CastingSkill;S->SkillCooldowns.RemoveAll([=](const auto& V){return V.Number==Number||V.Until<=Now;});FCelestSkillCooldown CD;CD.Number=Number;CD.Duration=S->EffectiveSkillCooldown(CastingRank.CooldownSeconds,Number);CD.Until=Now+CD.Duration;S->SkillCooldowns.Add(CD);S->StatsChanged.Broadcast();S->ForceNetUpdate();S->TriggerOwnAttackPassives();
 GetWorldTimerManager().ClearTimer(SkillCastTimer);BeginSkillAction(Duration);TickAreaHitSequence();return true;
}
void ACelestCharacter::TickAreaHitSequence()
{
 auto* S=GetPlayerState<ACelestPlayerState>();const int32 Number=CastingSkill;const auto* Skill=S?S->Skills.FindByPredicate([=](const auto& V){return V.Number==Number;}):nullptr;
 if(!HasAuthority()||!bAreaSequencePaid||!S||!S->bCharacterLoaded||S->bDead||S->Health.Current<=0||S->CombatLifeId!=AreaSequenceLifeId||!Skill||Skill->LearnedLevel<1||!S->CanUseSkill(*Skill)||GetCharacterMovement()->IsFalling()||GetVelocity().SizeSquared2D()>25||AreaSlotsDone>=CastingRank.AreaHitSlots){CancelSkillCast();return;}
 const FVector Center=GetActorLocation();FCollisionQueryParams Q(SCENE_QUERY_STAT(CelestAreaSequence),false,this);TArray<ACelestCreature*> All;
 for(TActorIterator<ACelestCreature> It(GetWorld());It;++It){Q.AddIgnoredActor(*It);if(!It->bDead)All.Add(*It);}for(TActorIterator<ACelestCharacter> It(GetWorld());It;++It)Q.AddIgnoredActor(*It);
 TArray<ACelestCreature*> Candidates;
 for(auto* T:All)
 {
  if(AreaSequenceCounts.FindRef(T)>=CastingRank.AreaMaxHitsPerTarget||(!AreaSequenceCounts.Contains(T)&&CastingRank.AreaMaxTargets>0&&AreaSequenceCounts.Num()>=CastingRank.AreaMaxTargets))continue;
  FVector Surface;if(!CelestCombatRange::FacingSurface(T,Center,Surface)||FVector::DistSquared(Center,Surface)>FMath::Square(CastingRank.AreaRadiusCentimeters))continue;
  FHitResult Hit;if(GetWorld()->LineTraceSingleByChannel(Hit,Center,Surface,ECC_Visibility,Q))continue;Candidates.Add(T);
 }
 Candidates.Sort([&](const auto& A,const auto& B){const int32 HA=AreaSequenceCounts.FindRef(const_cast<ACelestCreature*>(&A)),HB=AreaSequenceCounts.FindRef(const_cast<ACelestCreature*>(&B));if(HA!=HB)return HA<HB;const double DA=FVector::DistSquared2D(Center,A.GetActorLocation()),DB=FVector::DistSquared2D(Center,B.GetActorLocation());return DA==DB?A.GetUniqueID()<B.GetUniqueID():DA<DB;});
 ++AreaSlotsDone;
 if(!Candidates.IsEmpty())
 {
  auto* Target=Candidates[0];CelestCombat::FDamageParts Raw;if(!CelestSkillDamage::Physical(S,CastingRank,Number,Raw)){CancelSkillCast();return;}
  AreaSequenceCounts.FindOrAdd(Target)++;auto Event=CelestCombat::HitEvent(Raw,S->Progress.Level);Event.SkillNumber=Number;Event.HitEffects=CastingRank.HitEffects;Event.Debuffs=CastingRank.Debuffs;Event.PassiveSource=S;Event.PassiveActionId=AreaSequenceActionId;Target->TakeDamage(float(Raw.Total()),Event,GetController(),this);
 }
 if(!bAreaSequencePaid||CastingSkill!=Number)return;
 GetWorldTimerManager().ClearTimer(SkillCastTimer);
 if(AreaSlotsDone>=CastingRank.AreaHitSlots){ResetAreaHitSequence();CastingSkill=0;SkillTarget.Reset();return;}
 GetWorldTimerManager().SetTimer(SkillCastTimer,this,&ACelestCharacter::TickAreaHitSequence,AreaSequenceInterval,false);
}
void ACelestCharacter::ResetAreaHitSequence()
{bAreaSequencePaid=false;AreaSequenceCounts.Reset();AreaSlotsDone=0;AreaSequenceLifeId=0;AreaSequenceActionId=0;AreaSequenceInterval=0;}
