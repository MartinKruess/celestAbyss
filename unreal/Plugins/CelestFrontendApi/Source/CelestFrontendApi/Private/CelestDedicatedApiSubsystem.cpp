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
    Requests.Reset(); Departures.Reset(); Leases.Reset();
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
    Request(TEXT("POST"), TEXT("/dedicated/admit"), Json, [this, Done = MoveTemp(Done)](const FString& Reply, const FCelestFrontendError& Error)
    {
        FCelestAdmission Admission;
        if (!Error.Code.IsEmpty()) { Done(FGuid(), Admission, Error); return; }
        if (!CelestPlayProtocol::ParseAdmission(Reply, Admission)) { Done(FGuid(), Admission, CelestFrontendProtocol::Error(TEXT("INVALID_RESPONSE"))); return; }
        const FGuid Handle = FGuid::NewGuid();
        FCelestServerLease Lease; Lease.CharacterId = Admission.Character.CharacterId; Lease.Secret = Admission.PlaySessionId;
        Leases.Add(Handle, MoveTemp(Lease));
        Done(Handle, Admission, FCelestFrontendError());
    });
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
        auto Waiters = MoveTemp(Current->Waiters);
        FCelestFrontendError Failure = Error;
        if (Failure.Code.IsEmpty() && !CelestPlayProtocol::ParseSave(Reply, Current->Sequence + 1, Current->bPendingRelease)) Failure = CelestFrontendProtocol::Error(TEXT("INVALID_RESPONSE"));
        RecordWrite(Handle,Failure);
        if (Failure.Code.IsEmpty())
        {
            Current->Sequence++; Current->PendingBody.Reset();
            if (Current->bPendingRelease) Leases.Remove(Handle);
        }
        Done(Failure);
        for (auto& Waiting : Waiters) Waiting();
    });
}
void UCelestDedicatedApiSubsystem::Save(const FGuid& Handle, const FCelestPlayState& State, bool bRelease, FSaved Done)
{
    auto* Lease = Leases.Find(Handle);
    if (!Lease) { Done(CelestFrontendProtocol::Error(TEXT("INVALID_PLAY_SESSION"))); return; }
    if (Lease->bBusy)
    {
        TWeakObjectPtr<UCelestDedicatedApiSubsystem> Weak(this);
        Lease->Waiters.Add([Weak, Handle, State, bRelease, Done = MoveTemp(Done)]() mutable
        { if (Weak.IsValid()) Weak->Save(Handle, State, bRelease, MoveTemp(Done)); });
        return;
    }
    if (!Lease->PendingBody.IsEmpty())
    {
        const bool bWasFinal = Lease->bPendingRelease;
        SendPending(Handle, [this, Handle, State, bRelease, bWasFinal, Done = MoveTemp(Done)](const FCelestFrontendError& Error) mutable
        {
            if (!Error.Code.IsEmpty() || bWasFinal) { Done(Error); return; }
            Save(Handle, State, bRelease, MoveTemp(Done));
        });
        return;
    }
    if (!CelestPlayProtocol::SaveBody(Lease->Secret, Lease->Sequence + 1, FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphens), bRelease, State, Lease->PendingBody))
    { Done(CelestFrontendProtocol::Error(TEXT("INVALID_SAVE_STATE"))); return; }
    Lease->bPendingRelease = bRelease;
    SendPending(Handle, MoveTemp(Done));
}
