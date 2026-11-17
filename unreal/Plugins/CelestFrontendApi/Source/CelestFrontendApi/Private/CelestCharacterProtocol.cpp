#include "CelestClassIdentity.h"
#include "CelestFrontendProtocol.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

bool CelestFrontendProtocol::IsCharacterOperation(ECelestFrontendOperation Operation)
{
    return Operation == ECelestFrontendOperation::ListCharacters || Operation == ECelestFrontendOperation::GetCharacter
        || Operation == ECelestFrontendOperation::CreateCharacter || Operation == ECelestFrontendOperation::DeleteCharacter
        || Operation == ECelestFrontendOperation::RequestPlayTicket;
}

bool CelestFrontendProtocol::IsCharacterId(const FString& Id)
{
    if (Id.Len() != 24) return false;
    for (TCHAR C : Id) if (!((C >= '0' && C <= '9') || (C >= 'a' && C <= 'f') || (C >= 'A' && C <= 'F'))) return false;
    return true;
}

bool CelestFrontendProtocol::BuildCharacterRequest(ECelestFrontendOperation Operation, const FCelestFrontendInput& Input, FString& Verb, FString& Path, FString& Body)
{
    Verb.Reset(); Path.Reset(); Body.Reset();
    if (!IsCharacterOperation(Operation)) return false;
    Path = TEXT("/characters");
    if (Operation == ECelestFrontendOperation::GetCharacter || Operation == ECelestFrontendOperation::DeleteCharacter || Operation == ECelestFrontendOperation::RequestPlayTicket)
    {
        if (!IsCharacterId(Input.CharacterId)) return false;
        Path += TEXT("/") + Input.CharacterId;
    }
    Verb = Operation == ECelestFrontendOperation::DeleteCharacter ? TEXT("DELETE") : TEXT("GET");
    if (Operation == ECelestFrontendOperation::RequestPlayTicket) { Path += TEXT("/play"); Verb = TEXT("POST"); }
    if (Operation == ECelestFrontendOperation::CreateCharacter)
    {
        const FString Name = Input.CharacterName.TrimStartAndEnd();
        if (Name.Len() < 3 || Name.Len() > 32 || Input.ClassKey.IsEmpty() || Input.ClassKey.Len() > 64) return false;
        auto Object = MakeShared<FJsonObject>();
        Object->SetStringField(TEXT("charName"), Name);
        Object->SetStringField(TEXT("class"), Input.ClassKey);
        FJsonSerializer::Serialize(Object, TJsonWriterFactory<>::Create(&Body));
        Verb = TEXT("POST");
    }
    return true;
}

namespace
{
    bool ReadSummary(const TSharedPtr<FJsonObject>& Object, FCelestCharacterSummary& Summary)
    {
        double Level;
        if (!Object.IsValid() || !Object->TryGetStringField(TEXT("_id"), Summary.CharacterId)
            || !CelestFrontendProtocol::IsCharacterId(Summary.CharacterId)
            || !Object->TryGetStringField(TEXT("charName"), Summary.CharacterName) || Summary.CharacterName.IsEmpty()
            || !Object->TryGetStringField(TEXT("class"), Summary.ClassKey) || Summary.ClassKey.IsEmpty()
            || !Object->TryGetStringField(TEXT("race"), Summary.Race)
            || !Object->TryGetStringField(TEXT("server"), Summary.Server)
            || !Object->TryGetNumberField(TEXT("level"), Level)
            || !FMath::IsFinite(Level) || Level < 1 || Level > MAX_int32 || FMath::FloorToDouble(Level) != Level) return false;
        Summary.Level = static_cast<int32>(Level);
        const TSharedPtr<FJsonObject>* Progression;
        if(Object->HasField(TEXT("classProgression")))
        {
            FString Lineage,Stage;
            if(!Object->TryGetObjectField(TEXT("classProgression"),Progression)
                ||!(*Progression)->TryGetStringField(TEXT("lineageId"),Lineage)||Lineage!=CelestClasses::LineageKey(Summary.ClassKey)
                ||!(*Progression)->TryGetStringField(TEXT("stage"),Stage)||(Stage!=TEXT("base")&&Stage!=TEXT("advanced")))return false;
            Summary.bAdvancedClass=Stage==TEXT("advanced");
        }

        return true;
    }
}

bool CelestFrontendProtocol::ParseCharacters(ECelestFrontendOperation Operation, const FString& Body, FCelestFrontendResult& Output)
{
    if (!IsCharacterOperation(Operation)) return false;
    TSharedPtr<FJsonObject> Root;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Body), Root) || !Root.IsValid()) return false;
    FCelestFrontendResult Parsed = Output;
    Parsed.Characters.Reset(); Parsed.CharacterId.Reset(); Parsed.CharacterDataJson.Reset();
    if (Operation == ECelestFrontendOperation::RequestPlayTicket)
    {
        if (!Root->TryGetStringField(TEXT("ticket"), Parsed.PlayTicket) || Parsed.PlayTicket.Len() != 43
            || !Root->TryGetStringField(TEXT("characterID"), Parsed.CharacterId) || !IsCharacterId(Parsed.CharacterId)
            || !Root->TryGetStringField(TEXT("serverAddress"), Parsed.ServerAddress)) return false;
        for (TCHAR C : Parsed.PlayTicket) if (!FChar::IsAlnum(C) || C > 127) { if (C != '_' && C != '-') return false; }
        FString Host, Port;
        if (!Parsed.ServerAddress.Split(TEXT(":"), &Host, &Port) || Host.IsEmpty() || !Port.IsNumeric() || FCString::Atoi(*Port) < 1 || FCString::Atoi(*Port) > 65535) return false;
        for (TCHAR C : Host) if (!(C >= 'a' && C <= 'z') && !(C >= 'A' && C <= 'Z') && !(C >= '0' && C <= '9') && C != '.' && C != '-') return false;
        Output = MoveTemp(Parsed); return true;
    }
    if (Operation == ECelestFrontendOperation::GetCharacter)
    {
        FCelestCharacterSummary Summary;
        if (!ReadSummary(Root, Summary)) return false;
        Parsed.CharacterId = Summary.CharacterId;
        Parsed.Characters.Add(Summary);
        Parsed.CharacterDataJson = Body;
    }
    else
    {
        TSharedPtr<FJsonObject> Container = Root;
        if (Operation != ECelestFrontendOperation::ListCharacters)
        {
            const TSharedPtr<FJsonObject>* User = nullptr;
            if (!Root->TryGetObjectField(TEXT("userData"), User) || !User || !User->IsValid()) return false;
            Container = *User;
        }
        const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
        if (!Container->TryGetArrayField(TEXT("characters"), Items) || !Items) return false;
        TSet<FString> Seen;
        const TArray<TSharedPtr<FJsonValue>>* Classes = nullptr;
        if (Operation == ECelestFrontendOperation::ListCharacters && Root->TryGetArrayField(TEXT("classes"), Classes))
        {
            for (const auto& Value : *Classes) { FString Key; if (!Value->TryGetString(Key) || Key.IsEmpty()) return false; Parsed.AvailableClasses.Add(Key); }
        }
        for (const auto& Item : *Items)
        {
            const TSharedPtr<FJsonObject>* Object = nullptr;
            FCelestCharacterSummary Summary;
            if (!Item.IsValid() || !Item->TryGetObject(Object) || !Object || !ReadSummary(*Object, Summary)
                || Seen.Contains(Summary.CharacterId)) return false;
            Seen.Add(Summary.CharacterId);
            Parsed.Characters.Add(MoveTemp(Summary));
        }
        if (Operation == ECelestFrontendOperation::CreateCharacter)
        {
            if (!Root->TryGetStringField(TEXT("characterID"), Parsed.CharacterId)
                || !IsCharacterId(Parsed.CharacterId) || !Seen.Contains(Parsed.CharacterId)) return false;
        }
    }
    Output = MoveTemp(Parsed);
    return true;
}
