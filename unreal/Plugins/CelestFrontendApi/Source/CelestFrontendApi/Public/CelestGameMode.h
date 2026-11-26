#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CelestPlayTypes.h"
#include "CelestGameMode.generated.h"
class ACelestPlayerController;
struct FCelestGameConnection
{
    FGuid Handle;
    FCelestPlayState LastState;
    bool bLeaving = false;
};
struct FCelestLeavingPlayer { bool bLogout=false,bQuit=false; };
UCLASS()
class CELESTFRONTENDAPI_API ACelestGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ACelestGameMode();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;
    virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;
    virtual bool PlayerCanRestart_Implementation(APlayerController* Player) override;
    void Admit(ACelestPlayerController* Controller, const FString& Ticket);
    void SaveAndLeave(ACelestPlayerController* Controller, bool bLogout, bool bQuit=false);
    void DrainForShutdown();
    void Disconnect(ACelestPlayerController* Controller);
    void Pickup(ACelestPlayerController* Controller, class ACelestWorldPickup* Item);
    void LearnSkill(ACelestPlayerController* Controller, int32 Number, int32 ExpectedRank);
    void RemoveToolbarBinding(ACelestPlayerController*,int32 Bar,int32 Index,int32 Number,const FString& InstanceId);
    void AssignToolbarSkill(ACelestPlayerController* Controller,int32 Number,int32 Bar,int32 Index);
    void AssignToolbarItem(ACelestPlayerController* Controller, const FString& Id, int32 Bar, int32 Index);
    void CompactInventory(ACelestPlayerController* Controller);
    void RewardCreature(ACelestPlayerController*,class ACelestCreature*);
    bool ResolveCreatureTaming(ACelestPlayerController*, class ACelestDevMonster*, double Mana, double Cooldown, double Chance);
    void MoveCompanion(ACelestPlayerController*, const FString& Id,int32 FormationSlot,int32 BagSlot,int32 Revision);
    bool CanUseCompanion(ACelestPlayerController*, const FString& Id,bool bRecall);
    bool UseCompanion(ACelestPlayerController*, const FString& Id,bool bRecall,double Mana,double Cooldown);
    void UseItem(ACelestPlayerController*,const FString& Id,int32 Revision);
    void FeedCompanion(ACelestPlayerController*,const FString& PetId,const FString& ItemId,int32 Revision);
    void BuyPetMeat(ACelestPlayerController*,int32 Amount,int32 Revision);
    void HarvestResource(ACelestPlayerController*,class ACelestResourceNode*,int32 Revision);
    void OpenStorage(ACelestPlayerController*,class ACelestStorageAccess*);
    void OpenMerchant(ACelestPlayerController*,class ACelestMerchant*);
    void SellItem(ACelestPlayerController*,const FString& Id,int32 Amount,int32 Revision);
    void TransferItem(ACelestPlayerController*,const FString& Id,bool bDeposit,int32 Amount,int32 Revision);
    void TransferGold(ACelestPlayerController*,bool bDeposit,int64 Amount,int32 Revision,int32 Silver=0);
    void MoveInventoryItem(ACelestPlayerController*,const FString& Id,int32 Slot,int32 Revision,bool bStorage=false);
    void SplitStack(ACelestPlayerController*,const FString& Id,bool bStorage,int32 Amount,int32 Slot,int32 Revision);
    void CompactStorage(ACelestPlayerController*);
    void UseSkillQuestCube(ACelestPlayerController*,class ACelestSkillQuestCube*);
    void RespawnPlayer(ACelestPlayerController*);
    void SaveLifecycle(ACelestPlayerController*);
private:
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestLifecycleTest;
    friend class FCelestInventorySliceTest;
#endif
    void SaveInventoryChange(ACelestPlayerController* Controller);
    void RemoveCompanions(ACelestPlayerController*);
    class ACelestPlayerState* InteractionPlayer(ACelestPlayerController* Controller,bool bRequireAlive=true) const;
    void CompleteInventoryMutation(ACelestPlayerController* Controller,bool bIncrementRevision=true);
    void SpawnInventoryTestItems(APawn* Pawn);
    void SpawnDevMapFixtures();
    bool bTestItemsSpawned = false;
    FCelestPlayState Snapshot(APlayerController* Controller, const FCelestGameConnection& Record) const;
    void Autosave();
    void SaveDisconnected(FGuid Handle, FCelestPlayState State, int32 Attempts);
    void EndParticipation(ACelestPlayerController* Controller, bool bLogout, bool bQuit, const FString& Reason, bool bNotify=true);
    void CheckSessions();
    void StorageCountdownChanged(int32 Seconds);
    bool bShuttingDown=false,bRollbackShutdown=false;
    FDelegateHandle ExitHandle;
    TMap<APlayerController*, FCelestGameConnection> Connections;
    TMap<ACelestPlayerController*,TWeakObjectPtr<class ACelestStorageAccess>> OpenStorages;
    bool CanUseStorage(ACelestPlayerController*) const;
    TMap<ACelestPlayerController*,TWeakObjectPtr<class ACelestMerchant>> OpenMerchants;
    bool CanUseMerchant(ACelestPlayerController*) const;
    TMap<APlayerController*, FCelestLeavingPlayer> LeavingPlayers;
    TSet<APlayerController*> PendingAdmissions;
    FTimerHandle AutosaveTimer;
    FTimerHandle SessionTimer;
};
