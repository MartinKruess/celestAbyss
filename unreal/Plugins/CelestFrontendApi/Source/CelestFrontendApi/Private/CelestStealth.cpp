#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestCharacter.h"
#include "CelestDebuffs.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

void ACelestPlayerState::UpdateStealthPresentation()
{
 StealthActiveUntil=StealthFullAt=StealthRevealEnd=StealthWarmup=0;
 for(const auto& B:ActiveBuffs)if(B.Number==188&&B.Until>GetWorld()->GetTimeSeconds())
 {StealthActiveUntil=B.Until;StealthFullAt=B.StealthReadyAt;StealthRevealEnd=B.StealthRevealUntil;if(const auto* S=Skills.FindByPredicate([](const auto& V){return V.Number==188;}))if(S->MovementBuffRanks.IsValidIndex(B.Level-1))StealthWarmup=S->MovementBuffRanks[B.Level-1].StealthDelaySeconds;break;}
}
bool ACelestPlayerState::IsStealthed() const
{
 const double Now=CelestDebuffs::Now(this);return bCharacterLoaded&&!bDead&&StealthActiveUntil>Now&&StealthFullAt<=Now&&StealthRevealEnd<=Now;
}
bool ACelestPlayerState::IsStealthVisualHidden() const
{
 if(!bCharacterLoaded||bDead)return false;if(IsStealthed())return true;const double Now=CelestDebuffs::Now(this);
 return StealthActiveUntil>Now&&StealthFullAt>Now&&StealthFullAt-Now>StealthWarmup*.5;
}
void ACelestPlayerState::BreakStealth()
{
 if(!HasAuthority())return;
 const bool Removed=ActiveBuffs.RemoveAll([](const auto& B){return B.Number==188;})>0;
 bStealthWasHidden=false;UpdateStealthPresentation();GetWorldTimerManager().ClearTimer(StealthTimer);if(Removed){RefreshMovementBuffs();OnStatsChanged();ForceNetUpdate();}
}
void ACelestPlayerState::ProcessStealth()
{
 if(!HasAuthority())return;if(!bCharacterLoaded||bDead){BreakStealth();return;}
 if(!ActiveBuffs.ContainsByPredicate([](const auto& B){return B.Number==188;})){GetWorldTimerManager().ClearTimer(StealthTimer);bStealthWasHidden=false;return;}
 UpdateStealthPresentation();const bool Hidden=IsStealthed();
 if(Hidden&&!bStealthWasHidden)
 {
  bStealthWasHidden=true;
  AController* Controller=GetPawn()?GetPawn()->GetController():Cast<AController>(GetOwner());
  if(Controller)for(TActorIterator<ACelestCreature> It(GetWorld());It;++It)It->ForgetThreat(Controller);
  RefreshMovementBuffs();OnStatsChanged();ForceNetUpdate();
 }
 else if(!Hidden)bStealthWasHidden=false;
}
void ACelestPlayerState::OnOwnAttackCommitted(int32 Number)
{
 if(!HasAuthority()||!ActiveBuffs.ContainsByPredicate([](const auto& B){return B.Number==188;}))return;
 if(Number==92&&IsStealthed())
 {
  const auto* S=Skills.FindByPredicate([](const auto& V){return V.Number==92;});
  if(S&&S->ProjectileRanks.IsValidIndex(S->LearnedLevel-1))for(auto& B:ActiveBuffs)if(B.Number==188){B.StealthRevealUntil=FMath::Min(B.Until,GetWorld()->GetTimeSeconds()+S->ProjectileRanks[S->LearnedLevel-1].TemporaryRevealSeconds);bStealthWasHidden=false;UpdateStealthPresentation();OnStatsChanged();ForceNetUpdate();return;}
 }
 BreakStealth();
}
void ACelestCharacter::UpdateStealthVisibility()
{
 if(GetNetMode()==NM_DedicatedServer)return;const auto* S=GetPlayerState<ACelestPlayerState>();
 // Owner always sees their own character. Collision remains active for area/random hits.
 const bool Visible=!S||IsLocallyControlled()||!ShouldHideStealthFrom(GetWorld()->GetFirstPlayerController());
 if(GetMesh()->IsVisible()!=Visible)GetMesh()->SetVisibility(Visible,true);
}

bool ACelestCharacter::ShouldHideStealthFrom(AController* Viewer) const
{const auto* S=GetPlayerState<ACelestPlayerState>();return S&&S->IsStealthVisualHidden()&&Viewer!=GetController();}
