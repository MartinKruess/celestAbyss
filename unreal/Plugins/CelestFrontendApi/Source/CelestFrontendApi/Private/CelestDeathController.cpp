#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestGameMode.h"
#include "CelestDeathScreen.h"
#include "Blueprint/UserWidget.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/GameStateBase.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "CelestCharacterWidget.h"
#include "CelestSkillsWidget.h"

bool ACelestPlayerController::IsDead() const
{const auto* PS=GetPlayerState<ACelestPlayerState>();return PS&&PS->bCharacterLoaded&&PS->bDead;}
void ACelestPlayerController::ServerRequestRespawn_Implementation()
{if(auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>())Mode->RespawnPlayer(this);}
void ACelestPlayerController::UpdateDeathScreen()
{
    if(!IsLocalController())return;
    if(IsDead()&&bEnteredGame)
    {
        if(!bDeathInputLocked)
        {
            FVector Location;FRotator Rotation;GetPlayerViewPoint(Location,Rotation);
            DeathCamera=GetWorld()->SpawnActor<ACameraActor>(Location,Rotation);
            if(DeathCamera){if(PlayerCameraManager)DeathCamera->GetCameraComponent()->SetFieldOfView(PlayerCameraManager->GetFOVAngle());SetViewTarget(DeathCamera);}
            CloseInventoryWindows();
            for(auto* W:{GameMenu.Get(),Frontend.Get(),ToolbarClearZone.Get()})if(W)W->RemoveFromParent();
            if(CharacterWindow)CharacterWindow->RemoveFromParent();
            if(SkillsWindow)SkillsWindow->RemoveFromParent();
            SetTrainingTarget(nullptr);
            SetIgnoreMoveInput(true);SetIgnoreLookInput(true);bDeathInputLocked=true;
            ApplyGameInputMode();
        }
        const auto* PS=GetPlayerState<ACelestPlayerState>();
        const double Now=GetWorld()->GetGameState()?GetWorld()->GetGameState()->GetServerWorldTimeSeconds():GetWorld()->GetTimeSeconds();
        if((PS->DeathScreenAt==0||Now>=PS->DeathScreenAt)&&!DeathScreen)
        {
            if(DeathCamera)
            {
                auto* Camera=DeathCamera->GetCameraComponent();Camera->PostProcessBlendWeight=1;
                Camera->PostProcessSettings.bOverride_ColorSaturation=true;Camera->PostProcessSettings.ColorSaturation=FVector4(.12,.12,.12,1);
            }
            DeathScreen=CreateWidget<UCelestDeathScreen>(this);DeathScreen->AddToViewport(100);
            ApplyGameInputMode();
        }
    }
    else if(bDeathInputLocked)
    {
        if(DeathScreen){DeathScreen->RemoveFromParent();DeathScreen=nullptr;}
        if(DeathCamera){SetViewTarget(GetPawn());DeathCamera->Destroy();DeathCamera=nullptr;}
        SetIgnoreMoveInput(false);SetIgnoreLookInput(false);bDeathInputLocked=false;
        if(bEnteredGame)ApplyGameInputMode();
    }
}
