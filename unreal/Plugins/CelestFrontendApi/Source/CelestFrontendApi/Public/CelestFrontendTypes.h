#pragma once

#include "CoreMinimal.h"
#include "CelestFrontendTypes.generated.h"

UENUM(BlueprintType)
enum class ECelestFrontendOperation : uint8
{
    Login,
    RefreshSession,
    Logout,
    ListCharacters,
    GetCharacter,
    CreateCharacter,
    DeleteCharacter,
    RequestPlayTicket
};

USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestAccount
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") FString AccountId;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") FString Username;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") FString Language;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") int32 MaxCharacters = 0;
};

USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestCharacterSummary
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") FString CharacterId;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") FString CharacterName;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") FString ClassKey;
    // Current stage for roster/HUD presentation. ClassKey remains the stable lineage.
    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") bool bAdvancedClass=false;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") FString Race;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") FString Server;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") int32 Level = 1;
};

// Input values are never used to choose the owning account; Node derives it from the session.
struct FCelestFrontendInput
{
    FString Username;
    FString Password;
    FString CharacterId;
    FString CharacterName;
    FString ClassKey;
};

USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestFrontendResult
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") ECelestFrontendOperation Operation = ECelestFrontendOperation::Login;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") bool bAuthenticated = false;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") FCelestAccount Account;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") TArray<FCelestCharacterSummary> Characters;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") FString CharacterId;
    // Read-only load payload until the gameplay data model has been migrated. Never sent as a save body.
    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") FString CharacterDataJson;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") TArray<FString> AvailableClasses;
    // Short-lived admission capability: deliberately not reflected or exposed to Blueprint.
    FString PlayTicket;
    FString ServerAddress;
};

USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestFrontendError
{
    GENERATED_BODY()

    // Stable machine-readable code; no response bodies or credentials.
    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") FString Code;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") FText Message;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Frontend API") int32 HttpStatus = 0;
};
