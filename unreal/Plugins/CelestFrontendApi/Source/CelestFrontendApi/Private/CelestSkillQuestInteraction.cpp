#include "CelestGameMode.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestSkillQuestCube.h"
#include "CelestDedicatedApiSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

void ACelestPlayerController::ServerUseSkillQuestCube_Implementation(ACelestSkillQuestCube* Cube)
{
    if (auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>()) Mode->UseSkillQuestCube(this,Cube);
}

void ACelestGameMode::UseSkillQuestCube(ACelestPlayerController* Controller,ACelestSkillQuestCube* Cube)
{
    auto* Record=Connections.Find(Controller);
    auto* PS=Controller?Controller->GetPlayerState<ACelestPlayerState>():nullptr;
    APawn* Pawn=Controller?Controller->GetPawn():nullptr;
    auto* Api=GetGameInstance()->GetSubsystem<UCelestDedicatedApiSubsystem>();
    if (!FParse::Param(FCommandLine::Get(),TEXT("CelestInventoryTestPickups")) || !Record || Record->bLeaving
        || !PS || !PS->bCharacterLoaded || PS->Health.Current<=0 || !Pawn || !IsValid(Cube) || Cube->GetWorld()!=GetWorld()
        || FVector::DistSquared(Pawn->GetActorLocation(),Cube->GetActorLocation())>FMath::Square(220.) || !Api) return;
    FHitResult Hit;FCollisionQueryParams Params;Params.AddIgnoredActor(Pawn);
    if(GetWorld()->LineTraceSingleByChannel(Hit,Pawn->GetActorLocation(),Cube->GetActorLocation(),ECC_Visibility,Params)&&Hit.GetActor()!=Cube)return;
    if(PS->Progress.Level<10){Controller->ClientInventoryNotice(TEXT("Skill-Testquest: mindestens Level 10 erforderlich."));return;}
    if(Api->IsSaving(Record->Handle)){Controller->ClientInventoryNotice(TEXT("Speichern läuft. Bitte den Questwürfel gleich erneut benutzen."));return;}
    PS->CompleteTestSkillQuests();
    Record->LastState=Snapshot(Controller,*Record);
    TWeakObjectPtr<ACelestPlayerController> PC(Controller);
    const bool Both=PS->Progress.CompletedSkillQuests.Contains(TEXT("specialization"));
    Api->Save(Record->Handle,Record->LastState,false,[PC,Both](const FCelestFrontendError& Error)
    {
        if(!PC.IsValid())return;
        PC->ClientInventoryNotice(Error.Code.IsEmpty()
            ? (Both?TEXT("Klassenaufstieg abgeschlossen und gespeichert. Neue Skills erscheinen beim Erreichen ihres erforderlichen Levels."):TEXT("Level-10-Skillquest abgeschlossen und gespeichert. Klassenaufstiegsquest ab Level 40."))
            : TEXT("Questfreigabe aktiv, Speicherung noch nicht bestätigt. Autosave versucht es erneut; Questwürfel kann erneut benutzt werden."));
    });
}
