#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestFrontendTypes.h"
#include "CelestLoginWidget.generated.h"

class UEditableTextBox;
class UButton;
class UTextBlock;
class UTexture2D;
class UCelestActionButtonWidget;

// Presentation only: session credentials remain inside the frontend API subsystem.
UCLASS(Abstract, Blueprintable)
class CELESTFRONTENDAPI_API UCelestLoginWidget : public UUserWidget
{
    GENERATED_BODY()
protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UEditableTextBox> UsernameInput;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UEditableTextBox> PasswordInput;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UCelestActionButtonWidget> PasswordVisibilityActionButton;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UButton> LoginButton;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UButton> LogoutButton;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> StatusText;

public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Appearance") TObjectPtr<UTexture2D> PasswordRevealIcon;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Appearance") TObjectPtr<UTexture2D> PasswordHideIcon;

protected:
    UFUNCTION(BlueprintImplementableEvent, Category="Celest|Login") void OnSessionChanged(bool bAuthenticated);
private:
    UFUNCTION() void HandleLogin();
    UFUNCTION() void HandleLogout();
    UFUNCTION() void TogglePasswordVisibility();
    void SetPasswordVisible(bool bVisible);
    void SetBusy(bool bBusy);
    void Submit(ECelestFrontendOperation Operation, const FCelestFrontendInput& Input);
    bool bAttached = false;
};
