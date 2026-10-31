#include "CelestCreature.h"
#include "CelestPlayerState.h"
#include "CelestCombatHit.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "GameFramework/Controller.h"

void ACelestCreature::StartReplayMark(const FDamageEvent& Event,AController* SourceController)
{
    if(!HasAuthority()||!IsAlive()||!SourceController||!Event.IsOfType(FCelestDamageEvent::ClassID))return;
    const auto& Hit=static_cast<const FCelestDamageEvent&>(Event);const auto& E=Hit.HitEffects;
    auto* S=SourceController->GetPlayerState<ACelestPlayerState>();
    if(Hit.bReplay||Hit.bPeriodic||!E.IsValid()||E.ReplaySeconds<=0||E.ReplayFraction<=0||!S||!S->bCharacterLoaded||S->bDead||CelestCombat::RandomRoll()>=E.ReplayChance)return;
    ReplayMarks.RemoveAll([&](const auto& M){return M.Source==S&&M.Number==Hit.SkillNumber;});
    if(ReplayMarks.Num()>=64)return;
    FReplayMark M;M.Source=S;M.Controller=SourceController;M.LifeId=S->CombatLifeId;M.Number=Hit.SkillNumber;
    M.Fraction=E.ReplayFraction;M.Until=CelestDebuffs::Now(this)+E.ReplaySeconds;
    FCelestDebuffSpec D;D.Key=TEXT("collected-damage-replay");D.Kind=TEXT("replay");D.Value=E.ReplayFraction;D.Seconds=E.ReplaySeconds;
    if(!ApplyDebuffEffect(Hit.SkillNumber,S,SourceController,D))return;
    ReplayMarks.Add(M);
    if(!GetWorldTimerManager().IsTimerActive(ReplayTimer))GetWorldTimerManager().SetTimer(ReplayTimer,this,&ACelestCreature::ProcessReplayMarks,.05f,true);
}
void ACelestCreature::CollectReplayDamage(double ActualHealthDamage,const FDamageEvent& Event,AController* SourceController)
{
    if(!HasAuthority()||!SourceController||ActualHealthDamage<=0||!FMath::IsFinite(ActualHealthDamage))return;
    if(Event.IsOfType(FCelestDamageEvent::ClassID)&&static_cast<const FCelestDamageEvent&>(Event).bReplay)return;
    auto* S=SourceController->GetPlayerState<ACelestPlayerState>();const double Now=CelestDebuffs::Now(this);
    for(auto& M:ReplayMarks)if(M.Source==S&&S&&S->bCharacterLoaded&&!S->bDead&&S->CombatLifeId==M.LifeId&&Now<M.Until)
        M.Collected=FMath::Min(1e12,M.Collected+ActualHealthDamage);
}
void ACelestCreature::ProcessReplayMarks()
{
    if(!HasAuthority())return;
    const double Now=CelestDebuffs::Now(this);TArray<FReplayMark> Due;
    for(int32 I=ReplayMarks.Num()-1;I>=0;--I)
    {
        const auto M=ReplayMarks[I];const auto* S=M.Source.Get();
        const bool Valid=IsAlive()&&S&&S->bCharacterLoaded&&!S->bDead&&S->Health.Current>0&&S->CombatLifeId==M.LifeId&&S->GetWorld()==GetWorld();
        if(!Valid||Now+1e-6>=M.Until)
        {
            ReplayMarks.RemoveAt(I);
            Debuffs.RemoveAll([&](const auto& D){return D.Number==M.Number&&D.Source==M.Source.Get()&&D.Kind==TEXT("replay");});
            if(Valid&&M.Collected>0)Due.Add(M);
            OnRep_Debuffs();ForceNetUpdate();
        }
    }
    for(const auto& M:Due)if(IsAlive())
    {
        const double Amount=M.Collected*M.Fraction;auto Hit=CelestCombat::HitEvent({Amount,0});Hit.bReplay=true;Hit.SkillNumber=M.Number;
        TakeDamage(float(Amount),Hit,M.Controller.Get(),M.Source.Get());
    }
    if(ReplayMarks.IsEmpty())GetWorldTimerManager().ClearTimer(ReplayTimer);
}
