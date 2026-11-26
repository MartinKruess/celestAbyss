#include "CelestLoginWidget.h"
#include "CelestFrontendApiSubsystem.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"
#include "CelestActionButtonWidget.h"
#include "Engine/GameInstance.h"
#include "CelestUiStyle.h"

void UCelestLoginWidget::NativeConstruct()
{
    Super::NativeConstruct();
    bAttached = true;
    SetPasswordVisible(false);
    PasswordVisibilityActionButton->OnClicked.AddUniqueDynamic(this, &UCelestLoginWidget::TogglePasswordVisibility);
    LoginButton->OnClicked.AddUniqueDynamic(this, &UCelestLoginWidget::HandleLogin);
    if (LogoutButton) LogoutButton->SetVisibility(ESlateVisibility::Collapsed);
    StatusText->SetVisibility(ESlateVisibility::Collapsed);
    RefreshSessionState();
}

void UCelestLoginWidget::NativeDestruct()
{
    bAttached = false;
    LoginButton->OnClicked.RemoveDynamic(this, &UCelestLoginWidget::HandleLogin);
    PasswordVisibilityActionButton->OnClicked.RemoveDynamic(this, &UCelestLoginWidget::TogglePasswordVisibility);
    SetPasswordVisible(false);
    PasswordInput->SetText(FText::GetEmpty());
    Super::NativeDestruct();
}

void UCelestLoginWidget::RefreshSessionState()
{
    const auto* Api = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCelestFrontendApiSubsystem>() : nullptr;
    SetBusy(Api && Api->IsRequestInProgress());
}

void UCelestLoginWidget::SetBusy(bool bBusy)
{
    const auto* Api = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCelestFrontendApiSubsystem>() : nullptr;
    const bool bHasSession = Api && (Api->IsAuthenticated() || Api->CanRefreshSession());
    LoginButton->SetIsEnabled(!bBusy && !bHasSession);
    UsernameInput->SetIsEnabled(!bBusy && !bHasSession);
    PasswordInput->SetIsEnabled(!bBusy && !bHasSession);
    PasswordVisibilityActionButton->SetIsEnabled(!bBusy && !bHasSession);
}

void UCelestLoginWidget::SetPasswordVisible(bool bVisible)
{
    PasswordInput->SetIsPassword(!bVisible);
    PasswordVisibilityActionButton->SetToolTipText(FText::FromString(bVisible ? TEXT("Passwort verbergen") : TEXT("Passwort anzeigen")));
    PasswordVisibilityActionButton->SetIcon(bVisible ? PasswordHideIcon : PasswordRevealIcon);
}

void UCelestLoginWidget::TogglePasswordVisibility()
{
    if (!PasswordInput->GetIsEnabled()) return;
    SetPasswordVisible(PasswordInput->GetIsPassword());
    PasswordInput->SetKeyboardFocus();
}

void UCelestLoginWidget::HandleLogin()
{
    FCelestFrontendInput Input;
    Input.Username = UsernameInput->GetText().ToString();
    Input.Password = PasswordInput->GetText().ToString();
    SetPasswordVisible(false);
    PasswordInput->SetText(FText::GetEmpty());
    auto* Api = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCelestFrontendApiSubsystem>() : nullptr;
    if (!Api) return;
    SetBusy(true);
    StatusText->SetVisibility(ESlateVisibility::Visible);
    StatusText->SetText(FText::FromString(TEXT("Verbindung wird hergestellt …")));
    StatusText->SetColorAndOpacity(CelestUi::Accent());
    const TWeakObjectPtr<UCelestLoginWidget> WeakThis(this);
    Api->Execute(ECelestFrontendOperation::Login, Input, [WeakThis](const FCelestFrontendResult& Result, const FCelestFrontendError& Error)
    {
        if (!WeakThis.IsValid() || !WeakThis->bAttached) return;
        auto* Widget = WeakThis.Get();
        Widget->SetBusy(false);
        Widget->StatusText->SetVisibility(Error.Code.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
        Widget->StatusText->SetColorAndOpacity(CelestUi::Error());
        Widget->StatusText->SetText(Error.Message);
        Widget->OnSessionChanged(Result.bAuthenticated);
    });
}
