#pragma once
#include "CoreMinimal.h"
#include "CelestDpsMeter.h"
#include "CelestDamageNumbers.h"
#include "GameFramework/PlayerController.h"
#include "CelestPlayerController.generated.h"
class UUserWidget;

UCLASS()
class CELESTFRONTENDAPI_API ACelestPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    UFUNCTION(Server,Reliable) void ServerOpenMerchant(class ACelestMerchant* Merchant);
    UFUNCTION(Server,Reliable) void ServerSellItem(const FString& Id,int32 Amount,int32 Revision);
    UFUNCTION(Client,Reliable) void ClientOpenMerchant(class ACelestMerchant* Merchant);
    class ACelestMerchant* FindNearbyMerchant() const;
    void CloseMerchant();
    bool IsMerchantOpen() const;
    bool IsMerchantNearby() const;
    UFUNCTION(Client,Reliable) void ClientTrainingMeter(class ACelestTrainingTarget* Target,double Total,double Started,double Last);
    FString TrainingMeterText(class ACelestTrainingTarget* Target) const;
    TMap<TWeakObjectPtr<class ACelestTrainingTarget>,FCelestDpsMeter> TrainingMeters;
    UFUNCTION(Client, Unreliable) void ClientDamageNumber(AActor* Target,FVector Anchor,double Damage,bool bPeriodic,bool bIncoming,bool bCritical=false,bool bHealing=false,ECelestDamageFeedback Feedback=ECelestDamageFeedback::Damage);
    UFUNCTION(Server,Reliable) void ServerVisitDamagePreview();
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
    UFUNCTION(Server,Reliable) void ServerFeedCompanion(const FString& PetId,const FString& ItemId,int32 Revision);
    UFUNCTION(Server,Reliable) void ServerBuyPetMeat(int32 Amount,int32 Revision);
    UFUNCTION(Server,Reliable) void ServerHarvestResource(class ACelestResourceNode* Resource,int32 Revision);
    class ACelestResourceNode* FindGatherResource() const;
    UFUNCTION(Server,Reliable) void ServerOpenStorage(class ACelestStorageAccess* Access);
    UFUNCTION(Server,Reliable) void ServerTransferItem(const FString& Id,bool bDeposit,int32 Amount,int32 Revision);
    UFUNCTION(Server,Reliable) void ServerTransferGold(bool bDeposit,int64 Gold,int32 Silver,int32 Revision);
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
    void RequestGoldTransferAmount(bool bDeposit);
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
    void ActivateDodgeRoll();
    void ToggleSitting();
    FVector MovementSkillDirection() const;
    void RequestActivateSkill(int32 Bar,int32 Index);
    UFUNCTION(Server,Reliable) void ServerSelectForgottenSpell(int32 Number);
    UFUNCTION(Server, Reliable) void ServerLearnSkill(int32 Number, int32 ExpectedRank);
    UFUNCTION(Client, Reliable) void ClientSkillLearned(int32 Number,int32 Rank);
    UFUNCTION(Client, Reliable) void ClientInventoryNotice(const FString& Message);
    class ACelestWorldPickup* FindNearbyPickup() const;
    bool RequestToolbarItem(const FString& Id, int32 Bar, int32 Index);
    void SelectCompanionSlot(int32 Slot);
    void OpenCompanionFormation(int32 Slot);
    void CloseCompanionFormation();
    int32 GetCompanionSelection() const { return CompanionSelection; }
    int32 GetCompanionFocus() const { return CompanionFocus; }
    void SetCompanionFocus(int32 Slot);
    UFUNCTION(Server,Reliable) void ServerSelectCompanion(int32 Slot);
    UFUNCTION(Server,Reliable) void ServerMoveCompanion(const FString& Id,int32 FormationSlot,int32 BagSlot,int32 Revision);
    void RequestMoveCompanion(const FString& Id,int32 FormationSlot,int32 BagSlot);
    FString SelectedCompanionId() const;
    void OfferCaughtCompanionName(const FString& Id);
    UFUNCTION(Server,Reliable) void ServerNameCaughtCompanion(const FString& Id,const FString& Name);
    UFUNCTION(Client,Reliable) void ClientOfferCompanionName(const FString& Id,const FString& Original);
    UFUNCTION(Client,Reliable) void ClientCompanionNameResult(const FString& Id,const FString& Error);
    UFUNCTION(BlueprintCallable, Category="Celest|Game") void ToggleMouseControl();
    UFUNCTION(BlueprintCallable, Category="Celest|Diagnostics") void PrintCharacterData();
private:
    void CycleCompanionSelection();
    FString PendingPetName;
    FString LastNamedPet;
    UPROPERTY() TObjectPtr<class UCelestPetNameWidget> PetNameWindow;
    int32 CompanionSelection=0;
    int32 CompanionFocus=INDEX_NONE;
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestTargetingTest;
#endif
    void GatherTrainingTargets(TArray<class ACelestCreature*>& Out) const;
    void EscapeCombat();
    bool HasManualMovementInput() const;
    void CancelAttackApproach();
    void QueueAttackApproach(class ACelestCreature* Target,double Range,int32 Bar,int32 Index,int32 Number,bool bAuto=false);
    void TickAttackApproach();
    void QueueResourceApproach(class ACelestResourceNode* Resource);
    void TickResourceApproach();
    void CancelResourceApproach();
    TWeakObjectPtr<class ACelestResourceNode> ResourceApproachTarget;
    bool bResourceApproachActive=false;
    double ResourceApproachStarted=0.,ResourceApproachProgress=0.,ResourceApproachSettled=-1.;
    FVector ResourceApproachPosition=FVector::ZeroVector;
    TWeakObjectPtr<class ACelestCreature> ApproachTarget;
    int32 ApproachBar=-1,ApproachIndex=-1,ApproachNumber=0;
    double ApproachRange=0,ApproachStarted=0,ApproachProgress=0,ApproachSettled=-1;
    FVector ApproachPosition=FVector::ZeroVector;
    bool bApproachAuto=false,bAwaitingCombatCancel=false;
    UPROPERTY(Transient) TObjectPtr<class UCelestDamageNumbers> DamageNumbers;
    TOptional<FVector> DamagePreviewReturn;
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
    UPROPERTY(Transient) TObjectPtr<class UCelestMerchantWidget> MerchantWindow;
    TWeakObjectPtr<class ACelestMerchant> ActiveMerchant;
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
    void StopPlayerAttack();
    void StopRunning();
    void ZoomCameraIn();
    void ZoomCameraOut();
    void ZoomCamera(float Direction);
    TWeakObjectPtr<class USpringArmComponent> CameraArm;
    double CameraMinimum=0, CameraDistance=0;
};
