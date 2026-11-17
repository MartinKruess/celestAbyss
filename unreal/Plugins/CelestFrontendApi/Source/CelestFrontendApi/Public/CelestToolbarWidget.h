#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestToolbarWidget.generated.h"
class ACelestPlayerState;
class UProgressBar;
class UTextBlock;
class USizeBox;
class UBorder;
class UButton;
class UCelestToolbarLockIcon;
class UCelestToolbarDockIcon;
class UHorizontalBox;
class UVerticalBox;

UENUM(BlueprintType)
enum class ECelestToolbarBar : uint8 { Skills, ItemsAndSkills, LeftSpecialSkills, RightSpecialSkills };
UENUM(BlueprintType)
enum class ECelestToolbarEntryKind : uint8 { Skill, SpecialSkill, Item };

// First layout draft: slots are presentation only. XP reads the replicated player state.
UCLASS(Blueprintable)
class CELESTFRONTENDAPI_API UCelestToolbarWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    void BindState(ACelestPlayerState* NewState);
    UFUNCTION(BlueprintPure, Category="Celest|Toolbar") bool IsEditingLocked() const { return bEditingLocked; }
    UFUNCTION(BlueprintCallable, Category="Celest|Toolbar") void SetEditingLocked(bool bLocked);
    UFUNCTION(BlueprintCallable, Category="Celest|Toolbar") void ToggleEditingLocked();
    UFUNCTION(BlueprintCallable, Category="Celest|Toolbar") void CycleDockMode();
    UFUNCTION(BlueprintPure, Category="Celest|Toolbar") int32 GetDockMode() const { return DockMode; }
    UFUNCTION(BlueprintCallable, Category="Celest|Toolbar") void ToggleExperiencePinned();
    UFUNCTION(BlueprintPure, Category="Celest|Toolbar") bool IsExperiencePinned() const { return bExperiencePinned; }
    UFUNCTION(BlueprintPure, Category="Celest|Toolbar") bool CanAssignToBar(ECelestToolbarBar Bar, ECelestToolbarEntryKind Entry) const;
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeOnMouseEnter(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual void NativeOnMouseLeave(const FPointerEvent& Event) override;
private:
    void Refresh();
    void BuildFormationCards(UVerticalBox& Formation);
    void RefreshFormationCards();
    void SelectFormationCard(int32 Slot);
    UFUNCTION() void SelectFirstFormationCard() { SelectFormationCard(0); }
    UFUNCTION() void SelectSecondFormationCard() { SelectFormationCard(1); }
    UFUNCTION() void SelectThirdFormationCard() { SelectFormationCard(2); }
    void UpdateExperienceHover(const FPointerEvent& Event);
    void RefreshDockMode();
    void RefreshExperienceVisibility();
    void SendSettings();
    TWeakObjectPtr<ACelestPlayerState> State;
    FDelegateHandle ChangeHandle;
    UPROPERTY(Transient) TArray<TObjectPtr<UProgressBar>> ExperienceSegments;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> ExperienceLabel;
    UPROPERTY(Transient) TObjectPtr<UProgressBar> StaminaBar;
    UPROPERTY(Transient) TObjectPtr<USizeBox> StaminaArea;
    UPROPERTY(Transient) TObjectPtr<UBorder> ExperienceHoverArea;
    UPROPERTY(Transient) TObjectPtr<UBorder> ExperienceReadout;
    UPROPERTY(Transient) TObjectPtr<USizeBox> ExtraCompanionSlot;
    UPROPERTY(Transient) TObjectPtr<UButton> EditingLockButton;
    UPROPERTY(Transient) TObjectPtr<UCelestToolbarLockIcon> EditingLockIcon;
    UPROPERTY(Transient) TObjectPtr<UButton> DockModeButton;
    UPROPERTY(Transient) TObjectPtr<UCelestToolbarDockIcon> DockModeIcon;
    UPROPERTY(Transient) TObjectPtr<UHorizontalBox> DockRow;
    UPROPERTY(Transient) TObjectPtr<UBorder> LeftDock;
    UPROPERTY(Transient) TObjectPtr<UBorder> RightDock;
    UPROPERTY(Transient) TObjectPtr<UButton> ExperienceToggleButton;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> ExperienceToggleLabel;
    bool bExperiencePinned = false;
    bool bExperienceHovered = false;
    int32 DockMode = 0;
    // Assignment/drop handlers must check IsEditingLocked(); activation must not.
    bool bEditingLocked = false;
    bool bSettingsLoaded = false;
};
