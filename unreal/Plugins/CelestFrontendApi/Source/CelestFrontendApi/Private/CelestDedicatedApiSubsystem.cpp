#include "CelestDedicatedApiSubsystem.h"
#include "CelestFrontendApiSettings.h"
#include "CelestFrontendProtocol.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "HttpManager.h"
#include "CelestStorageWatchdog.h"

bool UCelestDedicatedApiSubsystem::ShouldCreateSubsystem(UObject* Outer) const { return IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer); }
void UCelestDedicatedApiSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    InstanceID=FPlatformMisc::GetEnvironmentVariable(TEXT("CELEST_DEDICATED_INSTANCE_ID"));
    StorageWatchdog=MakeShared<FCelestStorageWatchdog>();
    MonitorTicker=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,[this](float)
    { MonitorStorage(); return !bAbandoned; }),1.f);
    ProbeStorage();
}
void UCelestDedicatedApiSubsystem::ProbeStorage()
{
    if (bProbeBusy || bAbandoned) return;
    bProbeBusy=true; NextProbeAt=FPlatformTime::Seconds()+15;
    Request(TEXT("POST"),TEXT("/dedicated/runtime/probe"),TEXT("{}"),[this](const FString& Reply,const FCelestFrontendError& Error)
    {
        bProbeBusy=false; TSharedPtr<FJsonObject> Body; bool Ready=false; FString Instance;
        const bool Success=Error.Code.IsEmpty() && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Reply),Body) && Body
            && Body->TryGetBoolField(TEXT("ready"),Ready) && Body->TryGetStringField(TEXT("instanceID"),Instance) && Instance==InstanceID;
        bRuntimeReady=Success && Ready;
        if (StorageWatchdog) StorageWatchdog->Probe(Success,FPlatformTime::Seconds());
        if (!Success) UE_LOG(LogTemp,Warning,TEXT("[CelestStorage] Storage write probe failed (%s)."),*Error.Code);
    });
}
void UCelestDedicatedApiSubsystem::MonitorStorage()
{
    if (bAbandoned || !StorageWatchdog) return;
    const double Now=FPlatformTime::Seconds();
    if (Now>=NextProbeAt) ProbeStorage();
    const int32 Remaining=StorageWatchdog->Tick(Now);
    if (Remaining==LastCountdown) return;
    const bool Starting=LastCountdown<0 && Remaining>=0;
    LastCountdown=Remaining;
    if (Starting)
    {
        UE_LOG(LogTemp,Warning,TEXT("[CelestStorage] Persistent storage failure. Maintenance countdown: 120 seconds."));
        Request(TEXT("POST"),TEXT("/dedicated/runtime/maintenance"),TEXT("{}"),[](const FString&,const FCelestFrontendError&){});
    }
    StorageCountdown.Broadcast(Remaining);
}
void UCelestDedicatedApiSubsystem::RecordWrite(const FGuid& Handle,const FCelestFrontendError& Error)
{
    const bool Retryable=Error.HttpStatus>=500 || Error.Code==TEXT("NETWORK_ERROR") || Error.Code==TEXT("INVALID_RESPONSE");
    if (StorageWatchdog) StorageWatchdog->Save(Handle,Error.Code.IsEmpty(),Retryable,FPlatformTime::Seconds());
}
void UCelestDedicatedApiSubsystem::Deinitialize()
{
    FTSTicker::GetCoreTicker().RemoveTicker(MonitorTicker);
    if (!Drain()) DiscardForRollback();
    FTSTicker::GetCoreTicker().RemoveTicker(RetryTicker);
    for (auto& Request : Requests) { Request->OnProcessRequestComplete().Unbind(); Request->CancelRequest(); Request->SetContentAsString(TEXT("")); }
    Requests.Reset(); Leases.Reset(); Super::Deinitialize();
}

void UCelestDedicatedApiSubsystem::EndSession(const FGuid& Handle, const FCelestPlayState& State, bool bLogout,TFunction<void()> Completed)
{
    if (auto* Existing=Departures.Find(Handle)) { if (Completed) Existing->Completed.Add(MoveTemp(Completed)); return; }
    if (!Leases.Contains(Handle)) return;
    FCelestPendingDeparture Ending; Ending.State=State; Ending.bLogout=bLogout;
    Ending.bRevocationConfirmed=!bLogout;
    if (Completed) Ending.Completed.Add(MoveTemp(Completed));
    Departures.Add(Handle,MoveTemp(Ending));
    if (!RetryTicker.IsValid()) RetryTicker=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,[this](float)
    { RetryDepartures(); return true; }),2.f);
    RetryDepartures();
}

void UCelestDedicatedApiSubsystem::RetryDepartures()
{
    RetryAdmissionAborts();
    TArray<FGuid> Handles; Departures.GetKeys(Handles);
    for (const auto& Handle:Handles)
    {
        auto* Ending=Departures.Find(Handle); auto* Lease=Leases.Find(Handle);
        if (!Ending || Ending->bBusy || !Lease || Lease->bBusy) continue;
        Ending->bBusy=true;
        if (!Ending->bRevocationConfirmed)
        {
            auto Body=MakeShared<FJsonObject>(); Body->SetStringField(TEXT("playSessionId"),Lease->Secret); Body->SetBoolField(TEXT("logout"),true);
            FString Json; FJsonSerializer::Serialize(Body,TJsonWriterFactory<>::Create(&Json));
            Request(TEXT("POST"),TEXT("/dedicated/characters/")+Lease->CharacterId+TEXT("/leave"),Json,[this,Handle](const FString& Reply,const FCelestFrontendError& Error)
            {
                auto* Current=Departures.Find(Handle); if (!Current) return;
                Current->bBusy=false;
                TSharedPtr<FJsonObject> Body; bool Ended=false,LoggedOut=false;
                Current->bRevocationConfirmed=Error.Code.IsEmpty() && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Reply),Body) && Body
                    && Body->TryGetBoolField(TEXT("ended"),Ended) && Ended && Body->TryGetBoolField(TEXT("loggedOut"),LoggedOut) && LoggedOut;
                if (Current->bRevocationConfirmed) RetryDepartures();
                else RecordWrite(Handle,Error.Code.IsEmpty()?CelestFrontendProtocol::Error(TEXT("INVALID_RESPONSE")):Error);
            });
        }
        else
        {
            Save(Handle,Ending->State,true,[this,Handle](const FCelestFrontendError& Error)
            {
                if (Error.Code.IsEmpty())
                {
                    FCelestPendingDeparture Finished;
                    if (Departures.RemoveAndCopyValue(Handle,Finished)) for (auto& Done:Finished.Completed) Done();
                }
                else if (auto* Current=Departures.Find(Handle))
                {
                    Current->bBusy=false;
                    UE_LOG(LogTemp,Warning,TEXT("[CelestSave] Final save pending (%s); retained for retry."),*Error.Code);
                }
            });
        }
    }
}

bool UCelestDedicatedApiSubsystem::Drain(double MaximumSeconds)
{
    double RetryAt=0,LogAt=0; const double Started=FPlatformTime::Seconds();
    while (HasPendingWork())
    {
        const double Now=FPlatformTime::Seconds();
        if ((MaximumSeconds>=0 && Now-Started>=MaximumSeconds) || (MaximumSeconds<0 && StorageWatchdog && StorageWatchdog->Tick(Now)==0)) return false;
        if (Now>=RetryAt) { RetryDepartures(); RetryAt=Now+2; }
        // The world no longer ticks during PreExit. HTTP callbacks still need the game thread.
        FHttpModule::Get().GetHttpManager().Tick(.01f);
        if (Now>=LogAt)
        { UE_LOG(LogTemp,Display,TEXT("[CelestSave] Shutdown waits for %d final saves and %d requests."),Departures.Num(),Requests.Num()); LogAt=Now+30; }
        FPlatformProcess::Sleep(.01f);
    }
    return true;
}
void UCelestDedicatedApiSubsystem::DiscardForRollback()
{
    UE_LOG(LogTemp,Error,TEXT("[CelestStorage] Controlled shutdown with rollback: %d final saves and %d unconfirmed requests. Last committed database state will be loaded."),Departures.Num(),Requests.Num());
    bAbandoned=true; bRuntimeReady=false;
    for (auto& Request:Requests) { Request->OnProcessRequestComplete().Unbind(); Request->CancelRequest(); Request->SetContentAsString(TEXT("")); Request->SetHeader(TEXT("Authorization"),TEXT("")); }
    Requests.Reset(); Departures.Reset(); AdmissionAborts.Reset(); Leases.Reset();
}

void UCelestDedicatedApiSubsystem::CheckSessions(FChecked Done)
{
    if (bChecking) return;
    auto Handles=MakeShared<TArray<FGuid>>();
    for (const auto& Pair:Leases) if (!Departures.Contains(Pair.Key)) Handles->Add(Pair.Key);
    if (Handles->IsEmpty()) return;
    bChecking=true; CheckBatch(Handles,0,MoveTemp(Done));
}
void UCelestDedicatedApiSubsystem::CheckBatch(TSharedRef<TArray<FGuid>> Handles,int32 Offset,FChecked Done)
{
    if (Offset>=Handles->Num()) { bChecking=false; return; }
    auto Body=MakeShared<FJsonObject>(); TArray<TSharedPtr<FJsonValue>> Values;
    TMap<FString,FGuid> Batch;
    const int32 End=FMath::Min(Offset+128,Handles->Num());
    for (int32 Index=Offset;Index<End;++Index) if (const auto* Lease=Leases.Find((*Handles)[Index]))
    {
        auto Entry=MakeShared<FJsonObject>(); Entry->SetStringField(TEXT("characterID"),Lease->CharacterId); Entry->SetStringField(TEXT("playSessionId"),Lease->Secret);
        Values.Add(MakeShared<FJsonValueObject>(Entry)); Batch.Add(Lease->CharacterId,(*Handles)[Index]);
    }
    Body->SetArrayField(TEXT("leases"),Values); FString Json; FJsonSerializer::Serialize(Body,TJsonWriterFactory<>::Create(&Json));
    Request(TEXT("POST"),TEXT("/dedicated/sessions/check"),Json,[this,Handles,End,Batch,Done=MoveTemp(Done)](const FString& Reply,const FCelestFrontendError& Error) mutable
    {
        TSharedPtr<FJsonObject> Root; const TArray<TSharedPtr<FJsonValue>>* Results=nullptr;
        if (!Error.Code.IsEmpty() || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Reply),Root) || !Root
            || !Root->TryGetArrayField(TEXT("sessions"),Results) || Results->Num()!=Batch.Num()) { bChecking=false; return; }
        TArray<FCelestSessionDecision> Decisions; TSet<FString> Seen;
        for (const auto& Value:*Results)
        {
            const TSharedPtr<FJsonObject>* Object; FString Id; FCelestSessionDecision Decision;
            if (!Value->TryGetObject(Object) || !(*Object)->TryGetStringField(TEXT("characterID"),Id) || !Batch.Contains(Id) || Seen.Contains(Id)
                || !(*Object)->TryGetBoolField(TEXT("allowed"),Decision.bAllowed) || !(*Object)->TryGetStringField(TEXT("code"),Decision.Code)
                || !(*Object)->TryGetStringField(TEXT("reason"),Decision.Reason) || Decision.Reason.Len()>500) { bChecking=false; return; }
            if (!Decision.bAllowed && Decision.Code!=TEXT("ACCOUNT_BANNED") && Decision.Code!=TEXT("INVALID_SESSION") && Decision.Code!=TEXT("PLAY_SESSION_ENDED")) { bChecking=false; return; }
            Seen.Add(Id); Decision.Handle=Batch[Id]; Decisions.Add(Decision);
        }
        Done(Decisions); CheckBatch(Handles,End,MoveTemp(Done));
    });
}
bool UCelestDedicatedApiSubsystem::IsSaving(const FGuid& Handle) const { const auto* Lease = Leases.Find(Handle); return Lease && Lease->bBusy; }

void UCelestDedicatedApiSubsystem::Request(const FString& Verb, const FString& Path, const FString& Body, FHttpDone Done)
{
    FString Base;
    FString Key = FPlatformMisc::GetEnvironmentVariable(TEXT("CELEST_DEDICATED_API_KEY"));
    FString ConfiguredBase = FPlatformMisc::GetEnvironmentVariable(TEXT("CELEST_BACKEND_URL"));
    if (ConfiguredBase.IsEmpty()) ConfiguredBase = GetDefault<UCelestFrontendApiSettings>()->BackendBaseUrl;
    bool bSafeKey = Key.Len() >= 32 && Key.Len() <= 256;
    for (TCHAR C : Key) if (C <= ' ' || C >= 127) bSafeKey = false;
    if (!bSafeKey || !CelestFrontendProtocol::NormalizeBaseUrl(ConfiguredBase, Base)) { Done(TEXT(""), CelestFrontendProtocol::Error(TEXT("DEDICATED_NOT_CONFIGURED"))); return; }
    auto Request = FHttpModule::Get().CreateRequest();
    Request->SetURL(Base + Path); Request->SetVerb(Verb);
    Request->SetHeader(TEXT("Content-Type"), TEXT("application/json")); Request->SetHeader(TEXT("Accept"), TEXT("application/json"));
    Request->SetHeader(TEXT("Authorization"), TEXT("Bearer ") + Key); Request->SetContentAsString(Body);
    const FString RuntimeInstance=InstanceID.IsEmpty()?FPlatformMisc::GetEnvironmentVariable(TEXT("CELEST_DEDICATED_INSTANCE_ID")):InstanceID;
    Request->SetHeader(TEXT("X-Celest-Instance"),RuntimeInstance);
    Request->SetTimeout(15); Request->SetDelegateThreadPolicy(EHttpRequestDelegateThreadPolicy::CompleteOnGameThread);
    auto Completion = MakeShared<FHttpDone>(MoveTemp(Done));
    Request->OnProcessRequestComplete().BindWeakLambda(this, [this, Completion](FHttpRequestPtr Req, FHttpResponsePtr Response, bool bSuccess)
    {
        if (!Requests.Remove(Req)) return;
        Req->SetContentAsString(TEXT("")); Req->SetHeader(TEXT("Authorization"), TEXT(""));
        if (!bSuccess || !Response) (*Completion)(TEXT(""), CelestFrontendProtocol::Error(TEXT("NETWORK_ERROR")));
        else if (Response->GetResponseCode() != 200) (*Completion)(TEXT(""), CelestFrontendProtocol::ParseHttpError(Response->GetResponseCode(), Response->GetContentAsString()));
        else (*Completion)(Response->GetContentAsString(), FCelestFrontendError());
    });
    Requests.Add(Request);
    if (!Request->ProcessRequest() && Requests.Remove(Request))
    {
        Request->OnProcessRequestComplete().Unbind(); Request->SetContentAsString(TEXT(""));
        (*Completion)(TEXT(""), CelestFrontendProtocol::Error(TEXT("NETWORK_ERROR")));
    }
}
void UCelestDedicatedApiSubsystem::Admit(const FString& Ticket, FAdmit Done)
{
    auto Object = MakeShared<FJsonObject>(); Object->SetStringField(TEXT("ticket"), Ticket);
    FString Json; FJsonSerializer::Serialize(Object, TJsonWriterFactory<>::Create(&Json));
    Request(TEXT("POST"), TEXT("/dedicated/admit"), Json, [this, Ticket, Done = MoveTemp(Done)](const FString& Reply, const FCelestFrontendError& Error)
    {
        FCelestAdmission Admission;
        if (!Error.Code.IsEmpty())
        {
            if (Error.HttpStatus>=500 || Error.Code==TEXT("NETWORK_ERROR")) AbortAdmission(Ticket);
            Done(FGuid(), Admission, Error); return;
        }
        if (!CelestPlayProtocol::ParseAdmission(Reply, Admission))
        { AbortAdmission(Ticket); Done(FGuid(), Admission, CelestFrontendProtocol::Error(TEXT("INVALID_RESPONSE"))); return; }
        const FGuid Handle = FGuid::NewGuid();
        FCelestServerLease Lease; Lease.CharacterId = Admission.Character.CharacterId; Lease.Secret = Admission.PlaySessionId;
        Leases.Add(Handle, MoveTemp(Lease));
        Done(Handle, Admission, FCelestFrontendError());
    });
}
void UCelestDedicatedApiSubsystem::AbortAdmission(const FString& Ticket)
{
    AdmissionAborts.FindOrAdd(Ticket)=false;
    if (!RetryTicker.IsValid()) RetryTicker=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,[this](float)
    { RetryDepartures(); return true; }),2.f);
    RetryAdmissionAborts();
}
void UCelestDedicatedApiSubsystem::RetryAdmissionAborts()
{
    TArray<FString> Tickets; AdmissionAborts.GetKeys(Tickets);
    for (const auto& Ticket:Tickets)
    {
        auto* Busy=AdmissionAborts.Find(Ticket); if (!Busy || *Busy) continue;
        *Busy=true;
        auto Body=MakeShared<FJsonObject>();Body->SetStringField(TEXT("ticket"),Ticket);
        FString Json;FJsonSerializer::Serialize(Body,TJsonWriterFactory<>::Create(&Json));
        Request(TEXT("POST"),TEXT("/dedicated/admit/abort"),Json,[this,Ticket](const FString& Reply,const FCelestFrontendError& Error)
        {
            TSharedPtr<FJsonObject> Body;bool Cancelled=false;
            const bool Confirmed=Error.Code.IsEmpty() && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Reply),Body)
                && Body && Body->TryGetBoolField(TEXT("cancelled"),Cancelled) && Cancelled;
            // A fenced predecessor was already released by the supervisor transaction.
            if (Confirmed || Error.Code==TEXT("SERVER_INSTANCE_CHANGED")) AdmissionAborts.Remove(Ticket);
            else if (auto* Busy=AdmissionAborts.Find(Ticket)) *Busy=false;
        });
    }
}
void UCelestDedicatedApiSubsystem::SendPending(const FGuid& Handle, FSaved Done)
{
    auto* Lease = Leases.Find(Handle);
    if (!Lease) { Done(CelestFrontendProtocol::Error(TEXT("INVALID_PLAY_SESSION"))); return; }
    Lease->bBusy = true;
    Request(TEXT("PATCH"), TEXT("/dedicated/characters/") + Lease->CharacterId + TEXT("/state"), Lease->PendingBody,
        [this, Handle, Done = MoveTemp(Done)](const FString& Reply, const FCelestFrontendError& Error)
    {
        auto* Current = Leases.Find(Handle); if (!Current) return;
        Current->bBusy = false;
        FCelestFrontendError Failure = Error;
        if (Failure.Code.IsEmpty() && !CelestPlayProtocol::ParseSave(Reply, Current->Sequence + 1, Current->bPendingRelease)) Failure = CelestFrontendProtocol::Error(TEXT("INVALID_RESPONSE"));
        RecordWrite(Handle,Failure);
        if (!Failure.Code.IsEmpty() && Failure.HttpStatus>=400 && Failure.HttpStatus<500)
            Current->PermanentFailure=Failure;
        if (Failure.Code.IsEmpty())
        {
            Current->Sequence++; Current->PendingBody.Reset();
            if (Current->bPendingRelease) Leases.Remove(Handle);
        }
        Done(Failure);
    });
}
void UCelestDedicatedApiSubsystem::Save(const FGuid& Handle, const FCelestPlayState& State, bool bRelease, FSaved Done)
{
    auto* Lease = Leases.Find(Handle);
    if (!Lease) { Done(CelestFrontendProtocol::Error(TEXT("INVALID_PLAY_SESSION"))); return; }
    if (!Lease->PermanentFailure.Code.IsEmpty()) { Done(Lease->PermanentFailure); return; }
    if ((Lease->bQueuedRelease || Lease->bPendingRelease) && !bRelease)
    { Done(CelestFrontendProtocol::Error(TEXT("PLAY_SESSION_ENDING"))); return; }
    // Bounded callback storage as well as bounded snapshots. Reject before
    // changing the queued state so rejected operations never receive success.
    if (Lease->QueuedCallbacks.Num()>=64)
    { Done(CelestFrontendProtocol::Error(TEXT("SAVE_BACKPRESSURE"))); return; }
    Lease->QueuedState=State;
    Lease->bQueuedRelease=bRelease;
    Lease->QueuedCallbacks.Add(MoveTemp(Done));
    PumpSave(Handle);
}

void UCelestDedicatedApiSubsystem::PumpSave(const FGuid& Handle)
{
    auto* Lease=Leases.Find(Handle);
    if (!Lease || Lease->bBusy || !Lease->QueuedState.IsSet()) return;
    TArray<FSaved> Callbacks;
    // An unacknowledged request must be replayed byte-for-byte before the newest
    // state is sent. Its acknowledgement alone does not confirm the successor.
    if (Lease->PendingBody.IsEmpty())
    {
        const bool Valid=CelestPlayProtocol::SaveBody(Lease->Secret,Lease->Sequence+1,
            FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphens),Lease->bQueuedRelease,
            Lease->QueuedState.GetValue(),Lease->PendingBody);
        Callbacks=MoveTemp(Lease->QueuedCallbacks);
        Lease->QueuedState.Reset();
        if (!Valid)
        {
            const auto Error=CelestFrontendProtocol::Error(TEXT("INVALID_SAVE_STATE"));
            Lease->PermanentFailure=Error;RecordWrite(Handle,Error);
            for(auto& Callback:Callbacks) Callback(Error);
            return;
        }
        Lease->bPendingRelease=Lease->bQueuedRelease;
        Lease->bQueuedRelease=false;
    }
    const bool Final=Lease->bPendingRelease;
    if (Final && !Lease->QueuedCallbacks.IsEmpty())
    {
        Callbacks.Append(MoveTemp(Lease->QueuedCallbacks));
        Lease->QueuedState.Reset();Lease->bQueuedRelease=false;
    }
    SendPending(Handle,[this,Handle,Final,Callbacks=MoveTemp(Callbacks)](const FCelestFrontendError& Error) mutable
    {
        // Failed queued work is explicitly unconfirmed. The caller's live state
        // remains available for autosave; the immutable PendingBody is retained.
        if (auto* Current=Leases.Find(Handle); Current && !Error.Code.IsEmpty())
        {
            Callbacks.Append(MoveTemp(Current->QueuedCallbacks));
            Current->QueuedState.Reset();Current->bQueuedRelease=false;
        }
        for(auto& Callback:Callbacks) Callback(Error);
        if (!Final && Error.Code.IsEmpty()) PumpSave(Handle);
    });
}
