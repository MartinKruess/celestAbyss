#include "CelestGameMode.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestCharacter.h"
#include "CelestCompanionState.h"
#include "CelestDedicatedApiSubsystem.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"

void ACelestGameMode::SaveLifecycle(ACelestPlayerController* PC)
{
    auto* Record=Connections.Find(PC);if(!Record||Record->bLeaving)return;
    Record->LastState=Snapshot(PC,*Record);
    if(auto* Api=GetGameInstance()->GetSubsystem<UCelestDedicatedApiSubsystem>())
        Api->Save(Record->Handle,Record->LastState,false,[](const FCelestFrontendError& Error)
        {if(!Error.Code.IsEmpty())UE_LOG(LogTemp,Warning,TEXT("[CelestDeath] Lifecycle save pending; existing persistence recovery retains the snapshot."));});
}
void ACelestGameMode::RespawnPlayer(ACelestPlayerController* PC)
{
    const auto* Record=Connections.Find(PC);auto* PS=PC?PC->GetPlayerState<ACelestPlayerState>():nullptr;
    auto* Pawn=PC?Cast<ACelestCharacter>(PC->GetPawn()):nullptr;
    if(!Record||Record->bLeaving||!PS||!PS->bCharacterLoaded||!PS->bDead||!Pawn||GetWorld()->GetTimeSeconds()<PS->DeathScreenAt)return;
    FVector Point=PS->Progress.RespawnPoint;FRotator Rotation=FRotator::ZeroRotator;
    if(!PS->Progress.bHasRespawnPoint)
    {
        auto* Start=FindPlayerStart(PC);if(!Start)return;
        Point=Start->GetActorLocation();Rotation=Start->GetActorRotation();
    }
    if(!GetWorld()->FindTeleportSpot(Pawn,Point,Rotation)||!Pawn->TeleportTo(Point,Rotation))
    {PC->ClientInventoryNotice(TEXT("Der Wiederbelebungspunkt ist blockiert. Bitte erneut versuchen."));return;}
    PS->Progress.Position=Point;PS->ReviveAtCheckpoint();
    CelestCompanions::RestoreSummoned(PC);
    SaveLifecycle(PC);
}
