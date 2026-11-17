#pragma once
#include "CoreMinimal.h"
#include "CelestInventoryTypes.h"
class FJsonObject;
namespace CelestInventoryProtocol
{
    bool Parse(const TSharedPtr<FJsonObject>& Root,const TSharedPtr<FJsonObject>& Character,FCelestInventoryState& Out);
    TSharedPtr<FJsonObject> Serialize(const FCelestInventoryState& Bag);
}
