#include "CelestLoginWidget.h"
#include "CelestActionButtonWidget.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/Image.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestPasswordVisibilityTest, "Celest.FrontendApi.PasswordVisibility", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCelestPasswordVisibilityTest::RunTest(const FString&)
{
    auto* Class = LoadClass<UCelestLoginWidget>(nullptr, TEXT("/Game/UI/WBP_Login.WBP_Login_C"));
    if (!TestNotNull(TEXT("Login template loads"), Class)) return false;
    auto* Login = NewObject<UCelestLoginWidget>(GetTransientPackage(), Class);
    if (!TestTrue(TEXT("Login template initializes"), Login->Initialize())) return false;
    const auto SlateWidget = Login->TakeWidget();
    auto* Password = Cast<UEditableTextBox>(Login->GetWidgetFromName(TEXT("PasswordInput")));
    auto* Toggle = Cast<UCelestActionButtonWidget>(Login->GetWidgetFromName(TEXT("PasswordVisibilityActionButton")));
    if (!Password || !Toggle) { AddError(TEXT("Password controls not bound")); return false; }
    TestTrue(TEXT("Password starts masked"), Password->GetIsPassword());
    Password->SetText(FText::FromString(TEXT("synthetic-ui-check")));
    Toggle->OnClicked.Broadcast();
    TestFalse(TEXT("Eye click reveals text"), Password->GetIsPassword());
    TestTrue(TEXT("Reveal preserves input"), Password->GetText().EqualTo(FText::FromString(TEXT("synthetic-ui-check"))));
    TestTrue(TEXT("Hide-action icon is selected"), Toggle->Icon == Login->PasswordHideIcon);
    Toggle->OnClicked.Broadcast();
    TestTrue(TEXT("Second click masks text"), Password->GetIsPassword());
    TestTrue(TEXT("Reveal-action icon is selected"), Toggle->Icon == Login->PasswordRevealIcon);
    const auto OriginalColor = Toggle->IconColor;
    Toggle->SetIconColor(FLinearColor::Red); Toggle->SetButtonColor(FLinearColor(1, 0, 0, .25f));
    TestTrue(TEXT("Per-instance icon color is configurable"), Toggle->IconColor == FLinearColor::Red);
    TestEqual(TEXT("Per-instance background supports transparency"), Toggle->ButtonColor.A, .25f);
    auto* Other = NewObject<UCelestActionButtonWidget>();
    const auto OtherSlate = Other->TakeWidget();
    TestTrue(TEXT("Other instances retain transparent default"), Other->ButtonColor == FLinearColor::Transparent);
    TestTrue(TEXT("Other instances retain their own icon color"), Other->IconColor == FLinearColor::White);
    Toggle->ForceLayoutPrepass(); Other->ForceLayoutPrepass();
    TestEqual(TEXT("Action buttons use a fixed 40px square"), Other->GetDesiredSize(), FVector2D(40, 40));
    TestEqual(TEXT("Different icons and colors keep the same dimensions"), Toggle->GetDesiredSize(), Other->GetDesiredSize());
    Toggle->SetIconColor(OriginalColor); Toggle->SetButtonColor(FLinearColor::Transparent);
    Password->SetIsEnabled(false); Toggle->OnClicked.Broadcast();
    TestTrue(TEXT("Disabled field cannot reveal"), Password->GetIsPassword());
    Password->SetIsEnabled(true); Toggle->OnClicked.Broadcast();
    auto* Submit = Login->FindFunction(TEXT("HandleLogin"));
    if (TestNotNull(TEXT("Submit handler exists"), Submit)) Login->ProcessEvent(Submit, nullptr);
    TestTrue(TEXT("Submit resets masking"), Password->GetIsPassword());
    TestTrue(TEXT("Submit clears password even without a live backend"), Password->GetText().IsEmpty());
    Login->ReleaseSlateResources(true);
    return true;
}
#endif
