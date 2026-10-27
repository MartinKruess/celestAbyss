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
UCLASS()
class CELESTFRONTENDAPI_API ACelestGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ACelestGameMode();
    virtual void BeginPlay() override;
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;
    virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;
    virtual bool PlayerCanRestart_Implementation(APlayerController* Player) override;
    void Admit(ACelestPlayerController* Controller, const FString& Ticket);
    void SaveAndLeave(ACelestPlayerController* Controller, bool bLogout);
    void Disconnect(ACelestPlayerController* Controller);
    void Pickup(ACelestPlayerController* Controller, class ACelestWorldPickup* Item);
    void LearnSkill(ACelestPlayerController* Controller, int32 Number, int32 ExpectedRank);
    void RemoveToolbarBinding(ACelestPlayerController*,int32 Bar,int32 Index,int32 Number,const FString& InstanceId);
    void AssignToolbarSkill(ACelestPlayerController* Controller,int32 Number,int32 Bar,int32 Index);
    void AssignToolbarItem(ACelestPlayerController* Controller, const FString& Id, int32 Bar, int32 Index);
    void CompactInventory(ACelestPlayerController* Controller);
private:
    void SaveInventoryChange(ACelestPlayerController* Controller);
    void SpawnInventoryTestItems(APawn* Pawn);
    bool bTestItemsSpawned = false;
    FCelestPlayState Snapshot(APlayerController* Controller, const FCelestGameConnection& Record) const;
    void Autosave();
    void SaveDisconnected(FGuid Handle, FCelestPlayState State, int32 Attempts);
    TMap<APlayerController*, FCelestGameConnection> Connections;
    TSet<APlayerController*> PendingAdmissions;
    FTimerHandle AutosaveTimer;
};
