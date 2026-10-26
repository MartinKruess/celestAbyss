#include "CelestFrontendFlowSubsystem.h"
#include "CelestFrontendApiSubsystem.h"
#include "CelestFrontendApiSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "CelestPlayerController.h"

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
}
void UCelestFrontendFlowSubsystem::Deinitialize()
{
    if (Api()) Api()->SessionChanged.Remove(SessionHandle);
    if (GEngine) GEngine->OnNetworkFailure().Remove(NetworkHandle);
    if (GEngine) GEngine->OnTravelFailure().Remove(TravelHandle);
    Super::Deinitialize();
}
void UCelestFrontendFlowSubsystem::HandleSession(bool bAuthenticated)
{
    if (bReturning) return;
    if (bAuthenticated && Step == ECelestFrontendStep::Login) RefreshCharacters();
    else if (!bAuthenticated) { Characters.Reset(); Classes.Reset(); SelectedId.Reset(); Step = ECelestFrontendStep::Login; bBusy = false; Changed.Broadcast(); }
}
void UCelestFrontendFlowSubsystem::Report(const FString& Message) { Status = Message; Changed.Broadcast(); }
void UCelestFrontendFlowSubsystem::Run(ECelestFrontendOperation Op, const FCelestFrontendInput& Input)
{
    if (!Api() || bBusy || Step == ECelestFrontendStep::Connecting || Step == ECelestFrontendStep::Playing || Step == ECelestFrontendStep::Saving) return;
    bBusy = true; Status = TEXT("Anfrage laeuft ..."); Changed.Broadcast();
    if (Api()->IsAuthenticated()) { Send(Op, Input); return; }
    if (!Api()->CanRefreshSession()) { bBusy = false; Step = ECelestFrontendStep::Login; Report(TEXT("Bitte erneut anmelden.")); return; }
    TWeakObjectPtr<UCelestFrontendFlowSubsystem> Weak(this);
    Api()->Execute(ECelestFrontendOperation::RefreshSession, {}, [Weak, Op, Input](const FCelestFrontendResult&, const FCelestFrontendError& Error)
    {
        if (!Weak.IsValid()) return;
        if (Error.Code.IsEmpty()) Weak->Send(Op, Input);
        else { Weak->bBusy = false; Weak->Report(Error.Message.ToString()); }
    });
}
void UCelestFrontendFlowSubsystem::Send(ECelestFrontendOperation Op, FCelestFrontendInput Input)
{
    TWeakObjectPtr<UCelestFrontendFlowSubsystem> Weak(this);
    Api()->Execute(Op, Input, [Weak, Op](const FCelestFrontendResult& Result, const FCelestFrontendError& Error)
    {
        if (!Weak.IsValid()) return;
        auto* Flow = Weak.Get(); Flow->bBusy = false;
        if (!Error.Code.IsEmpty())
        {
            if (!Flow->Api()->IsAuthenticated() && !Flow->Api()->CanRefreshSession()) Flow->Step = ECelestFrontendStep::Login;
            Flow->Report(Error.Message.ToString()); return;
        }
        if (Op == ECelestFrontendOperation::RequestPlayTicket)
        {
            auto* PC = Flow->GetGameInstance()->GetFirstLocalPlayerController();
            if (!PC) { Flow->Report(TEXT("Kein lokaler Spieler vorhanden.")); return; }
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
        Flow->Status = TEXT("Charakter auswählen oder erstellen."); Flow->Changed.Broadcast();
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
void UCelestFrontendFlowSubsystem::EnteredGame() { bReturning = false; bBusy = false; Step = ECelestFrontendStep::Playing; Status.Reset(); Changed.Broadcast(); }
void UCelestFrontendFlowSubsystem::Saving() { Step = ECelestFrontendStep::Saving; Report(TEXT("Charakter wird gespeichert ...")); }
void UCelestFrontendFlowSubsystem::OpenFrontend()
{
    bReturning = true; bBusy = false;
    Step = Api() && Api()->CanResumeSession() ? ECelestFrontendStep::Characters : ECelestFrontendStep::Login;
    UGameplayStatics::OpenLevel(GetGameInstance(), FName(*GetDefault<UCelestFrontendApiSettings>()->FrontendMap), true);
    bReturning = false;
}
void UCelestFrontendFlowSubsystem::Returning(bool bLogout, const FString& Message)
{
    PendingTicket.Reset(); Status = Message; bReturning = true;
    if (!bLogout || !Api()) { OpenFrontend(); return; }
    // Logout is sent only after the Dedicated Server acknowledged the final save.
    auto Finish = [Weak = TWeakObjectPtr<UCelestFrontendFlowSubsystem>(this)](const FCelestFrontendResult&, const FCelestFrontendError& Error)
    { if (Weak.IsValid()) { if (!Error.Code.IsEmpty()) Weak->Status = Error.Message.ToString(); Weak->OpenFrontend(); } };
    if (!Api()->IsAuthenticated() && Api()->CanRefreshSession())
    {
        TWeakObjectPtr<UCelestFrontendFlowSubsystem> Weak(this);
        Api()->Execute(ECelestFrontendOperation::RefreshSession, {}, [Weak, Finish = MoveTemp(Finish)](const FCelestFrontendResult&, const FCelestFrontendError&) mutable
        { if (Weak.IsValid()) Weak->Api()->Execute(ECelestFrontendOperation::Logout, {}, MoveTemp(Finish)); });
    }
    else Api()->Execute(ECelestFrontendOperation::Logout, {}, MoveTemp(Finish));
}
void UCelestFrontendFlowSubsystem::HandleNetworkFailure(UWorld* World, UNetDriver*, ENetworkFailure::Type, const FString&)
{
    if (!bReturning && World && World->GetGameInstance() == GetGameInstance() && (Step == ECelestFrontendStep::Connecting || Step == ECelestFrontendStep::Playing || Step == ECelestFrontendStep::Saving))
        Returning(false, TEXT("Verbindung zum Dedicated Server unterbrochen. Der letzte bestaetigte Speicherstand bleibt erhalten."));
}
void UCelestFrontendFlowSubsystem::HandleTravelFailure(UWorld* World, ETravelFailure::Type, const FString&)
{
    if (!bReturning && World && World->GetGameInstance() == GetGameInstance() && Step == ECelestFrontendStep::Connecting)
        Returning(false, TEXT("Der Wechsel zum Dedicated Server ist fehlgeschlagen. Bitte erneut versuchen."));
}
