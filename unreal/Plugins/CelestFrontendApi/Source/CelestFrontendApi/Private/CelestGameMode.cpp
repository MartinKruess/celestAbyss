#include "CelestGameMode.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestWorldPickup.h"
#include "CelestDamageTestZone.h"
#include "CelestTrainingTarget.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "CelestDedicatedApiSubsystem.h"
#include "CelestFrontendApiSettings.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DefaultPawn.h"
#include "TimerManager.h"

ACelestGameMode::ACelestGameMode()
{
    PlayerControllerClass = ACelestPlayerController::StaticClass(); PlayerStateClass = ACelestPlayerState::StaticClass();
    DefaultPawnClass = ADefaultPawn::StaticClass(); bStartPlayersAsSpectators = true;
}
void ACelestGameMode::BeginPlay()
{
    Super::BeginPlay();
    if (GetNetMode() != NM_DedicatedServer) return;
    if(FParse::Param(FCommandLine::Get(),TEXT("CelestInventoryTestPickups")))
    {
        for(int32 I=0;I<2;++I)
        {
            FVector TargetLocation(300,650+300*I,50); FHitResult Ground;
            if(GetWorld()->LineTraceSingleByChannel(Ground,TargetLocation+FVector(0,0,1000),TargetLocation-FVector(0,0,1000),ECC_Visibility) && Ground.ImpactNormal.Z>.9f)
            {
                TargetLocation.Z=Ground.ImpactPoint.Z+50;
                if(auto* Target=GetWorld()->SpawnActor<ACelestTrainingTarget>(TargetLocation,FRotator::ZeroRotator)) Target->SetTargetNumber(I+1);
            }
        }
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
        if (Weak.IsValid() && PC.IsValid() && !Weak->Connections.Contains(PC.Get()))
        { PC->ClientAdmissionFailed(TEXT("Charakter konnte nicht rechtzeitig geladen werden.")); PC->SetLifeSpan(1); }
    }, 30, false);
}
void ACelestGameMode::Admit(ACelestPlayerController* Controller, const FString& Ticket)
{
    if (GetNetMode() != NM_DedicatedServer || !Controller || Connections.Contains(Controller) || PendingAdmissions.Contains(Controller)) return;
    if (Ticket.Len() != 43) { Controller->ClientAdmissionFailed(TEXT("Kein gueltiges Eintrittsticket vorhanden.")); return; }
    auto* Api = GetGameInstance()->GetSubsystem<UCelestDedicatedApiSubsystem>(); if (!Api) return;
    PendingAdmissions.Add(Controller);
    TWeakObjectPtr<ACelestGameMode> Weak(this); TWeakObjectPtr<ACelestPlayerController> PC(Controller);
    Api->Admit(Ticket, [Weak, PC](const FGuid& Handle, const FCelestAdmission& Admission, const FCelestFrontendError& Error)
    {
        if (!Weak.IsValid()) return;
        auto* Mode = Weak.Get(); Mode->PendingAdmissions.Remove(PC.Get());
        if (!PC.IsValid()) { if (Error.Code.IsEmpty()) Mode->SaveDisconnected(Handle, Admission.State, 3); return; }
        if (!Error.Code.IsEmpty()) { PC->ClientAdmissionFailed(Error.Message.ToString()); return; }
        auto* State = PC->GetPlayerState<ACelestPlayerState>();
        if (!State) { Mode->SaveDisconnected(Handle, Admission.State, 3); PC->ClientAdmissionFailed(TEXT("Charakterzustand fehlt.")); return; }
        FCelestGameConnection Record; Record.Handle = Handle; Record.LastState = Admission.State;
        Mode->Connections.Add(PC.Get(), Record); State->Load(Admission);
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
    if (const auto* Player = Controller->GetPlayerState<ACelestPlayerState>()) State = Player->Snapshot();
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
    if (!Record || Record->bLeaving || !PS || !PS->bCharacterLoaded || !Controller->GetPawn() || !IsValid(Item) || !Item->IsAvailable()
        || FVector::DistSquared(Controller->GetPawn()->GetActorLocation(),Item->GetActorLocation()) > FMath::Square(220.f)) return;
    FHitResult Hit; FCollisionQueryParams Params; Params.AddIgnoredActor(Controller->GetPawn());
    if (GetWorld()->LineTraceSingleByChannel(Hit,Controller->GetPawn()->GetActorLocation(),Item->GetActorLocation(),ECC_Visibility,Params)) return;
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
    PS->StatsChanged.Broadcast(); PS->ForceNetUpdate(); SaveInventoryChange(Controller);
}
void ACelestGameMode::SaveInventoryChange(ACelestPlayerController* Controller)
{
    auto* Record=Connections.Find(Controller); auto* Api=GetGameInstance()->GetSubsystem<UCelestDedicatedApiSubsystem>();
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
void ACelestGameMode::SaveAndLeave(ACelestPlayerController* Controller, bool bLogout)
{
    auto* Record = Connections.Find(Controller); if (!Record || Record->bLeaving) return;
    auto* Api = GetGameInstance()->GetSubsystem<UCelestDedicatedApiSubsystem>(); if (!Api) return;
    Record->bLeaving = true; Record->LastState = Snapshot(Controller, *Record);
    if (auto* Character = Cast<ACharacter>(Controller->GetPawn())) Character->GetCharacterMovement()->DisableMovement();
    TWeakObjectPtr<ACelestGameMode> Weak(this); TWeakObjectPtr<ACelestPlayerController> PC(Controller);
    Api->Save(Record->Handle, Record->LastState, true, [Weak, PC, bLogout](const FCelestFrontendError& Error)
    {
        if (!Weak.IsValid() || !PC.IsValid()) return;
        if (Error.Code.IsEmpty()) Weak->Connections.Remove(PC.Get());
        else if (auto* Current = Weak->Connections.Find(PC.Get())) Current->bLeaving = false;
        PC->ClientSaveFinished(Error.Code.IsEmpty(), bLogout, Error.Code.IsEmpty() ? TEXT("") : TEXT("Speichern nicht bestaetigt. Du bleibst verbunden; bitte erneut versuchen."));
    });
}
void ACelestGameMode::Disconnect(ACelestPlayerController* Controller)
{
    FCelestGameConnection Record;
    if (Connections.RemoveAndCopyValue(Controller, Record)) SaveDisconnected(Record.Handle, Snapshot(Controller, Record), 3);
    PendingAdmissions.Remove(Controller);
}
void ACelestGameMode::SaveDisconnected(FGuid Handle, FCelestPlayState State, int32 Attempts)
{
    auto* Api = GetGameInstance()->GetSubsystem<UCelestDedicatedApiSubsystem>(); if (!Api) return;
    TWeakObjectPtr<ACelestGameMode> Weak(this);
    Api->Save(Handle, State, true, [Weak, Handle, State, Attempts](const FCelestFrontendError& Error)
    {
        if (!Weak.IsValid() || Error.Code.IsEmpty()) return;
        if (Attempts <= 1) { if (auto* Service = Weak->GetGameInstance()->GetSubsystem<UCelestDedicatedApiSubsystem>()) Service->Abandon(Handle); return; }
        FTimerHandle Timer;
        Weak->GetWorldTimerManager().SetTimer(Timer, [Weak, Handle, State, Attempts]() { if (Weak.IsValid()) Weak->SaveDisconnected(Handle, State, Attempts - 1); }, 2, false);
    });
}
void ACelestGameMode::Logout(AController* Exiting)
{ if (auto* PC = Cast<ACelestPlayerController>(Exiting)) Disconnect(PC); Super::Logout(Exiting); }

void ACelestGameMode::LearnSkill(ACelestPlayerController* Controller,int32 Number,int32 ExpectedRank)
{
    auto* Record=Connections.Find(Controller); auto* PS=Controller?Controller->GetPlayerState<ACelestPlayerState>():nullptr;
    auto* Api=GetGameInstance()->GetSubsystem<UCelestDedicatedApiSubsystem>();
    if (!Record || Record->bLeaving || !PS || !PS->bCharacterLoaded || !Api) return;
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
