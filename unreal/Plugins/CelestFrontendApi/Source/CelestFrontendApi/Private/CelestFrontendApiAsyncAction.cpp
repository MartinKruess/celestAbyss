#include "CelestFrontendApiAsyncAction.h"
#include "CelestFrontendApiSubsystem.h"
#include "CelestFrontendProtocol.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

UCelestFrontendApiAsyncAction* UCelestFrontendApiAsyncAction::Make(UObject* WorldContextObject, ECelestFrontendOperation InOperation)
{
    UCelestFrontendApiAsyncAction* Action = NewObject<UCelestFrontendApiAsyncAction>();
    Action->Operation = InOperation;
    if (UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr)
    {
        Action->GameInstance = World->GetGameInstance();
        if (Action->GameInstance.IsValid()) Action->RegisterWithGameInstance(Action->GameInstance.Get());
    }
    return Action;
}

UCelestFrontendApiAsyncAction* UCelestFrontendApiAsyncAction::Login(UObject* WorldContextObject, const FString& Username, const FString& Password)
{
    UCelestFrontendApiAsyncAction* Action = Make(WorldContextObject, ECelestFrontendOperation::Login);
    Action->PendingInput.Username = Username;
    Action->PendingInput.Password = Password;
    return Action;
}

UCelestFrontendApiAsyncAction* UCelestFrontendApiAsyncAction::RefreshSession(UObject* WorldContextObject)
{
    return Make(WorldContextObject, ECelestFrontendOperation::RefreshSession);
}

UCelestFrontendApiAsyncAction* UCelestFrontendApiAsyncAction::Logout(UObject* WorldContextObject)
{
    return Make(WorldContextObject, ECelestFrontendOperation::Logout);
}

void UCelestFrontendApiAsyncAction::Activate()
{
    if (bActivated) return;
    bActivated = true;
    UCelestFrontendApiSubsystem* Api = GameInstance.IsValid() ? GameInstance->GetSubsystem<UCelestFrontendApiSubsystem>() : nullptr;
    if (!Api)
    {
        PendingInput.Username.Reset();
        PendingInput.Password.Reset();
        FCelestFrontendResult Result;
        Result.Operation = Operation;
        Finish(Result, CelestFrontendProtocol::Error(TEXT("NO_GAME_INSTANCE")));
        return;
    }
    const TWeakObjectPtr<UCelestFrontendApiAsyncAction> WeakThis(this);
    Api->Execute(Operation, PendingInput,
        [WeakThis](const FCelestFrontendResult& Result, const FCelestFrontendError& Error)
        {
            if (WeakThis.IsValid()) WeakThis->Finish(Result, Error);
        });
    PendingInput = FCelestFrontendInput();
}

void UCelestFrontendApiAsyncAction::Finish(const FCelestFrontendResult& Result, const FCelestFrontendError& Error)
{
    if (bFinished) return;
    bFinished = true;
    if (Error.Code.IsEmpty()) OnSuccess.Broadcast(Result);
    else OnFailure.Broadcast(Error);
    SetReadyToDestroy();
}

UCelestFrontendApiAsyncAction* UCelestFrontendApiAsyncAction::ListCharacters(UObject* WorldContextObject)
{
    return Make(WorldContextObject, ECelestFrontendOperation::ListCharacters);
}
UCelestFrontendApiAsyncAction* UCelestFrontendApiAsyncAction::GetCharacter(UObject* WorldContextObject, const FString& CharacterId)
{
    auto* Action = Make(WorldContextObject, ECelestFrontendOperation::GetCharacter);
    Action->PendingInput.CharacterId = CharacterId;
    return Action;
}
UCelestFrontendApiAsyncAction* UCelestFrontendApiAsyncAction::CreateCharacter(UObject* WorldContextObject, const FString& CharacterName, const FString& ClassKey)
{
    auto* Action = Make(WorldContextObject, ECelestFrontendOperation::CreateCharacter);
    Action->PendingInput.CharacterName = CharacterName;
    Action->PendingInput.ClassKey = ClassKey;
    return Action;
}
UCelestFrontendApiAsyncAction* UCelestFrontendApiAsyncAction::DeleteCharacter(UObject* WorldContextObject, const FString& CharacterId)
{
    auto* Action = Make(WorldContextObject, ECelestFrontendOperation::DeleteCharacter);
    Action->PendingInput.CharacterId = CharacterId;
    return Action;
}
