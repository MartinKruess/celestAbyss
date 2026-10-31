#pragma once
#include "CelestInventoryTypes.h"

namespace CelestLoot
{
    // There is no active-quest/objective runtime yet. Do not manufacture quest
    // eligibility from an item flag or from the skill-unlock test station.
    // Replace this denial with the matching active objective check when it exists.
    inline bool MayReceiveWorldDrop(const FCelestItemDefinition& Item){return !Item.bQuestItem;}
}
