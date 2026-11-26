#include "CelestInteraction.h"
#include "CelestGameMode.h"
#include "CelestCreature.h"
#include "CelestDevMonster.h"
#include "CelestCompanionState.h"
#include "CelestWorldPickup.h"
#include "CelestStorageAccess.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestLootPolicy.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

void ACelestGameMode::RewardCreature(ACelestPlayerController* PC,ACelestCreature* Creature)
{
    auto* PS=InteractionPlayer(PC,false);
    if(!FParse::Param(FCommandLine::Get(),TEXT("CelestInventoryTestPickups"))||!PS||!IsValid(Creature)||!Creature->bDead)return;
    auto& Bag=PS->Progress.Inventory;
    if(Creature->GoldReward<0||Bag.Gold>9007199254740991LL-Creature->GoldReward)return;
    const FString Key=Creature->ItemRewardDefinition.IsEmpty()?(FMath::RandBool()?TEXT("test-small-heal-potion"):TEXT("test-small-mana-potion")):Creature->ItemRewardDefinition;
    const int32 Count=Creature->ItemRewardAmount;
    const auto* Definition=Bag.Definition(Key);if(!Definition||Count<1||Count>1000000)return;
    const bool DropAllowed=CelestLoot::MayReceiveWorldDrop(*Definition);
    const int32 PreviousLevel=PS->Progress.Level;
    const int64 PreviousXp=PS->Progress.Experience;
    if(!PS->GrantExperience(Creature->ExperienceReward))return;
    int64 Granted=PS->Progress.Experience-PreviousXp;
    for (int32 Level=PreviousLevel; Level<PS->Progress.Level; ++Level)
        Granted+=PS->GetStatProfile().ExperienceToNext.FindRef(Level);
    CelestCompanions::AwardActiveExperience(GetWorld(),PC,Granted,*Creature);
    Bag.Gold+=Creature->GoldReward;++Bag.Revision;
    if(DropAllowed)if(auto* Drop=GetWorld()->SpawnActor<ACelestWorldPickup>(Creature->GetActorLocation()+FVector(70,0,-25),FRotator::ZeroRotator))Drop->SetItem(Key,PS->Character.CharacterId,Count);
    const auto* Wolf = Cast<ACelestDevMonster>(Creature);
    const auto* Companion = Wolf ? CelestCompanions::Definition(Wolf->TamingVariant()) : nullptr;
    const auto* Stone = Companion ? Bag.Definition(Companion->Stone) : nullptr;
    if (Wolf && Wolf->IsTamable() && Stone && CelestLoot::MayReceiveWorldDrop(*Stone)
        && FMath::RandBool())
    {
        if (auto* Drop = GetWorld()->SpawnActor<ACelestWorldPickup>(
            Creature->GetActorLocation() + FVector(-70,0,-25), FRotator::ZeroRotator))
            Drop->SetItem(Stone->Key, PS->Character.CharacterId, 1);
    }
    PC->ClientInventoryNotice(FString::Printf(TEXT("+%lld Gold · +%lld XP"),Creature->GoldReward,Creature->ExperienceReward));
    CompleteInventoryMutation(PC,false);
}
void ACelestGameMode::UseItem(ACelestPlayerController* PC,const FString& Id,int32 Revision)
{
    auto* PS=InteractionPlayer(PC);
    if(!PS)return;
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
    CompleteInventoryMutation(PC);
}
void ACelestGameMode::OpenStorage(ACelestPlayerController* PC,ACelestStorageAccess* Access)
{
    auto* PS=InteractionPlayer(PC);
    if(!PS||!PC->GetPawn()||!IsValid(Access)||Access->GetWorld()!=GetWorld())return;
    OpenStorages.Add(PC,Access);if(!CanUseStorage(PC)){OpenStorages.Remove(PC);return;}
    PC->ClientOpenStorage();
}
bool ACelestGameMode::CanUseStorage(ACelestPlayerController* PC) const
{
    const auto* Entry=OpenStorages.Find(PC);
    return InteractionPlayer(PC)&&Entry&&Entry->IsValid()&&CelestInteraction::Reachable(PC->GetPawn(),Entry->Get());
}
void ACelestGameMode::TransferItem(ACelestPlayerController* PC,const FString& Id,bool bDeposit,int32 Amount,int32 Revision)
{
    auto* PS=InteractionPlayer(PC);
    if(!PS||!PS->bCharacterLoaded||PS->Health.Current<=0||!CanUseStorage(PC)||Revision!=PS->Progress.Inventory.Revision)return;
    if(!PS->Progress.Inventory.Transfer(Id,bDeposit,Amount)){PC->ClientInventoryNotice(TEXT("Verschieben nicht möglich: Menge oder freie Plätze prüfen."));return;}
    CompleteInventoryMutation(PC);
}
void ACelestGameMode::TransferGold(ACelestPlayerController* PC,bool bDeposit,int64 Amount,int32 Revision,int32 Silver)
{
    auto* PS=InteractionPlayer(PC);
    if(!PS||!PS->bCharacterLoaded||PS->Health.Current<=0||!CanUseStorage(PC)||Revision!=PS->Progress.Inventory.Revision)return;
    if(!PS->Progress.Inventory.TransferGold(bDeposit,Amount,Silver)){PC->ClientInventoryNotice(TEXT("Münztransfer nicht möglich: Betrag und Guthaben prüfen."));return;}
    CompleteInventoryMutation(PC);
}
void ACelestGameMode::MoveInventoryItem(ACelestPlayerController* PC,const FString& Id,int32 Slot,int32 Revision,bool bStorage)
{
    auto* PS=InteractionPlayer(PC,false);
    if(!PS||Revision!=PS->Progress.Inventory.Revision)return;
    if(bStorage&&!CanUseStorage(PC))return;
    if(!PS->Progress.Inventory.Move(Id,Slot,bStorage))return;
    CompleteInventoryMutation(PC);
}
void ACelestGameMode::SplitStack(ACelestPlayerController* PC,const FString& Id,bool bStorage,int32 Amount,int32 Slot,int32 Revision)
{
    auto* PS=InteractionPlayer(PC,false);
    if(!PS||Revision!=PS->Progress.Inventory.Revision||(bStorage&&!CanUseStorage(PC)))return;
    if(!PS->Progress.Inventory.Split(Id,bStorage,Amount,Slot)){PC->ClientInventoryNotice(TEXT("Aufteilen nicht möglich: Menge oder Zielplatz prüfen."));return;}
    CompleteInventoryMutation(PC);
}
void ACelestGameMode::CompactStorage(ACelestPlayerController* PC)
{
    auto* PS=InteractionPlayer(PC);
    if(!PS||!PS->bCharacterLoaded||!CanUseStorage(PC)||!PS->Progress.Inventory.CompactStorage())return;
    CompleteInventoryMutation(PC);
}
