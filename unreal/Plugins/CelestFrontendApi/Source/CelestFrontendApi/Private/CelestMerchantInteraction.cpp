#include "CelestMerchant.h"
#include "CelestMerchantWidget.h"
#include "CelestGameMode.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "EngineUtils.h"

void ACelestPlayerController::ServerOpenMerchant_Implementation(ACelestMerchant* Merchant)
{if(auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>())Mode->OpenMerchant(this,Merchant);}
void ACelestPlayerController::ServerSellItem_Implementation(const FString& Id,int32 Amount,int32 Revision)
{if(Id.Len()==32)if(auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>())Mode->SellItem(this,Id,Amount,Revision);}
ACelestMerchant* ACelestPlayerController::FindNearbyMerchant() const
{
    if(!bEnteredGame||!GetPawn())return nullptr;
    ACelestMerchant* Best=nullptr;double Distance=220.*220.;
    for(TActorIterator<ACelestMerchant> It(GetWorld());It;++It)
    {
        const double D=FVector::DistSquared(GetPawn()->GetActorLocation(),It->GetActorLocation());if(D>Distance)continue;
        FHitResult Hit;FCollisionQueryParams Q;Q.AddIgnoredActor(GetPawn());
        if(GetWorld()->LineTraceSingleByChannel(Hit,GetPawn()->GetActorLocation(),It->GetActorLocation(),ECC_Visibility,Q)&&Hit.GetActor()!=*It)continue;
        Best=*It;Distance=D;
    }
    return Best;
}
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
    const auto* Record=Connections.Find(PC);const auto* Entry=OpenMerchants.Find(PC);const auto* S=IsValid(PC)?PC->GetPlayerState<ACelestPlayerState>():nullptr;
    if(!Record||Record->bLeaving||!S||!S->bCharacterLoaded||S->Health.Current<=0||!PC->GetPawn()||!Entry||!Entry->IsValid())return false;
    const auto* Merchant=Entry->Get();if(FVector::DistSquared(PC->GetPawn()->GetActorLocation(),Merchant->GetActorLocation())>FMath::Square(220.))return false;
    FHitResult Hit;FCollisionQueryParams Q;Q.AddIgnoredActor(PC->GetPawn());
    return !GetWorld()->LineTraceSingleByChannel(Hit,PC->GetPawn()->GetActorLocation(),Merchant->GetActorLocation(),ECC_Visibility,Q)||Hit.GetActor()==Merchant;
}
void ACelestGameMode::SellItem(ACelestPlayerController* PC,const FString& Id,int32 Amount,int32 Revision)
{
    if(!CanUseMerchant(PC))return;
    auto* S=PC->GetPlayerState<ACelestPlayerState>();auto& Bag=S->Progress.Inventory;
    if(Revision!=Bag.Revision)return;
    if(!Bag.Sell(Id,Amount)){PC->ClientInventoryNotice(TEXT("Dieser Gegenstand oder diese Menge kann nicht verkauft werden."));return;}
    ++Bag.Revision;S->StatsChanged.Broadcast();S->ForceNetUpdate();SaveInventoryChange(PC);
    PC->ClientInventoryNotice(TEXT("Gegenstand verkauft. Gold wurde gutgeschrieben."));
}
