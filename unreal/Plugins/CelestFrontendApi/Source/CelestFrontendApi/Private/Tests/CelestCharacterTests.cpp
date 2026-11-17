#include "CelestFrontendProtocol.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestCharacterContractTest, "Celest.FrontendApi.CharacterContract", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCelestCharacterContractTest::RunTest(const FString& Parameters)
{
    const FString Character = TEXT(R"({"_id":"0123456789abcdef01234567","charName":"Tester","class":"Hunter","race":"Elf","server":"Asgard","level":1})");
    FCelestFrontendResult Result;
    TestTrue(TEXT("Empty account has a valid empty selection"), CelestFrontendProtocol::ParseCharacters(ECelestFrontendOperation::ListCharacters, TEXT("{\"characters\":[]}"), Result));
    TestTrue(TEXT("List summary parsed"), CelestFrontendProtocol::ParseCharacters(ECelestFrontendOperation::ListCharacters, TEXT("{\"characters\":[") + Character + TEXT("]}"), Result));
    TestEqual(TEXT("Name available to Blueprint"), Result.Characters[0].CharacterName, FString(TEXT("Tester")));
    TestTrue(TEXT("Creation uses its own reply, not a login reply"), CelestFrontendProtocol::ParseCharacters(ECelestFrontendOperation::CreateCharacter, TEXT("{\"characterID\":\"0123456789abcdef01234567\",\"userData\":{\"characters\":[") + Character + TEXT("]}}"), Result));
    TestTrue(TEXT("Delete supports an empty remaining roster"), CelestFrontendProtocol::ParseCharacters(ECelestFrontendOperation::DeleteCharacter, TEXT("{\"userData\":{\"characters\":[]}}"), Result));
    TestTrue(TEXT("Loaded document preserved for later gameplay migration"), CelestFrontendProtocol::ParseCharacters(ECelestFrontendOperation::GetCharacter, Character, Result));
    TestEqual(TEXT("Read-only load payload"), Result.CharacterDataJson, Character);
    TestFalse(TEXT("Malformed partial roster rejected"), CelestFrontendProtocol::ParseCharacters(ECelestFrontendOperation::ListCharacters, TEXT("{\"characters\":[{}]}"), Result));
    TestFalse(TEXT("Missing roster is not an empty successful roster"), CelestFrontendProtocol::ParseCharacters(ECelestFrontendOperation::ListCharacters, TEXT("{}"), Result));
    TestFalse(TEXT("Fractional level rejected"), CelestFrontendProtocol::ParseCharacters(ECelestFrontendOperation::GetCharacter, Character.Replace(TEXT("\"level\":1"), TEXT("\"level\":1.5")), Result));
    FCelestFrontendInput Input;
    Input.Username = TEXT("must-not-be-sent"); Input.Password = TEXT("must-not-be-sent");
    Input.CharacterName = TEXT(" Tester "); Input.ClassKey = TEXT("Hunter");
    FString Verb, Path, Body;
    TestTrue(TEXT("Creation request valid"), CelestFrontendProtocol::BuildCharacterRequest(ECelestFrontendOperation::CreateCharacter, Input, Verb, Path, Body));
    TestEqual(TEXT("Creation method"), Verb, FString(TEXT("POST")));
    TestTrue(TEXT("Creation sends name"), Body.Contains(TEXT("Tester")));
    TestFalse(TEXT("Credentials do not leak into character requests"), Body.Contains(TEXT("must-not-be-sent")));
    TestFalse(TEXT("Client cannot set owner or inventory"), Body.Contains(TEXT("accountID")) || Body.Contains(TEXT("inventory")));
    Input.CharacterId = TEXT("../user/logout");
    TestFalse(TEXT("Path injection rejected"), CelestFrontendProtocol::BuildCharacterRequest(ECelestFrontendOperation::DeleteCharacter, Input, Verb, Path, Body));
    Input.CharacterId = TEXT("0123456789abcdef01234567");
    TestTrue(TEXT("Delete request valid"), CelestFrontendProtocol::BuildCharacterRequest(ECelestFrontendOperation::DeleteCharacter, Input, Verb, Path, Body));
    TestEqual(TEXT("Delete method"), Verb, FString(TEXT("DELETE")));
    TestTrue(TEXT("Delete has no save payload"), Body.IsEmpty());
    return true;
}
#endif
