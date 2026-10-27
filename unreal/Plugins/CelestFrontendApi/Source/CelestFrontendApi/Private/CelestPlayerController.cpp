#include "CelestPlayerController.h"
#include "CelestCharacter.h"
#include "CelestTrainingTarget.h"
#include "CelestTargetWidget.h"
#include "Engine/DamageEvents.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "GameFramework/SpringArmComponent.h"
#include "CelestItemSlotWidget.h"
#include "CelestGameMode.h"
#include "CelestFrontendWidget.h"
#include "CelestGameMenu.h"
#include "CelestCharacterWidget.h"
#include "CelestSkillsWidget.h"
#include "CelestToolbarWidget.h"
#include "CelestInventoryWidget.h"
#include "CelestWorldPickup.h"
#include "CelestPickupPromptWidget.h"
#include "EngineUtils.h"
#include "CelestPlayerState.h"
#include "CelestFrontendApiSettings.h"
#include "CelestFrontendFlowSubsystem.h"
#include "Engine/GameInstance.h"
#include "InputCoreTypes.h"
#include "Components/InputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Engine.h"

void ACelestPlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController() || GetNetMode() == NM_DedicatedServer) return;
    if (GetNetMode() == NM_Standalone)
    {
        Frontend = CreateWidget<UCelestFrontendWidget>(this); Frontend->AddToViewport();
        bShowMouseCursor = true; FInputModeUIOnly Mode; Mode.SetWidgetToFocus(Frontend->TakeWidget()); SetInputMode(Mode);
    }
    else if (auto* Flow = GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>())
    {
        SetIgnoreMoveInput(true); SetIgnoreLookInput(true); Flow->RefreshLoadingScreen();
        FString Ticket = Flow->ConsumeTicket();
        if (Ticket.IsEmpty()) Flow->Returning(false, TEXT("Bitte zuerst einen Charakter auswaehlen."));
        else ServerSubmitAdmission(Ticket);
    }
}
void ACelestPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindAction(TEXT("CelestMenu"), IE_Pressed, this, &ACelestPlayerController::ToggleMenu);
    InputComponent->BindAction(TEXT("Characterstats"), IE_Pressed, this, &ACelestPlayerController::ToggleCharacterStats);
    InputComponent->BindAction(TEXT("Skilltree"), IE_Pressed, this, &ACelestPlayerController::ToggleSkills);
    InputComponent->BindAction(TEXT("CelestDataReport"), IE_Pressed, this, &ACelestPlayerController::PrintCharacterData);
    InputComponent->BindKey(EKeys::LeftAlt, IE_Pressed, this, &ACelestPlayerController::ToggleMouseControl);
    InputComponent->BindKey(EKeys::RightAlt, IE_Pressed, this, &ACelestPlayerController::ToggleMouseControl);
    InputComponent->BindKey(EKeys::LeftMouseButton,IE_Pressed,this,&ACelestPlayerController::SelectTrainingTarget);
    InputComponent->BindKey(EKeys::Tab,IE_Pressed,this,&ACelestPlayerController::CycleTrainingTarget);
    InputComponent->BindKey(EKeys::T,IE_Pressed,this,&ACelestPlayerController::TrainingSingleAttack);
    InputComponent->BindKey(EKeys::G,IE_Pressed,this,&ACelestPlayerController::TrainingAreaAttack);
    InputComponent->BindKey(EKeys::One,IE_Pressed,this,&ACelestPlayerController::PreviewWindGesture);
    InputComponent->BindKey(EKeys::I, IE_Pressed, this, &ACelestPlayerController::ToggleInventory);
    InputComponent->BindKey(EKeys::F, IE_Pressed, this, &ACelestPlayerController::InteractPickup);
    InputComponent->BindKey(EKeys::LeftShift,IE_Pressed,this,&ACelestPlayerController::StartRunning);
    InputComponent->BindKey(EKeys::LeftShift,IE_Released,this,&ACelestPlayerController::StopRunning);
    InputComponent->BindKey(EKeys::MouseScrollUp,IE_Pressed,this,&ACelestPlayerController::ZoomCameraIn);
    InputComponent->BindKey(EKeys::MouseScrollDown,IE_Pressed,this,&ACelestPlayerController::ZoomCameraOut);
}
void ACelestPlayerController::StartRunning()
{ if(!bShowMouseCursor) if(auto* PawnCharacter=Cast<ACelestCharacter>(GetPawn())) PawnCharacter->SetRunning(true); }
void ACelestPlayerController::PreviewWindGesture()
{
    if(!IsTrainingInputAllowed()) return;
    if(auto* PawnCharacter=Cast<ACelestCharacter>(GetPawn())) PawnCharacter->PreviewWindGesture();
}
void ACelestPlayerController::StopRunning()
{ if(auto* PawnCharacter=Cast<ACelestCharacter>(GetPawn())) PawnCharacter->SetRunning(false); }
void ACelestPlayerController::ZoomCameraIn() { ZoomCamera(-1); }
void ACelestPlayerController::ZoomCameraOut() { ZoomCamera(1); }
void ACelestPlayerController::ZoomCamera(float Direction)
{
    if(bShowMouseCursor || !CameraArm.IsValid()) return;
    CameraDistance=FMath::Clamp(CameraDistance+Direction*80.,CameraMinimum,CameraMinimum+800.);
}
void ACelestPlayerController::PlayerTick(float Seconds)
{
    Super::PlayerTick(Seconds);
    if (IsLocalController()) TryCompleteAdmission();
    if(!IsLocalController() || !GetPawn()) return;
    if(TargetHUD && TargetHUD->GetVisibility()!=ESlateVisibility::Collapsed && (!TrainingTarget.IsValid() || FVector::DistSquared(GetPawn()->GetActorLocation(),TrainingTarget->GetActorLocation())>FMath::Square(2500.))) SetTrainingTarget(nullptr);
    auto* Arm=GetPawn()->FindComponentByClass<USpringArmComponent>(); if(!Arm) return;
    if(CameraArm.Get()!=Arm) { CameraArm=Arm; CameraMinimum=Arm->TargetArmLength; CameraDistance=CameraMinimum; }
    Arm->TargetArmLength=FMath::FInterpTo(Arm->TargetArmLength,CameraDistance,Seconds,8.f);
}
void ACelestPlayerController::Destroyed()
{ if (ObservedState.IsValid()) ObservedState->StatsChanged.Remove(DataHandle); if (HasAuthority()) if (auto* Mode = GetWorld()->GetAuthGameMode<ACelestGameMode>()) Mode->Disconnect(this); Super::Destroyed(); }
void ACelestPlayerController::ServerSubmitAdmission_Implementation(const FString& Ticket)
{ if (auto* Mode = GetWorld()->GetAuthGameMode<ACelestGameMode>()) Mode->Admit(this, Ticket); }
void ACelestPlayerController::ServerSaveAndLeave_Implementation(bool bLogout, bool bQuit)
{ if (auto* Mode = GetWorld()->GetAuthGameMode<ACelestGameMode>()) Mode->SaveAndLeave(this, bLogout, bQuit); }
void ACelestPlayerController::ServerSetToolbarSettings_Implementation(int32 Mode, bool bIsLocked)
{
    if (Mode < 0 || Mode > 3) return;
    if (auto* PS = GetPlayerState<ACelestPlayerState>(); PS && PS->bCharacterLoaded)
    {
        PS->Progress.ToolbarSettings.Mode = Mode;
        PS->Progress.ToolbarSettings.bIsLocked = bIsLocked;
        PS->ForceNetUpdate();
    }
}
void ACelestPlayerController::ServerPickupItem_Implementation(ACelestWorldPickup* Item)
{ if (auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>()) Mode->Pickup(this,Item); }
void ACelestPlayerController::ServerAssignToolbarItem_Implementation(const FString& Id, int32 Bar, int32 Index)
{ if (Id.Len()==32) if (auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>()) Mode->AssignToolbarItem(this,Id,Bar,Index); }
void ACelestPlayerController::ServerCompactInventory_Implementation()
{ if (auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>()) Mode->CompactInventory(this); }
void ACelestPlayerController::ClientInventoryNotice_Implementation(const FString& Message)
{ if (GEngine) GEngine->AddOnScreenDebugMessage(891,4,FColor::Orange,Message); }
ACelestWorldPickup* ACelestPlayerController::FindNearbyPickup() const
{
    if (!bEnteredGame || !GetPawn()) return nullptr;
    ACelestWorldPickup* Best=nullptr; double Distance=FMath::Square(220.);
    for (TActorIterator<ACelestWorldPickup> It(GetWorld());It;++It)
    {
        const double Current=FVector::DistSquared(GetPawn()->GetActorLocation(),It->GetActorLocation());
        if (!It->IsAvailable() || Current>Distance) continue;
        FHitResult Hit; FCollisionQueryParams Params; Params.AddIgnoredActor(GetPawn());
        if (GetWorld()->LineTraceSingleByChannel(Hit,GetPawn()->GetActorLocation(),It->GetActorLocation(),ECC_Visibility,Params)) continue;
        Distance=Current; Best=*It;
    }
    return Best;
}
void ACelestPlayerController::InteractPickup()
{
    auto* Flow=GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>();
    if (!Flow || Flow->GetStep()!=ECelestFrontendStep::Playing) return;
    if (auto* Item=FindNearbyPickup()) ServerPickupItem(Item);
}
bool ACelestPlayerController::RequestToolbarItem(const FString& Id, int32 Bar, int32 Index)
{
    auto* Flow=GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>();
    if (!bEnteredGame || !Flow || Flow->GetStep()!=ECelestFrontendStep::Playing || !Toolbar || Bar!=0 || Index<0 || Index>=10
        || !Toolbar->CanAssignToBar(ECelestToolbarBar::ItemsAndSkills,ECelestToolbarEntryKind::Item))
    { ClientInventoryNotice(TEXT("Nicht möglich: Leiste gesperrt oder dieser Platz akzeptiert keine Items.")); return false; }
    ServerAssignToolbarItem(Id,Bar,Index); return true;
}
void ACelestPlayerController::ClientEnteredGame_Implementation()
{
    bAdmissionConfirmed=true; TryCompleteAdmission();
}
void ACelestPlayerController::TryCompleteAdmission()
{
    if (!bAdmissionConfirmed || bEntryCompletionSent || !GetPawn()) return;
    const auto* PS=GetPlayerState<ACelestPlayerState>();
    if (!PS || !PS->bCharacterLoaded || !PS->Health.bReady || !PS->Mana.bReady || !PS->bSkillsLoaded
        || PS->Stats.Revision<=0 || PS->SkillCatalogCount!=PS->Skills.Num()) return;
    bEntryCompletionSent=true;
    if (auto* Flow=GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>()) Flow->EnteredGame();
}
void ACelestPlayerController::FinishLoadingGame()
{
    // The template controller previously installed these mappings. Our controller keeps that behavior.
    if (auto* Local = GetLocalPlayer()) if (auto* Input = Local->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
    {
        for (const TCHAR* Path : { TEXT("/Game/Input/IMC_Default.IMC_Default"), TEXT("/Game/Input/IMC_MouseLook.IMC_MouseLook") })
            if (auto* Context = LoadObject<UInputMappingContext>(nullptr, Path)) Input->AddMappingContext(Context, 0);
    }
    if (Frontend) Frontend->RemoveFromParent();
    bEnteredGame = true; BindCharacterWidgets();
    ResetIgnoreMoveInput(); ResetIgnoreLookInput(); bUiLookBlocked=false;
    bMouseControl = false; ApplyGameInputMode();
}
void ACelestPlayerController::ClientAdmissionFailed_Implementation(const FString& Message)
{ if (auto* Flow = GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>()) Flow->Returning(false, Message); }
void ACelestPlayerController::ClientSaveFinished_Implementation(bool bSuccess, bool bLogout, const FString& Message)
{
    if (auto* Flow = GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>())
    { if (bSuccess) Flow->Returning(bLogout); else Flow->Report(Message); }
}
void ACelestPlayerController::SaveAndLeave(bool bLogout)
{
    auto* Flow = GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>(); if (!Flow || GetNetMode() != NM_Client) return;
    if (Flow->GetStep()!=ECelestFrontendStep::Playing) return;
    SetIgnoreMoveInput(true); SetIgnoreLookInput(true); StopRunning();
    Flow->DeparturePending(bLogout,false); ServerSaveAndLeave(bLogout,false);
}
void ACelestPlayerController::QuitGame()
{
    auto* Flow=GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>();
    if (!Flow || GetNetMode()!=NM_Client || Flow->GetStep()!=ECelestFrontendStep::Playing) return;
    SetIgnoreMoveInput(true); SetIgnoreLookInput(true); StopRunning();
    Flow->DeparturePending(true,true); ServerSaveAndLeave(true,true);
}
void ACelestPlayerController::ClientDeparturePending_Implementation(bool bLogout,bool bQuit)
{
    bEnteredGame=false; bAdmissionConfirmed=false;
    if (auto* Flow=GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>()) Flow->DeparturePending(bLogout,bQuit);
}
void ACelestPlayerController::ClientStorageCountdown_Implementation(int32 Seconds,bool bRecoveryUsed)
{ if (auto* Flow=GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>()) Flow->SetStorageCountdown(Seconds,bRecoveryUsed); }
void ACelestPlayerController::ClientLeftGame_Implementation(bool bLogout,bool bQuit,const FString& Message)
{
    bEnteredGame=false; bAdmissionConfirmed=false; TrainingTarget.Reset();
    if (auto* Flow=GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>()) Flow->ServerEnded(bLogout,bQuit,Message);
}
void ACelestPlayerController::ToggleMenu()
{
    auto* Flow = GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>();
    if (!Flow || (Flow->GetStep() != ECelestFrontendStep::Playing && Flow->GetStep() != ECelestFrontendStep::Saving)) return;
    if (!GameMenu) GameMenu = CreateWidget<UCelestGameMenu>(this);
    if (CharacterWindow) CharacterWindow->RemoveFromParent();
    if (SkillsWindow) SkillsWindow->RemoveFromParent();
    if (InventoryWindow) InventoryWindow->RemoveFromParent();
    if (GameMenu->IsInViewport() && Flow->GetStep() != ECelestFrontendStep::Saving)
    { GameMenu->RemoveFromParent(); }
    else { GameMenu->AddToViewport(); }
    ApplyGameInputMode();
}
void ACelestPlayerController::OnRep_PlayerState()
{ Super::OnRep_PlayerState(); BindCharacterWidgets(); }
void ACelestPlayerController::BindCharacterWidgets()
{
    if (!bEnteredGame || !IsLocalController()) return;
    if (!CharacterHUD)
    {
        auto* WidgetClass = GetDefault<UCelestFrontendApiSettings>()->CharacterHUDClass.TryLoadClass<UCelestCharacterWidget>();
        CharacterHUD = CreateWidget<UCelestCharacterWidget>(this, WidgetClass ? WidgetClass : UCelestCharacterHUD::StaticClass()); CharacterHUD->AddToViewport();
    }
    CharacterHUD->BindState(GetPlayerState<ACelestPlayerState>());
    if (!Toolbar) { Toolbar = CreateWidget<UCelestToolbarWidget>(this); Toolbar->AddToViewport(); }
    Toolbar->BindState(GetPlayerState<ACelestPlayerState>());
    if (!PickupPrompt) { PickupPrompt=CreateWidget<UCelestPickupPromptWidget>(this); PickupPrompt->AddToViewport(); }
    if (!TargetHUD) { TargetHUD=CreateWidget<UCelestTargetWidget>(this); TargetHUD->AddToViewport(); }
    if (CharacterWindow) CharacterWindow->BindState(GetPlayerState<ACelestPlayerState>());
    if (SkillsWindow) SkillsWindow->BindState(GetPlayerState<ACelestPlayerState>());
    auto* PS = GetPlayerState<ACelestPlayerState>();
    if (ObservedState.Get() != PS)
    {
        if (ObservedState.IsValid()) ObservedState->StatsChanged.Remove(DataHandle);
        ObservedState = PS; bReportLogged = false;
        if (PS) DataHandle = PS->StatsChanged.AddUObject(this, &ACelestPlayerController::DataChanged);
    }
    DataChanged();
}
void ACelestPlayerController::ToggleCharacterStats()
{
    auto* Flow = GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>();
    if (!bEnteredGame || !Flow || Flow->GetStep() != ECelestFrontendStep::Playing) return;
    if (!CharacterWindow)
    {
        auto* WidgetClass = GetDefault<UCelestFrontendApiSettings>()->CharacterWidgetClass.TryLoadClass<UCelestCharacterWidget>();
        CharacterWindow = CreateWidget<UCelestCharacterWidget>(this, WidgetClass ? WidgetClass : UCelestCharacterWidget::StaticClass());
    }
    if (GameMenu) GameMenu->RemoveFromParent();
    if (SkillsWindow) SkillsWindow->RemoveFromParent();
    if (CharacterWindow->IsInViewport())
    { CharacterWindow->RemoveFromParent(); }
    else
    { CharacterWindow->AddToViewport(5); CharacterWindow->BindState(GetPlayerState<ACelestPlayerState>()); }
    ApplyGameInputMode();
}
void ACelestPlayerController::ToggleSkills()
{
    auto* Flow = GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>();
    if (!bEnteredGame || !Flow || Flow->GetStep() != ECelestFrontendStep::Playing) return;
    if (!SkillsWindow) SkillsWindow = CreateWidget<UCelestSkillsWidget>(this);
    if (GameMenu) GameMenu->RemoveFromParent();
    if (CharacterWindow) CharacterWindow->RemoveFromParent();
    if (SkillsWindow->IsInViewport())
    { SkillsWindow->RemoveFromParent(); }
    else
    { if (InventoryWindow) InventoryWindow->RemoveFromParent(); SkillsWindow->AddToViewport(5); SkillsWindow->BindState(GetPlayerState<ACelestPlayerState>()); }
    ApplyGameInputMode();
}
void ACelestPlayerController::ToggleInventory()
{
    auto* Flow = GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>();
    if (!bEnteredGame || !Flow || Flow->GetStep() != ECelestFrontendStep::Playing) return;
    if (!InventoryWindow) InventoryWindow = CreateWidget<UCelestInventoryWidget>(this);
    if (GameMenu) GameMenu->RemoveFromParent();
    if (InventoryWindow->IsInViewport()) InventoryWindow->RemoveFromParent();
    else InventoryWindow->AddToViewport(5);
    ApplyGameInputMode();
}
void ACelestPlayerController::ToggleMouseControl()
{
    if (!IsLocalController() || !bEnteredGame) return;
    bMouseControl = !bMouseControl;
    ApplyGameInputMode();
}
void ACelestPlayerController::ApplyGameInputMode()
{
    UUserWidget* Window = nullptr;
    if (GameMenu && GameMenu->IsInViewport()) Window = GameMenu;
    else if (CharacterWindow && CharacterWindow->IsInViewport()) Window = CharacterWindow;
    else if (SkillsWindow && SkillsWindow->IsInViewport()) Window = SkillsWindow;
    else if (InventoryWindow && InventoryWindow->IsInViewport()) Window = InventoryWindow;
    const bool UseMouse = bMouseControl || Window;
    if(UseMouse) StopRunning();
    if (bUiLookBlocked != UseMouse)
    {
        SetIgnoreLookInput(UseMouse); bUiLookBlocked = UseMouse;
    }
    bShowMouseCursor = UseMouse;
    if (UseMouse)
    {
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        if (Window) Mode.SetWidgetToFocus(Window->TakeWidget());
        SetInputMode(Mode);
    }
    else SetInputMode(FInputModeGameOnly());
}
void ACelestPlayerController::DataChanged()
{
    if (ObservedState.IsValid() && ObservedState->bCharacterLoaded && ObservedState->Stats.Revision > 0 && ObservedState->bSkillsLoaded && ObservedState->SkillCatalogCount == ObservedState->Skills.Num() && !bReportLogged)
    { bReportLogged = true; PrintCharacterData(); }
}
void ACelestPlayerController::PrintCharacterData()
{
    if (!IsLocalController() || !bEnteredGame) return;
    if (auto* PS = GetPlayerState<ACelestPlayerState>())
    {
        TArray<FString> Lines; PS->CharacterDataReport().ParseIntoArrayLines(Lines);
        for (const auto& Line : Lines) UE_LOG(LogTemp, Display, TEXT("[CelestData] %s"), *Line);
        if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 12, FColor::Cyan, FString::Printf(TEXT("Charakterdaten: %d Werte, %d Skills. C: Stats | K: Skills | F6: Ausgabe erneut. Details im Output Log [CelestData]."), PS->Stats.Values.Num(), PS->Skills.Num()));
    }
}

void ACelestPlayerController::ServerLearnSkill_Implementation(int32 Number,int32 ExpectedRank)
{ if (auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>()) Mode->LearnSkill(this,Number,ExpectedRank); }
void ACelestPlayerController::ClientSkillLearned_Implementation(int32 Number,int32 Rank)
{ if (SkillsWindow && SkillsWindow->IsInViewport()) SkillsWindow->LearnConfirmed(Number,Rank); }

void ACelestPlayerController::ServerAssignToolbarSkill_Implementation(int32 Number,int32 Bar,int32 Index)
{ if (auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>()) Mode->AssignToolbarSkill(this,Number,Bar,Index); }
bool ACelestPlayerController::RequestToolbarSkill(int32 Number,int32 Bar,int32 Index)
{
    if (!bEnteredGame || !Toolbar || Toolbar->IsEditingLocked() || Bar<0 || Bar>3 || Index<0 || Index>=(Bar<2?10:Bar==2?5:4))
    { ClientInventoryNotice(TEXT("Nicht möglich: Leiste gesperrt oder ungeeigneter Skillplatz.")); return false; }
    ServerAssignToolbarSkill(Number,Bar,Index); return true;
}

void ACelestPlayerController::ServerRemoveToolbarBinding_Implementation(int32 Bar,int32 Index,int32 Number,const FString& InstanceId)
{ if (auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>()) Mode->RemoveToolbarBinding(this,Bar,Index,Number,InstanceId); }
bool ACelestPlayerController::RequestRemoveToolbarBinding(UCelestItemDragOperation* Drag)
{
    if (!Drag || Drag->SourceController.Get()!=this || !bEnteredGame || !Toolbar || Toolbar->IsEditingLocked() || Drag->SourceBar<0) return false;
    ServerRemoveToolbarBinding(Drag->SourceBar,Drag->SourceIndex,Drag->SkillNumber,Drag->InstanceId); return true;
}
void ACelestPlayerController::BeginToolbarDrag()
{
    if (!ToolbarClearZone) ToolbarClearZone=CreateWidget<UCelestToolbarClearZone>(this);
    if (ToolbarClearZone && !ToolbarClearZone->IsInViewport()) ToolbarClearZone->AddToViewport(-1);
}
void ACelestPlayerController::EndToolbarDrag()
{ if (ToolbarClearZone) ToolbarClearZone->RemoveFromParent(); }

bool ACelestPlayerController::IsTrainingInputAllowed() const
{
    return bEnteredGame && GetPawn() && !(GameMenu && GameMenu->IsInViewport())
        && !(CharacterWindow && CharacterWindow->IsInViewport()) && !(SkillsWindow && SkillsWindow->IsInViewport())
        && !(InventoryWindow && InventoryWindow->IsInViewport());
}
void ACelestPlayerController::SelectTrainingTarget()
{
    if(!IsTrainingInputAllowed()) return;
    FHitResult Hit;
    if(bShowMouseCursor) GetHitResultUnderCursor(ECC_Visibility,false,Hit);
    else
    {
        FVector Start; FRotator Direction; GetPlayerViewPoint(Start,Direction);
        FCollisionQueryParams Query; Query.AddIgnoredActor(GetPawn());
        GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+Direction.Vector()*2000,ECC_Visibility,Query);
    }
    auto* Selected=Cast<ACelestTrainingTarget>(Hit.GetActor());
    if(Selected && FVector::DistSquared(GetPawn()->GetActorLocation(),Selected->GetActorLocation())>FMath::Square(2000.)) return;
    SetTrainingTarget(Selected);
}
void ACelestPlayerController::SetTrainingTarget(ACelestTrainingTarget* Selected)
{
    if(TrainingTarget.IsValid()) TrainingTarget->SetSelected(false);
    TrainingTarget=Selected;
    if(Selected) Selected->SetSelected(true);
    if(TargetHUD) TargetHUD->BindTarget(Selected);
    UE_LOG(LogTemp,Display,TEXT("[CelestTarget] selected=%d"),Selected?Selected->TargetNumber:0);
}
ACelestTrainingTarget* ACelestPlayerController::GetSelectedTrainingTarget() const
{ return TrainingTarget.Get(); }
void ACelestPlayerController::CycleTrainingTarget()
{
    if(!IsTrainingInputAllowed()) return;
    TArray<ACelestTrainingTarget*> Candidates;
    FVector View; FRotator Facing; GetPlayerViewPoint(View,Facing);
    for(TActorIterator<ACelestTrainingTarget> It(GetWorld());It;++It)
    {
        if(FVector::DistSquared(GetPawn()->GetActorLocation(),It->GetActorLocation())>FMath::Square(2000.) || FVector::DotProduct((It->GetActorLocation()-View).GetSafeNormal(),Facing.Vector())<=0) continue;
        FVector2D Screen; if(!ProjectWorldLocationToScreen(It->GetActorLocation(),Screen)) continue;
        int32 Width,Height; GetViewportSize(Width,Height); if(Screen.X<0 || Screen.Y<0 || Screen.X>Width || Screen.Y>Height) continue;
        FHitResult Hit; FCollisionQueryParams Query; Query.AddIgnoredActor(GetPawn());
        if(GetWorld()->LineTraceSingleByChannel(Hit,View,It->GetActorLocation(),ECC_Visibility,Query) && Hit.GetActor()!=*It) continue;
        Candidates.Add(*It);
    }
    Candidates.Sort([](const ACelestTrainingTarget& A,const ACelestTrainingTarget& B){ return A.TargetNumber<B.TargetNumber; });
    if(Candidates.IsEmpty()) { SetTrainingTarget(nullptr); return; }
    const int32 Current=Candidates.IndexOfByKey(TrainingTarget.Get());
    if(Current!=INDEX_NONE) { SetTrainingTarget(Candidates[(Current+1)%Candidates.Num()]); return; }
    auto* Nearest=Candidates[0];
    for(auto* Candidate:Candidates) if(FVector::DistSquared(GetPawn()->GetActorLocation(),Candidate->GetActorLocation())<FVector::DistSquared(GetPawn()->GetActorLocation(),Nearest->GetActorLocation())) Nearest=Candidate;
    SetTrainingTarget(Nearest);
}
ACelestTrainingTarget* ACelestPlayerController::ResolveTrainingTarget()
{
    if(TrainingTarget.IsValid()) return TrainingTarget.Get();
    ClientInventoryNotice(TEXT("Bitte zuerst ein Ziel anklicken oder mit Tab auswaehlen (Alt: Maus)."));
    return nullptr;
}
void ACelestPlayerController::TrainingSingleAttack()
{
    if(!IsTrainingInputAllowed()) return;
    if(auto* Target=ResolveTrainingTarget())
    {
        const auto* State=GetPlayerState<ACelestPlayerState>();
        if(State && State->Character.ClassKey.Equals(TEXT("herbalist"),ESearchCase::IgnoreCase))
        { if(auto* Caster=Cast<ACelestCharacter>(GetPawn())) Caster->CastUnarmedMagic(Target); }
        else ServerTrainingAttack(Target,false);
    }
}
void ACelestPlayerController::TrainingAreaAttack()
{ if(IsTrainingInputAllowed()) if(auto* Target=ResolveTrainingTarget()) ServerTrainingAttack(Target,true); }
void ACelestPlayerController::ServerTrainingAttack_Implementation(ACelestTrainingTarget* Target,bool bArea)
{
    // Development fixtures only; never accept client-provided damage, range or position.
    if(!FParse::Param(FCommandLine::Get(),TEXT("CelestInventoryTestPickups")) || !IsValid(Target) || !GetPawn())
    { UE_LOG(LogTemp,Warning,TEXT("[CelestTrainingAttack] rejected: missing test mode, target or pawn")); return; }
    auto* State=GetPlayerState<ACelestPlayerState>();
    if(!State || !State->bCharacterLoaded || State->Health.Current<=0 || GetWorld()->GetTimeSeconds()<NextTrainingAttackTime)
    { UE_LOG(LogTemp,Warning,TEXT("[CelestTrainingAttack] rejected: character unavailable or cooldown")); return; }
    if(FVector::DistSquared(GetPawn()->GetActorLocation(),Target->GetActorLocation())>FMath::Square(1200.))
    { UE_LOG(LogTemp,Warning,TEXT("[CelestTrainingAttack] rejected: out of range")); return; }
    auto ClearLine=[this](const FVector& Start,ACelestTrainingTarget* End,AActor* Ignore)
    {
        FHitResult Hit; FCollisionQueryParams Query; Query.AddIgnoredActor(GetPawn()); if(Ignore) Query.AddIgnoredActor(Ignore);
        const bool Clear=!GetWorld()->LineTraceSingleByChannel(Hit,Start,End->GetActorLocation(),ECC_Visibility,Query) || Hit.GetActor()==End;
        if(!Clear) UE_LOG(LogTemp,Warning,TEXT("[CelestTrainingAttack] blocked by %s from %s to %s"),*GetNameSafe(Hit.GetActor()),*Start.ToString(),*End->GetActorLocation().ToString());
        return Clear;
    };
    if(!ClearLine(GetPawn()->GetActorLocation(),Target,nullptr)) return;
    NextTrainingAttackTime=GetWorld()->GetTimeSeconds()+.35;
    int32 Count=0;
    for(TActorIterator<ACelestTrainingTarget> It(GetWorld());It;++It)
    {
        if(*It!=Target && (!bArea || FVector::DistSquared(Target->GetActorLocation(),It->GetActorLocation())>FMath::Square(350.)
            || !ClearLine(Target->GetActorLocation(),*It,Target))) continue;
        (*It)->TakeDamage(100.f,FDamageEvent(),this,GetPawn()); ++Count;
    }
    UE_LOG(LogTemp,Display,TEXT("[CelestTrainingAttack] mode=%s targets=%d damagePerTarget=100"),bArea?TEXT("area"):TEXT("single"),Count);
}
