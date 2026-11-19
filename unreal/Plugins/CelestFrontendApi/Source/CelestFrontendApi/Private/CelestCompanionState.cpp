#include "CelestCompanionState.h"
#include "CelestCompanionCare.h"
#include "Internationalization/Regex.h"

bool CelestCompanions::IsValidName(const FString& Name)
{
    if (Name.Len()<3 || Name.Len()>20) return false;
    const FRegexPattern Pattern(TEXT("^[\\p{L}\\p{N}_-]{3,20}$"));
    FRegexMatcher Matcher(Pattern,Name);
    return Matcher.FindNext() && Matcher.GetMatchBeginning()==0 && Matcher.GetMatchEnding()==Name.Len();
}

namespace
{
    int32 FreeFormation(const FCelestPlayState& State)
    {
        for (int32 Slot=0; Slot<CelestCompanions::FormationCapacity; ++Slot)
            if (!State.Companions.ContainsByPredicate([Slot](const auto& Pet){return Pet.FormationSlot==Slot;}))
                return Slot;
        return INDEX_NONE;
    }

    bool PlaceCard(FCelestInventoryState& Bag, const FCelestCompanionRecord& Pet, int32 Slot)
    {
        const FString Key = CelestCompanions::CardKey(Pet.Variant);
        if (Slot >= 0 && (Slot >= Bag.Capacity ||
            Bag.Entries.ContainsByPredicate([Slot](const auto& Item){return Item.Slot==Slot;}))) return false;
        if (!Bag.AddItem(Key, 1)) return false;
        auto& Card = Bag.Entries.Last();
        Card.InstanceId = Pet.Id;
        if (Slot >= 0) Card.Slot = Slot;
        return Bag.IsValid();
    }
}

bool CelestCompanions::IsValid(const FCelestPlayState& State)
{
    if (State.Companions.Num()>Capacity) return false;
    TMap<FString,const FCelestInventoryEntry*> Entries;
    for (const auto& Item : State.Inventory.Entries) Entries.Add(Item.InstanceId, &Item);
    for (const auto& Item : State.Inventory.StorageEntries) Entries.Add(Item.InstanceId, &Item);
    TSet<FString> Ids;
    TSet<int32> Slots;
    int32 Summoned=0;
    for (const auto& Pet : State.Companions)
    {
        FGuid Guid;
        if ((!Pet.Name.IsEmpty() && !IsValidName(Pet.Name)) || !ValidCare(Pet)) return false;
        if (!FGuid::ParseExact(Pet.Id, EGuidFormats::Digits, Guid) || Pet.Id != Pet.Id.ToLower() ||
            Ids.Contains(Pet.Id) || !Definition(Pet.Variant) || Pet.Level<1 || Pet.Level>200 ||
            Pet.Experience<0 || Pet.Experience>9007199254740991LL || Pet.Skillpoints<0 || Pet.Skillpoints>=Pet.Level ||
            Pet.Trust<0 || Pet.Trust>100 || Pet.FormationSlot<INDEX_NONE || Pet.FormationSlot>=FormationCapacity ||
            State.Inventory.Toolbar.Contains(Pet.Id)) return false;
        if (Pet.bSummoned && (Pet.FormationSlot==INDEX_NONE || ++Summoned>2)) return false;
        Ids.Add(Pet.Id);
        if (Pet.FormationSlot==INDEX_NONE)
        {
            const auto* Item = Entries.FindRef(Pet.Id);
            if (!Item || Item->DefinitionId != CardKey(Pet.Variant)) return false;
            Entries.Remove(Pet.Id);
        }
        else
        {
            if (Entries.Contains(Pet.Id) || Slots.Contains(Pet.FormationSlot)) return false;
            Slots.Add(Pet.FormationSlot);
        }
    }
    for (const auto& Entry : Entries)
        if (IsCard(Entry.Value->DefinitionId)) return false;
    return true;
}

bool CelestCompanions::CanCatch(const FCelestPlayState& State, const FString& Variant)
{
    return Definition(Variant) && State.Companions.Num()<Capacity &&
        (FreeFormation(State)>=0 || (State.Inventory.Entries.Num()<State.Inventory.Capacity &&
            State.Inventory.Definition(CardKey(Variant))));
}

bool CelestCompanions::Catch(FCelestPlayState& State, const FString& Variant)
{
    if (!CanCatch(State,Variant)) return false;
    FCelestCompanionRecord Pet;
    Pet.Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower();
    Pet.Variant = Variant;
    Pet.FormationSlot = FreeFormation(State);
    if (Pet.FormationSlot==INDEX_NONE && !PlaceCard(State.Inventory, Pet, INDEX_NONE)) return false;
    State.Companions.Add(MoveTemp(Pet));
    return true;
}

bool CelestCompanions::Sell(FCelestPlayState& State,const FString& Id,int32 Amount)
{
    if(!IsValid(State))return false;
    auto Copy=State;
    const auto* Entry=Copy.Inventory.Entries.FindByPredicate([&](const auto& Item){return Item.InstanceId==Id;});
    if(!Entry)return false;
    if(IsCard(Entry->DefinitionId))
    {
        const auto* Pet=Copy.Companions.FindByPredicate([&](const auto& Item){return Item.Id==Id;});
        if(!Pet||Pet->FormationSlot!=INDEX_NONE||Pet->bSummoned||Amount!=1||Entry->Amount!=1||Entry->DefinitionId!=CardKey(Pet->Variant))return false;
        Copy.Companions.RemoveAll([&](const auto& Item){return Item.Id==Id;});
    }
    if(!Copy.Inventory.Sell(Id,Amount)||!IsValid(Copy))return false;
    State.Inventory=MoveTemp(Copy.Inventory);
    State.Companions=MoveTemp(Copy.Companions);
    return true;
}

bool CelestCompanions::Move(FCelestPlayState& State, const FString& Id, int32 FormationSlot, int32 InventorySlot)
{
    if (FormationSlot<INDEX_NONE || FormationSlot>=FormationCapacity) return false;
    FCelestPlayState Copy = State;
    auto* Pet = Copy.Companions.FindByPredicate([&](const auto& Entry){return Entry.Id==Id;});
    if (!Pet || Pet->FormationSlot==FormationSlot) return false;
    if (FormationSlot==INDEX_NONE)
    {
        if (!PlaceCard(Copy.Inventory,*Pet,InventorySlot)) return false;
        Pet->FormationSlot=INDEX_NONE;
        Pet->bSummoned=false;
    }
    else
    {
        auto* Other = Copy.Companions.FindByPredicate([=](const auto& Entry){return Entry.FormationSlot==FormationSlot;});
        if (Pet->FormationSlot==INDEX_NONE)
        {
            const auto* Card = Copy.Inventory.Entries.FindByPredicate([&](const auto& Item){return Item.InstanceId==Id;});
            if (!Card || Card->DefinitionId!=CardKey(Pet->Variant)) return false;
            const int32 OldSlot = Card->Slot;
            if (!Copy.Inventory.ConsumeOne(Id) || (Other && !PlaceCard(Copy.Inventory,*Other,OldSlot))) return false;
        }
        if (Other)
        {
            Other->FormationSlot=Pet->FormationSlot;
            if (Other->FormationSlot==INDEX_NONE) Other->bSummoned=false;
        }
        Pet->FormationSlot=FormationSlot;
    }
    if (!IsValid(Copy)) return false;
    State.Inventory = MoveTemp(Copy.Inventory);
    State.Companions = MoveTemp(Copy.Companions);
    return true;
}

bool CelestCompanions::GrantExperience(FCelestCompanionRecord& Pet,const FCelestStatProfile& Profile,int64 Award,int32 BreedRank)
{
    if (Award<=0 || BreedRank<1 || BreedRank>3 || Pet.Level>=Profile.MaximumLevel) return false;
    const int64 Percent=100+10*BreedRank;
    if (Award>(9007199254740900LL-Pet.Experience)/Percent) return false;
    int64 Experience=Pet.Experience+Award*Percent;
    int32 Level=Pet.Level;
    while (Level<Profile.MaximumLevel)
    {
        const auto* Needed=Profile.ExperienceToNext.Find(Level);
        if (!Needed || *Needed<=0 || *Needed>90071992547409LL) return false;
        if (Experience<100*(*Needed)) break;
        Experience-=100*(*Needed);
        ++Level;
    }
    Pet.Skillpoints+=Level-Pet.Level;
    Pet.Level=Level;
    Pet.ExperienceToNext=Profile.ExperienceToNext.FindRef(Level);
    Pet.Experience=Level==Profile.MaximumLevel ? 0 : Experience;
    return true;
}
