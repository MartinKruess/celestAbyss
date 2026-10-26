#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CelestPlayerController.generated.h"
class UUserWidget;

UCLASS()
class CELESTFRONTENDAPI_API ACelestPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;
    virtual void Destroyed() override;
    virtual void OnRep_PlayerState() override;
    UFUNCTION(Server, Reliable) void ServerSubmitAdmission(const FString& Ticket);
    UFUNCTION(Server, Reliable) void ServerSaveAndLeave(bool bLogout);
    UFUNCTION(Client, Reliable) void ClientEnteredGame();
    UFUNCTION(Client, Reliable) void ClientAdmissionFailed(const FString& Message);
    UFUNCTION(Client, Reliable) void ClientSaveFinished(bool bSuccess, bool bLogout, const FString& Message);
    UFUNCTION(BlueprintCallable, Category="Celest|Game") void SaveAndLeave(bool bLogout);
    UFUNCTION(BlueprintCallable, Category="Celest|Game") void ToggleMenu();
    UFUNCTION(BlueprintCallable, Category="Celest|Game") void ToggleCharacterStats();
    UFUNCTION(BlueprintCallable, Category="Celest|Game") void ToggleSkills();
    UFUNCTION(BlueprintCallable, Category="Celest|Game") void ToggleInventory();
    UFUNCTION(Server, Reliable) void ServerSetToolbarSettings(int32 Mode, bool bIsLocked);
    UFUNCTION(Server, Reliable) void ServerPickupItem(class ACelestWorldPickup* Item);
    UFUNCTION(Server, Reliable) void ServerAssignToolbarItem(const FString& Id, int32 Bar, int32 Index);
    UFUNCTION(Server, Reliable) void ServerAssignToolbarSkill(int32 Number,int32 Bar,int32 Index);
    UFUNCTION(Server, Reliable) void ServerRemoveToolbarBinding(int32 Bar,int32 Index,int32 Number,const FString& InstanceId);
    bool RequestRemoveToolbarBinding(class UCelestItemDragOperation*);
    void BeginToolbarDrag();
    void EndToolbarDrag();
    bool RequestToolbarSkill(int32 Number,int32 Bar,int32 Index);
    UFUNCTION(Server, Reliable) void ServerLearnSkill(int32 Number, int32 ExpectedRank);
    UFUNCTION(Client, Reliable) void ClientSkillLearned(int32 Number,int32 Rank);
    UFUNCTION(Client, Reliable) void ClientInventoryNotice(const FString& Message);
    class ACelestWorldPickup* FindNearbyPickup() const;
    bool RequestToolbarItem(const FString& Id, int32 Bar, int32 Index);
    UFUNCTION(BlueprintCallable, Category="Celest|Game") void ToggleMouseControl();
    UFUNCTION(BlueprintCallable, Category="Celest|Diagnostics") void PrintCharacterData();
private:
    UPROPERTY(Transient) TObjectPtr<UUserWidget> ToolbarClearZone;
    UPROPERTY(Transient) TObjectPtr<UUserWidget> Frontend;
    UPROPERTY(Transient) TObjectPtr<UUserWidget> GameMenu;
    UPROPERTY(Transient) TObjectPtr<class UCelestCharacterWidget> CharacterWindow;
    UPROPERTY(Transient) TObjectPtr<class UCelestCharacterWidget> CharacterHUD;
    UPROPERTY(Transient) TObjectPtr<class UCelestToolbarWidget> Toolbar;
    UPROPERTY(Transient) TObjectPtr<class UCelestSkillsWidget> SkillsWindow;
    UPROPERTY(Transient) TObjectPtr<class UCelestInventoryWidget> InventoryWindow;
    UPROPERTY(Transient) TObjectPtr<class UCelestPickupPromptWidget> PickupPrompt;
    TWeakObjectPtr<class ACelestPlayerState> ObservedState;
    FDelegateHandle DataHandle;
    bool bReportLogged = false;
    void DataChanged();
    bool bEnteredGame = false;
    bool bMouseControl = false;
    bool bUiLookBlocked = false;
    void ApplyGameInputMode();
    void BindCharacterWidgets();
    void InteractPickup();
};
