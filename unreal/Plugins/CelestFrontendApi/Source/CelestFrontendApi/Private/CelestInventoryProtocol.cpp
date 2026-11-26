#include "CelestInventoryProtocol.h"
#include "Dom/JsonObject.h"

namespace
{
bool Int(const TSharedPtr<FJsonObject>& O,const TCHAR* Key,double Min,double Max,double& V)
{return O->TryGetNumberField(Key,V)&&FMath::IsFinite(V)&&V>=Min&&V<=Max&&FMath::FloorToDouble(V)==V;}
bool Entries(const TSharedPtr<FJsonObject>& O,const TCHAR* Key,TArray<FCelestInventoryEntry>& Out)
{
    const TArray<TSharedPtr<FJsonValue>>* Values;
    if(!O->TryGetArrayField(Key,Values)||Values->Num()>64)return false;
    for(const auto& V:*Values)
    {
        const TSharedPtr<FJsonObject>* E;FCelestInventoryEntry Entry;double Slot,Amount=1;
        if(!V->TryGetObject(E)||!(*E)->TryGetStringField(TEXT("instanceId"),Entry.InstanceId)
            ||!(*E)->TryGetStringField(TEXT("definitionId"),Entry.DefinitionId)||!Int(*E,TEXT("slot"),0,63,Slot)
            ||((*E)->HasField(TEXT("amount"))&&!Int(*E,TEXT("amount"),1,1000000,Amount)))return false;
        Entry.Slot=static_cast<int32>(Slot);Entry.Amount=static_cast<int32>(Amount);Out.Add(Entry);
    }
    return true;
}
TArray<TSharedPtr<FJsonValue>> WriteEntries(const TArray<FCelestInventoryEntry>& Entries)
{
    TArray<TSharedPtr<FJsonValue>> Result;
    for(const auto& E:Entries)
    {auto O=MakeShared<FJsonObject>();O->SetStringField(TEXT("instanceId"),E.InstanceId);O->SetStringField(TEXT("definitionId"),E.DefinitionId);O->SetNumberField(TEXT("slot"),E.Slot);O->SetNumberField(TEXT("amount"),E.Amount);Result.Add(MakeShared<FJsonValueObject>(O));}
    return Result;
}
}
bool CelestInventoryProtocol::Parse(const TSharedPtr<FJsonObject>& Root,const TSharedPtr<FJsonObject>& Character,FCelestInventoryState& Out)
{
    FCelestInventoryState Bag;
    if(Root->HasField(TEXT("itemCatalog")))
    {
        const TArray<TSharedPtr<FJsonValue>>* Items;TSet<FString> Keys;
        if(!Root->TryGetArrayField(TEXT("itemCatalog"),Items)||Items->Num()>4096)return false;
        for(const auto& V:*Items)
        {
            const TSharedPtr<FJsonObject>* O;FCelestItemDefinition D;double Stack,Level;
            if(!V->TryGetObject(O)||!(*O)->TryGetStringField(TEXT("key"),D.Key)||D.Key.IsEmpty()||D.Key.Len()>64||Keys.Contains(D.Key)
                ||!(*O)->TryGetStringField(TEXT("name"),D.Name)||D.Name.Len()>160||!Int(*O,TEXT("stackLimit"),1,1000000,Stack)
                ||!Int(*O,TEXT("minimumLevel"),1,200,Level))return false;
            for(const auto& Pair:{TPair<const TCHAR*,double*>(TEXT("health"),&D.Health),{TEXT("mana"),&D.Mana},{TEXT("cooldownSeconds"),&D.CooldownSeconds}})
                if(!(*O)->TryGetNumberField(Pair.Key,*Pair.Value)||!FMath::IsFinite(*Pair.Value)||*Pair.Value<0||*Pair.Value>1e12)return false;
            if((*O)->HasField(TEXT("thumbnail"))&&(!(*O)->HasTypedField<EJson::String>(TEXT("thumbnail"))||!(*O)->TryGetStringField(TEXT("thumbnail"),D.Thumbnail)||D.Thumbnail.Len()>256))return false;
            if((*O)->HasField(TEXT("thumbnailRegion")))
            {
                const TSharedPtr<FJsonObject>* R;double X,Y,W,H;
                if(!(*O)->TryGetObjectField(TEXT("thumbnailRegion"),R)||!Int(*R,TEXT("x"),0,16384,X)||!Int(*R,TEXT("y"),0,16384,Y)
                    ||!Int(*R,TEXT("width"),1,16384,W)||!Int(*R,TEXT("height"),1,16384,H))return false;
                D.ThumbnailRegion=FVector4(X,Y,W,H);
            }
            double Price=0;
            if((*O)->HasField(TEXT("sellable"))&&!(*O)->TryGetBoolField(TEXT("sellable"),D.bSellable))return false;
            if((*O)->HasField(TEXT("questItem"))&&!(*O)->TryGetBoolField(TEXT("questItem"),D.bQuestItem))return false;
            if((*O)->HasField(TEXT("sellPrice"))&&!Int(*O,TEXT("sellPrice"),0,9007199254740991.,Price))return false;
            D.SellPrice=int64(Price);if(D.bSellable&&(D.bQuestItem||D.SellPrice<=0))return false;
            D.StackLimit=static_cast<int32>(Stack);D.MinimumLevel=static_cast<int32>(Level);Bag.Definitions.Add(D);Keys.Add(D.Key);
        }
    }
    if(Character->HasField(TEXT("inventoryState")))
    {
        const TSharedPtr<FJsonObject>* O;const TArray<TSharedPtr<FJsonValue>>* Bindings;double Capacity;
        if(!Character->TryGetObjectField(TEXT("inventoryState"),O)||!Int(*O,TEXT("capacity"),64,64,Capacity)
            ||!Entries(*O,TEXT("entries"),Bag.Entries)||!(*O)->TryGetArrayField(TEXT("toolbar"),Bindings)||Bindings->Num()!=10)return false;
        for(int32 I=0;I<10;++I)if(!(*Bindings)[I]->TryGetString(Bag.Toolbar[I]))return false;
        if((*O)->HasField(TEXT("storageEntries"))&&!Entries(*O,TEXT("storageEntries"),Bag.StorageEntries))return false;
        double Gold=0,Stored=0;
        if(((*O)->HasField(TEXT("gold"))&&!Int(*O,TEXT("gold"),0,9007199254740991.,Gold))
            ||((*O)->HasField(TEXT("storageGold"))&&!Int(*O,TEXT("storageGold"),0,9007199254740991.,Stored)))return false;
        Bag.Gold=static_cast<int64>(Gold);Bag.StorageGold=static_cast<int64>(Stored);
        double Bronze=0,StoredSilver=0;
        constexpr int32 MaxRemainder=FCelestInventoryState::BronzePerGold-1;
        if (((*O)->HasField(TEXT("bronzeRemainder"))&&!Int(*O,TEXT("bronzeRemainder"),0,MaxRemainder,Bronze))
            || ((*O)->HasField(TEXT("storageSilver"))&&!Int(*O,TEXT("storageSilver"),0,FCelestInventoryState::SilverPerGold-1,StoredSilver))) return false;
        Bag.BronzeRemainder=static_cast<int32>(Bronze);
        Bag.StorageSilver=static_cast<int32>(StoredSilver);
        if((*O)->HasField(TEXT("cooldowns")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Times;TSet<FString> Seen;
            if(!(*O)->TryGetArrayField(TEXT("cooldowns"),Times)||Times->Num()>Bag.Definitions.Num())return false;
            for(const auto& V:*Times)
            {const TSharedPtr<FJsonObject>* C;FCelestItemCooldown Cool;double Until;
                if(!V->TryGetObject(C)||!(*C)->TryGetStringField(TEXT("definitionId"),Cool.DefinitionId)||!Bag.Definition(Cool.DefinitionId)||Seen.Contains(Cool.DefinitionId)||!Int(*C,TEXT("untilUtc"),0,9007199254740991.,Until))return false;
                Cool.UntilUtc=static_cast<int64>(Until);Bag.Cooldowns.Add(Cool);Seen.Add(Cool.DefinitionId);}
        }
    }
    if(!Bag.IsValid())return false;
    Out=MoveTemp(Bag);return true;
}
TSharedPtr<FJsonObject> CelestInventoryProtocol::Serialize(const FCelestInventoryState& Bag)
{
    auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("capacity"),64);
    O->SetArrayField(TEXT("entries"),WriteEntries(Bag.Entries));O->SetArrayField(TEXT("storageEntries"),WriteEntries(Bag.StorageEntries));
    TArray<TSharedPtr<FJsonValue>> Bindings;for(const auto& Id:Bag.Toolbar)Bindings.Add(MakeShared<FJsonValueString>(Id));O->SetArrayField(TEXT("toolbar"),Bindings);
    O->SetNumberField(TEXT("gold"),Bag.Gold);O->SetNumberField(TEXT("storageGold"),Bag.StorageGold);
    if (Bag.BronzeRemainder) O->SetNumberField(TEXT("bronzeRemainder"),Bag.BronzeRemainder);
    if (Bag.StorageSilver) O->SetNumberField(TEXT("storageSilver"),Bag.StorageSilver);
    TArray<TSharedPtr<FJsonValue>> Cooldowns;
    for(const auto& C:Bag.Cooldowns){auto V=MakeShared<FJsonObject>();V->SetStringField(TEXT("definitionId"),C.DefinitionId);V->SetNumberField(TEXT("untilUtc"),C.UntilUtc);Cooldowns.Add(MakeShared<FJsonValueObject>(V));}
    O->SetArrayField(TEXT("cooldowns"),Cooldowns);return O;
}
