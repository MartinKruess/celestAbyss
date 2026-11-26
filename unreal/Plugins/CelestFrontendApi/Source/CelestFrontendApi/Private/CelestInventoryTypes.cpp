#include "CelestInventoryTypes.h"
#include "CelestCompanionState.h"

namespace { bool ValidId(const FString& Id)
{
    if (Id.Len() != 32) return false;
    for (TCHAR C : Id) if (!(C >= '0' && C <= '9') && !(C >= 'a' && C <= 'f')) return false;
    return true;
} }
bool FCelestInventoryState::Sell(const FString& Id,int32 Amount)
{
    if(!IsValid()||Amount<=0)return false;
    const auto* Entry=Entries.FindByPredicate([&](const auto& E){return E.InstanceId==Id;});
    const auto* Spec=Entry?Definition(Entry->DefinitionId):nullptr;
    if(!Spec||!Spec->bSellable||Spec->bQuestItem||Spec->SellPrice<=0||Amount>Entry->Amount
        ||Spec->SellPrice>(9007199254740991LL-Gold)/Amount)return false;
    auto Copy=*this;const int64 Proceeds=Spec->SellPrice*Amount;
    auto& Sold=*Copy.Entries.FindByPredicate([&](const auto& E){return E.InstanceId==Id;});Sold.Amount-=Amount;
    if(Sold.Amount==0){Copy.Entries.RemoveAll([&](const auto& E){return E.InstanceId==Id;});for(auto& Binding:Copy.Toolbar)if(Binding==Id)Binding.Empty();}
    Copy.Gold+=Proceeds;if(!Copy.IsValid())return false;*this=MoveTemp(Copy);return true;
}
bool FCelestInventoryState::IsValid() const
{
    if (Entries.Num() > Capacity || StorageEntries.Num()>Capacity || Toolbar.Num() != 10
        || Gold<0 || StorageGold<0 || Gold>MaxGold || StorageGold>MaxGold
        || BronzeRemainder<0 || BronzeRemainder>=BronzePerGold
        || StorageSilver<0 || StorageSilver>=SilverPerGold) return false;
    TSet<FString> Ids, Bound; TSet<int32> Slots;
    for (const auto& Entry : Entries)
    {
        const auto* Spec=Definition(Entry.DefinitionId);
        if (!ValidId(Entry.InstanceId) || !Spec || Entry.Amount<1 || Entry.Amount>Spec->StackLimit || Entry.Slot < 0 || Entry.Slot >= Capacity
            || Ids.Contains(Entry.InstanceId) || Slots.Contains(Entry.Slot)) return false;
        Ids.Add(Entry.InstanceId); Slots.Add(Entry.Slot);
    }
    for (const auto& Id : Toolbar) if (!Id.IsEmpty())
    { if (!Ids.Contains(Id) || Bound.Contains(Id)) return false; Bound.Add(Id); }
    Slots.Empty();
    for(const auto& Entry:StorageEntries)
    {
        const auto* Spec=Definition(Entry.DefinitionId);
        if(!ValidId(Entry.InstanceId) || !Spec || Entry.Amount<1 || Entry.Amount>Spec->StackLimit
            || Entry.Slot<0 || Entry.Slot>=Capacity || Ids.Contains(Entry.InstanceId) || Slots.Contains(Entry.Slot)) return false;
        Ids.Add(Entry.InstanceId); Slots.Add(Entry.Slot);
    }
    return true;
}
const FCelestItemDefinition* FCelestInventoryState::Definition(const FString& Key) const
{
    static const FCelestItemDefinition Legacy=[](){ FCelestItemDefinition D;D.Key=TEXT("item-x");D.Name=TEXT("Item X");return D;}();
    if(Key==Legacy.Key) return &Legacy;
    return Definitions.FindByPredicate([&](const auto& D){return D.Key==Key;});
}
bool FCelestInventoryState::AddItem(const FString& Key,int32 Count)
{
    const auto* Spec=Definition(Key);
    if(!Spec || Count<1 || Count>1000000 || !IsValid()) return false;
    auto Copy=*this; int32 Remaining=Count;
    for(auto& Entry:Copy.Entries) if(Entry.DefinitionId==Key)
    { const int32 Added=FMath::Min(Remaining,Spec->StackLimit-Entry.Amount);Entry.Amount+=Added;Remaining-=Added; }
    for(int32 Slot=0;Remaining>0 && Slot<Capacity;++Slot)
        if(!Copy.Entries.ContainsByPredicate([&](const auto& E){return E.Slot==Slot;}))
        { FCelestInventoryEntry E;E.InstanceId=FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower();E.DefinitionId=Key;E.Slot=Slot;E.Amount=FMath::Min(Remaining,Spec->StackLimit);Remaining-=E.Amount;Copy.Entries.Add(E); }
    if(Remaining || !Copy.IsValid()) return false;
    *this=MoveTemp(Copy);return true;
}
bool FCelestInventoryState::ConsumeOne(const FString& Id)
{
    if(!IsValid()) return false;
    auto* E=Entries.FindByPredicate([&](const auto& V){return V.InstanceId==Id;});
    if(!E) return false;
    if(--E->Amount==0) { Entries.RemoveAll([&](const auto& V){return V.InstanceId==Id;});for(auto& B:Toolbar) if(B==Id) B.Reset(); }
    return true;
}
bool FCelestInventoryState::Transfer(const FString& Id,bool bDeposit,int32 Count)
{
    if(!IsValid() || Count<1) return false;
    auto Copy=*this;
    auto& Source=bDeposit?Copy.Entries:Copy.StorageEntries;
    auto& Dest=bDeposit?Copy.StorageEntries:Copy.Entries;
    auto* E=Source.FindByPredicate([&](const auto& V){return V.InstanceId==Id;});
    if(!E || Count>E->Amount) return false;
    const auto DefinitionId=E->DefinitionId; const int32 Limit=Copy.Definition(DefinitionId)->StackLimit;
    int32 Remaining=Count;
    for(auto& D:Dest) if(D.DefinitionId==DefinitionId)
    {const int32 Added=FMath::Min(Remaining,Limit-D.Amount);D.Amount+=Added;Remaining-=Added;}
    for(int32 Slot=0;Remaining && Slot<Capacity;++Slot) if(!Dest.ContainsByPredicate([&](const auto& D){return D.Slot==Slot;}))
    {auto New=*E;if(!CelestCompanions::IsCard(DefinitionId))New.InstanceId=FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower();New.Slot=Slot;New.Amount=FMath::Min(Remaining,Limit);Remaining-=New.Amount;Dest.Add(New);}
    if(Remaining) return false;
    E->Amount-=Count;
    if(E->Amount==0)
    {Source.RemoveAll([&](const auto& V){return V.InstanceId==Id;});if(bDeposit)for(auto& B:Copy.Toolbar)if(B==Id)B.Reset();}
    if(!Copy.IsValid()) return false;
    *this=MoveTemp(Copy);return true;
}
bool FCelestInventoryState::TransferGold(bool bDeposit,int64 Amount,int32 Silver)
{
    if (Amount<0 || Amount>MaxGold || Silver<0 || Silver>=SilverPerGold
        || (Amount==0 && Silver==0) || !IsValid()) return false;

    int64& FromGold=bDeposit?Gold:StorageGold;
    int64& ToGold=bDeposit?StorageGold:Gold;
    int32 BagSilver=BronzeRemainder/BronzePerSilver;
    int32& FromSilver=bDeposit?BagSilver:StorageSilver;
    int32& ToSilver=bDeposit?StorageSilver:BagSilver;
    const int32 Borrow=FromSilver<Silver ? 1 : 0;
    const int32 Carry=(ToSilver+Silver)/SilverPerGold;
    if (FromGold<Amount+Borrow || ToGold>MaxGold-Amount-Carry) return false;

    FromGold-=Amount+Borrow;
    FromSilver+=Borrow*SilverPerGold-Silver;
    ToGold+=Amount+Carry;
    ToSilver=(ToSilver+Silver)%SilverPerGold;
    BronzeRemainder=BagSilver*BronzePerSilver+BronzeRemainder%BronzePerSilver;
    return true;
}
bool FCelestInventoryState::Move(const FString& Id,int32 Slot,bool bStorage)
{
    if(!IsValid() || Slot<0 || Slot>=Capacity) return false;
    auto Copy=*this;auto& Items=bStorage?Copy.StorageEntries:Copy.Entries;
    auto* E=Items.FindByPredicate([&](const auto& V){return V.InstanceId==Id;});if(!E)return false;
    auto* Other=Items.FindByPredicate([&](const auto& V){return V.Slot==Slot;});
    if(Other==E)return false;
    if(Other&&Other->DefinitionId==E->DefinitionId)
    {
        const int32 Count=FMath::Min(E->Amount,Copy.Definition(E->DefinitionId)->StackLimit-Other->Amount);
        if(Count<=0)return false;
        Other->Amount+=Count;E->Amount-=Count;
        if(E->Amount==0)
        {
            const FString DestinationId=Other->InstanceId;
            if(!bStorage)for(auto& B:Copy.Toolbar)if(B==Id){if(Copy.Toolbar.Contains(DestinationId))B.Reset();else B=DestinationId;}
            Items.RemoveAll([&](const auto& V){return V.InstanceId==Id;});
        }
    }
    else {if(Other)Other->Slot=E->Slot;E->Slot=Slot;}
    if(!Copy.IsValid())return false;*this=MoveTemp(Copy);return true;
}
bool FCelestInventoryState::AddItemX(const FString& Id)
{
    if (!IsValid() || !ValidId(Id) || Entries.Num() >= Capacity || Entries.ContainsByPredicate([&](const auto& E) { return E.InstanceId == Id; })) return false;
    for (int32 Index = 0; Index < Capacity; ++Index) if (!Entries.ContainsByPredicate([&](const auto& E) { return E.Slot == Index; }))
    { FCelestInventoryEntry Entry; Entry.InstanceId = Id; Entry.Slot = Index; Entries.Add(Entry); return true; }
    return false;
}
bool FCelestInventoryState::Split(const FString& Id,bool bStorage,int32 Count,int32 Slot)
{
    if(!IsValid()||Count<1||Slot<0||Slot>=Capacity)return false;
    auto Copy=*this;auto& Items=bStorage?Copy.StorageEntries:Copy.Entries;
    auto* Source=Items.FindByPredicate([&](const auto& E){return E.InstanceId==Id;});
    if(!Source||Count>=Source->Amount||Items.ContainsByPredicate([&](const auto& E){return E.Slot==Slot;}))return false;
    auto New=*Source;Source->Amount-=Count;New.Amount=Count;New.Slot=Slot;New.InstanceId=FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower();Items.Add(New);
    if(!Copy.IsValid())return false;*this=MoveTemp(Copy);return true;
}
namespace
{
bool CompactStacks(FCelestInventoryState& State,bool bStorage)
{
    if(!State.IsValid())return false;
    auto Copy=State;auto& Packed=bStorage?Copy.StorageEntries:Copy.Entries;
    Packed.Sort([](const auto& A,const auto& B){return A.Slot<B.Slot;});bool Changed=false;
    for(int32 I=0;I<Packed.Num();++I)
    {
        auto& Destination=Packed[I];if(Destination.Amount<=0)continue;
        const int32 Limit=Copy.Definition(Destination.DefinitionId)->StackLimit;
        for(int32 J=I+1;J<Packed.Num()&&Destination.Amount<Limit;++J)
        {
            auto& Source=Packed[J];if(Source.Amount<=0||Source.DefinitionId!=Destination.DefinitionId)continue;
            const int32 Count=FMath::Min(Source.Amount,Limit-Destination.Amount);
            Destination.Amount+=Count;Source.Amount-=Count;Changed=true;
            if(Source.Amount==0&&!bStorage)
                for(auto& Binding:Copy.Toolbar)if(Binding==Source.InstanceId)
                {if(Copy.Toolbar.Contains(Destination.InstanceId))Binding.Reset();else Binding=Destination.InstanceId;}
        }
    }
    Packed.RemoveAll([](const auto& E){return E.Amount==0;});
    for(int32 I=0;I<Packed.Num();++I){Changed|=Packed[I].Slot!=I;Packed[I].Slot=I;}
    if(!Changed||!Copy.IsValid())return false;
    State=MoveTemp(Copy);return true;
}
}
bool FCelestInventoryState::CompactStorage(){return CompactStacks(*this,true);}
bool FCelestInventoryState::AssignItem(const FString& Id, int32 Bar, int32 Index, bool bLocked)
{
    // Row zero is F1-F10. Number/special bars must never accept inventory items.
    if (bLocked || Bar != 0 || Index < 0 || Index >= 10 || !IsValid()
        || !Entries.ContainsByPredicate([&](const auto& E) { return E.InstanceId == Id && !CelestCompanions::IsCard(E.DefinitionId); })) return false;
    const int32 Previous = Toolbar.IndexOfByKey(Id);
    if (Previous == Index) return true;
    // Moving between occupied slots swaps the two references, never the bag entries.
    if (Previous != INDEX_NONE) Toolbar[Previous] = Toolbar[Index];
    Toolbar[Index] = Id;
    return true;
}

// Surviving stacks retain their identities; merged hotbar references follow their destination.
bool FCelestInventoryState::Compact()
{
    return CompactStacks(*this,false);
}
TArray<int32> FCelestInventoryState::VisibleSlots(ECelestItemCategory Category,bool bFiltered) const
{
    TArray<int32> Result;
    if (!bFiltered) { for(int32 Index=0;Index<Capacity;++Index) Result.Add(Index); return Result; }
    for(const auto& Entry:Entries) if(Entry.Category==Category) Result.Add(Entry.Slot);
    Result.Sort();
    return Result;
}
