#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CelestFrontendApiSettings.generated.h"

UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Celest Frontend API"))
class CELESTFRONTENDAPI_API UCelestFrontendApiSettings : public UDeveloperSettings
{
    GENERATED_BODY()

public:
    // Node backend URL; credentials are never stored in project settings.
    UPROPERTY(Config, EditAnywhere, Category="Backend") FString BackendBaseUrl = TEXT("http://127.0.0.1:5600");
    UPROPERTY(Config, EditAnywhere, Category="Backend", meta=(ClampMin="1.0", ClampMax="120.0")) float RequestTimeoutSeconds = 15.0f;
    UPROPERTY(Config, EditAnywhere, Category="Frontend") FString FrontendMap = TEXT("/Game/Frontend/L_Frontend");
    UPROPERTY(Config, EditAnywhere, Category="Frontend") FSoftClassPath CharacterWidgetClass = FSoftClassPath(TEXT("/Game/UI/WBP_CharacterStats.WBP_CharacterStats_C"));
    UPROPERTY(Config, EditAnywhere, Category="Frontend") FSoftClassPath CharacterHUDClass = FSoftClassPath(TEXT("/Game/UI/WBP_CharacterHUD.WBP_CharacterHUD_C"));
    UPROPERTY(Config, EditAnywhere, Category="Gameplay") FSoftClassPath CharacterPawnClass = FSoftClassPath(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"));
};
