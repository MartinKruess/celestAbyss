#include "CelestPlayTypes.h"
#include "CelestFrontendProtocol.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonWriter.h"

namespace
{
    bool Integer(const TSharedPtr<FJsonObject>& Object, const TCHAR* Name, double Min, double Max, double& Out)
    {
        return Object->TryGetNumberField(Name, Out) && FMath::IsFinite(Out) && Out >= Min && Out <= Max && FMath::FloorToDouble(Out) == Out;
    }
}
bool CelestPlayProtocol::ParseAdmission(const FString& Json, FCelestAdmission& Out)
{
    TSharedPtr<FJsonObject> Root;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root) return false;
    const TSharedPtr<FJsonObject>* Character;
    FCelestAdmission Parsed;
    double Sequence, Level, Xp, Points, Moral;
    if (!Root->TryGetStringField(TEXT("playSessionId"), Parsed.PlaySessionId) || Parsed.PlaySessionId.Len() != 43
        || !Integer(Root, TEXT("sequence"), 0, 0, Sequence) || !Root->TryGetObjectField(TEXT("character"), Character)) return false;
    for (TCHAR C : Parsed.PlaySessionId) if (!(C >= 'A' && C <= 'Z') && !(C >= 'a' && C <= 'z') && !(C >= '0' && C <= '9') && C != '_' && C != '-') return false;
    FString CharacterJson;
    FJsonSerializer::Serialize(Character->ToSharedRef(), TJsonWriterFactory<>::Create(&CharacterJson));
    FCelestFrontendResult Summary;
    if (!CelestFrontendProtocol::ParseCharacters(ECelestFrontendOperation::GetCharacter, CharacterJson, Summary)
        || !Integer(*Character, TEXT("level"), 1, MAX_int32, Level)
        || !Integer(*Character, TEXT("experience"), 0, 9007199254740991.0, Xp)
        || !Integer(*Character, TEXT("skillpoints"), 0, MAX_int32, Points)
        || !Integer(*Character, TEXT("moral"), MIN_int32, MAX_int32, Moral)) return false;
    Parsed.Character = Summary.Characters[0];
    Parsed.State.Level = static_cast<int32>(Level); Parsed.State.Experience = static_cast<int64>(Xp);
    Parsed.State.Skillpoints = static_cast<int32>(Points); Parsed.State.Moral = static_cast<int32>(Moral);
    if ((*Character)->HasField(TEXT("inventoryState")))
    {
        const TSharedPtr<FJsonObject>* Bag; const TArray<TSharedPtr<FJsonValue>> *Entries, *Bindings; double Capacity;
        if (!(*Character)->TryGetObjectField(TEXT("inventoryState"), Bag)
            || !Integer(*Bag, TEXT("capacity"), FCelestInventoryState::Capacity, FCelestInventoryState::Capacity, Capacity)
            || !(*Bag)->TryGetArrayField(TEXT("entries"), Entries) || Entries->Num() > FCelestInventoryState::Capacity
            || !(*Bag)->TryGetArrayField(TEXT("toolbar"), Bindings) || Bindings->Num() != 10) return false;
        for (const auto& Value : *Entries)
        {
            const TSharedPtr<FJsonObject>* Object; FCelestInventoryEntry Entry; double Slot;
            if (!Value->TryGetObject(Object) || !(*Object)->TryGetStringField(TEXT("instanceId"), Entry.InstanceId)
                || !(*Object)->TryGetStringField(TEXT("definitionId"), Entry.DefinitionId)
                || !Integer(*Object, TEXT("slot"), 0, FCelestInventoryState::Capacity - 1, Slot)) return false;
            Entry.Slot = static_cast<int32>(Slot); Parsed.State.Inventory.Entries.Add(Entry);
        }
        for (int32 Index = 0; Index < 10; ++Index) if (!(*Bindings)[Index]->TryGetString(Parsed.State.Inventory.Toolbar[Index])) return false;
        if (!Parsed.State.Inventory.IsValid()) return false;
    }
    if ((*Character)->HasField(TEXT("hudProfile")))
    {
        const TSharedPtr<FJsonObject> *Hud, *Fast, *Toolbar;
        double Mode;
        if (!(*Character)->TryGetObjectField(TEXT("hudProfile"), Hud)
            || !(*Hud)->TryGetObjectField(TEXT("fastSettings"), Fast)
            || !(*Fast)->TryGetObjectField(TEXT("toolbar"), Toolbar)
            || !Integer(*Toolbar, TEXT("mode"), 0, 3, Mode)
            || !(*Toolbar)->TryGetBoolField(TEXT("isLocked"), Parsed.State.ToolbarSettings.bIsLocked)) return false;
        Parsed.State.ToolbarSettings.Mode = static_cast<int32>(Mode);
    }
    const TSharedPtr<FJsonObject>* Profile;
    if (!Root->TryGetObjectField(TEXT("statProfile"), Profile) || !CelestStats::Parse(*Profile, Parsed.StatProfile)
        || Parsed.State.Level > Parsed.StatProfile.MaximumLevel) return false;
    const bool HasHP = (*Character)->HasField(TEXT("currentHealth")), HasMP = (*Character)->HasField(TEXT("currentMana"));
    if (HasHP != HasMP) return false;
    if (HasHP)
    {
        if (!(*Character)->TryGetNumberField(TEXT("currentHealth"), Parsed.State.CurrentHealth)
            || !(*Character)->TryGetNumberField(TEXT("currentMana"), Parsed.State.CurrentMana)
            || !FMath::IsFinite(Parsed.State.CurrentHealth) || !FMath::IsFinite(Parsed.State.CurrentMana)
            || Parsed.State.CurrentHealth < 0 || Parsed.State.CurrentMana < 0
            || Parsed.State.CurrentHealth > 1e12 || Parsed.State.CurrentMana > 1e12) return false;
        Parsed.State.bHasVitals = true;
    }
    FString Position; TArray<FString> Coordinates;
    const TArray<TSharedPtr<FJsonValue>>* Catalog;
    if (!Root->TryGetArrayField(TEXT("skillCatalog"), Catalog) || Catalog->Num() > 512) return false;
    TSet<int32> SkillNumbers;
    for (const auto& Value : *Catalog)
    {
        const TSharedPtr<FJsonObject>* S; FCelestSkillSummary Skill; double Nr, Max, Min, Cost, Learned;
        if (!Value->TryGetObject(S) || !Integer(*S, TEXT("number"), 1, MAX_int32, Nr)
            || SkillNumbers.Contains(static_cast<int32>(Nr))
            || !Integer(*S, TEXT("maximumLevel"), 1, MAX_int32, Max)
            || !Integer(*S, TEXT("minimumCharacterLevel"), -1, MAX_int32, Min)
            || !Integer(*S, TEXT("firstPointCost"), -1, MAX_int32, Cost)
            || !Integer(*S, TEXT("learnedLevel"), 0, Max, Learned)
            || !(*S)->TryGetStringField(TEXT("name"), Skill.Name) || Skill.Name.IsEmpty() || Skill.Name.Len() > 256
            || !(*S)->TryGetStringField(TEXT("type"), Skill.Type) || Skill.Type.Len() > 32
            || !(*S)->TryGetStringField(TEXT("description"), Skill.Description) || Skill.Description.Len() > 2048
            || !(*S)->TryGetBoolField(TEXT("learnedLevelKnown"), Skill.bLearnedLevelKnown)) return false;
        Skill.Number = static_cast<int32>(Nr); Skill.MaximumLevel = static_cast<int32>(Max);
        Skill.MinimumCharacterLevel = static_cast<int32>(Min); Skill.FirstPointCost = static_cast<int32>(Cost); Skill.LearnedLevel = static_cast<int32>(Learned);
        if ((*S)->HasField(TEXT("passiveStats")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Columns;
            if (!(*S)->TryGetArrayField(TEXT("passiveStats"),Columns) || Columns->Num()>64) return false;
            TSet<FString> Seen;
            for (const auto& V:*Columns)
            {
                const TSharedPtr<FJsonObject>* C; const TArray<TSharedPtr<FJsonValue>>* Values;
                FCelestPassiveStatColumn Column; FString Key,Source; bool Fraction;
                if (!V->TryGetObject(C) || !(*C)->TryGetStringField(TEXT("key"),Key) || Key.IsEmpty() || Key.Len()>64
                    || !(*C)->TryGetStringField(TEXT("sourceAttribute"),Source) || Source.Len()>64
                    || !(*C)->TryGetBoolField(TEXT("fraction"),Fraction)
                    || !(*C)->TryGetArrayField(TEXT("values"),Values) || Values->Num()!=Skill.MaximumLevel || Values->Num()>1000) return false;
                for (TCHAR Ch:Key+Source) if (!FChar::IsAlnum(Ch)) return false;
                const FString ID=Key+TEXT(":")+Source+(Fraction?TEXT(":fraction"):TEXT(":flat"));
                if (Seen.Contains(ID) || (Skill.Type!=TEXT("passive"))) return false;
                Seen.Add(ID); Column.Key=FName(*Key); Column.SourceAttribute=Source.IsEmpty()?NAME_None:FName(*Source); Column.bFraction=Fraction;
                if (!Parsed.StatProfile.Base.ContainsByPredicate([&Column](const auto& V){return V.Key==Column.Key;})
                    || (!Column.SourceAttribute.IsNone() && !Parsed.StatProfile.Base.ContainsByPredicate([&Column](const auto& V){return V.Key==Column.SourceAttribute && V.bAttribute;}))) return false;
                for (const auto& RankAmount:*Values)
                { double Amount; if (RankAmount->Type!=EJson::Number || !RankAmount->TryGetNumber(Amount) || !FMath::IsFinite(Amount) || FMath::Abs(Amount)>1e9) return false; Column.Values.Add(Amount); }
                Skill.PassiveStats.Add(MoveTemp(Column));
            }
        }
        if ((*S)->HasField(TEXT("tooltipRows")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Rows;
            if (!(*S)->TryGetStringField(TEXT("tooltipCategory"),Skill.TooltipCategory) || Skill.TooltipCategory.Len()>128
                || !(*S)->TryGetArrayField(TEXT("tooltipRows"),Rows) || Rows->Num()>96) return false;
            TSet<FString> Keys;
            for (const auto& V:*Rows)
            {
                const TSharedPtr<FJsonObject>* Row; const TArray<TSharedPtr<FJsonValue>>* Values;
                FCelestSkillValueColumn Column;
                if (!V->TryGetObject(Row) || !(*Row)->TryGetStringField(TEXT("key"),Column.Key) || Column.Key.IsEmpty() || Column.Key.Len()>96 || Keys.Contains(Column.Key)
                    || !(*Row)->TryGetStringField(TEXT("label"),Column.Label) || Column.Label.IsEmpty() || Column.Label.Len()>256
                    || !(*Row)->TryGetArrayField(TEXT("values"),Values) || Values->Num()!=Skill.MaximumLevel || Values->Num()>1000) return false;
                for (const auto& RankValue:*Values)
                { FString Display; if (RankValue->Type!=EJson::String || !RankValue->TryGetString(Display) || Display.Len()>512) return false; Column.Values.Add(Display); }
                Keys.Add(Column.Key); Skill.TooltipRows.Add(MoveTemp(Column));
            }
        }
        if ((*S)->HasField(TEXT("discoveryLevel"))) { double D; if (!Integer(*S,TEXT("discoveryLevel"),-1,MAX_int32,D)) return false; Skill.DiscoveryLevel=static_cast<int32>(D); }
        if ((*S)->HasField(TEXT("rankCosts")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Costs;
            if (!(*S)->TryGetArrayField(TEXT("rankCosts"),Costs) || Costs->Num()!=Skill.MaximumLevel || Costs->Num()>1000) return false;
            for (const auto& V:*Costs) { double C; if (!V->TryGetNumber(C) || C < -1 || C > MAX_int32 || FMath::FloorToDouble(C)!=C) return false; Skill.RankCosts.Add(static_cast<int32>(C)); }
            if (!(*S)->TryGetBoolField(TEXT("furtherLevelsDefined"),Skill.bFurtherLevelsDefined)
                || !(*S)->TryGetBoolField(TEXT("raceCore"),Skill.bRaceCore)) return false;
        }
        if ((*S)->HasField(TEXT("requirements")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Reqs; double Defined;
            if (!(*S)->TryGetArrayField(TEXT("requirements"),Reqs) || Reqs->Num()>16
                || !Integer(*S,TEXT("definedLearningRanks"),1,1000,Defined)
                || !(*S)->TryGetStringField(TEXT("treeBranch"),Skill.TreeBranch) || Skill.TreeBranch.Len()>32) return false;
            Skill.DefinedLearningRanks=static_cast<int32>(Defined);
            if ((*S)->HasField(TEXT("furtherPrerequisiteLevel"))) { double F; if (!Integer(*S,TEXT("furtherPrerequisiteLevel"),0,1000,F)) return false; Skill.FurtherPrerequisiteLevel=static_cast<int32>(F); }
            TSet<int32> RequiredNumbers;
            for (const auto& V:*Reqs)
            {
                const TSharedPtr<FJsonObject>* O; double Number,Rank;
                if (!V->TryGetObject(O) || !Integer(*O,TEXT("number"),1,MAX_int32,Number) || !Integer(*O,TEXT("level"),1,1000,Rank)
                    || Number==Skill.Number || RequiredNumbers.Contains(static_cast<int32>(Number))) return false;
                FCelestLearnedSkill R; R.Number=static_cast<int32>(Number); R.Level=static_cast<int32>(Rank); Skill.Requirements.Add(R); RequiredNumbers.Add(R.Number);
            }
        }
        if (Skill.LearnedLevel>0) { FCelestLearnedSkill Rank; Rank.Number=Skill.Number; Rank.Level=Skill.LearnedLevel; Parsed.State.LearnedSkills.Add(Rank); }
        SkillNumbers.Add(Skill.Number); Parsed.Skills.Add(MoveTemp(Skill));
    }
    if ((*Character)->HasField(TEXT("learnedSkills")))
    {
        const TArray<TSharedPtr<FJsonValue>>* Ranks; TSet<int32> Seen;
        if (!(*Character)->TryGetArrayField(TEXT("learnedSkills"),Ranks) || Ranks->Num()>512) return false;
        Parsed.State.LearnedSkills.Reset();
        for (const auto& V:*Ranks)
        {
            const TSharedPtr<FJsonObject>* O; double Number,Rank;
            if (!V->TryGetObject(O) || !Integer(*O,TEXT("number"),1,MAX_int32,Number) || !Integer(*O,TEXT("level"),1,1000,Rank) || Seen.Contains(static_cast<int32>(Number))) return false;
            FCelestLearnedSkill R; R.Number=static_cast<int32>(Number); R.Level=static_cast<int32>(Rank); Parsed.State.LearnedSkills.Add(R); Seen.Add(R.Number);
        }
    }
    if ((*Character)->HasField(TEXT("toolbarSkills")))
    {
        const TArray<TSharedPtr<FJsonValue>>* Bindings; TSet<int32> Slots,Bound;
        if (!(*Character)->TryGetArrayField(TEXT("toolbarSkills"),Bindings) || Bindings->Num()>29) return false;
        for (const auto& V:*Bindings)
        {
            const TSharedPtr<FJsonObject>* O; double Bar,Index,Number;
            if (!V->TryGetObject(O) || !Integer(*O,TEXT("bar"),0,3,Bar) || !Integer(*O,TEXT("index"),0,9,Index) || !Integer(*O,TEXT("number"),1,MAX_int32,Number)) return false;
            if (Index>=(Bar<2?10:Bar==2?5:4)) return false;
            const int32 Slot=static_cast<int32>(Bar)*10+static_cast<int32>(Index);
            if (Slots.Contains(Slot) || Bound.Contains(static_cast<int32>(Number)) || !Parsed.State.LearnedSkills.ContainsByPredicate([Number](const auto& R){return R.Number==Number && R.Level>0;})) return false;
            if (Bar==0 && !Parsed.State.Inventory.Toolbar[static_cast<int32>(Index)].IsEmpty()) return false;
            FCelestToolbarSkill Binding; Binding.Bar=Bar; Binding.Index=Index; Binding.Number=Number; Parsed.State.ToolbarSkills.Add(Binding); Slots.Add(Slot); Bound.Add(Binding.Number);
        }
    }
    if (!(*Character)->TryGetStringField(TEXT("position"), Position) || Position.ParseIntoArray(Coordinates, TEXT(","), false) != 3) return false;
    double Values[3];
    for (int32 I = 0; I < 3; I++) if (!LexTryParseString(Values[I], *Coordinates[I]) || !FMath::IsFinite(Values[I]) || FMath::Abs(Values[I]) > 1e8) return false;
    Parsed.State.Position = FVector(Values[0], Values[1], Values[2]);
    FString LastSaved;
    Parsed.bHasSavedPosition = (*Character)->TryGetStringField(TEXT("lastSavedAt"), LastSaved) || !Parsed.State.Position.IsNearlyZero();
    Out = MoveTemp(Parsed); return true;
}
bool CelestPlayProtocol::SaveBody(const FString& Lease, int32 Sequence, const FString& SaveId, bool bRelease, const FCelestPlayState& State, FString& Out)
{
    if (Lease.Len() != 43 || Sequence < 1 || SaveId.IsEmpty() || State.Position.ContainsNaN()
        || State.Position.GetAbsMax() > 1e8 || State.Level < 1 || State.Experience < 0 || State.Experience > 9007199254740991LL || State.Skillpoints < 0) return false;
    auto Root = MakeShared<FJsonObject>(); auto Body = MakeShared<FJsonObject>();
    if (!State.Inventory.IsValid()) return false;
    auto Bag = MakeShared<FJsonObject>(); TArray<TSharedPtr<FJsonValue>> Entries, Bindings;
    for (const auto& Entry : State.Inventory.Entries)
    {
        auto Object = MakeShared<FJsonObject>(); Object->SetStringField(TEXT("instanceId"), Entry.InstanceId);
        Object->SetStringField(TEXT("definitionId"), Entry.DefinitionId); Object->SetNumberField(TEXT("slot"), Entry.Slot);
        Entries.Add(MakeShared<FJsonValueObject>(Object));
    }
    for (const auto& Id : State.Inventory.Toolbar) Bindings.Add(MakeShared<FJsonValueString>(Id));
    Bag->SetNumberField(TEXT("capacity"), FCelestInventoryState::Capacity); Bag->SetArrayField(TEXT("entries"), Entries); Bag->SetArrayField(TEXT("toolbar"), Bindings);
    Body->SetObjectField(TEXT("inventoryState"), Bag);
    TArray<TSharedPtr<FJsonValue>> Ranks; TSet<int32> Numbers;
    if (State.LearnedSkills.Num()>512) return false;
    for (const auto& Rank:State.LearnedSkills)
    {
        if (Rank.Number<1 || Rank.Level<1 || Rank.Level>1000 || Numbers.Contains(Rank.Number)) return false;
        Numbers.Add(Rank.Number); auto Object=MakeShared<FJsonObject>(); Object->SetNumberField(TEXT("number"),Rank.Number); Object->SetNumberField(TEXT("level"),Rank.Level);
        Ranks.Add(MakeShared<FJsonValueObject>(Object));
    }
    Body->SetArrayField(TEXT("learnedSkills"),Ranks);
    if (State.ToolbarSkills.Num()>29) return false;
    TArray<TSharedPtr<FJsonValue>> SkillBindings; TSet<int32> BoundSlots,BoundSkills;
    for (const auto& B:State.ToolbarSkills)
    {
        if (B.Bar<0 || B.Bar>3 || B.Index<0 || B.Index>=(B.Bar<2?10:B.Bar==2?5:4) || B.Number<1 || BoundSlots.Contains(B.Bar*10+B.Index) || BoundSkills.Contains(B.Number)
            || !State.LearnedSkills.ContainsByPredicate([&B](const auto& R){return R.Number==B.Number && R.Level>0;})
            || (B.Bar==0 && !State.Inventory.Toolbar[B.Index].IsEmpty())) return false;
        auto O=MakeShared<FJsonObject>(); O->SetNumberField(TEXT("bar"),B.Bar); O->SetNumberField(TEXT("index"),B.Index); O->SetNumberField(TEXT("number"),B.Number);
        SkillBindings.Add(MakeShared<FJsonValueObject>(O)); BoundSlots.Add(B.Bar*10+B.Index); BoundSkills.Add(B.Number);
    }
    Body->SetArrayField(TEXT("toolbarSkills"),SkillBindings);

    if (State.ToolbarSettings.Mode < 0 || State.ToolbarSettings.Mode > 3) return false;
    auto Hud = MakeShared<FJsonObject>(); auto Fast = MakeShared<FJsonObject>(); auto Toolbar = MakeShared<FJsonObject>();
    Toolbar->SetNumberField(TEXT("mode"), State.ToolbarSettings.Mode); Toolbar->SetBoolField(TEXT("isLocked"), State.ToolbarSettings.bIsLocked);
    Fast->SetObjectField(TEXT("toolbar"), Toolbar); Hud->SetObjectField(TEXT("fastSettings"), Fast);
    Hud->SetObjectField(TEXT("settings"), MakeShared<FJsonObject>()); Body->SetObjectField(TEXT("hudProfile"), Hud);
    TArray<TSharedPtr<FJsonValue>> Position = { MakeShared<FJsonValueNumber>(State.Position.X), MakeShared<FJsonValueNumber>(State.Position.Y), MakeShared<FJsonValueNumber>(State.Position.Z) };
    Body->SetArrayField(TEXT("position"), Position); Body->SetNumberField(TEXT("level"), State.Level);
    Body->SetNumberField(TEXT("experience"), State.Experience); Body->SetNumberField(TEXT("skillpoints"), State.Skillpoints); Body->SetNumberField(TEXT("moral"), State.Moral);
    if (State.bHasVitals)
    {
        if (!FMath::IsFinite(State.CurrentHealth) || !FMath::IsFinite(State.CurrentMana) || State.CurrentHealth < 0 || State.CurrentMana < 0 || State.CurrentHealth > 1e12 || State.CurrentMana > 1e12) return false;
        Body->SetNumberField(TEXT("currentHealth"), State.CurrentHealth); Body->SetNumberField(TEXT("currentMana"), State.CurrentMana);
    }
    Root->SetStringField(TEXT("playSessionId"), Lease); Root->SetNumberField(TEXT("sequence"), Sequence);
    Root->SetStringField(TEXT("saveId"), SaveId); Root->SetBoolField(TEXT("release"), bRelease); Root->SetObjectField(TEXT("state"), Body);
    return FJsonSerializer::Serialize(Root, TJsonWriterFactory<>::Create(&Out));
}
bool CelestPlayProtocol::ParseSave(const FString& Json, int32 Sequence, bool bRelease)
{
    TSharedPtr<FJsonObject> Root; bool Saved, Released; double Number;
    return FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) && Root
        && Root->TryGetBoolField(TEXT("saved"), Saved) && Saved
        && Root->TryGetBoolField(TEXT("released"), Released) && Released == bRelease
        && Integer(Root, TEXT("sequence"), Sequence, Sequence, Number);
}
