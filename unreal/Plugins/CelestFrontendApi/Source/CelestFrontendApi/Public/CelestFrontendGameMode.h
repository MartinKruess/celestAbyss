#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CelestFrontendGameMode.generated.h"

// Local menu world: owns UI and a camera, never a gameplay pawn or admission session.
UCLASS()
class CELESTFRONTENDAPI_API ACelestFrontendGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ACelestFrontendGameMode();
    virtual void HandleStartingNewPlayer_Implementation(APlayerController*) override;
};
