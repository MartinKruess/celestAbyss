#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CelestFrontendTypes.h"
#include "CelestFrontendApiSubsystem.generated.h"

class IHttpRequest;
DECLARE_MULTICAST_DELEGATE_OneParam(FCelestSessionChanged, bool);

// Local frontend state. No requests are sent by initialization or asset loading.
UCLASS()
class CELESTFRONTENDAPI_API UCelestFrontendApiSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Deinitialize() override;

    UFUNCTION(BlueprintPure, Category="Celest|Frontend API") bool IsAuthenticated() const;
    UFUNCTION(BlueprintPure, Category="Celest|Frontend API") bool CanRefreshSession() const;
    UFUNCTION(BlueprintPure, Category="Celest|Frontend API") bool IsRequestInProgress() const { return ActiveRequest.IsValid(); }
    UFUNCTION(BlueprintPure, Category="Celest|Frontend API") FCelestAccount GetAccount() const { return Account; }

    bool CanResumeSession() const { return IsAuthenticated() || CanRefreshSession(); }

    using FCompletion = TFunction<void(const FCelestFrontendResult&, const FCelestFrontendError&)>;
    void Execute(ECelestFrontendOperation Operation, const FCelestFrontendInput& Input, FCompletion Completion);
    void InvalidateSession();
    FCelestSessionChanged SessionChanged;

private:
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestHttpSequence;
#endif
    void ClearSession();

    // Deliberately not reflected, saved, logged, or returned to Blueprint.
    FString AccessToken;
    FString RefreshToken;
    FDateTime AccessExpiresAt = FDateTime::MinValue();
    FDateTime RefreshExpiresAt = FDateTime::MinValue();
    FCelestAccount Account;
    TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> ActiveRequest;
};
