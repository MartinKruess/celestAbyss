#include "CelestGameMode.h"
#include "CelestCreature.h"
#include "CelestWorldPickup.h"
#include "CelestStorageAccess.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestLootPolicy.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

void ACelestGameMode::RewardCreature(ACelestPlayerController* PC,ACelestCreature* Creature)
{
    const auto* Record=Connections.Find(PC);auto* PS=PC?PC->GetPlayerState<ACelestPlayerState>():nullptr;
    if(!FParse::Param(FCommandLine::Get(),TEXT("CelestInventoryTestPickups"))||!Record||Record->bLeaving||!PS||!PS->bCharacterLoaded||!IsValid(Creature)||!Creature->bDead)return;
    auto& Bag=PS->Progress.Inventory;
    if(Creature->GoldReward<0||Bag.Gold>9007199254740991LL-Creature->GoldReward)return;
    const FString Key=Creature->ItemRewardDefinition.IsEmpty()?(FMath::RandBool()?TEXT("test-small-heal-potion"):TEXT("test-small-mana-potion")):Creature->ItemRewardDefinition;
    const int32 Count=Creature->ItemRewardAmount;
    const auto* Definition=Bag.Definition(Key);if(!Definition||Count<1||Count>1000000)return;
    const bool DropAllowed=CelestLoot::MayReceiveWorldDrop(*Definition);
    if(!PS->GrantExperience(Creature->ExperienceReward))return;
    Bag.Gold+=Creature->GoldReward;++Bag.Revision;
    if(DropAllowed)if(auto* Drop=GetWorld()->SpawnActor<ACelestWorldPickup>(Creature->GetActorLocation()+FVector(70,0,-25),FRotator::ZeroRotator))Drop->SetItem(Key,PS->Character.CharacterId,Count);
    PC->ClientInventoryNotice(FString::Printf(TEXT("+%lld Gold · +%lld XP"),Creature->GoldReward,Creature->ExperienceReward));
    PS->StatsChanged.Broadcast();PS->ForceNetUpdate();SaveInventoryChange(PC);
}
void ACelestGameMode::UseItem(ACelestPlayerController* PC,const FString& Id,int32 Revision)
{
    const auto* Record=Connections.Find(PC);auto* PS=PC?PC->GetPlayerState<ACelestPlayerState>():nullptr;
    if(!Record||Record->bLeaving||!PS||!PS->bCharacterLoaded||PS->Health.Current<=0)return;
    auto& Bag=PS->Progress.Inventory;
    const auto* Entry=Bag.Entries.FindByPredicate([&](const auto& E){return E.InstanceId==Id;});
    const auto* D=Entry?Bag.Definition(Entry->DefinitionId):nullptr;
    if(!D||Revision!=Bag.Revision||PS->Progress.Level<D->MinimumLevel)return;
    const int64 Now=FDateTime::UtcNow().ToUnixTimestamp();
    const auto* Cool=Bag.Cooldowns.FindByPredicate([&](const auto& C){return C.DefinitionId==D->Key;});
    if(Cool&&Cool->UntilUtc>Now){PC->ClientInventoryNotice(TEXT("Trank ist noch im Cooldown."));return;}
    if(D->Health<=0&&D->Mana<=0)
    {PC->ClientInventoryNotice(TEXT("Item nicht benutzbar."));return;}
    const auto Spec=*D;
    if(!Bag.ConsumeOne(Id))return;
    if(Spec.Health>0)PS->ChangeHealth(Spec.Health);if(Spec.Mana>0)PS->RestoreMana(Spec.Mana);
    Bag.Cooldowns.RemoveAll([&](const auto& C){return C.DefinitionId==Spec.Key||C.UntilUtc<=Now;});
    if(Spec.CooldownSeconds>0){FCelestItemCooldown C;C.DefinitionId=Spec.Key;C.UntilUtc=Now+FMath::CeilToInt64(Spec.CooldownSeconds);Bag.Cooldowns.Add(C);}
    ++Bag.Revision;PS->StatsChanged.Broadcast();PS->ForceNetUpdate();SaveInventoryChange(PC);
}
void ACelestGameMode::OpenStorage(ACelestPlayerController* PC,ACelestStorageAccess* Access)
{
    const auto* Record=Connections.Find(PC);auto* PS=PC?PC->GetPlayerState<ACelestPlayerState>():nullptr;
    if(!Record||Record->bLeaving||!PS||!PS->bCharacterLoaded||PS->Health.Current<=0||!PC->GetPawn()||!IsValid(Access)||Access->GetWorld()!=GetWorld())return;
    OpenStorages.Add(PC,Access);if(!CanUseStorage(PC)){OpenStorages.Remove(PC);return;}
    PC->ClientOpenStorage();
}
bool ACelestGameMode::CanUseStorage(ACelestPlayerController* PC) const
{
    const auto* Entry=OpenStorages.Find(PC);const auto* Record=Connections.Find(PC);
    if(!Record||Record->bLeaving||!PC->GetPawn()||!Entry||!Entry->IsValid())return false;
    const auto* Access=Entry->Get();
    if(FVector::DistSquared(PC->GetPawn()->GetActorLocation(),Access->GetActorLocation())>FMath::Square(220.))return false;
    FHitResult Hit;FCollisionQueryParams Query;Query.AddIgnoredActor(PC->GetPawn());
    return !GetWorld()->LineTraceSingleByChannel(Hit,PC->GetPawn()->GetActorLocation(),Access->GetActorLocation(),ECC_Visibility,Query)||Hit.GetActor()==Access;
}
void ACelestGameMode::TransferItem(ACelestPlayerController* PC,const FString& Id,bool bDeposit,int32 Amount,int32 Revision)
{
    auto* PS=PC?PC->GetPlayerState<ACelestPlayerState>():nullptr;
    if(!PS||!PS->bCharacterLoaded||PS->Health.Current<=0||!CanUseStorage(PC)||Revision!=PS->Progress.Inventory.Revision)return;
    if(!PS->Progress.Inventory.Transfer(Id,bDeposit,Amount)){PC->ClientInventoryNotice(TEXT("Verschieben nicht möglich: Menge oder freie Plätze prüfen."));return;}
    ++PS->Progress.Inventory.Revision;PS->StatsChanged.Broadcast();PS->ForceNetUpdate();SaveInventoryChange(PC);
}
void ACelestGameMode::TransferGold(ACelestPlayerController* PC,bool bDeposit,int64 Amount,int32 Revision)
{
    auto* PS=PC?PC->GetPlayerState<ACelestPlayerState>():nullptr;
    if(!PS||!PS->bCharacterLoaded||PS->Health.Current<=0||!CanUseStorage(PC)||Revision!=PS->Progress.Inventory.Revision)return;
    if(!PS->Progress.Inventory.TransferGold(bDeposit,Amount)){PC->ClientInventoryNotice(TEXT("Goldtransfer nicht möglich: Betrag und Guthaben prüfen."));return;}
    ++PS->Progress.Inventory.Revision;PS->StatsChanged.Broadcast();PS->ForceNetUpdate();SaveInventoryChange(PC);
}
void ACelestGameMode::MoveInventoryItem(ACelestPlayerController* PC,const FString& Id,int32 Slot,int32 Revision,bool bStorage)
{
    const auto* Record=Connections.Find(PC);auto* PS=PC?PC->GetPlayerState<ACelestPlayerState>():nullptr;
    if(!Record||Record->bLeaving||!PS||!PS->bCharacterLoaded||Revision!=PS->Progress.Inventory.Revision)return;
    if(bStorage&&!CanUseStorage(PC))return;
    if(!PS->Progress.Inventory.Move(Id,Slot,bStorage))return;
    ++PS->Progress.Inventory.Revision;PS->StatsChanged.Broadcast();PS->ForceNetUpdate();SaveInventoryChange(PC);
}
void ACelestGameMode::SplitStack(ACelestPlayerController* PC,const FString& Id,bool bStorage,int32 Amount,int32 Slot,int32 Revision)
{
    const auto* Record=Connections.Find(PC);auto* PS=PC?PC->GetPlayerState<ACelestPlayerState>():nullptr;
    if(!Record||Record->bLeaving||!PS||!PS->bCharacterLoaded||Revision!=PS->Progress.Inventory.Revision||(bStorage&&!CanUseStorage(PC)))return;
    if(!PS->Progress.Inventory.Split(Id,bStorage,Amount,Slot)){PC->ClientInventoryNotice(TEXT("Aufteilen nicht möglich: Menge oder Zielplatz prüfen."));return;}
    ++PS->Progress.Inventory.Revision;PS->StatsChanged.Broadcast();PS->ForceNetUpdate();SaveInventoryChange(PC);
}
void ACelestGameMode::CompactStorage(ACelestPlayerController* PC)
{
    auto* PS=PC?PC->GetPlayerState<ACelestPlayerState>():nullptr;
    if(!PS||!PS->bCharacterLoaded||!CanUseStorage(PC)||!PS->Progress.Inventory.CompactStorage())return;
    ++PS->Progress.Inventory.Revision;PS->StatsChanged.Broadcast();PS->ForceNetUpdate();SaveInventoryChange(PC);
}
