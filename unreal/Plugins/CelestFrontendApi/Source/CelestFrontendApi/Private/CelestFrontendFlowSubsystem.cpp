#include "CelestFrontendFlowSubsystem.h"
#include "CelestFrontendApiSubsystem.h"
#include "CelestFrontendApiSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/PlayerController.h"
#include "CelestPlayerController.h"
#include "Engine/GameViewportClient.h"
#include "UObject/UObjectGlobals.h"
#include "MoviePlayer.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Images/SThrobber.h"
#include "Styling/CoreStyle.h"
#include "HAL/PlatformTime.h"

UCelestFrontendFlowSubsystem* UCelestFrontendFlowSubsystem::GetFrontendFlow(UObject* WorldContextObject)
{
    auto* Instance = UGameplayStatics::GetGameInstance(WorldContextObject);
    return Instance ? Instance->GetSubsystem<UCelestFrontendFlowSubsystem>() : nullptr;
}

bool UCelestFrontendFlowSubsystem::ShouldCreateSubsystem(UObject* Outer) const { return !IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer); }
UCelestFrontendApiSubsystem* UCelestFrontendFlowSubsystem::Api() const { return GetGameInstance()->GetSubsystem<UCelestFrontendApiSubsystem>(); }
void UCelestFrontendFlowSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection); Collection.InitializeDependency<UCelestFrontendApiSubsystem>();
    if (Api()) SessionHandle = Api()->SessionChanged.AddUObject(this, &UCelestFrontendFlowSubsystem::HandleSession);
    if (GEngine) NetworkHandle = GEngine->OnNetworkFailure().AddUObject(this, &UCelestFrontendFlowSubsystem::HandleNetworkFailure);
    if (GEngine) TravelHandle = GEngine->OnTravelFailure().AddUObject(this, &UCelestFrontendFlowSubsystem::HandleTravelFailure);
    LoadingHandle=Changed.AddUObject(this,&UCelestFrontendFlowSubsystem::RefreshLoadingScreen);
    PreLoadHandle=FCoreUObjectDelegates::PreLoadMap.AddUObject(this,&UCelestFrontendFlowSubsystem::BeforeMapLoad);
    PostLoadHandle=FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this,&UCelestFrontendFlowSubsystem::AfterMapLoad);
    CompletionTicker=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,[this](float)
    {
        if (PendingCompletion && FPlatformTime::Seconds()-LoadingStartedAt>=.5)
        { auto Complete=MoveTemp(PendingCompletion); PendingCompletion={}; Complete(); }
        return true;
    }),.05f);
}
void UCelestFrontendFlowSubsystem::Deinitialize()
{
    FTSTicker::GetCoreTicker().RemoveTicker(CompletionTicker); PendingCompletion={};
    Changed.Remove(LoadingHandle); FCoreUObjectDelegates::PreLoadMap.Remove(PreLoadHandle); FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostLoadHandle);
    RemoveLoadingScreen();
    if (Api()) Api()->SessionChanged.Remove(SessionHandle);
    if (GEngine) GEngine->OnNetworkFailure().Remove(NetworkHandle);
    if (GEngine) GEngine->OnTravelFailure().Remove(TravelHandle);
    Super::Deinitialize();
}
void UCelestFrontendFlowSubsystem::HandleSession(bool bAuthenticated)
{
    if (bReturning) return;
    if (bAuthenticated && Step == ECelestFrontendStep::Login) RefreshCharacters();
    else if (!bAuthenticated && Step != ECelestFrontendStep::Login)
    { Characters.Reset(); Classes.Reset(); SelectedId.Reset(); Step = ECelestFrontendStep::Login; bBusy = false; Changed.Broadcast(); }
}
void UCelestFrontendFlowSubsystem::Report(const FString& Message) { Status = Message; Changed.Broadcast(); }
void UCelestFrontendFlowSubsystem::AfterMinimumDisplay(TFunction<void()> Completion)
{
    if (FPlatformTime::Seconds()-LoadingStartedAt>=.5) Completion();
    else PendingCompletion=MoveTemp(Completion);
}
TSharedRef<SWidget> UCelestFrontendFlowSubsystem::MakeLoadingScreen(bool bBlocking)
{
    TWeakObjectPtr<UCelestFrontendFlowSubsystem> Weak(this);
    return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(bBlocking?FLinearColor(.005f,.012f,.025f,1):FLinearColor::Transparent)
        .Visibility(bBlocking?EVisibility::Visible:EVisibility::HitTestInvisible)
        .HAlign(HAlign_Center).VAlign(bBlocking?VAlign_Center:VAlign_Top).Padding(FMargin(24))
        [SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(10)
            [SNew(SThrobber).Visibility(bBlocking?EVisibility::Visible:EVisibility::Collapsed)]
            +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(10)
            [SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",22)).ColorAndOpacity(FLinearColor::White)
                .Text_Lambda([Weak,bBlocking](){ return FText::FromString(Weak.IsValid() && bBlocking
                    ? (Weak->Step==ECelestFrontendStep::Saving?TEXT("Charakter wird gespeichert …"):TEXT("Charakter wird geladen …")):TEXT("")); })]
            +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(10)
            [SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",18)).ColorAndOpacity(FLinearColor(1,.75f,.25f))
                .Text_Lambda([Weak](){return FText::FromString(Weak.IsValid()?Weak->StorageWarning:TEXT(""));})]];
}
void UCelestFrontendFlowSubsystem::RemoveLoadingScreen()
{
    if (LoadingScreen && LoadingViewport.IsValid()) LoadingViewport->RemoveViewportWidgetContent(LoadingScreen.ToSharedRef());
    LoadingScreen.Reset(); LoadingViewport.Reset();
}
void UCelestFrontendFlowSubsystem::RefreshLoadingScreen()
{
    auto* Viewport=GetGameInstance()->GetGameViewportClient(); const bool Blocking=IsLoading();
    if (!Viewport || (!Blocking && StorageWarning.IsEmpty())) { RemoveLoadingScreen(); return; }
    if (LoadingScreen && LoadingViewport.Get()==Viewport && bScreenBlocking==Blocking) return;
    RemoveLoadingScreen(); bScreenBlocking=Blocking; LoadingViewport=Viewport;
    LoadingScreen=MakeLoadingScreen(Blocking); Viewport->AddViewportWidgetContent(LoadingScreen.ToSharedRef(),10000);
}
void UCelestFrontendFlowSubsystem::BeforeMapLoad(const FString&)
{
    if (!IsLoading() || !GetMoviePlayer()) return;
    FLoadingScreenAttributes Screen; Screen.bAutoCompleteWhenLoadingCompletes=true;
    // Immutable text on the loading thread; no UObject reads while the world loads.
    Screen.WidgetLoadingScreen=SNew(SBorder).HAlign(HAlign_Center).VAlign(VAlign_Center)
        [SNew(STextBlock).Text(FText::FromString(TEXT("Spielwelt wird geladen …"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",24))];
    GetMoviePlayer()->SetupLoadingScreen(Screen);
}
void UCelestFrontendFlowSubsystem::AfterMapLoad(UWorld* World)
{ if (World && World->GetGameInstance()==GetGameInstance()) { bLoadingFrontend=false; RemoveLoadingScreen(); RefreshLoadingScreen(); } }
void UCelestFrontendFlowSubsystem::SetStorageCountdown(int32 Seconds,bool bRecoveryUsed)
{
    const int32 Minutes=FMath::Max(0,Seconds)/60, Rest=FMath::Max(0,Seconds)%60;
    StorageWarning=bRecoveryUsed
        ? FString::Printf(TEXT("Speicherstörung: Server wird in %d:%02d geschlossen. Letzter gespeicherter Stand bleibt erhalten."),Minutes,Rest)
        : FString::Printf(TEXT("Speicherstörung: Serverneustart in %d:%02d. Ein Zurücksetzen auf den letzten gespeicherten Stand ist möglich."),Minutes,Rest);
    Changed.Broadcast();
}
void UCelestFrontendFlowSubsystem::Run(ECelestFrontendOperation Op, const FCelestFrontendInput& Input)
{
    if (!Api() || bBusy || Step == ECelestFrontendStep::Connecting || Step == ECelestFrontendStep::Playing || Step == ECelestFrontendStep::Saving) return;
    bBusy = true; Status = TEXT("Anfrage laeuft ...");
    if (Op == ECelestFrontendOperation::ListCharacters && Api()->CanResumeSession())
        Step = ECelestFrontendStep::Characters;
    if (Op==ECelestFrontendOperation::RequestPlayTicket) { bLoadingAdmission=true; LoadingStartedAt=FPlatformTime::Seconds(); StorageWarning.Reset(); }
    Changed.Broadcast();
    if (Api()->IsAuthenticated() || (Op == ECelestFrontendOperation::Logout && !Api()->CanRefreshSession()))
    { Send(Op, Input); return; }
    if (!Api()->CanRefreshSession()) { bLoadingAdmission=false; bBusy = false; Step = ECelestFrontendStep::Login; Report(TEXT("Bitte erneut anmelden.")); return; }
    TWeakObjectPtr<UCelestFrontendFlowSubsystem> Weak(this);
    Api()->Execute(ECelestFrontendOperation::RefreshSession, {}, [Weak, Op, Input](const FCelestFrontendResult&, const FCelestFrontendError& Error)
    {
        if (!Weak.IsValid()) return;
        if (Error.Code.IsEmpty() || Op == ECelestFrontendOperation::Logout) Weak->Send(Op, Input);
        else
        {
            Weak->bLoadingAdmission=false; Weak->bBusy = false;
            if (!Weak->Api()->CanResumeSession()) Weak->Step = ECelestFrontendStep::Login;
            Weak->Report(Error.Message.ToString());
        }
    });
}
void UCelestFrontendFlowSubsystem::Send(ECelestFrontendOperation Op, FCelestFrontendInput Input)
{
    TWeakObjectPtr<UCelestFrontendFlowSubsystem> Weak(this);
    Api()->Execute(Op, Input, [Weak, Op](const FCelestFrontendResult& Result, const FCelestFrontendError& Error)
    {
        if (!Weak.IsValid()) return;
        auto* Flow = Weak.Get(); Flow->bBusy = false;
        if (Op == ECelestFrontendOperation::Logout)
        {
            Flow->Characters.Reset(); Flow->Classes.Reset(); Flow->SelectedId.Reset();
            Flow->Step = ECelestFrontendStep::Login;
            Flow->Report(Error.Code.IsEmpty() ? FString() : Error.Message.ToString());
            return;
        }
        if (!Error.Code.IsEmpty())
        {
            Flow->bLoadingAdmission=false;
            if (!Flow->Api()->IsAuthenticated() && !Flow->Api()->CanRefreshSession()) Flow->Step = ECelestFrontendStep::Login;
            Flow->Report(Error.Message.ToString()); return;
        }
        if (Op == ECelestFrontendOperation::RequestPlayTicket)
        {
            auto* PC = Flow->GetGameInstance()->GetFirstLocalPlayerController();
            if (!PC) { Flow->bLoadingAdmission=false; Flow->Report(TEXT("Kein lokaler Spieler vorhanden.")); return; }
            Flow->PendingTicket = Result.PlayTicket; Flow->Step = ECelestFrontendStep::Connecting;
            Flow->Status = TEXT("Verbinde mit Dedicated Server ..."); Flow->Changed.Broadcast();
            // No token or ticket in travel URLs or engine logs. Ticket is sent by the controller RPC.
            PC->ClientTravel(Result.ServerAddress, TRAVEL_Absolute); return;
        }
        Flow->Step = ECelestFrontendStep::Characters;
        Flow->Characters = Result.Characters;
        if (Op == ECelestFrontendOperation::ListCharacters) Flow->Classes = Result.AvailableClasses;
        if (Op == ECelestFrontendOperation::CreateCharacter) Flow->SelectedId = Result.CharacterId;
        if (!Flow->Characters.ContainsByPredicate([Flow](const auto& Character) { return Character.CharacterId == Flow->SelectedId; }))
            Flow->SelectedId = Flow->Characters.IsEmpty() ? TEXT("") : Flow->Characters[0].CharacterId;
        Flow->Status.Reset(); Flow->Changed.Broadcast();
        if (Op == ECelestFrontendOperation::CreateCharacter) Flow->CharacterCreated.Broadcast(Result.CharacterId);
    });
}
void UCelestFrontendFlowSubsystem::RefreshCharacters() { Run(ECelestFrontendOperation::ListCharacters, {}); }
void UCelestFrontendFlowSubsystem::CreateCharacter(const FString& Name, const FString& ClassKey)
{ FCelestFrontendInput Input; Input.CharacterName = Name; Input.ClassKey = ClassKey; Run(ECelestFrontendOperation::CreateCharacter, Input); }
void UCelestFrontendFlowSubsystem::SelectCharacter(const FString& Id)
{ if (!bBusy && Characters.ContainsByPredicate([&Id](const auto& C) { return C.CharacterId == Id; })) { SelectedId = Id; Changed.Broadcast(); } }
void UCelestFrontendFlowSubsystem::ConfirmDeleteSelected()
{ if (SelectedId.IsEmpty()) return; FCelestFrontendInput Input; Input.CharacterId = SelectedId; Run(ECelestFrontendOperation::DeleteCharacter, Input); }
void UCelestFrontendFlowSubsystem::EnterSelectedCharacter()
{ if (SelectedId.IsEmpty()) return; FCelestFrontendInput Input; Input.CharacterId = SelectedId; Run(ECelestFrontendOperation::RequestPlayTicket, Input); }
void UCelestFrontendFlowSubsystem::Logout()
{
    if (Step == ECelestFrontendStep::Playing)
    { if (auto* PC = Cast<ACelestPlayerController>(GetGameInstance()->GetFirstLocalPlayerController())) PC->SaveAndLeave(true); }
    else Run(ECelestFrontendOperation::Logout, {});
}
FString UCelestFrontendFlowSubsystem::ConsumeTicket() { FString Ticket = MoveTemp(PendingTicket); PendingTicket.Reset(); return Ticket; }
void UCelestFrontendFlowSubsystem::EnteredGame()
{
    AfterMinimumDisplay([this]()
    {
        bReturning=false; bBusy=false; bLoadingAdmission=false; Step=ECelestFrontendStep::Playing; Status.Reset(); Changed.Broadcast();
        if (auto* PC=Cast<ACelestPlayerController>(GetGameInstance()->GetFirstLocalPlayerController())) PC->FinishLoadingGame();
    });
}
void UCelestFrontendFlowSubsystem::Saving()
{
    PendingCompletion={}; if (Step!=ECelestFrontendStep::Saving) LoadingStartedAt=FPlatformTime::Seconds();
    bLoadingAdmission=false; bBusy=true; Step=ECelestFrontendStep::Saving; Report(TEXT("Charakter wird gespeichert …"));
}
void UCelestFrontendFlowSubsystem::DeparturePending(bool bLogout,bool bQuit)
{ bPendingLogout=bLogout; bPendingQuit=bQuit; Saving(); }
void UCelestFrontendFlowSubsystem::ServerEnded(bool bLogout,bool bQuit,const FString& Message)
{
    const bool WaitForMinimum=Step==ECelestFrontendStep::Saving && Message.IsEmpty();
    PendingCompletion={}; bReturning=true; bBusy=false; PendingTicket.Reset(); Status=Message;
    if (bLogout || bQuit)
    {
        if (Api()) Api()->InvalidateSession();
        Characters.Reset(); Classes.Reset(); SelectedId.Reset();
    }
    auto Complete=[this,bQuit]()
    {
        bLoadingAdmission=false; StorageWarning.Reset(); bPendingLogout=false; bPendingQuit=false;
        if (bQuit)
        {
            Step=ECelestFrontendStep::Login; RemoveLoadingScreen();
            UKismetSystemLibrary::QuitGame(GetGameInstance(),GetGameInstance()->GetFirstLocalPlayerController(),EQuitPreference::Quit,false);
        }
        else OpenFrontend();
    };
    if (WaitForMinimum) AfterMinimumDisplay(MoveTemp(Complete)); else Complete();
}
void UCelestFrontendFlowSubsystem::OpenFrontend()
{
    bReturning = true; bBusy = false; bLoadingFrontend=true;
    Step = Api() && Api()->CanResumeSession() ? ECelestFrontendStep::Characters : ECelestFrontendStep::Login;
    Changed.Broadcast();
    UGameplayStatics::OpenLevel(GetGameInstance(), FName(*GetDefault<UCelestFrontendApiSettings>()->FrontendMap), true);
    bReturning = false;
}
void UCelestFrontendFlowSubsystem::Returning(bool bLogout, const FString& Message)
{ ServerEnded(bLogout,false,Message); }
void UCelestFrontendFlowSubsystem::HandleNetworkFailure(UWorld* World, UNetDriver*, ENetworkFailure::Type, const FString&)
{
    if (!bReturning && World && World->GetGameInstance() == GetGameInstance() && (Step == ECelestFrontendStep::Connecting || Step == ECelestFrontendStep::Playing || Step == ECelestFrontendStep::Saving))
        ServerEnded(bPendingLogout,bPendingQuit, TEXT("Verbindung zum Dedicated Server unterbrochen. Der letzte bestätigte Speicherstand bleibt erhalten."));
}
void UCelestFrontendFlowSubsystem::HandleTravelFailure(UWorld* World, ETravelFailure::Type, const FString&)
{
    if (!bReturning && World && World->GetGameInstance() == GetGameInstance() && Step == ECelestFrontendStep::Connecting)
        Returning(false, TEXT("Der Wechsel zum Dedicated Server ist fehlgeschlagen. Bitte erneut versuchen."));
}
