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

bool UCelestDedicatedApiSubsystem::ShouldCreateSubsystem(UObject* Outer) const { return IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer); }
void UCelestDedicatedApiSubsystem::Deinitialize()
{
    for (auto& Request : Requests) { Request->OnProcessRequestComplete().Unbind(); Request->CancelRequest(); Request->SetContentAsString(TEXT("")); }
    Requests.Reset(); Leases.Reset(); Super::Deinitialize();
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
