#include "CelestFrontendGameMode.h"
#include "CelestPlayerController.h"
ACelestFrontendGameMode::ACelestFrontendGameMode()
{
    PlayerControllerClass = ACelestPlayerController::StaticClass();
    DefaultPawnClass = nullptr; SpectatorClass = nullptr; bStartPlayersAsSpectators = true;
}
void ACelestFrontendGameMode::HandleStartingNewPlayer_Implementation(APlayerController*) {}
