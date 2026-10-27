#include "CelestInventoryTypes.h"

namespace { bool ValidId(const FString& Id)
{
    if (Id.Len() != 32) return false;
    for (TCHAR C : Id) if (!(C >= '0' && C <= '9') && !(C >= 'a' && C <= 'f')) return false;
    return true;
} }
bool FCelestInventoryState::IsValid() const
{
    if (Entries.Num() > Capacity || Toolbar.Num() != 10) return false;
    TSet<FString> Ids, Bound; TSet<int32> Slots;
    for (const auto& Entry : Entries)
    {
        if (!ValidId(Entry.InstanceId) || Entry.DefinitionId != TEXT("item-x") || Entry.Slot < 0 || Entry.Slot >= Capacity
            || Ids.Contains(Entry.InstanceId) || Slots.Contains(Entry.Slot)) return false;
        Ids.Add(Entry.InstanceId); Slots.Add(Entry.Slot);
    }
    for (const auto& Id : Toolbar) if (!Id.IsEmpty())
    { if (!Ids.Contains(Id) || Bound.Contains(Id)) return false; Bound.Add(Id); }
    return true;
}
bool FCelestInventoryState::AddItemX(const FString& Id)
{
    if (!IsValid() || !ValidId(Id) || Entries.Num() >= Capacity || Entries.ContainsByPredicate([&](const auto& E) { return E.InstanceId == Id; })) return false;
    for (int32 Index = 0; Index < Capacity; ++Index) if (!Entries.ContainsByPredicate([&](const auto& E) { return E.Slot == Index; }))
    { FCelestInventoryEntry Entry; Entry.InstanceId = Id; Entry.Slot = Index; Entries.Add(Entry); return true; }
    return false;
}
bool FCelestInventoryState::AssignItem(const FString& Id, int32 Bar, int32 Index, bool bLocked)
{
    // Row zero is F1-F10. Number/special bars must never accept inventory items.
    if (bLocked || Bar != 0 || Index < 0 || Index >= 10 || !IsValid()
        || !Entries.ContainsByPredicate([&](const auto& E) { return E.InstanceId == Id; })) return false;
    const int32 Previous = Toolbar.IndexOfByKey(Id);
    if (Previous == Index) return true;
    // Moving between occupied slots swaps the two references, never the bag entries.
    if (Previous != INDEX_NONE) Toolbar[Previous] = Toolbar[Index];
    Toolbar[Index] = Id;
    return true;
}

// Stable packing preserves item identities, relative slot order and all toolbar references.
bool FCelestInventoryState::Compact()
{
    if (!IsValid()) return false;
    TArray<FCelestInventoryEntry> Packed=Entries;
    Packed.Sort([](const auto& A,const auto& B){return A.Slot<B.Slot;});
    bool Changed=false;
    for (int32 Index=0;Index<Packed.Num();++Index)
    { Changed|=Packed[Index].Slot!=Index; Packed[Index].Slot=Index; }
    if (Changed) Entries=MoveTemp(Packed);
    return Changed;
}
TArray<int32> FCelestInventoryState::VisibleSlots(ECelestItemCategory Category,bool bFiltered) const
{
    TArray<int32> Result;
    if (!bFiltered) { for(int32 Index=0;Index<Capacity;++Index) Result.Add(Index); return Result; }
    for(const auto& Entry:Entries) if(Entry.Category==Category) Result.Add(Entry.Slot);
    Result.Sort();
    return Result;
}
