#include "CelestInteraction.h"
#include "CelestMerchant.h"
#include "CelestMerchantWidget.h"
#include "CelestGameMode.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestCompanionState.h"
#include "EngineUtils.h"

void ACelestPlayerController::ServerOpenMerchant_Implementation(ACelestMerchant* Merchant)
{if(auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>())Mode->OpenMerchant(this,Merchant);}
void ACelestPlayerController::ServerSellItem_Implementation(const FString& Id,int32 Amount,int32 Revision)
{if(Id.Len()==32)if(auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>())Mode->SellItem(this,Id,Amount,Revision);}
void ACelestPlayerController::ServerBuyPetMeat_Implementation(int32 Amount,int32 Revision)
{if(auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>())Mode->BuyPetMeat(this,Amount,Revision);}

void ACelestGameMode::BuyPetMeat(ACelestPlayerController* PC,int32 Amount,int32 Revision)
{
    if(!CanUseMerchant(PC)||Amount<1||Amount>500)return;
    auto& Bag=PC->GetPlayerState<ACelestPlayerState>()->Progress.Inventory;
    const int64 Cost=int64(Amount)*10;
    if(Revision!=Bag.Revision||Bag.Gold<Cost)return;
    auto Copy=Bag;
    if(!Copy.AddItem(TEXT("test-pet-meat"),Amount))return;
    Copy.Gold-=Cost;
    Bag=MoveTemp(Copy);
    CompleteInventoryMutation(PC);
}
ACelestMerchant* ACelestPlayerController::FindNearbyMerchant() const
{return bEnteredGame?CelestInteraction::Nearest<ACelestMerchant>(GetPawn()):nullptr;}
bool ACelestPlayerController::IsMerchantOpen() const{return MerchantWindow&&MerchantWindow->IsInViewport();}
bool ACelestPlayerController::IsMerchantNearby() const
{return ActiveMerchant.IsValid()&&GetPawn()&&FVector::DistSquared(GetPawn()->GetActorLocation(),ActiveMerchant->GetActorLocation())<=FMath::Square(250.);}
void ACelestPlayerController::ClientOpenMerchant_Implementation(ACelestMerchant* Merchant)
{
    if(!bEnteredGame||!IsValid(Merchant))return;
    CloseStorage();ActiveMerchant=Merchant;
    if(!MerchantWindow)MerchantWindow=CreateWidget<UCelestMerchantWidget>(this);
    if(!MerchantWindow->IsInViewport())MerchantWindow->AddToViewport(7);ApplyGameInputMode();
}
void ACelestPlayerController::CloseMerchant()
{if(MerchantWindow)MerchantWindow->RemoveFromParent();MerchantWindow=nullptr;ActiveMerchant.Reset();ApplyGameInputMode();}
void ACelestGameMode::OpenMerchant(ACelestPlayerController* PC,ACelestMerchant* Merchant)
{
    if(!IsValid(PC)||!IsValid(Merchant)||Merchant->GetWorld()!=GetWorld())return;
    OpenMerchants.Add(PC,Merchant);if(!CanUseMerchant(PC)){OpenMerchants.Remove(PC);return;}
    PC->ClientOpenMerchant(Merchant);
}
bool ACelestGameMode::CanUseMerchant(ACelestPlayerController* PC) const
{
    const auto* Entry=OpenMerchants.Find(PC);
    return InteractionPlayer(PC)&&Entry&&Entry->IsValid()&&CelestInteraction::Reachable(PC->GetPawn(),Entry->Get());
}
void ACelestGameMode::SellItem(ACelestPlayerController* PC,const FString& Id,int32 Amount,int32 Revision)
{
    if(!CanUseMerchant(PC))return;
    auto* S=PC->GetPlayerState<ACelestPlayerState>();auto& Bag=S->Progress.Inventory;
    if(Revision!=Bag.Revision)return;
    if(!CelestCompanions::Sell(S->Progress,Id,Amount)){PC->ClientInventoryNotice(TEXT("Dieser Gegenstand oder diese Menge kann nicht verkauft werden."));return;}
    CompleteInventoryMutation(PC);
    PC->ClientInventoryNotice(TEXT("Gegenstand verkauft. Gold wurde gutgeschrieben."));
}
