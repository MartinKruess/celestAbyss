#include "CelestInteraction.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestGameMode.h"
#include "CelestStorageAccess.h"
#include "CelestStorageWidget.h"
#include "CelestInventoryWidget.h"
#include "CelestQuantityWidget.h"
#include "EngineUtils.h"
void ACelestPlayerController::ServerUseItem_Implementation(const FString& Id,int32 Revision)
{if(Id.Len()==32)if(auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>())Mode->UseItem(this,Id,Revision);}
void ACelestPlayerController::ServerOpenStorage_Implementation(ACelestStorageAccess* Access)
{if(auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>())Mode->OpenStorage(this,Access);}
void ACelestPlayerController::ServerTransferItem_Implementation(const FString& Id,bool Deposit,int32 Amount,int32 Revision)
{if(Id.Len()==32)if(auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>())Mode->TransferItem(this,Id,Deposit,Amount,Revision);}
void ACelestPlayerController::ServerTransferGold_Implementation(bool Deposit,int64 Gold,int32 Silver,int32 Revision)
{if(auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>())Mode->TransferGold(this,Deposit,Gold,Revision,Silver);}
void ACelestPlayerController::ServerMoveItem_Implementation(const FString& Id,int32 Slot,int32 Revision,bool Storage)
{if(Id.Len()==32)if(auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>())Mode->MoveInventoryItem(this,Id,Slot,Revision,Storage);}
void ACelestPlayerController::RequestUseItem(const FString& Id)
{const auto* PS=GetPlayerState<ACelestPlayerState>();if(bEnteredGame&&PS&&PS->bCharacterLoaded)ServerUseItem(Id,PS->Progress.Inventory.Revision);}
void ACelestPlayerController::ActivateItemSlot(int32 Index)
{
    if(!IsTrainingInputAllowed())return;
    const auto* PS=GetPlayerState<ACelestPlayerState>();
    if(PS&&PS->Progress.ToolbarSkills.ContainsByPredicate([=](const auto& B){return B.Bar==0&&B.Index==Index;})){RequestActivateSkill(0,Index);return;}
    if(PS&&PS->Progress.Inventory.Toolbar.IsValidIndex(Index)&&!PS->Progress.Inventory.Toolbar[Index].IsEmpty())RequestUseItem(PS->Progress.Inventory.Toolbar[Index]);
}
bool ACelestPlayerController::IsStorageOpen() const
{return StorageWindow&&StorageWindow->IsInViewport();}
void ACelestPlayerController::RequestItemTransfer(const FString& Id,bool Deposit,bool bChooseAmount)
{
    const auto* PS=GetPlayerState<ACelestPlayerState>();if(!bEnteredGame||!PS)return;
    const auto& From=Deposit?PS->Progress.Inventory.Entries:PS->Progress.Inventory.StorageEntries;
    if(const auto* E=From.FindByPredicate([&](const auto& V){return V.InstanceId==Id;}))
    {
        if(!bChooseAmount||E->Amount==1){ServerTransferItem(Id,Deposit,E->Amount,PS->Progress.Inventory.Revision);return;}
        CloseQuantity();QuantityWindow=CreateWidget<UCelestQuantityWidget>(this);
        const auto* D=PS->Progress.Inventory.Definition(E->DefinitionId);
        QuantityWindow->Configure(Id,Deposit?ECelestQuantityAction::Deposit:ECelestQuantityAction::Withdraw,E->Amount,PS->Progress.Inventory.Revision,-1,D?D->Name:E->DefinitionId);
        QuantityWindow->AddToViewport(50);ApplyGameInputMode();QuantityWindow->FocusAmount();
    }
}
void ACelestPlayerController::RequestGoldTransferAmount(bool bDeposit)
{
    const auto* PS=GetPlayerState<ACelestPlayerState>();
    if (!bEnteredGame || !IsStorageOpen() || !PS || !PS->bCharacterLoaded) return;

    const auto& Bag=PS->Progress.Inventory;
    const int64 Gold=bDeposit ? Bag.Gold : Bag.StorageGold;
    const int32 Silver=bDeposit ? Bag.BronzeRemainder/FCelestInventoryState::BronzePerSilver : Bag.StorageSilver;
    CloseQuantity();
    QuantityWindow=CreateWidget<UCelestQuantityWidget>(this);
    QuantityWindow->ConfigureMoney(bDeposit,Gold,Silver,Bag.Revision);
    QuantityWindow->AddToViewport(50);
    ApplyGameInputMode();
    QuantityWindow->FocusAmount();
}
void ACelestPlayerController::RequestMoveItem(const FString& Id,int32 Slot,bool Storage)
{const auto* PS=GetPlayerState<ACelestPlayerState>();if(bEnteredGame&&PS)ServerMoveItem(Id,Slot,PS->Progress.Inventory.Revision,Storage);}
ACelestStorageAccess* ACelestPlayerController::FindNearbyStorage() const
{return bEnteredGame?CelestInteraction::Nearest<ACelestStorageAccess>(GetPawn()):nullptr;}
void ACelestPlayerController::ClientOpenStorage_Implementation()
{
    if(!bEnteredGame)return;
    if(!InventoryWindow)InventoryWindow=CreateWidget<UCelestInventoryWidget>(this);
    InventoryWindow->SetStandaloneCompanionFormation(false);
    if(!InventoryWindow->IsInViewport())InventoryWindow->AddToViewport(5);
    if(!StorageWindow)StorageWindow=CreateWidget<UCelestStorageWidget>(this);
    if(!StorageWindow->IsInViewport())StorageWindow->AddToViewport(6);
    ApplyGameInputMode();
}
void ACelestPlayerController::CloseStorage()
{CloseQuantity();if(StorageWindow)StorageWindow->RemoveFromParent();ApplyGameInputMode();}
void ACelestPlayerController::CloseQuantity()
{if(QuantityWindow)QuantityWindow->RemoveFromParent();QuantityWindow=nullptr;ApplyGameInputMode();}
void ACelestPlayerController::CloseInventoryWindows()
{CloseQuantity();CloseMerchant();if(StorageWindow)StorageWindow->RemoveFromParent();if(InventoryWindow)InventoryWindow->RemoveFromParent();}
void ACelestPlayerController::ServerSplitStack_Implementation(const FString& Id,bool Storage,int32 Amount,int32 Slot,int32 Revision)
{if(Id.Len()==32)if(auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>())Mode->SplitStack(this,Id,Storage,Amount,Slot,Revision);}
void ACelestPlayerController::ServerCompactStorage_Implementation()
{if(auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>())Mode->CompactStorage(this);}
void ACelestPlayerController::RequestSplitStack(const FString& Id,bool Storage,int32 Slot)
{
    const auto* PS=GetPlayerState<ACelestPlayerState>();if(!bEnteredGame||!PS||Slot<0||Slot>=64)return;
    const auto& Items=Storage?PS->Progress.Inventory.StorageEntries:PS->Progress.Inventory.Entries;
    const auto* E=Items.FindByPredicate([&](const auto& V){return V.InstanceId==Id;});
    if(!E||E->Amount<2||Items.ContainsByPredicate([&](const auto& V){return V.Slot==Slot;}))return;
    CloseQuantity();QuantityWindow=CreateWidget<UCelestQuantityWidget>(this);const auto* D=PS->Progress.Inventory.Definition(E->DefinitionId);
    QuantityWindow->Configure(Id,Storage?ECelestQuantityAction::SplitStorage:ECelestQuantityAction::SplitInventory,E->Amount-1,PS->Progress.Inventory.Revision,Slot,D?D->Name:E->DefinitionId);
    QuantityWindow->AddToViewport(50);ApplyGameInputMode();QuantityWindow->FocusAmount();
}
