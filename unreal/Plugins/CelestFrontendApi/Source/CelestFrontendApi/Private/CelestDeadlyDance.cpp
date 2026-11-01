#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestCombatRange.h"
#include "CelestCombatDamage.h"
#include "CelestCombatHit.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

namespace
{
 bool DanceWithin(ACelestCharacter* C,ACelestCreature* T,double Range)
 {
  if(!IsValid(T)||T->bDead)return false;FVector Surface;const FVector From=C->GetActorLocation();if(!CelestCombatRange::FacingSurface(T,From,Surface)||FVector::DistSquared(From,Surface)>FMath::Square(Range))return false;
  FCollisionQueryParams Q(SCENE_QUERY_STAT(CelestDanceSight),false,C);for(TActorIterator<ACelestCreature> It(C->GetWorld());It;++It)Q.AddIgnoredActor(*It);for(TActorIterator<ACelestCharacter> It(C->GetWorld());It;++It)Q.AddIgnoredActor(*It);FHitResult Hit;return !C->GetWorld()->LineTraceSingleByChannel(Hit,From,Surface,ECC_Visibility,Q);
 }
}
bool ACelestCharacter::PlanDancePath(ACelestCreature* Target,bool bOpposite,TArray<FVector>& Path) const
{
 const auto* Body=Target?Cast<UPrimitiveComponent>(Target->GetRootComponent()):nullptr;if(!Body)return false;
 if(!bOpposite&&DanceWithin(const_cast<ACelestCharacter*>(this),Target,200)&&MovementPathSafe(GetActorLocation(),GetActorLocation())){Path.Reset();return true;}
 FVector Center=Body->Bounds.Origin;Center.Z=GetActorLocation().Z;
 const double Radius=(FVector2D(Body->Bounds.BoxExtent.X,Body->Bounds.BoxExtent.Y).Size()+GetCapsuleComponent()->GetScaledCapsuleRadius()+14)/FMath::Cos(FMath::DegreesToRadians(15.));
 FVector Start=(GetActorLocation()-Center).GetSafeNormal2D();if(Start.IsNearlyZero())Start=-GetActorForwardVector().GetSafeNormal2D();
 const FVector OriginalStart=Start;
 for(double ApproachAngle:{0.,60.,-60.,90.,-90.,180.})
 {
 Start=OriginalStart.RotateAngleAxis(ApproachAngle,FVector::UpVector);
 FVector End=bOpposite?(Center-DanceStart).GetSafeNormal2D():Start;if(End.IsNearlyZero())End=-Start;
 const double Angle=FMath::RadiansToDegrees(FMath::Atan2(FVector::CrossProduct(Start,End).Z,FVector::DotProduct(Start,End)));
 for(int32 Side=0;Side<2;++Side)
 {
  Path.Reset();FVector From=GetActorLocation();const FVector Near=Center+Start*Radius;
  if(FVector::Dist2D(From,Near)>1){if(!MovementPathSafe(From,Near))
   {
    bool Detour=false;const FVector Right=FVector::CrossProduct(FVector::UpVector,(Near-From).GetSafeNormal2D());
    for(double Offset:{150.,-150.,250.,-250.}){const FVector A=From+Right*Offset,B=Near+Right*Offset;if(MovementPathSafe(From,A)&&MovementPathSafe(A,B)&&MovementPathSafe(B,Near)){Path.Add(A);Path.Add(B);Detour=true;break;}}
    if(!Detour)continue;
   }
   Path.Add(Near);From=Near;}
  const double Turn=Side==0?Angle:Angle>=0?Angle-360:Angle+360;const int32 Steps=FMath::CeilToInt(FMath::Abs(Turn)/30.);bool Safe=true;
  for(int32 I=1;I<=Steps;++I){const FVector Goal=Center+Start.RotateAngleAxis(Turn*I/Steps,FVector::UpVector)*Radius;if(!MovementPathSafe(From,Goal)){Safe=false;break;}Path.Add(Goal);From=Goal;}
  if(Safe)
  {
   FVector Surface;if(!CelestCombatRange::FacingSurface(Target,From,Surface))continue;
   FVector Close=Surface+(From-Surface).GetSafeNormal2D()*(GetCapsuleComponent()->GetScaledCapsuleRadius()+14);Close.Z=GetActorLocation().Z;
   if(FVector::Dist2D(From,Close)>1){if(!MovementPathSafe(From,Close))continue;Path.Add(Close);}
   return true;
  }
 }
 }
 Path.Reset();return false;
}
void ACelestCharacter::StartDeadlyDance(const FCelestSkillSummary& Skill,const FCelestProjectileRank& Rank,ACelestCreature* Target)
{
 auto* S=GetPlayerState<ACelestPlayerState>();if(!HasAuthority()||!S||S->IsRooted()||!DanceWithin(this,Target,Rank.RangeCentimeters)||!S->CanPayAttackSkill(Rank.Mana)||GetVelocity().SizeSquared2D()>25||GetCharacterMovement()->IsFalling())return;
 ResetDeadlyDance();CancelHealingAura();CancelMeleeAutoAttack();CastingSkill=Skill.Number;CastingRank=Rank;SkillTarget=Target;DanceLifeId=S->CombatLifeId;DanceStart=GetActorLocation();bWantsToRun=false;BeginSkillAction(Rank.CastSeconds+Rank.DanceSeconds);
 if(Rank.CastSeconds<=0)BeginDanceHop();else GetWorldTimerManager().SetTimer(SkillCastTimer,this,&ACelestCharacter::BeginDanceHop,Rank.CastSeconds,false);
}
void ACelestCharacter::BeginDanceHop()
{
 auto* S=GetPlayerState<ACelestPlayerState>();const auto* Skill=S?S->Skills.FindByPredicate([](const auto& V){return V.Number==113;}):nullptr;
 if(!HasAuthority()||CastingSkill!=113||!S||!S->bCharacterLoaded||S->bDead||S->Health.Current<=0||S->CombatLifeId!=DanceLifeId||!Skill||Skill->LearnedLevel<1||!S->CanUseSkill(*Skill)||S->IsRooted()||GetCharacterMovement()->IsFalling()||DanceHitsDone>=CastingRank.DanceHitCount){CancelSkillCast();return;}
 TArray<ACelestCreature*> Candidates;
 if(!bDancePaid){auto* First=SkillTarget.Get();if(!DanceWithin(this,First,CastingRank.RangeCentimeters)){CancelSkillCast();return;}Candidates.Add(First);}
 else for(TActorIterator<ACelestCreature> It(GetWorld());It;++It)if(DanceWithin(this,*It,CastingRank.RangeCentimeters))Candidates.Add(*It);
 Candidates.Sort([&](const auto& A,const auto& B){const int32 HA=DanceHitCounts.FindRef(const_cast<ACelestCreature*>(&A)),HB=DanceHitCounts.FindRef(const_cast<ACelestCreature*>(&B));if(HA!=HB)return HA<HB;const double DA=FVector::DistSquared2D(GetActorLocation(),A.GetActorLocation()),DB=FVector::DistSquared2D(GetActorLocation(),B.GetActorLocation());return DA==DB?A.GetUniqueID()<B.GetUniqueID():DA<DB;});
 ACelestCreature* Chosen=nullptr;
 for(auto* T:Candidates){const bool Opposite=DanceHitsDone==CastingRank.DanceHitCount-1&&DanceHitCounts.Num()==1&&DanceHitCounts.Contains(T);if(PlanDancePath(T,Opposite,DancePath)){Chosen=T;break;}}
 if(!Chosen){CancelSkillCast();return;}
 if(!bDancePaid)
 {
  if(S->SkillCooldownRemaining(113,GetWorld()->GetTimeSeconds())>0||!S->PayAttackSkill(CastingRank.Mana)){CancelSkillCast();return;}
  bDancePaid=true;DanceActionId=S->BeginTargetPassiveAction(113);const double Now=GetWorld()->GetTimeSeconds();FCelestSkillCooldown CD;CD.Number=113;CD.Duration=S->EffectiveSkillCooldown(CastingRank.CooldownSeconds,113);CD.Until=Now+CD.Duration;S->SkillCooldowns.RemoveAll([=](const auto& V){return V.Number==113||V.Until<=Now;});S->SkillCooldowns.Add(CD);S->StatsChanged.Broadcast();S->ForceNetUpdate();S->TriggerOwnAttackPassives();
 }
 SkillTarget=Chosen;DanceLegIndex=0;GetWorldTimerManager().ClearTimer(SkillCastTimer);
 if(DancePath.IsEmpty())GetWorldTimerManager().SetTimer(SkillCastTimer,this,&ACelestCharacter::CompleteDanceHit,CastingRank.DanceSeconds/CastingRank.DanceHitCount,false);
 else{MulticastArrowFacing(DancePath[0]);StartDashMotion(DancePath[0],CastingRank.DanceSeconds/CastingRank.DanceHitCount/DancePath.Num());}
}
void ACelestCharacter::AdvanceDanceLeg()
{
 if(CastingSkill!=113)return;
 if(!DancePath.IsValidIndex(DanceLegIndex)||FVector::Dist2D(GetActorLocation(),DancePath[DanceLegIndex])>15){CancelSkillCast();return;}
 ++DanceLegIndex;if(DanceLegIndex>=DancePath.Num()){CompleteDanceHit();return;}
 if(!ShieldPathSafe(DancePath[DanceLegIndex])){CancelSkillCast();return;}
 MulticastArrowFacing(DancePath[DanceLegIndex]);StartDashMotion(DancePath[DanceLegIndex],CastingRank.DanceSeconds/CastingRank.DanceHitCount/DancePath.Num());
}
void ACelestCharacter::CompleteDanceHit()
{
 auto* S=GetPlayerState<ACelestPlayerState>();const auto* Skill=S?S->Skills.FindByPredicate([](const auto& V){return V.Number==113;}):nullptr;
 if(!HasAuthority()||CastingSkill!=113||!bDancePaid||bDashActive||!S||!S->bCharacterLoaded||S->bDead||S->Health.Current<=0||S->CombatLifeId!=DanceLifeId||!Skill||Skill->LearnedLevel<1||!S->CanUseSkill(*Skill)||S->IsRooted()||GetCharacterMovement()->IsFalling()){CancelSkillCast();return;}
 auto* T=SkillTarget.Get();if(DanceWithin(this,T,200))
 {
  CelestCombat::FDamageParts Raw;double Cost,Multiplier;const auto Mod=S->SkillModifiers(113);
  if(!CelestCombat::BuildAttack({CastingRank.BaseDamage,0},{S->CombatStat(TEXT("physicalAttack")),0},{1,0},{S->BuffSkillDamageBonus(113,true)+Mod.FlatPhysical,0},Raw)||!S->AttackSkillModifier(Cost,Multiplier)){CancelSkillCast();return;}
  Multiplier*=S->TargetPassiveSkillMultiplier(113)*Mod.PhysicalMultiplier;Raw.Physical*=Multiplier;Raw.Magical*=Multiplier;
  auto Event=CelestCombat::HitEvent(Raw,S->Progress.Level);Event.SkillNumber=113;Event.HitEffects=CastingRank.HitEffects;Event.Debuffs=CastingRank.Debuffs;Event.PassiveSource=S;Event.PassiveActionId=DanceActionId;MulticastArrowFacing(T->GetActorLocation());T->TakeDamage(float(Raw.Total()),Event,GetController(),this);DanceHitCounts.FindOrAdd(T)++;
 }
 ++DanceHitsDone;GetWorldTimerManager().ClearTimer(SkillCastTimer);
 if(DanceHitsDone>=CastingRank.DanceHitCount){ResetDeadlyDance();CastingSkill=0;SkillTarget.Reset();return;}
 BeginDanceHop();
}
void ACelestCharacter::ResetDeadlyDance()
{
 if(CastingSkill==113&&bDashActive)CancelDash(false);DancePath.Reset();DanceHitCounts.Reset();DanceHitsDone=0;DanceLegIndex=0;DanceLifeId=0;DanceActionId=0;bDancePaid=false;
}
