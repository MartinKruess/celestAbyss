#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "CelestMovementBuffVisual.h"
#include "CelestBodyBuffVisual.h"
#include "CelestAncestorVisual.h"
#include "CelestCreature.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimMontage.h"

bool ACelestPlayerState::ActivateMovementBuff(int32 Number,int32 Level,double DurationSeconds,bool bApply)
{
    if(!HasAuthority()||!bCharacterLoaded||!FMath::IsFinite(DurationSeconds)||DurationSeconds<=0||DurationSeconds>86400)return false;
    const auto* S=Skills.FindByPredicate([=](const auto& V){return V.Number==Number;});
    if(!S||!S->bLearnedLevelKnown||S->LearnedLevel<Level||Level<1||!S->MovementBuffRanks.IsValidIndex(Level-1))return false;
    const auto& R=S->MovementBuffRanks[Level-1];
    if(!FMath::IsFinite(R.MovementPoints)||R.MovementPoints<0||DurationSeconds>R.DurationSeconds)return false;
    const double Now=GetWorld()->GetTimeSeconds();
    auto ProposedBuffs=ActiveBuffs;ProposedBuffs.RemoveAll([=](const auto& B){return B.Number==Number||B.Until<=Now;});
    if(ProposedBuffs.Num()>=64)return false;
    FCelestActiveBuff B;B.Number=Number;B.Level=Level;B.Until=Now+DurationSeconds;ProposedBuffs.Add(B);
    TArray<FCelestStatBonus> Bonuses;
    for(const auto& Buff:ProposedBuffs)
        if(const auto* Definition=Skills.FindByPredicate([&](const auto& V){return V.Number==Buff.Number;}))
            if(Definition->MovementBuffRanks.IsValidIndex(Buff.Level-1))Bonuses.Append(Definition->MovementBuffRanks[Buff.Level-1].Bonuses);
    auto ProposedSources=Sources;ProposedSources.Add(TEXT("active.buffs"),Bonuses);
    FCelestStatsSnapshot Check;if(!CelestStats::Calculate(Profile,Progress.Level,ProposedSources,Check))return false;
    if(!bApply)return true;
    ActiveBuffs=MoveTemp(ProposedBuffs);RefreshMovementBuffs();return true;
}

void ACelestPlayerState::RefreshMovementBuffs()
{
    if(!HasAuthority())return;
    const double Now=GetWorld()->GetTimeSeconds();double Next=86400.;MovementBuffPoints=0;MovementBuffFraction=0;
    ActiveBuffs.RemoveAll([=](const auto& B){return B.Until<=Now;});
    TArray<FCelestStatBonus> Bonuses;
    for(const auto& B:ActiveBuffs)
    {
        const auto* S=Skills.FindByPredicate([&](const auto& V){return V.Number==B.Number;});
        if(S&&S->MovementBuffRanks.IsValidIndex(B.Level-1))
        {
            const auto& R=S->MovementBuffRanks[B.Level-1];MovementBuffPoints+=R.MovementPoints;MovementBuffFraction+=R.MovementFraction;Bonuses.Append(R.Bonuses);
        }
        Next=FMath::Min(Next,B.Until-Now);
    }
    Sources.Add(TEXT("active.buffs"),MoveTemp(Bonuses));SourceKinds.Add(TEXT("active.buffs"),ECelestBonusSource::Buff);
    if(bCharacterLoaded)Recalculate();
    GetWorldTimerManager().ClearTimer(BuffExpiryTimer);
    if(!ActiveBuffs.IsEmpty())GetWorldTimerManager().SetTimer(BuffExpiryTimer,this,&ACelestPlayerState::RefreshMovementBuffs,FMath::Max(.001,Next),false);
    StatsChanged.Broadcast();ForceNetUpdate();
}

double ACelestPlayerState::BuffSkillDamageBonus(int32 Number,bool bPhysical) const
{
    double Amount=0;const double Now=GetWorld()->GetTimeSeconds();
    for(const auto& B:ActiveBuffs)if(B.Until>Now)
        if(const auto* S=Skills.FindByPredicate([&](const auto& V){return V.Number==B.Number;}))
            if(S->MovementBuffRanks.IsValidIndex(B.Level-1))
                for(const auto& D:S->MovementBuffRanks[B.Level-1].DamageBonuses)
                    if((bPhysical?D.bPhysical:D.bMagical)&&(D.SkillNumbers.IsEmpty()||D.SkillNumbers.Contains(Number)))Amount+=D.Amount;
    return Amount;
}

void ACelestCharacter::StartMovementBuffCast(const FCelestSkillSummary& Skill,ACelestCreature* Target)
{
    auto* S=GetPlayerState<ACelestPlayerState>();auto* PC=Cast<ACelestPlayerController>(GetController());
    if(!S||!S->CanUseSkill(Skill)||!Skill.MovementBuffRanks.IsValidIndex(Skill.LearnedLevel-1))return;
    auto Notice=[&](const TCHAR* M){if(PC)PC->ClientInventoryNotice(M);};
    if(S->SkillCooldownRemaining(Skill.Number,GetWorld()->GetTimeSeconds())>0){Notice(TEXT("Skill ist noch in der Abklingzeit."));return;}
    if(GetVelocity().SizeSquared2D()>25||GetCharacterMovement()->IsFalling()){Notice(TEXT("Zum Wirken bitte stehen bleiben."));return;}
    const auto Rank=Skill.MovementBuffRanks[Skill.LearnedLevel-1];
    if(!S->Mana.bReady||S->Mana.Current+1e-9<Rank.Mana){Notice(TEXT("Nicht genug Mana."));return;}
    CastingSkill=Skill.Number;CastingBuffRank=Rank;CastingBuffLevel=Skill.LearnedLevel;SkillTarget.Reset();bWantsToRun=false;
    BeginSkillAction(Rank.CastSeconds);
    if(Rank.CastSeconds<=0)CompleteSkillCast();
    else GetWorldTimerManager().SetTimer(SkillCastTimer,this,&ACelestCharacter::CompleteSkillCast,Rank.CastSeconds,false);
}

void ACelestCharacter::CompleteMovementBuffCast()
{
    auto* S=GetPlayerState<ACelestPlayerState>();auto* PC=Cast<ACelestPlayerController>(GetController());const int32 Number=CastingSkill;
    const auto* Skill=S?S->Skills.FindByPredicate([=](const auto& V){return V.Number==Number;}):nullptr;
    if(!HasAuthority()||!S||!S->bCharacterLoaded||S->Health.Current<=0||!Skill||!Skill->bLearnedLevelKnown
        ||!S->CanUseSkill(*Skill)||Skill->LearnedLevel!=CastingBuffLevel||!Skill->MovementBuffRanks.IsValidIndex(CastingBuffLevel-1)
        ||GetVelocity().SizeSquared2D()>25||GetCharacterMovement()->IsFalling()
        ||S->SkillCooldownRemaining(Number,GetWorld()->GetTimeSeconds())>0){CancelSkillCast();return;}
    const auto R=Skill->MovementBuffRanks[CastingBuffLevel-1];
    if(!R.ArrowEffects.IsValid()){CancelSkillCast();return;}
    const bool bMovementVisual=CelestMovementVisual::Applies(*Skill,R);
    const auto BodyStyle=CelestBodyVisual::Select(*Skill,R);
    for(double V:{R.MovementPoints,R.MovementFraction,R.Mana,R.CastSeconds,R.CooldownSeconds,R.DurationSeconds})
        if(!FMath::IsFinite(V)||V<0||V>1e9){CancelSkillCast();return;}
    if(R.DurationSeconds<=0||R.DurationSeconds>86400||!S->ActivateMovementBuff(Number,CastingBuffLevel,R.DurationSeconds,false)){CancelSkillCast();return;}
    if(!S->Mana.bReady||S->Mana.Current+1e-9<R.Mana)
    {if(PC)PC->ClientInventoryNotice(TEXT("Buff abgebrochen: nicht genug Mana."));CancelSkillCast();return;}
    if(!S->SpendMana(R.Mana)){CancelSkillCast();return;}
    S->ActivateMovementBuff(Number,CastingBuffLevel,R.DurationSeconds);
    if(R.ArrowEffects.AncestorCount>0)
    {
        AncestorTarget.Reset();
        if(IsValid(AncestorVisual))AncestorVisual->Destroy();
        FActorSpawnParameters P;P.Owner=this;P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        AncestorVisual=GetWorld()->SpawnActor<ACelestAncestorVisual>(GetActorLocation(),GetActorRotation(),P);
        if(AncestorVisual)AncestorVisual->Start(this,R.DurationSeconds);
    }
    if(bMovementVisual)MulticastMovementBuffActivated();
    else if(BodyStyle!=ECelestBodyBuffStyle::None)MulticastBodyBuffActivated(uint8(BodyStyle));
    const double Now=GetWorld()->GetTimeSeconds();
    S->SkillCooldowns.RemoveAll([=](const auto& C){return C.Number==Number||C.Until<=Now;});
    FCelestSkillCooldown C;C.Number=Number;C.Duration=R.CooldownSeconds;C.Until=Now+R.CooldownSeconds;S->SkillCooldowns.Add(C);
    CastingSkill=0;CastingBuffLevel=0;SkillTarget.Reset();GetWorldTimerManager().ClearTimer(SkillCastTimer);
    S->StatsChanged.Broadcast();S->ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("[CelestBuff] nr=%d rank=%d mana=%g duration=%g"),Number,Skill->LearnedLevel,R.Mana,R.DurationSeconds);
}

void ACelestCharacter::MulticastMovementBuffActivated_Implementation()
{
    UE_LOG(LogTemp,Display,TEXT("[CelestBuffVisual] activation netmode=%d"),int32(GetNetMode()));
    if(GetNetMode()==NM_DedicatedServer)return;
    if(auto* Visual=GetWorld()->SpawnActor<ACelestMovementBuffVisual>())Visual->Start(this);
    // Reuse the approved clip at half a second, without adding a gameplay lock.
    if(auto* Instance=GetMesh()->GetAnimInstance())
        if(auto* Animation=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Combat/Animations/Prototypes/A_SelfBuffGather_Draft.A_SelfBuffGather_Draft"),nullptr,LOAD_NoWarn))
            SelfBuffMontage=Instance->PlaySlotAnimationAsDynamicMontage(Animation,TEXT("DefaultSlot"),.03f,.08f,2.f);
}

void ACelestCharacter::MulticastBodyBuffActivated_Implementation(uint8 Style)
{
    if(GetNetMode()==NM_DedicatedServer||Style<uint8(ECelestBodyBuffStyle::Attack)||Style>uint8(ECelestBodyBuffStyle::Guard))return;
    if(auto* Visual=GetWorld()->SpawnActor<ACelestBodyBuffVisual>())Visual->Start(this,ECelestBodyBuffStyle(Style));
    if(auto* Instance=GetMesh()->GetAnimInstance())
        if(auto* Animation=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Combat/Animations/Prototypes/A_PhysicalBuffBrace_Draft.A_PhysicalBuffBrace_Draft"),nullptr,LOAD_NoWarn))
            SelfBuffMontage=Instance->PlaySlotAnimationAsDynamicMontage(Animation,TEXT("DefaultSlot"),.03f,.08f,1.8f);
}
