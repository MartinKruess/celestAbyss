#include "CelestCombatSource.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCombatHit.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"

void FCelestCombatSource::Capture(APawn* Pawn)
{
    *this={};if(!IsValid(Pawn))return;
    Controller=Pawn->GetController();State=Pawn->GetPlayerState<ACelestPlayerState>();
    if(const auto* S=State.Get();S&&S->bCharacterLoaded)
    {LifeId=S->CombatLifeId;Level=S->Progress.Level;Ratings=CelestCombat::PlayerRatings(S->Stats);bHasRatings=Cast<ACelestPlayerController>(Controller.Get())!=nullptr;}
}
bool FCelestCombatSource::IsParticipationActive() const
{const auto* S=State.Get();return S&&S->bCharacterLoaded&&S->CombatLifeId==LifeId;}
AController* FCelestCombatSource::ActiveController() const
{
    const auto* S=State.Get();auto* C=Controller.Get();
    return IsParticipationActive()&&C&&C->GetPlayerState<ACelestPlayerState>()==S?C:nullptr;
}
void FCelestCombatSource::Apply(FCelestDamageEvent& Event) const
{
    if(bHasRatings){Event.AttackerLevel=Level;Event.bHasAttackerRatings=true;Event.AttackerRatings=Ratings;}
    if(!IsParticipationActive()){Event.PassiveSource.Reset();Event.PassiveActionId=0;}
}
