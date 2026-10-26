#pragma once

#include "CoreMinimal.h"
#include "CelestFrontendTypes.h"

// Internal parser types never reach the UI or logs.
struct FCelestSessionPayload
{
    FString AccessToken;
    FString RefreshToken;
    double ExpiresInSeconds = 0;
    FDateTime RefreshExpiresAt;
    FCelestAccount Account;
};

namespace CelestFrontendProtocol
{
    bool NormalizeBaseUrl(const FString& Input, FString& Output);
    bool ParseSession(const FString& Body, bool bRequireAccount, FCelestSessionPayload& Output);
    bool IsCharacterOperation(ECelestFrontendOperation Operation);
    bool IsCharacterId(const FString& Id);
    bool BuildCharacterRequest(ECelestFrontendOperation Operation, const FCelestFrontendInput& Input, FString& Verb, FString& Path, FString& Body);
    bool ParseCharacters(ECelestFrontendOperation Operation, const FString& Body, FCelestFrontendResult& Output);
    FCelestFrontendError Error(const FString& Code, int32 HttpStatus = 0);
    FCelestFrontendError ParseHttpError(int32 HttpStatus, const FString& Body);
}
