#include "CelestDebuffs.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "CelestCombatHit.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"

bool FCelestDebuffSpec::IsValid() const
{
    for(double V:{Value,Seconds,Chance,Interval,FirstTick})if(!FMath::IsFinite(V)||V<0||V>1e9)return false;
    if(Key.IsNone()||Key.ToString().Len()>96||Seconds<=0||Seconds>86400||Chance>1||Interval<=0||FirstTick<=0)return false;
    if(Kind==TEXT("stat"))return Value<=1&&(Stat==TEXT("physicalAttack")||Stat==TEXT("magicalAttack")||Stat==TEXT("physicalDefense")||Stat==TEXT("magicalDefense")||Stat==TEXT("attackSpeed")||Stat==TEXT("movementSpeed"));
    return Kind==TEXT("dot")||(Value<=1&&(Kind==TEXT("root")||Kind==TEXT("stun")||Kind==TEXT("dazed")||Kind==TEXT("freeze")||Kind==TEXT("paralysis")||Kind==TEXT("spellSuppression")||Kind==TEXT("reduction")));
}

bool CelestDebuffs::Apply(TArray<FCelestCreatureDebuff>& List,int32 Number,AActor* Actor,AController* Instigator,const FCelestDebuffSpec& Spec,double Now)
{
    if(Number<1||!IsValid(Actor)||!Spec.IsValid()||!FMath::IsFinite(Now))return false;
    auto* S=Cast<ACelestPlayerState>(Actor);
    if(auto* Pawn=Cast<APawn>(Actor))S=Pawn->GetPlayerState<ACelestPlayerState>();
    if(S&&!S->bCharacterLoaded)return false;
    AActor* Identity=S?static_cast<AActor*>(S):Actor;
    auto* D=List.FindByPredicate([&](const auto& V){return V.Number==Number&&V.Key==Spec.Key&&V.SourceActor==Identity;});
    if(!D){if(List.Num()>=64)return false;D=&List.AddDefaulted_GetRef();D->NextTick=Now+Spec.FirstTick;}
    else if(D->Until<Now)D->NextTick=Now+Spec.FirstTick;
    D->Number=Number;D->Key=Spec.Key;D->Source=S;D->SourceActor=Identity;D->Instigator=Instigator;
    D->SourceName=S?S->Character.CharacterName:Actor->GetName();
    D->SourceLevel=S?S->Progress.Level:Cast<ACelestCreature>(Actor)?Cast<ACelestCreature>(Actor)->Level:1;
    D->Kind=Spec.Kind;D->Stat=Spec.Stat;D->Value=Spec.Value;D->Until=Now+Spec.Seconds;D->Interval=Spec.Interval;
    D->DamagePerTick=Spec.Kind==TEXT("dot")?Spec.Value:0;
    D->bStun=Spec.Kind==TEXT("stun")||Spec.Kind==TEXT("dazed")||Spec.Kind==TEXT("freeze")||Spec.Kind==TEXT("paralysis");
    D->AttackSlow=0;D->MovementSlow=0;
    return true;
}
double CelestDebuffs::Reduction(const TArray<FCelestCreatureDebuff>& List,FName Stat,double Now)
{
    TMap<int32,double> BySkill;
    for(const auto& D:List)if(D.Until>Now)
    {
        double Value=D.Kind==TEXT("stat")&&D.Stat==Stat?D.Value:0;
        if(Stat==TEXT("attackSpeed"))Value=FMath::Max(Value,D.AttackSlow);
        if(Stat==TEXT("movementSpeed"))Value=FMath::Max(Value,D.MovementSlow);
        if(Stat==TEXT("damageReduction")&&D.Kind==TEXT("reduction"))Value=D.Value;
        BySkill.FindOrAdd(D.Number)=FMath::Max(BySkill.FindRef(D.Number),Value);
    }
    double Total=0;for(const auto& P:BySkill)Total+=P.Value;
    return FMath::Clamp(Total,0.,1.);
}
bool CelestDebuffs::Control(const TArray<FCelestCreatureDebuff>& List,FName Kind,double Now)
{return List.ContainsByPredicate([=](const auto& D){return D.Until>Now&&D.Kind==Kind;});}
bool CelestDebuffs::Stunned(const TArray<FCelestCreatureDebuff>& List,double Now)
{return List.ContainsByPredicate([=](const auto& D){return D.Until>Now&&D.bStun;});}

void CelestDebuffs::ApplyHitEffects(AActor* Target,AActor* Source,AController* Instigator,int32 Number,const TArray<FCelestDebuffSpec>& Effects)
{
    if(!IsValid(Target)||!Target->HasAuthority()||!IsValid(Source)||Number<1||Effects.Num()>16)return;
    TMap<FName,bool> Groups;
    for(const auto& E:Effects)
    {
        if(!E.IsValid())continue;
        const FName Group=E.Group.IsNone()?E.Key:E.Group;
        if(!Groups.Contains(Group))
        {
            const auto* Parent=Effects.FindByPredicate([&](const auto& V){return V.Key==Group;});
            Groups.Add(Group,CelestCombat::RandomRoll()<(Parent?Parent->Chance:E.Chance));
        }
        if(!Groups[Group])continue;
        auto Guaranteed=E;Guaranteed.Chance=1;
        if(auto* C=Cast<ACelestCreature>(Target))C->ApplyDebuffEffect(Number,Source,Instigator,Guaranteed);
        else if(auto* S=Cast<ACelestPlayerState>(Target))S->ApplyDebuffEffect(Number,Source,Instigator,Guaranteed);
    }
}

double CelestDebuffs::Now(const AActor* Actor)
{auto* W=Actor->GetWorld();return W->GetGameState()?W->GetGameState()->GetServerWorldTimeSeconds():W->GetTimeSeconds();}
