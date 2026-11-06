#include "CelestInteraction.h"
#include "CelestGameMode.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"

ACelestPlayerState* ACelestGameMode::InteractionPlayer(ACelestPlayerController* PC,bool bRequireAlive) const
{
    if(!IsValid(PC))return nullptr;
    const auto* Record=Connections.Find(PC);auto* State=PC->GetPlayerState<ACelestPlayerState>();
    return Record&&!Record->bLeaving&&State&&State->bCharacterLoaded&&(!bRequireAlive||(!State->bDead&&State->Health.Current>0))?State:nullptr;
}
void ACelestGameMode::CompleteInventoryMutation(ACelestPlayerController* PC,bool bIncrementRevision)
{
    auto* State=InteractionPlayer(PC,false);if(!State)return;
    if(bIncrementRevision)++State->Progress.Inventory.Revision;
    State->StatsChanged.Broadcast();State->ForceNetUpdate();SaveInventoryChange(PC);
}
