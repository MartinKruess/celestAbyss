#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CelestPlayTypes.h"
#include "CelestDedicatedApiSubsystem.generated.h"

class IHttpRequest;
struct FCelestServerLease
{
    FString CharacterId, Secret;
    int32 Sequence = 0;
    FString PendingBody;
    bool bPendingRelease = false;
    bool bBusy = false;
    TArray<TFunction<void()>> Waiters;
};

UCLASS()
class CELESTFRONTENDAPI_API UCelestDedicatedApiSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Deinitialize() override;
    using FAdmit = TFunction<void(const FGuid&, const FCelestAdmission&, const FCelestFrontendError&)>;
    using FSaved = TFunction<void(const FCelestFrontendError&)>;
    void Admit(const FString& Ticket, FAdmit Done);
    void Save(const FGuid& Handle, const FCelestPlayState& State, bool bRelease, FSaved Done);
    bool IsSaving(const FGuid& Handle) const;
    void Abandon(const FGuid& Handle) { Leases.Remove(Handle); }
private:
    using FHttpDone = TFunction<void(const FString&, const FCelestFrontendError&)>;
    void Request(const FString& Verb, const FString& Path, const FString& Body, FHttpDone Done);
    void SendPending(const FGuid& Handle, FSaved Done);
    TMap<FGuid, FCelestServerLease> Leases;
    TArray<TSharedPtr<IHttpRequest, ESPMode::ThreadSafe>> Requests;
};
