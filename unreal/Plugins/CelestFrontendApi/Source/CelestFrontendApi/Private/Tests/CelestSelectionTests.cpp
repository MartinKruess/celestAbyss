#include "CelestCharacterSelectionWidget.h"
#include "CelestFrontendGameMode.h"
#include "CelestChoiceButton.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "GameFramework/SpectatorPawn.h"
#include "WidgetBlueprint.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Kismet2/KismetEditorUtilities.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestSelectionTest, "Celest.FrontendApi.CharacterSelection", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCelestSelectionTest::RunTest(const FString&)
{
    const auto* Mode = GetDefault<ACelestFrontendGameMode>();
    TestNull(TEXT("Menu has no default gameplay pawn"), Mode->DefaultPawnClass.Get());
    TestNull(TEXT("Menu has no spectator pawn"), Mode->SpectatorClass.Get());
    auto* BP = Cast<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(UCelestCharacterSelectionWidget::StaticClass(),
        GetTransientPackage(), MakeUniqueObjectName(GetTransientPackage(), UWidgetBlueprint::StaticClass(), TEXT("SelectionFixture")),
        BPTYPE_Normal, UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass()));
    BP->bCanCallInitializedWithoutPlayerContext = true; FKismetEditorUtilities::CompileBlueprint(BP);
    auto* UI = NewObject<UCelestCharacterSelectionWidget>(GetTransientPackage(), BP->GeneratedClass); UI->Initialize(); const auto Slate = UI->TakeWidget();
    auto* Enter = Cast<UButton>(UI->GetWidgetFromName(TEXT("SelectionEnterButton")));
    auto* Create = Cast<UButton>(UI->GetWidgetFromName(TEXT("SelectionCreateButton")));
    auto* Cancel = Cast<UButton>(UI->GetWidgetFromName(TEXT("SelectionCancelButton")));
    auto* Cards = Cast<UHorizontalBox>(UI->GetWidgetFromName(TEXT("SelectionCards")));
    if (!Enter || !Create || !Cancel || !Cards) return false;
    UI->Configure({}, TEXT(""), true, true, false);
    TestFalse(TEXT("Empty roster cannot enter"), Enter->GetIsEnabled());
    TestTrue(TEXT("Empty account can create"), Create->GetIsEnabled());
    FCelestCharacterSummary A; A.CharacterId = TEXT("owned-a"); A.CharacterName = TEXT("Figur A"); A.ClassKey = TEXT("Hunter");
    auto B = A; B.CharacterId = TEXT("owned-b"); B.CharacterName = TEXT("Figur B");
    UI->Configure({A, B}, A.CharacterId, true, false, true);
    TestEqual(TEXT("One card per character"), Cards->GetChildrenCount(), 2);
    TestFalse(TEXT("Capacity disables creation"), Create->GetIsEnabled());
    TestTrue(TEXT("Delete confirmation can be cancelled"), Cancel->IsVisible());
    FString Selected; int32 Entries = 0;
    UI->Selected.AddLambda([&](const FString& Key) { Selected = Key; }); UI->Enter.AddLambda([&] { ++Entries; });
    Cast<UCelestChoiceButton>(Cards->GetChildAt(1))->OnClicked.Broadcast();
    TestEqual(TEXT("Card forwards exact owned character ID"), Selected, B.CharacterId);
    TestEqual(TEXT("Card does not enter game automatically"), Entries, 0);
    UI->Configure({A}, TEXT("missing-id"), true, true, false);
    TestFalse(TEXT("Stale selection cannot enter"), Enter->GetIsEnabled());
    UI->Configure({A}, A.CharacterId, false, true, false);
    Enter->OnClicked.Broadcast(); TestEqual(TEXT("Pending request cannot enter twice"), Entries, 0);
    UI->Configure({A}, A.CharacterId, true, true, false);
    Enter->OnClicked.Broadcast(); TestEqual(TEXT("Explicit entry forwards request"), Entries, 1);
    UI->ReleaseSlateResources(true); return true;
}
#endif
