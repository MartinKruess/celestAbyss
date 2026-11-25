#include "CelestCreature.h"
#include "CelestDevMap.h"
#include "CelestDevMonster.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"
void ACelestCreature::ForgetThreat(AController* Source){if(HasAuthority())Threat.Remove(Source);}
void ACelestCreature::AddThreat(AController* Source,double Amount,bool bFromDamage)
{
    if (CelestDevMap::IsInTown(this) || CelestDevMap::IsInTown(Source ? Source->GetPawn() : nullptr))
        return;
 if(!HasAuthority()||!IsAlive()||!IsValid(Source)||Source->GetWorld()!=GetWorld()||!FMath::IsFinite(Amount)||Amount<=0)return;
 auto* S=Source->GetPlayerState<ACelestPlayerState>();if(!S||!S->bCharacterLoaded||S->bDead||S->Health.Current<=0)return;
 HighestThreatTarget();if(Threat.Num()>=128&&!Threat.Contains(Source))return;
 auto& Entry=Threat.FindOrAdd(Source);if(Entry.LifeId!=S->CombatLifeId)Entry.Value=0;Entry.LifeId=S->CombatLifeId;
 Entry.Value=FMath::Min(1e15,Entry.Value+Amount*(bFromDamage?S->DamageThreatMultiplier():1));
}
AController* ACelestCreature::HighestThreatTarget()
{
 AController* Best=nullptr;double Most=-1;
 for(auto It=Threat.CreateIterator();It;++It){auto* C=It.Key().Get();auto* S=C?C->GetPlayerState<ACelestPlayerState>():nullptr;if(!S||!S->bCharacterLoaded||S->bDead||S->Health.Current<=0||!C->GetPawn()||It.Value().LifeId!=S->CombatLifeId){It.RemoveCurrent();continue;}if(S->IsStealthed())continue;if(It.Value().Value>Most){Most=It.Value().Value;Best=C;}}
 const double Now=GetWorld()->GetTimeSeconds();double LastUntil=0;
 for(const auto& D:Debuffs)if(D.Kind==TEXT("taunt")&&D.Until>Now&&D.Until>=LastUntil&&D.Instigator.IsValid())
 {auto* S=D.Instigator->GetPlayerState<ACelestPlayerState>();if(S&&S->bCharacterLoaded&&!S->bDead&&!S->IsStealthed()&&S->Health.Current>0&&D.Instigator->GetPawn()){Best=D.Instigator.Get();LastUntil=D.Until;}}
 return Best;
}
void ACelestDevMonster::AddThreat(AController* Source,double Amount,bool bFromDamage)
{
 if(Behavior==ECelestDevMonsterState::Returning||!Source||!Source->GetPawn()||CelestDevMap::IsInTown(Source->GetPawn()))return;
 Super::AddThreat(Source,Amount,bFromDamage);
 if(auto* PC=Cast<ACelestPlayerController>(HighestThreatTarget()))if(PC!=Enemy.Get())Engage(PC);
}

void ACelestDevMonster::ForgetThreat(AController* Source)
{
 Super::ForgetThreat(Source);if(Enemy.Get()!=Source)return;
 if(auto* Next=Cast<ACelestPlayerController>(HighestThreatTarget()))Engage(Next);else ReturnHome();
}
