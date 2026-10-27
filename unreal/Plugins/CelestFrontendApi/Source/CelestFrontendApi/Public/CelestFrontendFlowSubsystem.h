#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Engine/EngineBaseTypes.h"
#include "CelestFrontendTypes.h"
#include "Containers/Ticker.h"
#include "CelestFrontendFlowSubsystem.generated.h"

class UCelestFrontendApiSubsystem;
class UNetDriver;
UENUM(BlueprintType)
enum class ECelestFrontendStep : uint8 { Login, Characters, Connecting, Playing, Saving };
DECLARE_MULTICAST_DELEGATE(FCelestFlowChanged);
DECLARE_MULTICAST_DELEGATE_OneParam(FCelestCharacterCreated, const FString&);

UCLASS()
class CELESTFRONTENDAPI_API UCelestFrontendFlowSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure, Category="Celest|Frontend", meta=(WorldContext="WorldContextObject"))
    static UCelestFrontendFlowSubsystem* GetFrontendFlow(UObject* WorldContextObject);
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    UFUNCTION(BlueprintCallable, Category="Celest|Frontend") void RefreshCharacters();
    UFUNCTION(BlueprintCallable, Category="Celest|Frontend") void CreateCharacter(const FString& Name, const FString& ClassKey);
    UFUNCTION(BlueprintCallable, Category="Celest|Frontend") void SelectCharacter(const FString& Id);
    UFUNCTION(BlueprintCallable, Category="Celest|Frontend") void ConfirmDeleteSelected();
    UFUNCTION(BlueprintCallable, Category="Celest|Frontend") void EnterSelectedCharacter();
    UFUNCTION(BlueprintCallable, Category="Celest|Frontend") void Logout();
    UFUNCTION(BlueprintPure, Category="Celest|Frontend") ECelestFrontendStep GetStep() const { return Step; }
    UFUNCTION(BlueprintPure, Category="Celest|Frontend") TArray<FCelestCharacterSummary> GetCharacters() const { return Characters; }
    UFUNCTION(BlueprintPure, Category="Celest|Frontend") FString GetSelectedId() const { return SelectedId; }
    UFUNCTION(BlueprintPure, Category="Celest|Frontend") FString GetStatus() const { return Status; }
    UFUNCTION(BlueprintPure, Category="Celest|Frontend") bool IsBusy() const { return bBusy; }
    TArray<FString> GetClasses() const { return Classes; }
    FString ConsumeTicket();
    void EnteredGame();
    void Returning(bool bLogout, const FString& Message = TEXT(""));
    void ServerEnded(bool bLogout, bool bQuit, const FString& Message);
    void Saving();
    void DeparturePending(bool bLogout,bool bQuit);
    void SetStorageCountdown(int32 Seconds,bool bRecoveryUsed);
    void RefreshLoadingScreen();
    void Report(const FString& Message);
    FCelestFlowChanged Changed;
    FCelestCharacterCreated CharacterCreated;
private:
    void BeforeMapLoad(const FString& Map);
    void AfterMapLoad(UWorld* World);
    void RemoveLoadingScreen();
    void AfterMinimumDisplay(TFunction<void()> Completion);
    bool IsLoading() const { return bLoadingFrontend || bLoadingAdmission || Step==ECelestFrontendStep::Connecting || Step==ECelestFrontendStep::Saving; }
    TSharedRef<class SWidget> MakeLoadingScreen(bool bBlocking);
    TSharedPtr<class SWidget> LoadingScreen;
    TWeakObjectPtr<class UGameViewportClient> LoadingViewport;
    TFunction<void()> PendingCompletion;
    double LoadingStartedAt=0;
    bool bLoadingFrontend=false,bLoadingAdmission=false,bPendingLogout=false,bPendingQuit=false,bScreenBlocking=false;
    FString StorageWarning;
    FTSTicker::FDelegateHandle CompletionTicker;
    FDelegateHandle PreLoadHandle,PostLoadHandle,LoadingHandle;
    void Run(ECelestFrontendOperation Op, const FCelestFrontendInput& Input);
    void Send(ECelestFrontendOperation Op, FCelestFrontendInput Input);
    void HandleSession(bool bAuthenticated);
    void HandleNetworkFailure(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Type, const FString& Message);
    void HandleTravelFailure(UWorld* World, ETravelFailure::Type Type, const FString& Message);
    void OpenFrontend();
    UCelestFrontendApiSubsystem* Api() const;
    ECelestFrontendStep Step = ECelestFrontendStep::Login;
    TArray<FCelestCharacterSummary> Characters;
    TArray<FString> Classes;
    FString SelectedId, Status, PendingTicket;
    bool bBusy = false, bReturning = false;
    FDelegateHandle SessionHandle, NetworkHandle, TravelHandle;
};
