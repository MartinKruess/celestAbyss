#pragma once
#include "CoreMinimal.h"

namespace CelestClasses
{
    FString LineageKey(const FString& Name);
    FString DisplayName(const FString& Name,bool bAdvanced=false);
    bool IsAdvanced(int32 HighestLevel,const TArray<FString>& CompletedQuests);
}
