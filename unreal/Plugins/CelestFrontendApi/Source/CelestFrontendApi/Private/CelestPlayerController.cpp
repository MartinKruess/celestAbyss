#include "CelestPlayerController.h"
#include "CelestDevMap.h"
#include "CelestResourceNode.h"
#include "CelestInteraction.h"
#include "CelestMerchantWidget.h"
#include "CelestCharacter.h"
#include "CelestSpatialTargets.h"
#include "CelestArrowProjectile.h"
#include "CelestCombatRange.h"
#include "CelestTargeting.h"
#include "CelestCreature.h"
#include "CelestTargetWidget.h"
#include "Engine/DamageEvents.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/GameStateBase.h"
#include "CelestItemSlotWidget.h"
#include "CelestGameMode.h"
#include "CelestFrontendWidget.h"
#include "CelestGameMenu.h"
#include "CelestDeathScreen.h"
#include "CelestCharacterWidget.h"
#include "CelestPetNameWidget.h"
#include "CelestSkillsWidget.h"
#include "CelestToolbarWidget.h"
#include "CelestInventoryWidget.h"
#include "CelestStorageWidget.h"
#include "CelestQuantityWidget.h"
#include "CelestStorageAccess.h"
#include "CelestSkillQuestCube.h"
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

namespace CelestTargeting { void InstallEscapeInput(ACelestPlayerController* PC,TFunction<void()> Action); void RemoveEscapeInput(ACelestPlayerController* PC); }

void ACelestPlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController() || GetNetMode() == NM_DedicatedServer) return;
    TWeakObjectPtr<ACelestPlayerController> EscapeOwner(this);
    CelestTargeting::InstallEscapeInput(this,[EscapeOwner](){if(auto* PC=EscapeOwner.Get())PC->EscapeCombat();});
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
    InputComponent->BindAction(TEXT("Characterstats"), IE_Pressed, this, &ACelestPlayerController::ToggleCharacterStats);
    InputComponent->BindAction(TEXT("Skilltree"), IE_Pressed, this, &ACelestPlayerController::ToggleSkills);
    // F6 now belongs to the item row; diagnostics use Ctrl+F6.
    InputComponent->BindKey(FInputChord(EKeys::F6,false,true,false,false),IE_Pressed,this,&ACelestPlayerController::PrintCharacterData);
    InputComponent->BindKey(EKeys::LeftAlt, IE_Pressed, this, &ACelestPlayerController::ToggleMouseControl);
    InputComponent->BindKey(EKeys::RightAlt, IE_Pressed, this, &ACelestPlayerController::ToggleMouseControl);
    InputComponent->BindKey(EKeys::LeftMouseButton,IE_Pressed,this,&ACelestPlayerController::SelectTrainingTarget);
    InputComponent->BindKey(EKeys::Tab,IE_Pressed,this,&ACelestPlayerController::CycleTrainingTarget);
    InputComponent->BindKey(EKeys::B,IE_Pressed,this,&ACelestPlayerController::CycleCompanionSelection);
    InputComponent->BindKey(EKeys::Escape,IE_Pressed,this,&ACelestPlayerController::EscapeCombat);
    InputComponent->BindKey(EKeys::RightMouseButton,IE_Pressed,this,&ACelestPlayerController::StopPlayerAttack);
    InputComponent->BindKey(EKeys::T,IE_Pressed,this,&ACelestPlayerController::TrainingSingleAttack);
    InputComponent->BindKey(EKeys::G,IE_Pressed,this,&ACelestPlayerController::TrainingAreaAttack);
    const FKey SkillKeys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero};
    for(int32 I=0;I<10;++I){FInputKeyBinding Binding(FInputChord(SkillKeys[I]),IE_Pressed);Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&ACelestPlayerController::ActivateSkillSlot,I);InputComponent->KeyBindings.Add(Binding);}
    InputComponent->BindKey(FInputChord(EKeys::One,false,true,false,false),IE_Pressed,this,&ACelestPlayerController::PreviewWindGesture);
    InputComponent->BindKey(EKeys::V, IE_Pressed, this, &ACelestPlayerController::ActivateDodgeRoll);
    InputComponent->BindKey(EKeys::X, IE_Pressed, this, &ACelestPlayerController::ToggleSitting);
    InputComponent->BindKey(EKeys::I, IE_Pressed, this, &ACelestPlayerController::ToggleInventory);
    InputComponent->BindKey(EKeys::F, IE_Pressed, this, &ACelestPlayerController::InteractPickup);
    const FKey ItemKeys[]={EKeys::F1,EKeys::F2,EKeys::F3,EKeys::F4,EKeys::F5,EKeys::F6,EKeys::F7,EKeys::F8,EKeys::F9,EKeys::F10};
    for(int32 I=0;I<10;++I){FInputKeyBinding Binding(FInputChord(ItemKeys[I]),IE_Pressed);Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this,&ACelestPlayerController::ActivateItemSlot,I);InputComponent->KeyBindings.Add(Binding);}
    InputComponent->BindKey(EKeys::F12,IE_Pressed,this,&ACelestPlayerController::ServerVisitDamagePreview);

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
FVector ACelestPlayerController::MovementSkillDirection() const
{
    const float Forward = float(IsInputKeyDown(EKeys::W)) - float(IsInputKeyDown(EKeys::S));
    const float Right = float(IsInputKeyDown(EKeys::D)) - float(IsInputKeyDown(EKeys::A));
    return FRotator(0, GetControlRotation().Yaw, 0).RotateVector(FVector(Forward, Right, 0)).GetSafeNormal();
}

void ACelestPlayerController::ToggleSitting()
{
    if (!IsTrainingInputAllowed())
        return;
    if (auto* PawnCharacter = Cast<ACelestCharacter>(GetPawn()))
        PawnCharacter->ServerToggleSitting();
}

void ACelestPlayerController::ActivateDodgeRoll()
{
    if (!IsTrainingInputAllowed())
        return;
    if (auto* PawnCharacter = Cast<ACelestCharacter>(GetPawn()))
    {
        CancelAttackApproach();
        PawnCharacter->ServerCastDodgeRoll(MovementSkillDirection());
    }
}

void ACelestPlayerController::ActivateSkillSlot(int32 Index)
{
    if(!IsTrainingInputAllowed())return;
    if(auto* C=Cast<ACelestCharacter>(GetPawn()))if(auto* S=GetPlayerState<ACelestPlayerState>())
        if(S->Progress.ToolbarSkills.ContainsByPredicate([=](const auto& B){return B.Bar==1&&B.Index==Index&&B.Number==186;}))
        {C->SoulCollectorInputIndex=Index;C->ServerSetSoulCollectorHeld(1,Index,true);}
    RequestActivateSkill(1,Index);
}
void ACelestPlayerController::RequestActivateSkill(int32 Bar,int32 Index)
{
    const auto* State=GetPlayerState<ACelestPlayerState>();
    if(!State || !State->bCharacterLoaded || (GameMenu&&GameMenu->IsInViewport()) || QuantityWindow || PetNameWindow)return;
    const auto* Binding=State->Progress.ToolbarSkills.FindByPredicate([=](const auto& B){return B.Bar==Bar&&B.Index==Index;});
    if(!Binding)return;
    auto* CharacterPawn=Cast<ACelestCharacter>(GetPawn());if(!CharacterPawn)return;
    // A repeated skill key must not enqueue an approach that cancels its cast.
    // This check precedes target/range/velocity decisions, including charge motion.
    const auto* Skill=State->Skills.FindByPredicate([&](const auto& S){return S.Number==Binding->Number;});
    if(!Skill||!Skill->bLearnedLevelKnown||Skill->LearnedLevel<1)return;
    const double Now=GetWorld()->GetGameState()?GetWorld()->GetGameState()->GetServerWorldTimeSeconds():GetWorld()->GetTimeSeconds();
    const int32 RankIndex=Skill->LearnedLevel-1;
    const bool bDeactivatingToggle=Skill->MovementBuffRanks.IsValidIndex(RankIndex)
        && Skill->MovementBuffRanks[RankIndex].bToggle && State->IsToggleActive(Skill->Number);
    if(State->SkillCooldownRemaining(Skill->Number,Now)>0 && !bDeactivatingToggle)return;
    if(CharacterPawn->IsCastingSkill() && (!CharacterPawn->IsCastingLifeTransfer() || Skill->DashRanks.IsEmpty()))return;
    if(CelestDevMap::IsHostileSkill(*Skill) && CelestDevMap::IsInTown(CharacterPawn))
    {ClientInventoryNotice(TEXT("Angriffe sind in der Stadt gesperrt."));return;}
    if(!State->CanUseSkill(*Skill)){ClientInventoryNotice(TEXT("Durch Debuff gerade nicht einsetzbar."));return;}
    if(Skill->Number==250)
    {
        CancelAttackApproach();
        CharacterPawn->ServerCastLifeTransfer(Bar,Index,CompanionFocus);
        return;
    }
    if(!Skill->DashRanks.IsEmpty())
    {
        CancelAttackApproach();
        CharacterPawn->ServerCastMovementSkill(Bar, Index, MovementSkillDirection());
        return;
    }
    if(!Skill->HealingRanks.IsEmpty()||!Skill->MovementBuffRanks.IsEmpty()||!Skill->BuffUnavailableReason.IsEmpty()||!Skill->ProjectileRanks.IsValidIndex(Skill->LearnedLevel-1))
    {
        auto* Target=TrainingTarget.Get();
        CancelAttackApproach();CharacterPawn->ServerCastToolbarSkill(Bar,Index,Target);return;
    }
    const auto& Rank=Skill->ProjectileRanks[Skill->LearnedLevel-1];
    if (Rank.AreaRadiusCentimeters>0 || Skill->Number==230 || Skill->Number==8 || Skill->Number==40 ||
        Skill->Number==99 || Skill->Number==106 || Skill->Number==109 || Skill->Number==127 ||
        Skill->Number==180 || Skill->Number==219 || Skill->Number==227 || Skill->Number==258)
    {
        if (auto* Selected=TrainingTarget.Get(); Selected && State->CanAffordSkillMana(Rank.Mana,Skill->Number))
            CharacterPawn->ServerOrderCompanionAttack(Selected);
        CancelAttackApproach();
        CharacterPawn->ServerCastToolbarSkill(Bar,Index,nullptr);
        return;
    }
    if(!State->CanAffordSkillMana(Rank.Mana,Skill->Number)){ClientInventoryNotice(TEXT("Nicht genug Mana."));return;}
    if (Skill->Number == 231 && (!TrainingTarget.IsValid() || TrainingTarget->bDead))
    {
        CancelAttackApproach();
        if (CharacterPawn->HasAuthority())
            CharacterPawn->ServerCastToolbarSkill_Implementation(Bar, Index, nullptr);
        else
            CharacterPawn->ServerCastToolbarSkill(Bar, Index, nullptr);
        return;
    }
    auto* Target=ResolveTrainingTarget();if(!Target)return;
    if(ApproachTarget.Get()==Target&&ApproachBar==Bar&&ApproachIndex==Index&&!bApproachAuto)return;
    if(Rank.DanceHitCount>0&&GetPawn()->GetVelocity().SizeSquared2D()<=25){FVector Surface;if(CelestCombatRange::FacingSurface(Target,GetPawn()->GetActorLocation(),Surface)&&FVector::DistSquared(GetPawn()->GetActorLocation(),Surface)<=FMath::Square(Rank.RangeCentimeters)){CancelAttackApproach();CharacterPawn->ServerCastToolbarSkill(Bar,Index,Target);return;}}
    double Range=CelestArrow::CanUseSkill(State->Character.ClassKey,Skill->Number)?CelestCombatRange::ForClass(State->Character.ClassKey):Rank.RangeCentimeters;
    if (Rank.bPhysicalDirect && Range <= CelestMeleeAuto::Range && CelestMeleeAuto::IsClass(State->Character.ClassKey))
        Range = FMath::Min(Range, CelestCombatRange::ForAutoAttack(State->Character.ClassKey));
    if(!CelestCombatRange::VisibleWithin(GetPawn(),Target,Range)||GetPawn()->GetVelocity().SizeSquared2D()>25)
    {if(State->IsRooted()){ClientInventoryNotice(TEXT("Gefesselt: Ziel ausser Reichweite."));return;}QueueAttackApproach(Target,Range,Bar,Index,Skill->Number);return;}
    CancelAttackApproach();CharacterPawn->ServerCastToolbarSkill(Bar,Index,Target);
}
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
    if(IsLocalController())if(auto* C=Cast<ACelestCharacter>(GetPawn()))if(C->SoulCollectorInputIndex!=INDEX_NONE)
    {
        const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero};
        if(!IsTrainingInputAllowed()||!IsInputKeyDown(Keys[C->SoulCollectorInputIndex])||!TrainingTarget.IsValid()||(C->SoulMarkedTarget&&TrainingTarget.Get()!=C->SoulMarkedTarget))
        {C->ServerSetSoulCollectorHeld(1,C->SoulCollectorInputIndex,false);C->SoulCollectorInputIndex=INDEX_NONE;}
    }
    if(IsLocalController()){UpdateDeathScreen();if(IsDead()){CancelAttackApproach();if(TrainingTarget.IsValid())SetTrainingTarget(nullptr);return;}}
    if(!IsLocalController() || !GetPawn()) return;
    if(TrainingTarget.IsValid())
    {FVector Surface;if(TrainingTarget->bDead||!CelestCombatRange::FacingSurface(TrainingTarget.Get(),GetPawn()->GetActorLocation(),Surface)
        ||FVector::DistSquared(GetPawn()->GetActorLocation(),Surface)>FMath::Square(CelestTargeting::ReleaseRange))SetTrainingTarget(nullptr);}
    else if(TargetHUD&&TargetHUD->GetVisibility()!=ESlateVisibility::Collapsed)SetTrainingTarget(nullptr);
    TickAttackApproach();
    TickResourceApproach();
    auto* Arm=GetPawn()->FindComponentByClass<USpringArmComponent>(); if(!Arm) return;
    if(CameraArm.Get()!=Arm) { CameraArm=Arm; CameraMinimum=Arm->TargetArmLength; CameraDistance=CameraMinimum; }
    Arm->TargetArmLength=FMath::FInterpTo(Arm->TargetArmLength,CameraDistance,Seconds,8.f);
}
void ACelestPlayerController::Destroyed()
{ CelestTargeting::RemoveEscapeInput(this); if (ObservedState.IsValid()) ObservedState->StatsChanged.Remove(DataHandle); if (HasAuthority()) if (auto* Mode = GetWorld()->GetAuthGameMode<ACelestGameMode>()) Mode->Disconnect(this); Super::Destroyed(); }
void ACelestPlayerController::ServerSubmitAdmission_Implementation(const FString& Ticket)
{ if (auto* Mode = GetWorld()->GetAuthGameMode<ACelestGameMode>()) Mode->Admit(this, Ticket); }
void ACelestPlayerController::ServerSaveAndLeave_Implementation(bool bLogout, bool bQuit)
{ if(auto* PawnCharacter=Cast<ACelestCharacter>(GetPawn()))PawnCharacter->StopAutoAttack(); if (auto* Mode = GetWorld()->GetAuthGameMode<ACelestGameMode>()) Mode->SaveAndLeave(this, bLogout, bQuit); }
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
    if(auto* Resource=FindGatherResource())QueueResourceApproach(Resource);
    else if (auto* Item=FindNearbyPickup()) ServerPickupItem(Item);
    else if(auto* Storage=FindNearbyStorage())ServerOpenStorage(Storage);
    else if(auto* Merchant=FindNearbyMerchant())ServerOpenMerchant(Merchant);
    else if(GetPawn())
    {
        ACelestSkillQuestCube* Best=nullptr;double Distance=220.*220.;
        for(TActorIterator<ACelestSkillQuestCube> It(GetWorld());It;++It)
        {
            const double D=FVector::DistSquared(GetPawn()->GetActorLocation(),It->GetActorLocation());
            if(D>Distance)continue;
            FHitResult Hit;FCollisionQueryParams Params;Params.AddIgnoredActor(GetPawn());
            if(GetWorld()->LineTraceSingleByChannel(Hit,GetPawn()->GetActorLocation(),It->GetActorLocation(),ECC_Visibility,Params)&&Hit.GetActor()!=*It)continue;
            Best=*It;Distance=D;
        }
        if(Best)ServerUseSkillQuestCube(Best);
    }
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
    if (GameMenu->IsInViewport() && Flow->GetStep() == ECelestFrontendStep::Saving) return;
    if (CharacterWindow) CharacterWindow->RemoveFromParent();
    if (SkillsWindow) SkillsWindow->RemoveFromParent();
    CloseInventoryWindows();
    if (GameMenu->IsInViewport())
    { GameMenu->RemoveFromParent(); }
    else { GameMenu->AddToViewport(IsDead()?200:20); }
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
    if(IsDead())return;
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
    if(IsDead())return;
    auto* Flow = GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>();
    if (!bEnteredGame || !Flow || Flow->GetStep() != ECelestFrontendStep::Playing) return;
    if (!SkillsWindow) SkillsWindow = CreateWidget<UCelestSkillsWidget>(this);
    if (GameMenu) GameMenu->RemoveFromParent();
    if (CharacterWindow) CharacterWindow->RemoveFromParent();
    if (SkillsWindow->IsInViewport())
    { SkillsWindow->RemoveFromParent(); }
    else
    { CloseInventoryWindows(); SkillsWindow->AddToViewport(5); SkillsWindow->BindState(GetPlayerState<ACelestPlayerState>()); }
    ApplyGameInputMode();
}
void ACelestPlayerController::ToggleInventory()
{
    if(IsDead())return;
    auto* Flow = GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>();
    if (!bEnteredGame || !Flow || Flow->GetStep() != ECelestFrontendStep::Playing) return;
    if (!InventoryWindow) InventoryWindow = CreateWidget<UCelestInventoryWidget>(this);
    if (GameMenu) GameMenu->RemoveFromParent();
    if (InventoryWindow->IsInViewport() && !InventoryWindow->IsStandaloneCompanionFormation()) CloseInventoryWindows();
    else
    {
        InventoryWindow->SetStandaloneCompanionFormation(false);
        if (!InventoryWindow->IsInViewport()) InventoryWindow->AddToViewport(5);
    }
    ApplyGameInputMode();
}
void ACelestPlayerController::OpenCompanionFormation(int32 Slot)
{
    const auto* State=GetPlayerState<ACelestPlayerState>();
    if (IsDead() || !bEnteredGame || !State || !State->bCharacterLoaded) return;
    const auto& Companions=State->Progress.Companions;
    auto HasCompanion=[&Companions](int32 Index)
    {
        return Index>=0 && Companions.ContainsByPredicate([Index](const auto& Pet){return Pet.FormationSlot==Index;});
    };
    if (Slot==INDEX_NONE)
    {
        Slot=GetCompanionSelection();
        if (!HasCompanion(Slot))
        {
            const auto* First=Companions.FindByPredicate([](const auto& Pet){return Pet.FormationSlot>=0;});
            Slot=First ? First->FormationSlot : INDEX_NONE;
        }
    }
    else if (!HasCompanion(Slot)) return;
    const auto* Flow=GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>();
    if (!Flow || Flow->GetStep()!=ECelestFrontendStep::Playing) return;
    if (!InventoryWindow) InventoryWindow=CreateWidget<UCelestInventoryWidget>(this);
    if (Slot!=INDEX_NONE && Slot!=GetCompanionSelection()) SelectCompanionSlot(Slot);
    InventoryWindow->SetStandaloneCompanionFormation(true);
    if (!InventoryWindow->IsInViewport()) InventoryWindow->AddToViewport(5);
    ApplyGameInputMode();
}
void ACelestPlayerController::CloseCompanionFormation()
{
    if (!InventoryWindow || !InventoryWindow->IsStandaloneCompanionFormation()) return;
    InventoryWindow->RemoveFromParent();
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
    if(IsDead())
    {
        bShowMouseCursor=true;FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        if(GameMenu&&GameMenu->IsInViewport())Mode.SetWidgetToFocus(GameMenu->TakeWidget());
        else if(DeathScreen)Mode.SetWidgetToFocus(DeathScreen->TakeWidget());
        SetInputMode(Mode);return;
    }
    if (PetNameWindow && PetNameWindow->IsInViewport())
    {
        StopRunning();
        bShowMouseCursor=true;
        FInputModeUIOnly Mode;
        Mode.SetWidgetToFocus(PetNameWindow->TakeWidget());
        SetInputMode(Mode);
        return;
    }
    UUserWidget* Window = nullptr;
    if (QuantityWindow && QuantityWindow->IsInViewport()) Window = QuantityWindow;
    else if (GameMenu && GameMenu->IsInViewport()) Window = GameMenu;
    else if (StorageWindow && StorageWindow->IsInViewport()) Window = StorageWindow;
    else if (MerchantWindow && MerchantWindow->IsInViewport()) Window = MerchantWindow;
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

void ACelestPlayerController::ServerSelectForgottenSpell_Implementation(int32 Number)
{if(auto* S=GetPlayerState<ACelestPlayerState>())if(S->SelectForgottenSpellTarget(Number))if(auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>())Mode->SaveLifecycle(this);}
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
    return !IsDead() && bEnteredGame && GetPawn() && !(GameMenu && GameMenu->IsInViewport())
        && !(CharacterWindow && CharacterWindow->IsInViewport()) && !(SkillsWindow && SkillsWindow->IsInViewport())
        && !(InventoryWindow && InventoryWindow->IsInViewport()) && !(StorageWindow && StorageWindow->IsInViewport()) && !IsMerchantOpen() && !(QuantityWindow && QuantityWindow->IsInViewport()) && !PetNameWindow;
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
        GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+Direction.Vector()*(CelestTargeting::AcquireRange+FVector::Dist(Start,GetPawn()->GetActorLocation())),ECC_Visibility,Query);
    }
    auto* Selected=Cast<ACelestCreature>(Hit.GetActor());
    if(!Selected||Selected->bDead||!CelestCombatRange::VisibleWithin(GetPawn(),Selected,CelestTargeting::AcquireRange))return;
    SetTrainingTarget(Selected);
}
void ACelestPlayerController::SetTrainingTarget(ACelestCreature* Selected)
{
    if (Selected) SetCompanionFocus(INDEX_NONE);
    if(TrainingTarget.Get()!=Selected)CancelAttackApproach();
    if(TrainingTarget.IsValid()) TrainingTarget->SetSelected(false);
    if(TrainingTarget.Get()!=Selected)if(auto* PawnCharacter=Cast<ACelestCharacter>(GetPawn()))PawnCharacter->ServerUpdateAutoAttackTarget(Selected);
    TrainingTarget=Selected;
    if(auto* PawnCharacter=Cast<ACelestCharacter>(GetPawn()))PawnCharacter->ServerSetBowReady(Selected&&!Selected->bDead);
    if(Selected) Selected->SetSelected(true);
    if(TargetHUD) TargetHUD->BindTarget(Selected);
    UE_LOG(LogTemp,Display,TEXT("[CelestTarget] selected=%d"),Selected?Selected->TargetNumber:0);
}
ACelestCreature* ACelestPlayerController::GetSelectedTrainingTarget() const
{ return TrainingTarget.Get(); }
void ACelestPlayerController::CycleTrainingTarget()
{
    if(!IsTrainingInputAllowed()) return;
    TArray<ACelestCreature*> Candidates;
    GatherTrainingTargets(Candidates);
    const int32 Current=Candidates.IndexOfByKey(TrainingTarget.Get());
    const int32 Next=CelestTargeting::NextIndex(Current,Candidates.Num());
    SetTrainingTarget(Candidates.IsValidIndex(Next)?Candidates[Next]:nullptr);
}
ACelestCreature* ACelestPlayerController::ResolveTrainingTarget()
{
    if(TrainingTarget.IsValid()&&!TrainingTarget->bDead) return TrainingTarget.Get();
    TArray<ACelestCreature*> Candidates;GatherTrainingTargets(Candidates);
    if(!Candidates.IsEmpty()){SetTrainingTarget(Candidates[0]);return Candidates[0];}
    ClientInventoryNotice(TEXT("Kein sichtbares Ziel innerhalb von 15 Metern."));
    return nullptr;
}
void ACelestPlayerController::StopPlayerAttack()
{
    if (!IsTrainingInputAllowed()) return;
    CancelAttackApproach();
    if (auto* CharacterPawn=Cast<ACelestCharacter>(GetPawn()))
    {
        if (CharacterPawn->HasAuthority()) CharacterPawn->StopAutoAttack();
        else CharacterPawn->ServerCancelCombatAction();
    }
}
void ACelestPlayerController::TrainingSingleAttack()
{
    if(!IsTrainingInputAllowed()) return;
    if(auto* Target=ResolveTrainingTarget())
    {
        const auto* State=GetPlayerState<ACelestPlayerState>();
        if(State && (CelestMagic::IsMagicAutoAttackClass(State->Character.ClassKey)||CelestArrow::IsAutoAttackClass(State->Character.ClassKey)||CelestMeleeAuto::IsClass(State->Character.ClassKey)))
        { if(auto* Caster=Cast<ACelestCharacter>(GetPawn())) Caster->CastUnarmedMagic(Target); }
        else ServerTrainingAttack(Target,false);
    }
}
void ACelestPlayerController::TrainingAreaAttack()
{ if(IsTrainingInputAllowed()) if(auto* Target=ResolveTrainingTarget()) ServerTrainingAttack(Target,true); }
void ACelestPlayerController::ServerTrainingAttack_Implementation(ACelestCreature* Target,bool bArea)
{
    // Development fixtures only; never accept client-provided damage, range or position.
    if(!FParse::Param(FCommandLine::Get(),TEXT("CelestInventoryTestPickups")) || !IsValid(Target) || Target->bDead || !GetPawn())
    { UE_LOG(LogTemp,Warning,TEXT("[CelestTrainingAttack] rejected: missing test mode, target or pawn")); return; }
    auto* State=GetPlayerState<ACelestPlayerState>();
    if(!State || !State->bCharacterLoaded || State->Health.Current<=0 || State->IsStunned() || GetWorld()->GetTimeSeconds()<NextTrainingAttackTime)
    { UE_LOG(LogTemp,Warning,TEXT("[CelestTrainingAttack] rejected: character unavailable or cooldown")); return; }
    if(FVector::DistSquared(GetPawn()->GetActorLocation(),Target->GetActorLocation())>FMath::Square(1200.))
    { UE_LOG(LogTemp,Warning,TEXT("[CelestTrainingAttack] rejected: out of range")); return; }
    auto ClearLine=[this](const FVector& Start,ACelestCreature* End,AActor* Ignore)
    {
        FHitResult Hit; FCollisionQueryParams Query; Query.AddIgnoredActor(GetPawn()); if(Ignore) Query.AddIgnoredActor(Ignore);
        const bool Clear=!GetWorld()->LineTraceSingleByChannel(Hit,Start,End->GetActorLocation(),ECC_Visibility,Query) || Hit.GetActor()==End;
        if(!Clear) UE_LOG(LogTemp,Warning,TEXT("[CelestTrainingAttack] blocked by %s from %s to %s"),*GetNameSafe(Hit.GetActor()),*Start.ToString(),*End->GetActorLocation().ToString());
        return Clear;
    };
    if(!ClearLine(GetPawn()->GetActorLocation(),Target,nullptr)) return;
    const double Damage=State->Stats.Get(TEXT("physicalAttack"));
    if(!FMath::IsFinite(Damage)||Damage<=0){ClientInventoryNotice(TEXT("Kein physischer Angriff verfügbar."));return;}
    NextTrainingAttackTime=GetWorld()->GetTimeSeconds()+1./FMath::Max(.1,State->Stats.Get(TEXT("attackSpeed")));
    int32 Count=0;
    for(auto* Candidate:CelestSpatialTargets::Gather(GetWorld(),Target->GetActorLocation(),350.))
    {
        if(Candidate!=Target && (!bArea || FVector::DistSquared(Target->GetActorLocation(),Candidate->GetActorLocation())>FMath::Square(350.)
            || !ClearLine(Target->GetActorLocation(),Candidate,Target))) continue;
        if(Candidate->bDead)continue;
        (Candidate)->TakeDamage(static_cast<float>(Damage),FDamageEvent(),this,GetPawn()); ++Count;
    }
    UE_LOG(LogTemp,Display,TEXT("[CelestTrainingAttack] mode=%s targets=%d physicalAttack=%.4f"),bArea?TEXT("area"):TEXT("single"),Count,Damage);
}
