#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestTrainingTarget.h"
#include "CelestArrowProjectile.h"
#include "CelestSoulVisual.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "Misc/CommandLine.h"

void ACelestCharacter::ResetSoulCollection()
{
    if(!HasAuthority())return;
    GetWorldTimerManager().ClearTimer(SoulRepeatTimer);bSoulCollectorHeld=false;
    ++SoulSession;SoulMarkedTarget=nullptr;SoulMarkUntil=0;SoulCount=0;SoulApplications=0;SoulNextRelease=0;bSoulMarkPending=false;ForceNetUpdate();
}
void ACelestCharacter::StartSoulCast(const FCelestSkillSummary& Skill,const FCelestProjectileRank& Rank,ACelestCreature* Target)
{
    auto* S=GetPlayerState<ACelestPlayerState>();
    const double Now=GetWorld()->GetTimeSeconds();
    if(!HasAuthority()||!S||!CelestArrow::IsCrossbowClass(S->Character.ClassKey)||!ValidateSkillTarget(Target,Rank.RangeCentimeters)
        ||GetVelocity().SizeSquared2D()>25||GetCharacterMovement()->IsFalling())return;
    if(Skill.Number==185)
    {
        if(bSoulMarkPending||S->SkillCooldownRemaining(185,Now)>0||!S->CanPayAttackSkill(Rank.Mana))return;
    }
    else if(SoulMarkedTarget!=Target||SoulLifeId!=S->CombatLifeId||Now>=SoulMarkUntil||SoulApplications>=25||Now+1e-6<SoulNextRelease)return;
    CancelHealingAura();CastingSkill=Skill.Number;CastingRank=Rank;SkillTarget=Target;bWantsToRun=false;
    // Immediate release followed by one inclusive recovery period, never cast + cooldown.
    bSoulWeaponPose=true;BeginSkillAction(Skill.Number==186?.25:0.);
    MulticastSoulFacing(Target->GetActorLocation());
    CompleteSoulCast();
}
void ACelestCharacter::CompleteSoulCast()
{
    auto* S=GetPlayerState<ACelestPlayerState>();auto* T=SkillTarget.Get();const int32 Number=CastingSkill;
    const double Now=GetWorld()->GetTimeSeconds();
    const auto* Skill=S?S->Skills.FindByPredicate([=](const auto& V){return V.Number==Number;}):nullptr;
    if(!HasAuthority()||!S||!Skill||Skill->LearnedLevel<1||!S->bCharacterLoaded||S->bDead||S->Health.Current<=0||!S->CanUseSkill(*Skill)
        ||!ValidateSkillTarget(T,CastingRank.RangeCentimeters)||GetVelocity().SizeSquared2D()>25||GetCharacterMovement()->IsFalling())
    {CancelSkillCast();return;}
    if(Number==186&&(SoulMarkedTarget!=T||SoulLifeId!=S->CombatLifeId||Now>=SoulMarkUntil||Now<SoulNextRelease-1e-6||SoulApplications>=25))
    {CancelSkillCast();return;}
    if(Number==185&&(bSoulMarkPending||S->SkillCooldownRemaining(185,Now)>0||!S->CanPayAttackSkill(CastingRank.Mana))){CancelSkillCast();return;}
    const double Damage=Number==185?0.:(S->CombatStat(TEXT("physicalAttack"))+CastingRank.BaseDamage+S->BuffSkillDamageBonus(186,true)+S->SkillModifiers(186).FlatPhysical)*S->SkillModifiers(186).PhysicalMultiplier;
    if(!FMath::IsFinite(Damage)||Damage<0){CancelSkillCast();return;}
    MulticastSoulFacing(T->GetActorLocation());
    auto* A=SpawnArrow(T,Damage);if(!A){CancelSkillCast();return;}
    if(Number==185)
    {
        if(!S->PayAttackSkill(CastingRank.Mana)){A->Destroy();CancelSkillCast();return;}
        ResetSoulCollection();bSoulMarkPending=true;SoulLifeId=S->CombatLifeId;
        FCelestSkillCooldown C;C.Number=185;C.Duration=S->EffectiveSkillCooldown(CastingRank.CooldownSeconds,185);C.Until=Now+C.Duration;
        S->SkillCooldowns.RemoveAll([Now](const auto& V){return V.Number==185||V.Until<=Now;});S->SkillCooldowns.Add(C);S->StatsChanged.Broadcast();S->ForceNetUpdate();
        // A miss or collision still consumes the paid shot, but never opens collection.
        const uint32 Session=SoulSession;FTimerHandle Timeout;
        GetWorldTimerManager().SetTimer(Timeout,FTimerDelegate::CreateWeakLambda(this,[this,Session](){if(SoulSession==Session)bSoulMarkPending=false;}),3.,false);
    }
    else
    {
        ++SoulApplications;
        // Every released shot receives the full fixed cooldown, including held fire.
        SoulNextRelease=Now+.25;
        FCelestSkillCooldown C;C.Number=186;C.Duration=.25;C.Until=SoulNextRelease;
        S->SkillCooldowns.RemoveAll([Now](const auto& V){return V.Number==186||V.Until<=Now;});S->SkillCooldowns.Add(C);S->ForceNetUpdate();
    }
    A->SourceSkillNumber=Number;A->SoulSession=SoulSession;A->bSoulArrow=true;A->bVanishOnHit=true;A->HitEffects=CastingRank.HitEffects;
    if(Number==186){A->PassiveSource=S;A->PassiveActionId=S->BeginTargetPassiveAction(186);S->TriggerOwnAttackPassives();}
    A->OnRep_SoulArrow();A->ForceNetUpdate();
    CastingSkill=0;SkillTarget.Reset();GetWorldTimerManager().ClearTimer(SkillCastTimer);ForceNetUpdate();
    if(Number==186&&bSoulCollectorHeld&&SoulApplications<25&&SoulNextRelease<SoulMarkUntil)
    {
        GetWorldTimerManager().SetTimer(SoulRepeatTimer,FTimerDelegate::CreateWeakLambda(this,[this]()
        {if(bSoulCollectorHeld)ServerCastToolbarSkill_Implementation(SoulHeldBar,SoulHeldIndex,SoulMarkedTarget);}),FMath::Max(.001,SoulNextRelease-Now),false);
    }
}
bool ACelestCharacter::ConfirmSoulHit(ACelestCreature* Target,uint32 Session,bool bMark,FVector Position)
{
    auto* S=GetPlayerState<ACelestPlayerState>();const double Now=GetWorld()->GetTimeSeconds();
    if(!HasAuthority()||!S||!S->bCharacterLoaded||S->bDead||S->Health.Current<=0||S->CombatLifeId!=SoulLifeId||Session!=SoulSession||!IsValid(Target))return false;
    if(bMark)
    {
        if(!bSoulMarkPending||Target->bDead)return false;
        bSoulMarkPending=false;SoulMarkedTarget=Target;SoulMarkUntil=Now+7.;SoulCount=0;SoulApplications=0;SoulNextRelease=Now;
    }
    else
    {
        // Release is gated by the mark; already released arrows may finish their flight.
        bool TrainingTest=false;
#if !UE_BUILD_SHIPPING
        TrainingTest=FParse::Param(FCommandLine::Get(),TEXT("CelestSoulTrainingTest"));
#endif
        if((Cast<ACelestTrainingTarget>(Target)&&!TrainingTest)||SoulMarkedTarget!=Target||Now>SoulMarkUntil+1.5||SoulCount>=25)return false;
        ++SoulCount;ClientSoulReturned(Position,Session);
    }
    UE_LOG(LogTemp,Display,TEXT("[CelestSoul] confirmed mark=%d target=%s count=%d applications=%d"),bMark?1:0,*GetNameSafe(Target),int32(SoulCount),SoulApplications);
    ForceNetUpdate();return true;
}
void ACelestCharacter::ClientSoulReturned_Implementation(FVector Position,uint32 Session)
{
    if(GetNetMode()==NM_DedicatedServer||!IsLocallyControlled())return;
    if(!SoulVisual){SoulVisual=GetWorld()->SpawnActor<ACelestSoulVisual>();if(SoulVisual)SoulVisual->Follow(this);}
    if(SoulVisual)SoulVisual->QueueReturn(Position,Session);
}
void ACelestCharacter::MulticastSoulFacing_Implementation(FVector Aim)
{
    bSoulWeaponPose=true;MulticastArrowFacing_Implementation(Aim);
}
void ACelestCharacter::UpdateSoulPresentation(float Seconds)
{
    auto* S=GetPlayerState<ACelestPlayerState>();if(!S)return;
    if(HasAuthority()&&(SoulMarkedTarget||bSoulMarkPending||SoulCount)&&
        (S->bDead||S->Health.Current<=0||S->CombatLifeId!=SoulLifeId||(!bSoulMarkPending&&(!IsValid(SoulMarkedTarget)||SoulMarkedTarget->bDead||GetWorld()->GetTimeSeconds()>SoulMarkUntil+1.5))))ResetSoulCollection();
    if(GetNetMode()==NM_DedicatedServer||!IsLocallyControlled())return;
    if(!SoulVisual&&SoulMarkedTarget){SoulVisual=GetWorld()->SpawnActor<ACelestSoulVisual>();if(SoulVisual)SoulVisual->Follow(this);}
}

void ACelestCharacter::ServerSetSoulCollectorHeld_Implementation(int32 Bar,int32 Index,bool bHeld)
{
    if(!bHeld){bSoulCollectorHeld=false;GetWorldTimerManager().ClearTimer(SoulRepeatTimer);return;}
    auto* S=GetPlayerState<ACelestPlayerState>();
    if(!S||!S->bCharacterLoaded||S->bDead)return;
    const auto* Binding=S->Progress.ToolbarSkills.FindByPredicate([=](const auto& B){return B.Bar==Bar&&B.Index==Index&&B.Number==186;});
    if(!Binding)return;
    SoulHeldBar=Bar;SoulHeldIndex=Index;bSoulCollectorHeld=true;
}
