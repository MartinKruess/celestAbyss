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
    virtual void PlayerTick(float Seconds) override;
    virtual void Destroyed() override;
    virtual void OnRep_PlayerState() override;
    UFUNCTION(Server, Reliable) void ServerSubmitAdmission(const FString& Ticket);
    UFUNCTION(Server, Reliable) void ServerSaveAndLeave(bool bLogout, bool bQuit);
    UFUNCTION(Server,Reliable) void ServerRequestRespawn();
    bool IsDead() const;
    void UpdateDeathScreen();
    UFUNCTION(Client, Reliable) void ClientEnteredGame();
    UFUNCTION(Client, Reliable) void ClientAdmissionFailed(const FString& Message);
    UFUNCTION(Client, Reliable) void ClientSaveFinished(bool bSuccess, bool bLogout, const FString& Message);
    UFUNCTION(Client, Reliable) void ClientLeftGame(bool bLogout, bool bQuit, const FString& Message);
    UFUNCTION(Client, Reliable) void ClientDeparturePending(bool bLogout,bool bQuit);
    UFUNCTION(Client, Reliable) void ClientStorageCountdown(int32 Seconds,bool bRecoveryUsed);
    void FinishLoadingGame();
    UFUNCTION(BlueprintCallable, Category="Celest|Game") void SaveAndLeave(bool bLogout);
    UFUNCTION(BlueprintCallable, Category="Celest|Game") void QuitGame();
    bool HasEndedGameSession() const { return bServerSessionEnded; }
    void MarkGameSessionEnded() { bServerSessionEnded = true; }
    UFUNCTION(BlueprintCallable, Category="Celest|Game") void ToggleMenu();
    UFUNCTION(BlueprintCallable, Category="Celest|Game") void ToggleCharacterStats();
    UFUNCTION(BlueprintCallable, Category="Celest|Game") void ToggleSkills();
    UFUNCTION(BlueprintCallable, Category="Celest|Game") void ToggleInventory();
    UFUNCTION(Server, Reliable) void ServerSetToolbarSettings(int32 Mode, bool bIsLocked);
    UFUNCTION(Server, Reliable) void ServerPickupItem(class ACelestWorldPickup* Item);
    UFUNCTION(Server, Reliable) void ServerCompactInventory();
    UFUNCTION(Server,Reliable) void ServerUseItem(const FString& Id,int32 Revision);
    UFUNCTION(Server,Reliable) void ServerOpenStorage(class ACelestStorageAccess* Access);
    UFUNCTION(Server,Reliable) void ServerTransferItem(const FString& Id,bool bDeposit,int32 Amount,int32 Revision);
    UFUNCTION(Server,Reliable) void ServerTransferGold(bool bDeposit,int64 Amount,int32 Revision);
    UFUNCTION(Server,Reliable) void ServerMoveItem(const FString& Id,int32 Slot,int32 Revision,bool bStorage);
    UFUNCTION(Server,Reliable) void ServerSplitStack(const FString& Id,bool bStorage,int32 Amount,int32 Slot,int32 Revision);
    UFUNCTION(Server,Reliable) void ServerCompactStorage();
    UFUNCTION(Server,Reliable) void ServerUseSkillQuestCube(class ACelestSkillQuestCube* Cube);
    void RequestSplitStack(const FString& Id,bool bStorage,int32 Slot);
    void CloseQuantity();
    UFUNCTION(Client,Reliable) void ClientOpenStorage();
    void RequestUseItem(const FString& Id);
    void RequestItemTransfer(const FString& Id,bool bDeposit,bool bChooseAmount=true);
    bool IsStorageOpen() const;
    void RequestGoldTransfer(bool bDeposit,int64 Amount);
    void RequestMoveItem(const FString& Id,int32 Slot,bool bStorage=false);
    void CloseStorage();
    class ACelestStorageAccess* FindNearbyStorage() const;
    UFUNCTION(Server, Reliable) void ServerTrainingAttack(class ACelestCreature* Target, bool bArea);
    UFUNCTION(BlueprintCallable, Category="Celest|Diagnostics") void TrainingSingleAttack();
    UFUNCTION(BlueprintCallable, Category="Celest|Diagnostics") void TrainingAreaAttack();
    UFUNCTION(BlueprintCallable, Category="Celest|Targeting") void CycleTrainingTarget();
    UFUNCTION(BlueprintPure, Category="Celest|Targeting") class ACelestCreature* GetSelectedTrainingTarget() const;
    UFUNCTION(Server, Reliable) void ServerAssignToolbarItem(const FString& Id, int32 Bar, int32 Index);
    UFUNCTION(Server, Reliable) void ServerAssignToolbarSkill(int32 Number,int32 Bar,int32 Index);
    UFUNCTION(Server, Reliable) void ServerRemoveToolbarBinding(int32 Bar,int32 Index,int32 Number,const FString& InstanceId);
    bool RequestRemoveToolbarBinding(class UCelestItemDragOperation*);
    void BeginToolbarDrag();
    void EndToolbarDrag();
    bool RequestToolbarSkill(int32 Number,int32 Bar,int32 Index);
    void ActivateSkillSlot(int32 Index);
    void RequestActivateSkill(int32 Bar,int32 Index);
    UFUNCTION(Server, Reliable) void ServerLearnSkill(int32 Number, int32 ExpectedRank);
    UFUNCTION(Client, Reliable) void ClientSkillLearned(int32 Number,int32 Rank);
    UFUNCTION(Client, Reliable) void ClientInventoryNotice(const FString& Message);
    class ACelestWorldPickup* FindNearbyPickup() const;
    bool RequestToolbarItem(const FString& Id, int32 Bar, int32 Index);
    UFUNCTION(BlueprintCallable, Category="Celest|Game") void ToggleMouseControl();
    UFUNCTION(BlueprintCallable, Category="Celest|Diagnostics") void PrintCharacterData();
private:
    bool bDeathInputLocked=false;
    UPROPERTY(Transient) TObjectPtr<class UCelestDeathScreen> DeathScreen;
    UPROPERTY(Transient) TObjectPtr<class ACameraActor> DeathCamera;
    bool bServerSessionEnded = false;
    bool bAdmissionConfirmed=false,bEntryCompletionSent=false;
    void TryCompleteAdmission();
    UPROPERTY(Transient) TObjectPtr<UUserWidget> ToolbarClearZone;
    UPROPERTY(Transient) TObjectPtr<UUserWidget> Frontend;
    UPROPERTY(Transient) TObjectPtr<UUserWidget> GameMenu;
    UPROPERTY(Transient) TObjectPtr<class UCelestCharacterWidget> CharacterWindow;
    UPROPERTY(Transient) TObjectPtr<class UCelestCharacterWidget> CharacterHUD;
    UPROPERTY(Transient) TObjectPtr<class UCelestToolbarWidget> Toolbar;
    UPROPERTY(Transient) TObjectPtr<class UCelestSkillsWidget> SkillsWindow;
    UPROPERTY(Transient) TObjectPtr<class UCelestInventoryWidget> InventoryWindow;
    UPROPERTY(Transient) TObjectPtr<class UCelestStorageWidget> StorageWindow;
    UPROPERTY(Transient) TObjectPtr<class UCelestQuantityWidget> QuantityWindow;
    void CloseInventoryWindows();
    UPROPERTY(Transient) TObjectPtr<class UCelestPickupPromptWidget> PickupPrompt;
    UPROPERTY(Transient) TObjectPtr<class UCelestTargetWidget> TargetHUD;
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
    void SelectTrainingTarget();
    void SetTrainingTarget(class ACelestCreature* Target);
    class ACelestCreature* ResolveTrainingTarget();
    bool IsTrainingInputAllowed() const;
    TWeakObjectPtr<class ACelestCreature> TrainingTarget;
    double NextTrainingAttackTime=-1;
    void StartRunning();
    void ActivateItemSlot(int32 Index);
    void PreviewWindGesture();
    void ToggleAutoAttack();
    void StopRunning();
    void ZoomCameraIn();
    void ZoomCameraOut();
    void ZoomCamera(float Direction);
    TWeakObjectPtr<class USpringArmComponent> CameraArm;
    double CameraMinimum=0, CameraDistance=0;
};
