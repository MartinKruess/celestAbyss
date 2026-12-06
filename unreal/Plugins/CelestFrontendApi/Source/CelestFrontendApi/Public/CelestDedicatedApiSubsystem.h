#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Containers/Ticker.h"
#include "CelestPlayTypes.h"
#include "CelestDedicatedApiSubsystem.generated.h"

class IHttpRequest;
struct FCelestWeatherSnapshot;
struct FCelestStorageWatchdog;
DECLARE_MULTICAST_DELEGATE_OneParam(FCelestStorageCountdown,int32);
struct FCelestServerLease
{
    FString CharacterId, Secret;
    int32 Sequence = 0;
    FString PendingBody;
    bool bPendingRelease = false;
    bool bBusy = false;
    // At most one successor snapshot; never retain one full copy per action.
    TOptional<FCelestPlayState> QueuedState;
    bool bQueuedRelease = false;
    TArray<TFunction<void(const FCelestFrontendError&)>> QueuedCallbacks;
    FCelestFrontendError PermanentFailure;
};

struct FCelestSessionDecision
{
    FGuid Handle;
    bool bAllowed = false;
    FString Code, Reason;
};
struct FCelestPendingDeparture
{
    FCelestPlayState State;
    bool bLogout=false, bRevocationConfirmed=false, bBusy=false;
    TArray<TFunction<void()>> Completed;
};

UCLASS()
class CELESTFRONTENDAPI_API UCelestDedicatedApiSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    using FAdmit = TFunction<void(const FGuid&, const FCelestAdmission&, const FCelestFrontendError&)>;
    using FSaved = TFunction<void(const FCelestFrontendError&)>;
    using FChecked = TFunction<void(const TArray<FCelestSessionDecision>&)>;
    using FWeather = TFunction<void(const FCelestWeatherSnapshot&, const FCelestFrontendError&)>;
    void Admit(const FString& Ticket, FAdmit Done);
    void Save(const FGuid& Handle, const FCelestPlayState& State, bool bRelease, FSaved Done);
    bool IsSaving(const FGuid& Handle) const;
    void EndSession(const FGuid& Handle, const FCelestPlayState& State, bool bLogout, TFunction<void()> Completed = {});
    void CheckSessions(FChecked Done);
    void FetchWeather(const FString& BiomeKey, const FString& RegionKey, FWeather Done);
    bool Drain(double MaximumSeconds=-1);
    void DiscardForRollback();
    bool IsRuntimeReady() const { return bRuntimeReady && LastCountdown<0; }
    FCelestStorageCountdown StorageCountdown;
    bool HasPendingWork() const { return !Departures.IsEmpty() || !AdmissionAborts.IsEmpty() || !Requests.IsEmpty(); }
private:
    void AbortAdmission(const FString& Ticket);
    void RetryAdmissionAborts();
    TMap<FString,bool> AdmissionAborts;
    void RetryDepartures();
    void MonitorStorage();
    void ProbeStorage();
    void RecordWrite(const FGuid& Handle,const FCelestFrontendError& Error);
    TSharedPtr<FCelestStorageWatchdog> StorageWatchdog;
    FString InstanceID;
    bool bRuntimeReady=false,bProbeBusy=false,bAbandoned=false;
    double NextProbeAt=0;
    int32 LastCountdown=-1;
    FTSTicker::FDelegateHandle MonitorTicker;
    void CheckBatch(TSharedRef<TArray<FGuid>> Handles, int32 Offset, FChecked Done);
    bool bChecking=false;
    TMap<FGuid, FCelestPendingDeparture> Departures;
    FTSTicker::FDelegateHandle RetryTicker;
    using FHttpDone = TFunction<void(const FString&, const FCelestFrontendError&)>;
    void Request(const FString& Verb, const FString& Path, const FString& Body, FHttpDone Done);
    void SendPending(const FGuid& Handle, FSaved Done);
    void PumpSave(const FGuid& Handle);
    TMap<FGuid, FCelestServerLease> Leases;
    TArray<TSharedPtr<IHttpRequest, ESPMode::ThreadSafe>> Requests;
};
