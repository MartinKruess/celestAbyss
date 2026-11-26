#pragma once
#include "CoreMinimal.h"
#include "CelestInventoryTypes.generated.h"

UENUM(BlueprintType)
enum class ECelestItemCategory : uint8 { Other, Equipment, Material };

// Master item data is supplied by the backend catalog; an inventory instance only references its key.
USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestItemDefinition
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) FString Key;
    UPROPERTY(BlueprintReadOnly) FString Name;
    UPROPERTY(BlueprintReadOnly) FString Thumbnail;
    UPROPERTY(BlueprintReadOnly) FVector4 ThumbnailRegion=FVector4(0,0,0,0);
    UPROPERTY(BlueprintReadOnly) int32 StackLimit=1;
    UPROPERTY(BlueprintReadOnly) int32 MinimumLevel=1;
    UPROPERTY(BlueprintReadOnly) double Health=0;
    UPROPERTY(BlueprintReadOnly) double Mana=0;
    UPROPERTY(BlueprintReadOnly) double CooldownSeconds=0;
    UPROPERTY(BlueprintReadOnly) bool bSellable=false;
    UPROPERTY(BlueprintReadOnly) bool bQuestItem=false;
    UPROPERTY(BlueprintReadOnly) int64 SellPrice=0;
};

USTRUCT()
struct FCelestItemCooldown
{
    GENERATED_BODY()
    UPROPERTY() FString DefinitionId;
    UPROPERTY() int64 UntilUtc=0;
};

USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestInventoryEntry
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) FString InstanceId;
    UPROPERTY(BlueprintReadOnly) FString DefinitionId = TEXT("item-x");
    UPROPERTY(BlueprintReadOnly) int32 Slot = -1;
    UPROPERTY(BlueprintReadOnly) int32 Amount = 1;
    // Presentation metadata supplied by the authoritative item catalog; Item X is Other.
    UPROPERTY(BlueprintReadOnly) ECelestItemCategory Category = ECelestItemCategory::Other;
};

USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestInventoryState
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) TArray<FCelestInventoryEntry> Entries;
    UPROPERTY(BlueprintReadOnly) TArray<FString> Toolbar;
    UPROPERTY(BlueprintReadOnly) TArray<FCelestInventoryEntry> StorageEntries;
    UPROPERTY(BlueprintReadOnly) TArray<FCelestItemDefinition> Definitions;
    UPROPERTY(BlueprintReadOnly) int64 Gold=0;
    UPROPERTY(BlueprintReadOnly) int64 StorageGold=0;
    UPROPERTY(BlueprintReadOnly) int32 BronzeRemainder=0;
    UPROPERTY(BlueprintReadOnly) int32 StorageSilver=0;
    UPROPERTY() TArray<FCelestItemCooldown> Cooldowns;
    UPROPERTY() int32 Revision=0; // Owning-client action precondition; not a second persisted truth.
    static constexpr int32 Capacity = 64;
    static constexpr int32 Columns = 8;
    static constexpr int32 BronzePerSilver = 100;
    static constexpr int32 SilverPerGold = 100;
    static constexpr int32 BronzePerGold = BronzePerSilver * SilverPerGold;
    static constexpr int64 MaxGold = 9007199254740991LL;
    FCelestInventoryState() { Toolbar.SetNum(10); }
    bool AddItemX(const FString& InstanceId);
    const FCelestItemDefinition* Definition(const FString& Key) const;
    bool AddItem(const FString& Key,int32 Amount);
    bool ConsumeOne(const FString& Id);
    bool Sell(const FString& Id,int32 Amount);
    bool Transfer(const FString& Id,bool bDeposit,int32 Amount);
    bool TransferGold(bool bDeposit,int64 Amount,int32 Silver=0);
    bool Move(const FString& Id,int32 Slot,bool bStorage=false);
    bool Split(const FString& Id,bool bStorage,int32 Amount,int32 Slot);
    bool CompactStorage();
    bool AssignItem(const FString& InstanceId, int32 Bar, int32 Index, bool bLocked);
    bool IsValid() const;
    bool Compact();
    TArray<int32> VisibleSlots(ECelestItemCategory Category, bool bFiltered) const;
};
