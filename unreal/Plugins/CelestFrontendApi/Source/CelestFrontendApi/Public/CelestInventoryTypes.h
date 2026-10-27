#pragma once
#include "CoreMinimal.h"
#include "CelestInventoryTypes.generated.h"

UENUM(BlueprintType)
enum class ECelestItemCategory : uint8 { Other, Equipment, Material };

USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestInventoryEntry
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) FString InstanceId;
    UPROPERTY(BlueprintReadOnly) FString DefinitionId = TEXT("item-x");
    UPROPERTY(BlueprintReadOnly) int32 Slot = -1;
    // Presentation metadata supplied by the authoritative item catalog; Item X is Other.
    UPROPERTY(BlueprintReadOnly) ECelestItemCategory Category = ECelestItemCategory::Other;
};

USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestInventoryState
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) TArray<FCelestInventoryEntry> Entries;
    UPROPERTY(BlueprintReadOnly) TArray<FString> Toolbar;
    static constexpr int32 Capacity = 64;
    static constexpr int32 Columns = 8;
    FCelestInventoryState() { Toolbar.SetNum(10); }
    bool AddItemX(const FString& InstanceId);
    bool AssignItem(const FString& InstanceId, int32 Bar, int32 Index, bool bLocked);
    bool IsValid() const;
    bool Compact();
    TArray<int32> VisibleSlots(ECelestItemCategory Category, bool bFiltered) const;
};
