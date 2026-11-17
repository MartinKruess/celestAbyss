#include "CelestFrontendApiSubsystem.h"
#include "CelestFrontendApiSettings.h"
#include "CelestFrontendProtocol.h"
#include "Dom/JsonObject.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

bool UCelestFrontendApiSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
    return !IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer);
}

void UCelestFrontendApiSubsystem::Deinitialize()
{
    InvalidateSession();
    Super::Deinitialize();
}

void UCelestFrontendApiSubsystem::InvalidateSession()
{
    if (ActiveRequest.IsValid())
    {
        ActiveRequest->OnProcessRequestComplete().Unbind();
        ActiveRequest->CancelRequest();
        ActiveRequest->SetContentAsString(TEXT(""));
        ActiveRequest->SetHeader(TEXT("Authorization"),TEXT(""));
        ActiveRequest.Reset();
    }
    ClearSession();
    SessionChanged.Broadcast(false);
}

bool UCelestFrontendApiSubsystem::IsAuthenticated() const
{
    return !AccessToken.IsEmpty() && AccessExpiresAt > FDateTime::UtcNow();
}

bool UCelestFrontendApiSubsystem::CanRefreshSession() const
{
    return !RefreshToken.IsEmpty() && RefreshExpiresAt > FDateTime::UtcNow();
}

void UCelestFrontendApiSubsystem::ClearSession()
{
    AccessToken.Reset();
    RefreshToken.Reset();
    Account = FCelestAccount();
    AccessExpiresAt = FDateTime::MinValue();
    RefreshExpiresAt = FDateTime::MinValue();
}

void UCelestFrontendApiSubsystem::Execute(ECelestFrontendOperation Operation, const FCelestFrontendInput& Input, FCompletion Completion)
{
    FCelestFrontendResult InitialResult;
    InitialResult.Operation = Operation;
    if (ActiveRequest.IsValid())
    {
        Completion(InitialResult, CelestFrontendProtocol::Error(TEXT("REQUEST_IN_PROGRESS")));
        return;
    }

    if (Operation == ECelestFrontendOperation::Login)
    {
        if (IsAuthenticated() || CanRefreshSession())
        {
            Completion(InitialResult, CelestFrontendProtocol::Error(TEXT("ALREADY_LOGGED_IN")));
            return;
        }
        ClearSession();
        const int32 UsernameLength = Input.Username.TrimStartAndEnd().Len();
        if (UsernameLength < 3 || UsernameLength > 32 || Input.Password.IsEmpty() || Input.Password.Len() > 128)
        {
            Completion(InitialResult, CelestFrontendProtocol::Error(TEXT("INVALID_INPUT")));
            return;
        }
    }
    else if (Operation == ECelestFrontendOperation::RefreshSession && !CanRefreshSession())
    {
        ClearSession();
        Completion(InitialResult, CelestFrontendProtocol::Error(TEXT("INVALID_SESSION")));
        return;
    }
    else if (Operation == ECelestFrontendOperation::Logout && AccessToken.IsEmpty())
    {
        ClearSession();
        Completion(InitialResult, FCelestFrontendError());
        return;
    }

    const bool bCharacterOperation = CelestFrontendProtocol::IsCharacterOperation(Operation);
    FString CharacterVerb, CharacterPath, CharacterBody;
    if (bCharacterOperation)
    {
        if (!IsAuthenticated())
        {
            Completion(InitialResult, CelestFrontendProtocol::Error(TEXT("INVALID_SESSION")));
            return;
        }
        if (!CelestFrontendProtocol::BuildCharacterRequest(Operation, Input, CharacterVerb, CharacterPath, CharacterBody))
        {
            Completion(InitialResult, CelestFrontendProtocol::Error(TEXT("INVALID_CHARACTER_INPUT")));
            return;
        }
    }

    const UCelestFrontendApiSettings* Settings = GetDefault<UCelestFrontendApiSettings>();
    FString BaseUrl;
    if (!CelestFrontendProtocol::NormalizeBaseUrl(Settings->BackendBaseUrl, BaseUrl))
    {
        if (Operation == ECelestFrontendOperation::Logout) ClearSession();
        Completion(InitialResult, CelestFrontendProtocol::Error(TEXT("INVALID_CONFIGURATION")));
        return;
    }

    const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
    FString Path = CharacterPath;
    FString LogoutToken;
    switch (Operation)
    {
    case ECelestFrontendOperation::Login:
        Path = TEXT("/user/login");
        Body->SetStringField(TEXT("username"), Input.Username.TrimStartAndEnd());
        Body->SetStringField(TEXT("password"), Input.Password);
        break;
    case ECelestFrontendOperation::RefreshSession:
        Path = TEXT("/user/refresh");
        Body->SetStringField(TEXT("refreshToken"), RefreshToken);
        break;
    case ECelestFrontendOperation::Logout:
        Path = TEXT("/user/logout");
        LogoutToken = AccessToken;
        // Logging out always ends the local session, even if revocation cannot reach Node.
        ClearSession();
        break;
    default:
        break;
    }

    const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
    Request->SetURL(BaseUrl + Path);
    Request->SetVerb(bCharacterOperation ? CharacterVerb : TEXT("POST"));
    Request->SetHeader(TEXT("Accept"), TEXT("application/json"));
    Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
    Request->SetDelegateThreadPolicy(EHttpRequestDelegateThreadPolicy::CompleteOnGameThread);
    const float Timeout = FMath::IsFinite(Settings->RequestTimeoutSeconds) ? FMath::Clamp(Settings->RequestTimeoutSeconds, 1.0f, 120.0f) : 15.0f;
    Request->SetTimeout(Timeout);
    if (Operation == ECelestFrontendOperation::Logout)
    {
        Request->SetHeader(TEXT("Authorization"), TEXT("Bearer ") + LogoutToken);
    }
    else if (bCharacterOperation)
    {
        Request->SetHeader(TEXT("Authorization"), TEXT("Bearer ") + AccessToken);
        if (!CharacterBody.IsEmpty()) Request->SetContentAsString(CharacterBody);
    }
    else
    {
        FString Json;
        FJsonSerializer::Serialize(Body, TJsonWriterFactory<>::Create(&Json));
        Request->SetContentAsString(Json);
    }

    const TSharedRef<FCompletion> Done = MakeShared<FCompletion>(MoveTemp(Completion));
    Request->OnProcessRequestComplete().BindWeakLambda(this,
        [this, Operation, bCharacterOperation, Done](FHttpRequestPtr CompletedRequest, FHttpResponsePtr Response, bool bTransportSuccess)
        {
            if (ActiveRequest != CompletedRequest) return;
            ActiveRequest.Reset();
            CompletedRequest->SetContentAsString(TEXT(""));
            FCelestFrontendResult Result;
            Result.Operation = Operation;
            Result.Account = Account;
            FCelestFrontendError Failure;
            if (!bTransportSuccess || !Response.IsValid())
            {
                Failure = CelestFrontendProtocol::Error(TEXT("NETWORK_ERROR"));
            }
            else
            {
                const int32 Status = Response->GetResponseCode();
                const int32 ExpectedStatus = Operation == ECelestFrontendOperation::Logout ? 204 : Operation == ECelestFrontendOperation::CreateCharacter ? 201 : 200;
                if (Status != ExpectedStatus)
                {
                    Failure = Status >= 200 && Status < 300
                        ? CelestFrontendProtocol::Error(TEXT("INVALID_RESPONSE"), Status)
                        : CelestFrontendProtocol::ParseHttpError(Status, Response->GetContentAsString());
                    if ((Operation == ECelestFrontendOperation::RefreshSession || bCharacterOperation) && (Status == 401 || Status == 403)) ClearSession();
                }
                else if (bCharacterOperation)
                {
                    if (!CelestFrontendProtocol::ParseCharacters(Operation, Response->GetContentAsString(), Result))
                        Failure = CelestFrontendProtocol::Error(TEXT("INVALID_RESPONSE"), Status);
                }
                else if (Operation != ECelestFrontendOperation::Logout)
                {
                    FCelestSessionPayload Payload;
                    if (!CelestFrontendProtocol::ParseSession(Response->GetContentAsString(), Operation == ECelestFrontendOperation::Login, Payload)
                        || Payload.RefreshExpiresAt <= FDateTime::UtcNow())
                    {
                        // A malformed refresh reply may have rotated the token on the backend.
                        ClearSession();
                        Failure = CelestFrontendProtocol::Error(TEXT("INVALID_RESPONSE"), Status);
                    }
                    else
                    {
                        AccessToken = MoveTemp(Payload.AccessToken);
                        RefreshToken = MoveTemp(Payload.RefreshToken);
                        AccessExpiresAt = FDateTime::UtcNow() + FTimespan::FromSeconds(Payload.ExpiresInSeconds);
                        RefreshExpiresAt = Payload.RefreshExpiresAt;
                        if (Operation == ECelestFrontendOperation::Login) Account = MoveTemp(Payload.Account);
                    }
                }
            }
            Result.bAuthenticated = IsAuthenticated();
            Result.Account = Account;
            (*Done)(Result, Failure);
            if (Operation == ECelestFrontendOperation::Login || Operation == ECelestFrontendOperation::Logout) SessionChanged.Broadcast(IsAuthenticated());
        });
    ActiveRequest = Request;
    if (!Request->ProcessRequest() && ActiveRequest == Request)
    {
        Request->OnProcessRequestComplete().Unbind();
        Request->SetContentAsString(TEXT(""));
        ActiveRequest.Reset();
        (*Done)(InitialResult, CelestFrontendProtocol::Error(TEXT("NETWORK_ERROR")));
    }
}
