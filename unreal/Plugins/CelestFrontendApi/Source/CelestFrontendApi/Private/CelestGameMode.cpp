#include "CelestGameMode.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestWorldPickup.h"
#include "CelestDamageTestZone.h"
#include "CelestTrainingTarget.h"
#include "CelestCreature.h"
#include "CelestStorageAccess.h"
#include "CelestSkillQuestCube.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "CelestDedicatedApiSubsystem.h"
#include "CelestFrontendApiSettings.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DefaultPawn.h"
#include "TimerManager.h"
#include "Misc/CoreDelegates.h"
#include "EngineUtils.h"
#include "CelestMagicProjectile.h"
#include "HAL/PlatformMisc.h"
#include "Engine/NetConnection.h"

ACelestGameMode::ACelestGameMode()
{
    PlayerControllerClass = ACelestPlayerController::StaticClass(); PlayerStateClass = ACelestPlayerState::StaticClass();
    DefaultPawnClass = ADefaultPawn::StaticClass(); bStartPlayersAsSpectators = true;
}
void ACelestGameMode::BeginPlay()
{
    Super::BeginPlay();
    if (GetNetMode() != NM_DedicatedServer) return;
    ExitHandle=FCoreDelegates::OnEnginePreExit.AddUObject(this,&ACelestGameMode::DrainForShutdown);
    if (auto* Api=GetGameInstance()->GetSubsystem<UCelestDedicatedApiSubsystem>()) Api->StorageCountdown.AddUObject(this,&ACelestGameMode::StorageCountdownChanged);
    GetWorldTimerManager().SetTimer(SessionTimer,this,&ACelestGameMode::CheckSessions,2.f,true);
    if(FParse::Param(FCommandLine::Get(),TEXT("CelestInventoryTestPickups")))
    {
        // Keep one immortal moving target and one defeatable creature. The
        // three-creature inventory/stack test has been completed.
        for(int32 I=1;I<2;++I)
        {
            FVector TargetLocation(300,650+300*I,50); FHitResult Ground;
            if(I==1)TargetLocation.X-=200.; // Two 1-metre fields left for the moving-target fixture.
            if(GetWorld()->LineTraceSingleByChannel(Ground,TargetLocation+FVector(0,0,1000),TargetLocation-FVector(0,0,1000),ECC_Visibility) && Ground.ImpactNormal.Z>.9f)
            {
                TargetLocation.Z=Ground.ImpactPoint.Z+50;
                if(auto* Target=GetWorld()->SpawnActor<ACelestTrainingTarget>(TargetLocation,FRotator::ZeroRotator))
                {
                    Target->SetTargetNumber(I+1);
                    if(I==1)Target->ConfigureProjectileMovementTest();
                }
            }
        }
        for(int32 I=0;I<1;++I)
        {
            FVector Position(-500,450+250*I,50);FHitResult Ground;
            if(GetWorld()->LineTraceSingleByChannel(Ground,Position+FVector(0,0,1000),Position-FVector(0,0,1000),ECC_Visibility)&&Ground.ImpactNormal.Z>.9f)
            {
                Position.Z=Ground.ImpactPoint.Z+50;
                if(auto* Creature=GetWorld()->SpawnActor<ACelestCreature>(Position,FRotator::ZeroRotator))
                {
                    Creature->SetTargetNumber(3+I);Creature->InitializeCreature(1,80,100,25);
                    Creature->ItemRewardDefinition=TEXT("test-small-mana-potion");
                    constexpr int32 DropAmounts[]={600,250,260};Creature->ItemRewardAmount=DropAmounts[I];
                }
            }
        }
        FVector StoragePosition(-750,250,50);FHitResult StorageGround;
        if(GetWorld()->LineTraceSingleByChannel(StorageGround,StoragePosition+FVector(0,0,1000),StoragePosition-FVector(0,0,1000),ECC_Visibility)&&StorageGround.ImpactNormal.Z>.9f)
        {StoragePosition.Z=StorageGround.ImpactPoint.Z+50;GetWorld()->SpawnActor<ACelestStorageAccess>(StoragePosition,FRotator::ZeroRotator);}
        FVector QuestPosition(-450,-350,50);FHitResult QuestGround;
        if(GetWorld()->LineTraceSingleByChannel(QuestGround,QuestPosition+FVector(0,0,1000),QuestPosition-FVector(0,0,1000),ECC_Visibility)&&QuestGround.ImpactNormal.Z>.9f)
        {QuestPosition.Z=QuestGround.ImpactPoint.Z+50;GetWorld()->SpawnActor<ACelestSkillQuestCube>(QuestPosition,FRotator::ZeroRotator);}
        FVector Location(650,650,5); FHitResult Hit;
        if(GetWorld()->LineTraceSingleByChannel(Hit,Location+FVector(0,0,1000),Location-FVector(0,0,1000),ECC_Visibility) && Hit.ImpactNormal.Z>.9f)
        { Location.Z=Hit.ImpactPoint.Z+5; GetWorld()->SpawnActor<ACelestDamageTestZone>(Location,FRotator(0,180,0)); }
    }
    if (auto* PawnClass = GetDefault<UCelestFrontendApiSettings>()->CharacterPawnClass.TryLoadClass<APawn>()) DefaultPawnClass = PawnClass;
    GetWorldTimerManager().SetTimer(AutosaveTimer, this, &ACelestGameMode::Autosave, 30, true);
}
void ACelestGameMode::HandleStartingNewPlayer_Implementation(APlayerController*) { /* Spawn only after authenticated admission. */ }
bool ACelestGameMode::PlayerCanRestart_Implementation(APlayerController* Player)
{
    const auto* Record = Connections.Find(Player);
    return GetNetMode() == NM_DedicatedServer && Record && !Record->bLeaving && Super::PlayerCanRestart_Implementation(Player);
}
void ACelestGameMode::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);
    if (GetNetMode() != NM_DedicatedServer) return;
    TWeakObjectPtr<ACelestGameMode> Weak(this); TWeakObjectPtr<ACelestPlayerController> PC(Cast<ACelestPlayerController>(NewPlayer));
    FTimerHandle Timeout;
    GetWorldTimerManager().SetTimer(Timeout, [Weak, PC]()
    {
        if (Weak.IsValid() && PC.IsValid() && !PC->HasEndedGameSession() && !Weak->Connections.Contains(PC.Get()))
        { PC->MarkGameSessionEnded(); PC->ClientAdmissionFailed(TEXT("Charakter konnte nicht rechtzeitig geladen werden.")); PC->SetLifeSpan(1); }
    }, 30, false);
}
void ACelestGameMode::Admit(ACelestPlayerController* Controller, const FString& Ticket)
{
    if (GetNetMode() != NM_DedicatedServer || bShuttingDown || !Controller || Controller->HasEndedGameSession() || Connections.Contains(Controller) || PendingAdmissions.Contains(Controller)) return;
    if (Ticket.Len() != 43) { Controller->ClientAdmissionFailed(TEXT("Kein gueltiges Eintrittsticket vorhanden.")); return; }
    auto* Api = GetGameInstance()->GetSubsystem<UCelestDedicatedApiSubsystem>(); if (!Api) return;
    if (!Api->IsRuntimeReady())
    { Controller->MarkGameSessionEnded(); Controller->ClientAdmissionFailed(TEXT("Der Spielserver ist wegen einer Speicherprüfung oder Wartung noch nicht bereit.")); Controller->SetLifeSpan(1); return; }
    PendingAdmissions.Add(Controller);
    TWeakObjectPtr<ACelestGameMode> Weak(this); TWeakObjectPtr<ACelestPlayerController> PC(Controller);
    Api->Admit(Ticket, [Weak, PC](const FGuid& Handle, const FCelestAdmission& Admission, const FCelestFrontendError& Error)
    {
        if (!Weak.IsValid()) return;
        auto* Mode = Weak.Get(); Mode->PendingAdmissions.Remove(PC.Get());
        if (Mode->bShuttingDown || (PC.IsValid() && PC->HasEndedGameSession()))
        { if (Error.Code.IsEmpty()) Mode->SaveDisconnected(Handle,Admission.State,3); return; }
        if (!PC.IsValid()) { if (Error.Code.IsEmpty()) Mode->SaveDisconnected(Handle, Admission.State, 3); return; }
        if (!Error.Code.IsEmpty()) { PC->ClientAdmissionFailed(Error.Message.ToString()); return; }
        auto* State = PC->GetPlayerState<ACelestPlayerState>();
        if (!State) { Mode->SaveDisconnected(Handle, Admission.State, 3); PC->ClientAdmissionFailed(TEXT("Charakterzustand fehlt.")); return; }
        FCelestGameConnection Record; Record.Handle = Handle; Record.LastState = Admission.State;
        Mode->Connections.Add(PC.Get(), Record); State->Load(Admission);
        if(!State->Progress.bHasRespawnPoint)
            if(auto* Start=Mode->FindPlayerStart(PC.Get())){State->Progress.RespawnPoint=Start->GetActorLocation();State->Progress.bHasRespawnPoint=true;}
        if (!State->bCharacterLoaded) { Mode->Disconnect(PC.Get()); PC->ClientAdmissionFailed(TEXT("Charakterwerte konnten nicht berechnet werden.")); return; }
        if (Admission.bHasSavedPosition) Mode->RestartPlayerAtTransform(PC.Get(), FTransform(Admission.State.Position));
        else Mode->RestartPlayer(PC.Get());
        if (!PC->GetPawn())
        { Mode->Disconnect(PC.Get()); PC->ClientAdmissionFailed(TEXT("Spielfigur konnte nicht erzeugt werden.")); return; }
        PC->ClientEnteredGame();
        Mode->SpawnInventoryTestItems(PC->GetPawn());
    });
}
FCelestPlayState ACelestGameMode::Snapshot(APlayerController* Controller, const FCelestGameConnection& Record) const
{
    FCelestPlayState State = Record.LastState;
    if (const auto* Player = Controller->GetPlayerState<ACelestPlayerState>(); Player && Player->bCharacterLoaded) State = Player->Snapshot();
    if (const APawn* Pawn = Controller->GetPawn()) State.Position = Pawn->GetActorLocation();
    return State;
}
void ACelestGameMode::SpawnInventoryTestItems(APawn* Pawn)
{
    if (bTestItemsSpawned || !Pawn || !FParse::Param(FCommandLine::Get(), TEXT("CelestInventoryTestPickups"))) return;
    bTestItemsSpawned = true;
    for (int32 Index=0; Index<10; ++Index)
    {
        const bool bXpBox=Index>=5;
        // Central green disc: centre (0,-10), top Z=210, radius 350.
        FVector Location(bXpBox?80:-80,-170+(Index%5)*80,226);
        FHitResult Hit; FCollisionQueryParams Params; Params.AddIgnoredActor(Pawn);
        if (!GetWorld()->LineTraceSingleByChannel(Hit,Location+FVector(0,0,200),Location-FVector(0,0,500),ECC_Visibility,Params)
            || Hit.ImpactNormal.Z<.9f) continue;
        Location.Z=Hit.ImpactPoint.Z+16;
        if (auto* Pickup=GetWorld()->SpawnActor<ACelestWorldPickup>(Location,FRotator::ZeroRotator)) Pickup->SetExperienceReward(bXpBox);
    }
}
void ACelestGameMode::Pickup(ACelestPlayerController* Controller, ACelestWorldPickup* Item)
{
    auto* Record=Connections.Find(Controller); auto* PS=Controller ? Controller->GetPlayerState<ACelestPlayerState>() : nullptr;
    if (!Record || Record->bLeaving || !PS || !PS->bCharacterLoaded || PS->bDead || PS->Health.Current<=0 || !Controller->GetPawn() || !IsValid(Item) || !Item->IsAvailable()
        || FVector::DistSquared(Controller->GetPawn()->GetActorLocation(),Item->GetActorLocation()) > FMath::Square(220.f)) return;
    FHitResult Hit; FCollisionQueryParams Params; Params.AddIgnoredActor(Controller->GetPawn());
    if (GetWorld()->LineTraceSingleByChannel(Hit,Controller->GetPawn()->GetActorLocation(),Item->GetActorLocation(),ECC_Visibility,Params)) return;
    if(!Item->DefinitionId.IsEmpty())
    {
        if(Item->OwnerCharacterId!=PS->Character.CharacterId)return;
        auto Copy=PS->Progress.Inventory;
        if(!Copy.AddItem(Item->DefinitionId,Item->Amount)){Controller->ClientInventoryNotice(TEXT("Nicht genug Platz für die gesamte Itemmenge oder Item unbekannt."));return;}
        if(!Item->Claim())return;
        ++Copy.Revision;PS->Progress.Inventory=MoveTemp(Copy);
        Item->Destroy();PS->StatsChanged.Broadcast();PS->ForceNetUpdate();SaveInventoryChange(Controller);return;
    }
    if (Item->bExperienceReward)
    {
        // Claim only after the authoritative award has been validated; the game thread serializes pickups.
        if (!PS->GrantExperience(350000) || !Item->Claim()) return;
        Controller->ClientInventoryNotice(TEXT("+350000 Erfahrungspunkte"));
    }
    else
    {
        if (PS->Progress.Skillpoints > MAX_int32-500 || !Item->Claim()) return;
        PS->Progress.Skillpoints+=500; Controller->ClientInventoryNotice(TEXT("+500 Skillpunkte"));
    }
    Item->Destroy(); PS->StatsChanged.Broadcast(); PS->ForceNetUpdate();
    SaveInventoryChange(Controller);
}
void ACelestGameMode::AssignToolbarItem(ACelestPlayerController* Controller, const FString& Id, int32 Bar, int32 Index)
{
    auto* Record=Connections.Find(Controller); auto* PS=Controller ? Controller->GetPlayerState<ACelestPlayerState>() : nullptr;
    if (!Record || Record->bLeaving || !PS || !PS->bCharacterLoaded) return;
    if (!PS->Progress.Inventory.AssignItem(Id,Bar,Index,PS->Progress.ToolbarSettings.bIsLocked))
    { Controller->ClientInventoryNotice(TEXT("Nicht möglich: Leiste gesperrt oder dieser Platz akzeptiert keine Items.")); return; }
    PS->Progress.ToolbarSkills.RemoveAll([=](const auto& B){return B.Bar==Bar && B.Index==Index;});
    PS->StatsChanged.Broadcast(); PS->ForceNetUpdate(); SaveInventoryChange(Controller);
}
void ACelestGameMode::CompactInventory(ACelestPlayerController* Controller)
{
    auto* Record=Connections.Find(Controller); auto* PS=Controller?Controller->GetPlayerState<ACelestPlayerState>():nullptr;
    if (!Record || Record->bLeaving || !PS || !PS->bCharacterLoaded) return;
    if (!PS->Progress.Inventory.Compact()) return;
    ++PS->Progress.Inventory.Revision;
    PS->StatsChanged.Broadcast(); PS->ForceNetUpdate(); SaveInventoryChange(Controller);
}
void ACelestGameMode::SaveInventoryChange(ACelestPlayerController* Controller)
{
    auto* Record=Connections.Find(Controller); auto* Instance=GetGameInstance();auto* Api=Instance?Instance->GetSubsystem<UCelestDedicatedApiSubsystem>():nullptr;
    if (!Record || !Api) return;
    Record->LastState=Snapshot(Controller,*Record); TWeakObjectPtr<ACelestPlayerController> PC(Controller);
    Api->Save(Record->Handle,Record->LastState,false,[PC](const FCelestFrontendError& Error)
    { if (PC.IsValid() && !Error.Code.IsEmpty()) PC->ClientInventoryNotice(TEXT("Inventar noch nicht bestätigt gespeichert. Automatisches Speichern versucht es erneut.")); });
}
void ACelestGameMode::Autosave()
{
    auto* Api = GetGameInstance()->GetSubsystem<UCelestDedicatedApiSubsystem>(); if (!Api) return;
    for (auto& Item : Connections)
    {
        if (!IsValid(Item.Key) || Item.Value.bLeaving || Api->IsSaving(Item.Value.Handle)) continue;
        Item.Value.LastState = Snapshot(Item.Key, Item.Value);
        TWeakObjectPtr<ACelestPlayerController> PC(Cast<ACelestPlayerController>(Item.Key));
        Api->Save(Item.Value.Handle, Item.Value.LastState, false, [PC](const FCelestFrontendError& Error)
        { if (PC.IsValid() && !Error.Code.IsEmpty()) PC->ClientSaveFinished(false, false, TEXT("Automatisches Speichern fehlgeschlagen. Bitte Verbindung zum Backend pruefen.")); });
    }
}
void ACelestGameMode::SaveAndLeave(ACelestPlayerController* Controller, bool bLogout, bool bQuit)
{ EndParticipation(Controller,bLogout || bQuit,bQuit,TEXT("")); }

void ACelestGameMode::EndParticipation(ACelestPlayerController* Controller,bool bLogout,bool bQuit,const FString& Reason,bool bNotify)
{
    FCelestGameConnection Record;
    if (!Controller || !Connections.RemoveAndCopyValue(Controller,Record)) return;
    OpenStorages.Remove(Controller);
    const auto State=Snapshot(Controller,Record);
    Controller->MarkGameSessionEnded();
    if (auto* PS=Controller->GetPlayerState<ACelestPlayerState>()) PS->Deactivate();
    if (APawn* Pawn=Controller->GetPawn())
    {
        for (TActorIterator<ACelestMagicProjectile> It(GetWorld());It;++It) if (It->GetOwner()==Pawn) It->Destroy();
        Controller->UnPossess(); Pawn->Destroy();
    }
    // The client cannot prolong participation by ignoring this RPC. It has no
    // pawn or gameplay permissions from this point on. Persistence outlives it.
    const bool WaitForSave=bNotify && Reason.IsEmpty();
    TFunction<void()> Completed;
    if (WaitForSave)
    {
        LeavingPlayers.Add(Controller,{bLogout,bQuit});
        Controller->ClientDeparturePending(bLogout,bQuit);
        TWeakObjectPtr<ACelestPlayerController> PC(Controller); TWeakObjectPtr<ACelestGameMode> Weak(this);
        Completed=[Weak,PC,bLogout,bQuit]()
        {
            if (Weak.IsValid()) Weak->LeavingPlayers.Remove(PC.Get());
            if (PC.IsValid()) { PC->ClientLeftGame(bLogout,bQuit,TEXT("")); if(auto* Link=PC->GetNetConnection()) Link->FlushNet(); PC->SetLifeSpan(1.f); }
        };
    }
    if (auto* Api=GetGameInstance()->GetSubsystem<UCelestDedicatedApiSubsystem>()) Api->EndSession(Record.Handle,State,bLogout,MoveTemp(Completed));
    if (bNotify && !WaitForSave) { Controller->ClientLeftGame(bLogout,bQuit,Reason); if(auto* Link=Controller->GetNetConnection()) Link->FlushNet(); Controller->SetLifeSpan(1.f); }
}
void ACelestGameMode::Disconnect(ACelestPlayerController* Controller)
{
    if (Controller) Controller->MarkGameSessionEnded();
    EndParticipation(Controller,false,false,TEXT(""),false);
    LeavingPlayers.Remove(Controller);
    PendingAdmissions.Remove(Controller);
}
void ACelestGameMode::SaveDisconnected(FGuid Handle,FCelestPlayState State,int32)
{
    if (auto* Api=GetGameInstance()->GetSubsystem<UCelestDedicatedApiSubsystem>()) Api->EndSession(Handle,State,false);
}
void ACelestGameMode::CheckSessions()
{
    if (bShuttingDown) return;
    if (auto* Api=GetGameInstance()->GetSubsystem<UCelestDedicatedApiSubsystem>())
    {
        TWeakObjectPtr<ACelestGameMode> Weak(this);
        Api->CheckSessions([Weak](const TArray<FCelestSessionDecision>& Decisions)
        {
            if (!Weak.IsValid() || Weak->bShuttingDown) return;
            for (const auto& Decision:Decisions) if (!Decision.bAllowed)
            {
                ACelestPlayerController* Controller=nullptr;
                for (const auto& Pair:Weak->Connections) if (Pair.Value.Handle==Decision.Handle) { Controller=Cast<ACelestPlayerController>(Pair.Key); break; }
                if (!IsValid(Controller)) continue;
                const FString Reason=Decision.Code==TEXT("ACCOUNT_BANNED")
                    ? TEXT("Dein Account wurde gesperrt. Grund: ")+Decision.Reason
                    : TEXT("Deine Sitzung wurde beendet. Bitte erneut anmelden.");
                Weak->EndParticipation(Controller,true,false,Reason);
            }
        });
    }
}
void ACelestGameMode::DrainForShutdown()
{
    if (bShuttingDown || GetNetMode()!=NM_DedicatedServer) return;
    bShuttingDown=true;
    GetWorldTimerManager().ClearTimer(AutosaveTimer); GetWorldTimerManager().ClearTimer(SessionTimer);
    TArray<APlayerController*> Players; Connections.GetKeys(Players);
    for (auto* Player:Players) if (auto* PC=Cast<ACelestPlayerController>(Player))
        EndParticipation(PC,false,false,TEXT("Der Spielserver wird heruntergefahren."));
    if (bRollbackShutdown)
    {
        for (const auto& Pair:LeavingPlayers) if (auto* PC=Cast<ACelestPlayerController>(Pair.Key); IsValid(PC))
        {
            PC->ClientLeftGame(Pair.Value.bLogout,Pair.Value.bQuit,TEXT("Speicherung wegen Serverstörung nicht bestätigt. Beim nächsten Eintritt gilt der letzte gespeicherte Stand."));
            if(auto* Link=PC->GetNetConnection()) Link->FlushNet();
        }
        LeavingPlayers.Empty();
    }
    if (auto* Api=GetGameInstance()->GetSubsystem<UCelestDedicatedApiSubsystem>())
        if (!Api->Drain(bRollbackShutdown?15.:-1.)) Api->DiscardForRollback();
}
void ACelestGameMode::StorageCountdownChanged(int32 Seconds)
{
    if (bShuttingDown || Seconds<0) return;
    const bool RecoveryUsed=FPlatformMisc::GetEnvironmentVariable(TEXT("CELEST_STORAGE_RECOVERY_ATTEMPTED"))==TEXT("1");
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
        if (auto* PC=Cast<ACelestPlayerController>(It->Get())) PC->ClientStorageCountdown(Seconds,RecoveryUsed);
    if (Seconds!=0) return;
    UE_LOG(LogTemp,Error,TEXT("[CelestStorage] %s due to persistent save failures; rollback to committed data if final retry fails."),RecoveryUsed?TEXT("Stopping after failed recovery"):TEXT("One supervised restart"));
    bRollbackShutdown=true; DrainForShutdown();
    const FString ExitFile=FPlatformMisc::GetEnvironmentVariable(TEXT("CELEST_STORAGE_EXIT_FILE"));
    const FString Instance=FPlatformMisc::GetEnvironmentVariable(TEXT("CELEST_DEDICATED_INSTANCE_ID"));
    const FString ExitMarker=FString::Printf(TEXT("{\"instanceID\":\"%s\",\"code\":%d}"),*Instance,RecoveryUsed?76:75);
    if(ExitFile.IsEmpty() || !FFileHelper::SaveStringToFile(ExitMarker,*ExitFile,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        UE_LOG(LogTemp,Error,TEXT("[CelestStorage] Could not persist the supervised recovery request."));
    FPlatformMisc::RequestExitWithStatus(false,RecoveryUsed?76:75);
}
void ACelestGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
    DrainForShutdown();
    FCoreDelegates::OnEnginePreExit.Remove(ExitHandle);
    Super::EndPlay(Reason);
}
void ACelestGameMode::Logout(AController* Exiting)
{ if (auto* PC = Cast<ACelestPlayerController>(Exiting)) Disconnect(PC); Super::Logout(Exiting); }

void ACelestGameMode::LearnSkill(ACelestPlayerController* Controller,int32 Number,int32 ExpectedRank)
{
    auto* Record=Connections.Find(Controller); auto* PS=Controller?Controller->GetPlayerState<ACelestPlayerState>():nullptr;
    auto* Api=GetGameInstance()->GetSubsystem<UCelestDedicatedApiSubsystem>();
    if (!Record || Record->bLeaving || !PS || !PS->bCharacterLoaded || PS->bDead || !Api) return;
    auto* Skill=PS->Skills.FindByPredicate([Number](const auto& S){ return S.Number==Number; });
    if (!Skill || Skill->LearnedLevel!=ExpectedRank || (!Skill->CanLearn(PS->Progress.Level,PS->Progress.Skillpoints) || !Skill->PrerequisitesMet(PS->Skills)))
    { Controller->ClientInventoryNotice(TEXT("Skill nicht lernbar: Voraussetzungen, Kosten oder Lernstand prüfen.")); return; }
    PS->Progress.Skillpoints-=Skill->NextCost(); ++Skill->LearnedLevel;
    auto* Rank=PS->Progress.LearnedSkills.FindByPredicate([Number](const auto& R){return R.Number==Number;});
    if (!Rank) { FCelestLearnedSkill New; New.Number=Number; PS->Progress.LearnedSkills.Add(New); Rank=&PS->Progress.LearnedSkills.Last(); }
    Rank->Level=Skill->LearnedLevel;
    PS->RefreshLearnedStats();
    PS->StatsChanged.Broadcast(); PS->ForceNetUpdate(); Record->LastState=Snapshot(Controller,*Record);
    const int32 LearnedRank=Skill->LearnedLevel;
    TWeakObjectPtr<ACelestPlayerController> PC(Controller);
    Api->Save(Record->Handle,Record->LastState,false,[PC,Number,LearnedRank](const FCelestFrontendError& Error)
    {
        if (!PC.IsValid()) return;
        if (Error.Code.IsEmpty()) PC->ClientSkillLearned(Number,LearnedRank);
        else PC->ClientInventoryNotice(TEXT("Lernstand lokal am Server übernommen; Speichern noch nicht bestätigt. Autosave versucht es erneut."));
    });
}

void ACelestGameMode::AssignToolbarSkill(ACelestPlayerController* Controller,int32 Number,int32 Bar,int32 Index)
{
    auto* Record=Connections.Find(Controller); auto* PS=Controller?Controller->GetPlayerState<ACelestPlayerState>():nullptr;
    if (!Record || Record->bLeaving || !PS || !PS->bCharacterLoaded) return;
    if (!CelestToolbarSkills::Assign(PS->Progress,PS->Skills,Number,Bar,Index))
    { Controller->ClientInventoryNotice(TEXT("Nicht möglich: Skill nicht gelernt, passiv oder Leiste gesperrt.")); return; }
    PS->StatsChanged.Broadcast(); PS->ForceNetUpdate(); SaveInventoryChange(Controller);
}

void ACelestGameMode::RemoveToolbarBinding(ACelestPlayerController* Controller,int32 Bar,int32 Index,int32 Number,const FString& InstanceId)
{
    auto* Record=Connections.Find(Controller); auto* PS=Controller?Controller->GetPlayerState<ACelestPlayerState>():nullptr;
    if (!Record || Record->bLeaving || !PS || !PS->bCharacterLoaded || !CelestToolbarSkills::Remove(PS->Progress,Bar,Index,Number,InstanceId)) return;
    PS->StatsChanged.Broadcast(); PS->ForceNetUpdate(); SaveInventoryChange(Controller);
}
