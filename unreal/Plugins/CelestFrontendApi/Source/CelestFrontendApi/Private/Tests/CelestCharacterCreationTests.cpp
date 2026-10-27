#include "CelestCharacterCreationWidget.h"
#include "CelestChoiceButton.h"
#include "Components/EditableTextBox.h"
#include "Components/Button.h"
#include "Components/UniformGridPanel.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestCreationTest, "Celest.FrontendApi.CharacterCreation", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCelestCreationTest::RunTest(const FString&)
{
    auto* Class = LoadClass<UCelestCharacterCreationWidget>(nullptr, TEXT("/Game/UI/WBP_CharacterCreation.WBP_CharacterCreation_C"));
    if (!TestNotNull(TEXT("Separate creation template loads"), Class)) return false;
    auto* UI = NewObject<UCelestCharacterCreationWidget>(GetTransientPackage(), Class);
    UI->Initialize(); const auto Slate = UI->TakeWidget();
    UI->Configure({TEXT("Adventurer"), TEXT("Hunter"), TEXT("Gladiator"), TEXT("Knight"), TEXT("Druide")}, true);
    auto* Name = Cast<UEditableTextBox>(UI->GetWidgetFromName(TEXT("CreationNameInput")));
    auto* Submit = Cast<UButton>(UI->GetWidgetFromName(TEXT("CreationSubmitButton")));
    auto* Back = Cast<UButton>(UI->GetWidgetFromName(TEXT("CreationBackButton")));
    auto* Human = Cast<UCelestChoiceButton>(UI->GetWidgetFromName(TEXT("Race_Human")));
    auto* Aurora = Cast<UCelestChoiceButton>(UI->GetWidgetFromName(TEXT("Race_Aurora")));
    if (!Name || !Submit || !Back || !Human || !Aurora) { AddError(TEXT("Creation controls missing")); return false; }
    TestTrue(TEXT("All supplied race icons are referenced"), UI->HumanIcon && UI->AuroraIcon && UI->UmbraIcon);
    int32 Submits = 0, Backs = 0; FString LastName, LastClass;
    UI->Submitted.AddLambda([&](const FString& N, const FString& C) { ++Submits; LastName = N; LastClass = C; });
    UI->Back.AddLambda([&] { ++Backs; });
    Name->SetText(FText::FromString(TEXT("  Testfigur  ")));
    TestFalse(TEXT("Name alone cannot create a character"), Submit->GetIsEnabled());
    Human->OnClicked.Broadcast();
    auto FindClass = [&](const FString& Key) -> UCelestChoiceButton*
    {
        auto* Grid = Cast<UUniformGridPanel>(UI->GetWidgetFromName(TEXT("CreationClassGrid")));
        if (Grid) for (auto* Child : Grid->GetAllChildren())
            if (auto* Choice = Cast<UCelestChoiceButton>(Child); Choice && Choice->ChoiceKey == Key) return Choice;
        return nullptr;
    };
    auto* Adventurer = FindClass(TEXT("Adventurer"));
    if (!TestNotNull(TEXT("Human offers the existing Adventurer class"), Adventurer)) return false;
    Adventurer->OnClicked.Broadcast();
    TestTrue(TEXT("Adventurer can be selected for creation"), Submit->GetIsEnabled());
    UI->ClearDraft(); Name->SetText(FText::FromString(TEXT("  Testfigur  "))); Human->OnClicked.Broadcast();
    auto* Hunter = FindClass(TEXT("Hunter"));
    auto* Knight = FindClass(TEXT("Knight"));
    if (!Hunter || !Knight) { AddError(TEXT("Race class cards missing")); return false; }
    TestTrue(TEXT("Knight key offers the confirmed Ritter class"), Knight->GetIsEnabled());
    TestFalse(TEXT("Choosing a race does not choose a class"), Submit->GetIsEnabled());
    Knight->OnClicked.Broadcast();
    TestTrue(TEXT("Ritter can be selected for creation"), Submit->GetIsEnabled());
    Hunter->OnClicked.Broadcast(); TestTrue(TEXT("Known allowed class enables valid draft"), Submit->GetIsEnabled());
    Aurora->OnClicked.Broadcast(); TestFalse(TEXT("Race change clears previous class"), Submit->GetIsEnabled());
    Hunter->OnClicked.Broadcast(); TestFalse(TEXT("Stale cross-race class cannot be submitted"), Submit->GetIsEnabled());
    auto* Druid = FindClass(TEXT("Druide"));
    if (!TestNotNull(TEXT("Aurora gets its existing API class"), Druid)) return false;
    Druid->OnClicked.Broadcast();
    UI->Configure({TEXT("Adventurer"), TEXT("Hunter"), TEXT("Gladiator"), TEXT("Knight"), TEXT("Druide")}, true, false);
    TestFalse(TEXT("Account capacity disables submit"), Submit->GetIsEnabled()); TestTrue(TEXT("Back remains usable at capacity"), Back->GetIsEnabled());
    UI->Configure({TEXT("Adventurer"), TEXT("Hunter"), TEXT("Gladiator"), TEXT("Knight"), TEXT("Druide")}, true);
    Back->OnClicked.Broadcast(); TestEqual(TEXT("Back only navigates"), Backs, 1); TestEqual(TEXT("No request before explicit submit"), Submits, 0);
    Submit->OnClicked.Broadcast(); Submit->OnClicked.Broadcast();
    TestEqual(TEXT("Double submit dispatches once"), Submits, 1);
    TestEqual(TEXT("Submitted name is trimmed"), LastName, FString(TEXT("Testfigur")));
    TestEqual(TEXT("Legacy API key remains unchanged"), LastClass, FString(TEXT("Druide")));
    UI->ClearDraft(); TestTrue(TEXT("Draft clears after confirmed completion"), Name->GetText().IsEmpty());
    UI->ReleaseSlateResources(true); return true;
}
#endif
