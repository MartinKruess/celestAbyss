#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "CelestFrontendTypes.h"
#include "CelestFrontendApiAsyncAction.generated.h"

class UGameInstance;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCelestFrontendSuccess, const FCelestFrontendResult&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCelestFrontendFailure, const FCelestFrontendError&, Error);

UCLASS()
class CELESTFRONTENDAPI_API UCelestFrontendApiAsyncAction : public UBlueprintAsyncActionBase
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintAssignable) FCelestFrontendSuccess OnSuccess;
    UPROPERTY(BlueprintAssignable) FCelestFrontendFailure OnFailure;

    UFUNCTION(BlueprintCallable, Category="Celest|Frontend API", meta=(BlueprintInternalUseOnly="true", WorldContext="WorldContextObject", DisplayName="Login to Backend"))
    static UCelestFrontendApiAsyncAction* Login(UObject* WorldContextObject, const FString& Username, const FString& Password);

    UFUNCTION(BlueprintCallable, Category="Celest|Frontend API", meta=(BlueprintInternalUseOnly="true", WorldContext="WorldContextObject", DisplayName="Refresh Backend Session"))
    static UCelestFrontendApiAsyncAction* RefreshSession(UObject* WorldContextObject);

    UFUNCTION(BlueprintCallable, Category="Celest|Frontend API", meta=(BlueprintInternalUseOnly="true", WorldContext="WorldContextObject", DisplayName="Logout from Backend"))
    static UCelestFrontendApiAsyncAction* Logout(UObject* WorldContextObject);

    UFUNCTION(BlueprintCallable, Category="Celest|Frontend API", meta=(BlueprintInternalUseOnly="true", WorldContext="WorldContextObject", DisplayName="List Backend Characters"))
    static UCelestFrontendApiAsyncAction* ListCharacters(UObject* WorldContextObject);
    UFUNCTION(BlueprintCallable, Category="Celest|Frontend API", meta=(BlueprintInternalUseOnly="true", WorldContext="WorldContextObject", DisplayName="Load Backend Character"))
    static UCelestFrontendApiAsyncAction* GetCharacter(UObject* WorldContextObject, const FString& CharacterId);
    UFUNCTION(BlueprintCallable, Category="Celest|Frontend API", meta=(BlueprintInternalUseOnly="true", WorldContext="WorldContextObject", DisplayName="Create Backend Character"))
    static UCelestFrontendApiAsyncAction* CreateCharacter(UObject* WorldContextObject, const FString& CharacterName, const FString& ClassKey);
    UFUNCTION(BlueprintCallable, Category="Celest|Frontend API", meta=(BlueprintInternalUseOnly="true", WorldContext="WorldContextObject", DisplayName="Delete Backend Character"))
    static UCelestFrontendApiAsyncAction* DeleteCharacter(UObject* WorldContextObject, const FString& CharacterId);

    virtual void Activate() override;

private:
    static UCelestFrontendApiAsyncAction* Make(UObject* WorldContextObject, ECelestFrontendOperation Operation);
    void Finish(const FCelestFrontendResult& Result, const FCelestFrontendError& Error);

    TWeakObjectPtr<UGameInstance> GameInstance;
    ECelestFrontendOperation Operation = ECelestFrontendOperation::Login;
    FCelestFrontendInput PendingInput;
    bool bActivated = false;
    bool bFinished = false;
};
