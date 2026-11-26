#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestInventoryTypes.h"
#include "CelestInventoryProtocol.h"
#include "CelestCreature.h"
#include "CelestCharacter.h"
#include "CelestDevMonster.h"
#include "CelestDevSlime.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "CelestSlimePoisonVisual.h"
#include "CelestSlimePoisonLayout.h"
#include "CelestTamingChance.h"
#include "CelestCompanionState.h"
#include "CelestCompanionCare.h"
#include "CelestCompanionCareVisual.h"
#include "CelestResourceNode.h"
#include "CelestCompanionActor.h"
#include "CelestCompanionNavigation.h"
#include "CelestCompanionLocomotion.h"
#include "CelestCompanionPortrait.h"
#include "CelestCombatHit.h"
#include "CelestWorldPickup.h"
#include "CelestStorageAccess.h"
#include "CelestMerchant.h"
#include "CelestLootPolicy.h"
#include "EngineUtils.h"
#include "CelestItemSlotWidget.h"
#include "CelestItemTooltip.h"
#include "CelestQuantityWidget.h"
#include "CelestPetNameWidget.h"
#include "CelestPlayTypes.h"
#include "Components/EditableTextBox.h"
#include "Components/BoxComponent.h"
#include "Components/TextBlock.h"
#include "InputCoreTypes.h"
#include "CelestGameMode.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestStatsTestData.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Engine/World.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/DefaultPawn.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "TimerManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestInventorySliceTest,"Celest.InventorySlice.Core",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestInventorySliceTest::RunTest(const FString&)
{
    FCelestItemDefinition Heal;Heal.Key=TEXT("test-small-heal-potion");Heal.Name=TEXT("Kleiner Heiltrank (Test)");Heal.StackLimit=500;Heal.Health=100;Heal.CooldownSeconds=60;
    TestEqual(TEXT("Test suffix is hidden only in the item presentation"),CelestItemDisplayName(Heal),FString(TEXT("Kleiner Heiltrank")));
    TestTrue(TEXT("Master item name is preserved"),Heal.Name.EndsWith(TEXT(" (Test)")));
    TestFalse(TEXT("Item preview omits the stack maximum"),CelestItemInfo(Heal,72,TEXT("")).ToString().Contains(TEXT("/ 500")));
    TestTrue(TEXT("Displayed effect is derived from the actual item values"),CelestItemEffect(Heal).Contains(TEXT("100 Leben")));
    FCelestInventoryState Bag;Bag.Definitions.Add(Heal);
    FCelestInventoryState SplitBag;SplitBag.Definitions.Add(Heal);
    TestTrue(TEXT("Prepare a real 100-unit stack"),SplitBag.AddItem(Heal.Key,100));
    if(SplitBag.Entries.Num()!=1)return false;
    const FString SplitSource=SplitBag.Entries[0].InstanceId;
    TestTrue(TEXT("Bind source stack"),SplitBag.AssignItem(SplitSource,0,0,false));
    TestTrue(TEXT("Choose 50 units for an empty inventory slot"),SplitBag.Split(SplitSource,false,50,1));
    TestEqual(TEXT("Splitting preserves original half"),SplitBag.Entries[0].Amount,50);
    TestEqual(TEXT("Splitting creates chosen half"),SplitBag.Entries[1].Amount,50);
    const FString SplitChild=SplitBag.Entries[1].InstanceId;
    TestTrue(TEXT("New half has independent identity"),SplitChild!=SplitSource);
    TestFalse(TEXT("Cannot split into occupied slot"),SplitBag.Split(SplitSource,false,1,1));
    TestFalse(TEXT("Cannot split away entire source"),SplitBag.Split(SplitSource,false,50,2));
    TestTrue(TEXT("Bind second half"),SplitBag.AssignItem(SplitChild,0,1,false));
    TestTrue(TEXT("Dragging like stacks together merges them"),SplitBag.Move(SplitChild,0));
    TestEqual(TEXT("Merged stack remains 100 units"),SplitBag.Entries[0].Amount,100);
    TestTrue(TEXT("Merge removes duplicate toolbar reference"),SplitBag.Toolbar[1].IsEmpty());
    TestTrue(TEXT("Choose only five of 100 units for storage"),SplitBag.Transfer(SplitSource,true,5));
    TestEqual(TEXT("95 units stay in inventory"),SplitBag.Entries[0].Amount,95);
    TestEqual(TEXT("Five units enter storage"),SplitBag.StorageEntries[0].Amount,5);
    TestTrue(TEXT("Storage stack can also split"),SplitBag.Split(SplitBag.StorageEntries[0].InstanceId,true,2,7));
    TestTrue(TEXT("Storage cleanup combines the two split parts"),SplitBag.CompactStorage());
    TestEqual(TEXT("One stored stack after cleanup"),SplitBag.StorageEntries.Num(),1);
    TestEqual(TEXT("Combined stored quantity preserved"),SplitBag.StorageEntries[0].Amount,5);
    TestTrue(TEXT("All identities and toolbar references remain valid"),SplitBag.IsValid());
    TestTrue(TEXT("Three identical potions stack"),Bag.AddItem(Heal.Key,3));
    TestEqual(TEXT("One stack only"),Bag.Entries.Num(),1);
    if(Bag.Entries.Num()!=1)return false;
    TestEqual(TEXT("Three potion units"),Bag.Entries[0].Amount,3);
    const FString Id=Bag.Entries[0].InstanceId;
    TestTrue(TEXT("Stack can be bound"),Bag.AssignItem(Id,0,0,false));
    TestTrue(TEXT("Two units can enter character storage"),Bag.Transfer(Id,true,2));
    TestEqual(TEXT("Bag retains one unit"),Bag.Entries[0].Amount,1);
    TestEqual(TEXT("Storage has two units"),Bag.StorageEntries[0].Amount,2);
    TestTrue(TEXT("Consume last bag unit"),Bag.ConsumeOne(Id));
    TestTrue(TEXT("Empty stack clears its toolbar reference"),Bag.Toolbar[0].IsEmpty());
    TestFalse(TEXT("Duplicate consume cannot consume again"),Bag.ConsumeOne(Id));
    TestTrue(TEXT("Storage withdrawal succeeds"),Bag.Transfer(Bag.StorageEntries[0].InstanceId,false,2));
    TestTrue(TEXT("No storage copy remains"),Bag.StorageEntries.IsEmpty());
    Bag.Gold=300;
    TestTrue(TEXT("Deposit selected 50 gold"),Bag.TransferGold(true,50));
    TestEqual(TEXT("250 gold remains"),Bag.Gold,250LL);TestEqual(TEXT("50 gold stored"),Bag.StorageGold,50LL);
    TestFalse(TEXT("Cannot deposit more than owned"),Bag.TransferGold(true,251));
    TestFalse(TEXT("Negative transfer rejected"),Bag.TransferGold(false,-1));
    auto Root=MakeShared<FJsonObject>();auto Character=MakeShared<FJsonObject>();
    Character->SetObjectField(TEXT("inventoryState"),CelestInventoryProtocol::Serialize(Bag));
    auto D=MakeShared<FJsonObject>();D->SetStringField(TEXT("key"),Heal.Key);D->SetStringField(TEXT("name"),Heal.Name);D->SetNumberField(TEXT("stackLimit"),500);D->SetNumberField(TEXT("minimumLevel"),1);D->SetNumberField(TEXT("health"),100);D->SetNumberField(TEXT("mana"),0);D->SetNumberField(TEXT("cooldownSeconds"),60);
    Root->SetArrayField(TEXT("itemCatalog"),{MakeShared<FJsonValueObject>(D)});
    FCelestInventoryState Reloaded;
    TestTrue(TEXT("Bag, storage and gold roundtrip together"),CelestInventoryProtocol::Parse(Root,Character,Reloaded));
    TestEqual(TEXT("Reloaded potion amount retained"),Reloaded.Entries[0].Amount,2);TestEqual(TEXT("Reloaded money retained"),Reloaded.StorageGold,50LL);
    TestEqual(TEXT("Legacy saves have no fractional coins"),Reloaded.BronzeRemainder,0);
    FCelestInventoryState Coins;
    Coins.Gold=1;
    Coins.BronzeRemainder=47;
    Coins.StorageSilver=99;
    TestTrue(TEXT("A silver deposit can make change from gold"),Coins.TransferGold(true,0,1));
    TestEqual(TEXT("The wallet borrows a whole gold"),Coins.Gold,0LL);
    TestEqual(TEXT("Only silver changes; 47 bronze remain in the wallet"),Coins.BronzeRemainder,9947);
    TestEqual(TEXT("100 stored silver become one gold"),Coins.StorageGold,1LL);
    TestEqual(TEXT("Storage keeps normalized silver"),Coins.StorageSilver,0);
    TestTrue(TEXT("A silver withdrawal can make change in storage"),Coins.TransferGold(false,0,1));
    TestEqual(TEXT("The wallet converts 100 silver back to gold"),Coins.Gold,1LL);
    TestEqual(TEXT("The withdrawal also preserves the wallet's bronze"),Coins.BronzeRemainder,47);
    TestFalse(TEXT("Zero coins cannot be transferred"),Coins.TransferGold(true,0,0));
    TestFalse(TEXT("Negative or unnormalized silver is rejected"),Coins.TransferGold(true,0,-1)||Coins.TransferGold(true,0,100));
    Character->SetObjectField(TEXT("inventoryState"),CelestInventoryProtocol::Serialize(Coins));
    FCelestInventoryState RestoredCoins;
    TestTrue(TEXT("Fractional coin balances deserialize"),CelestInventoryProtocol::Parse(Root,Character,RestoredCoins));
    TestEqual(TEXT("Stored silver round-trips"),RestoredCoins.StorageSilver,99);
    TestEqual(TEXT("Wallet bronze round-trips"),RestoredCoins.BronzeRemainder,47);
    auto Full=Bag;Full.Entries[0].Amount=499;
    for(int32 I=1;I<64;++I){FCelestInventoryEntry E;E.InstanceId=FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower();E.Slot=I;Full.Entries.Add(E);}
    TestFalse(TEXT("Insufficient room rejects entire pickup, including possible partial merge"),Full.AddItem(Heal.Key,2));
    TestEqual(TEXT("Failed pickup did not silently add one"),Full.Entries[0].Amount,499);
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    auto* Creature=World->SpawnActor<ACelestCreature>();
    TestTrue(TEXT("Creature initialized from reusable base"),Creature->InitializeCreature(1,80,100,25));
    int32 DeathSignals=0;Creature->Changed.AddLambda([&](){if(Creature->bDead)++DeathSignals;});
    TestEqual(TEXT("Overkill only applies remaining health"),Creature->TakeDamage(100,FDamageEvent(),nullptr,nullptr),80.f);
    TestTrue(TEXT("Creature is dead"),Creature->bDead);
    TestEqual(TEXT("Dead creature accepts no further damage"),Creature->TakeDamage(100,FDamageEvent(),nullptr,nullptr),0.f);
    TestEqual(TEXT("Only one death transition"),DeathSignals,1);
    auto* PS=World->SpawnActor<ACelestPlayerState>();
    TSharedPtr<FJsonObject> Json;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(CelestStatsFixture()),Json);
    FCelestAdmission Admission;TestTrue(TEXT("Stat fixture valid"),CelestStats::Parse(Json,Admission.StatProfile));
    Admission.StatProfile.MaximumLevel=200;
    Admission.StatProfile.ExperienceToNext={{1,6},{2,12},{3,18},{4,34},{5,60}};
    Admission.StatProfile.SkillPointsOnReach={{1,0},{2,3},{3,5},{4,6},{5,7}};
    PS->Load(Admission);
    TestTrue(TEXT("First cube XP granted"),PS->GrantExperience(25));TestEqual(TEXT("First cube reaches level 3"),PS->Progress.Level,3);TestEqual(TEXT("Both passed level SP rewards granted"),PS->Progress.Skillpoints,8);
    TestTrue(TEXT("Second cube XP granted"),PS->GrantExperience(25));TestTrue(TEXT("Third cube XP granted"),PS->GrantExperience(25));
    TestEqual(TEXT("Three cubes reach level 5"),PS->Progress.Level,5);TestEqual(TEXT("XP remainder retained"),PS->Progress.Experience,5LL);TestEqual(TEXT("SP total through level 5"),PS->Progress.Skillpoints,21);
    auto* Mode=World->SpawnActor<ACelestGameMode>();auto* PC=World->SpawnActor<ACelestPlayerController>();PC->SetPlayerState(PS);
    FCelestGameConnection Record;Record.Handle=FGuid::NewGuid();Mode->Connections.Add(PC,Record);
    PS->Progress.Inventory=Bag;PS->Health.Current=1;
    const FString UseId=PS->Progress.Inventory.Entries[0].InstanceId;
    const int32 Revision=PS->Progress.Inventory.Revision;
    const double ExpectedHealth=FMath::Min(PS->Health.Maximum,101.);
    Mode->UseItem(PC,UseId,Revision);
    TestEqual(TEXT("Authoritative potion use heals"),PS->Health.Current,ExpectedHealth);
    TestEqual(TEXT("Potion use consumes exactly one"),PS->Progress.Inventory.Entries[0].Amount,1);
    Mode->UseItem(PC,UseId,Revision);
    TestEqual(TEXT("Duplicate revision cannot consume twice"),PS->Progress.Inventory.Entries[0].Amount,1);
    Mode->UseItem(PC,UseId,PS->Progress.Inventory.Revision);
    TestEqual(TEXT("Cooldown rejects even a fresh revision"),PS->Progress.Inventory.Entries[0].Amount,1);
    PS->Progress.Inventory=Bag;PS->Progress.Inventory.Cooldowns.Empty();PS->Health.Current=PS->Health.Maximum;
    Mode->UseItem(PC,UseId,PS->Progress.Inventory.Revision);
    TestEqual(TEXT("Full health permits consuming a potion"),PS->Progress.Inventory.Entries[0].Amount,1);
    TestEqual(TEXT("Full health potion never overheals"),PS->Health.Current,PS->Health.Maximum);
    TestTrue(TEXT("Full health potion still starts cooldown"),!PS->Progress.Inventory.Cooldowns.IsEmpty());
    PS->Progress.Inventory.Cooldowns.Empty();PS->Health.Current=PS->Health.Maximum-1;
    Mode->UseItem(PC,UseId,PS->Progress.Inventory.Revision);
    TestEqual(TEXT("One missing HP is sufficient; excess healing is discarded"),PS->Health.Current,PS->Health.Maximum);
    TestTrue(TEXT("Last potion is consumed with only one HP missing"),PS->Progress.Inventory.Entries.IsEmpty());
    PS->Progress.Inventory=Bag;PS->Progress.Inventory.Definitions[0].Health=0;PS->Progress.Inventory.Definitions[0].Mana=100;
    PS->Mana.Current=PS->Mana.Maximum;
    Mode->UseItem(PC,UseId,PS->Progress.Inventory.Revision);
    TestEqual(TEXT("Full mana permits consuming a mana potion"),PS->Progress.Inventory.Entries[0].Amount,1);
    TestEqual(TEXT("Mana potion never exceeds maximum"),PS->Mana.Current,PS->Mana.Maximum);
    PS->Progress.Inventory.Cooldowns.Empty();PS->Mana.Current=PS->Mana.Maximum-1;
    Mode->UseItem(PC,UseId,PS->Progress.Inventory.Revision);
    TestTrue(TEXT("Mana potion consumed with one MP missing"),PS->Progress.Inventory.Entries.IsEmpty());
    TestEqual(TEXT("Excess mana restoration is discarded"),PS->Mana.Current,PS->Mana.Maximum);
    Mode->TransferGold(PC,true,50,PS->Progress.Inventory.Revision);
    TestEqual(TEXT("Gold transfer denied without storage interaction"),PS->Progress.Inventory.StorageGold,50LL);
    Mode->TransferItem(PC,UseId,true,1,PS->Progress.Inventory.Revision);
    TestTrue(TEXT("Item transfer denied without storage interaction"),PS->Progress.Inventory.StorageEntries.IsEmpty());
    PS->Progress.Inventory=SplitBag;
    const int32 BeforeSplit=PS->Progress.Inventory.Revision;
    Mode->SplitStack(PC,SplitSource,false,10,3,BeforeSplit);
    const int32 CountAfterSplit=PS->Progress.Inventory.Entries.Num();
    Mode->SplitStack(PC,SplitSource,false,10,4,BeforeSplit);
    TestEqual(TEXT("Repeated stale split cannot create another stack"),PS->Progress.Inventory.Entries.Num(),CountAfterSplit);
    auto* Pawn=World->SpawnActor<ADefaultPawn>(FVector(-1000,0,300),FRotator::ZeroRotator);PC->Possess(Pawn);
    auto* DamageTarget=World->SpawnActor<ACelestCreature>(FVector(-800,0,300),FRotator::ZeroRotator);
    FCelestStatValue Attack;Attack.Key=TEXT("physicalAttack");Attack.Value=10.2;
    FCelestStatValue Accuracy;Accuracy.Key=TEXT("accuracy");Accuracy.Value=350; // Verify damage deterministically, not a random miss.
    PS->Stats.Values={Attack,Accuracy};
    const FString OldCommand=FCommandLine::Get();FCommandLine::Append(TEXT(" -CelestInventoryTestPickups"));
    PC->ServerTrainingAttack_Implementation(DamageTarget,false);FCommandLine::Set(*OldCommand);
    TestTrue(TEXT("T uses character attack 10.2 rather than a fixed 100"),FMath::IsNearlyEqual(DamageTarget->Health,69.8,1e-5));
    TestFalse(TEXT("80-HP target survives a low-level basic test attack"),DamageTarget->bDead);
    FCelestItemDefinition Mana=Heal;Mana.Key=TEXT("test-small-mana-potion");Mana.Name=TEXT("Manatrank (Test)");Mana.Health=0;Mana.Mana=100;
    PS->Progress.Inventory=FCelestInventoryState();PS->Progress.Inventory.Definitions.Add(Mana);
    PS->Character.CharacterId=TEXT("synthetic-owner");
    auto PickupBundle=[&](int32 Count)
    {
        auto* Drop=World->SpawnActor<ACelestWorldPickup>(Pawn->GetActorLocation()+FVector(0,100,0),FRotator::ZeroRotator);
        Drop->SetItem(Mana.Key,PS->Character.CharacterId,Count);
        TestEqual(TEXT("World bundle retains its full amount"),Drop->Amount,Count);
        Mode->Pickup(PC,Drop);
        TestFalse(TEXT("Successful bundle is no longer available"),Drop->IsAvailable());
        const auto After=PS->Progress.Inventory;
        Mode->Pickup(PC,Drop);
        TestEqual(TEXT("Repeated pickup does not add another bundle"),PS->Progress.Inventory.Revision,After.Revision);
    };
    PickupBundle(600);
    auto& Bulk=PS->Progress.Inventory;
    TestEqual(TEXT("600 creates two stacks"),Bulk.Entries.Num(),2);
    if(Bulk.Entries.Num()!=2){World->DestroyWorld(false);return false;}
    TestEqual(TEXT("600: first stack at limit"),Bulk.Entries[0].Amount,500);
    TestEqual(TEXT("600: remainder is 100"),Bulk.Entries[1].Amount,100);
    PickupBundle(250);
    TestEqual(TEXT("250 fills existing second stack"),Bulk.Entries.Num(),2);
    TestEqual(TEXT("850: second stack is 350"),Bulk.Entries[1].Amount,350);
    PickupBundle(260);
    TestEqual(TEXT("1110 creates three stacks"),Bulk.Entries.Num(),3);
    if(Bulk.Entries.Num()!=3){World->DestroyWorld(false);return false;}
    TestEqual(TEXT("1110: first stack is 500"),Bulk.Entries[0].Amount,500);
    TestEqual(TEXT("1110: second stack is 500"),Bulk.Entries[1].Amount,500);
    TestEqual(TEXT("1110: third stack is 110"),Bulk.Entries[2].Amount,110);
    TestTrue(TEXT("Bulk result respects all stack and identity rules"),Bulk.IsValid());
    auto* Foreign=World->SpawnActor<ACelestWorldPickup>(Pawn->GetActorLocation()+FVector(0,100,0),FRotator::ZeroRotator);
    Foreign->SetItem(Mana.Key,TEXT("another-character"),600);
    const int32 ForeignRevision=Bulk.Revision;Mode->Pickup(PC,Foreign);
    TestEqual(TEXT("Foreign bundle cannot change the inventory"),Bulk.Revision,ForeignRevision);
    TestTrue(TEXT("Foreign bundle remains for its owner"),Foreign->IsAvailable());
    Bulk.Entries.SetNum(1);Bulk.Entries[0].Amount=499;
    for(int32 I=1;I<64;++I){FCelestInventoryEntry E;E.InstanceId=FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower();E.Slot=I;Bulk.Entries.Add(E);}
    auto* TooLarge=World->SpawnActor<ACelestWorldPickup>(Pawn->GetActorLocation()+FVector(0,100,0),FRotator::ZeroRotator);
    TooLarge->SetItem(Mana.Key,PS->Character.CharacterId,600);
    const int32 FullRevision=Bulk.Revision;Mode->Pickup(PC,TooLarge);
    TestEqual(TEXT("No partial quantity credited when bundle cannot fit"),Bulk.Entries[0].Amount,499);
    TestEqual(TEXT("Failed bundle leaves inventory revision unchanged"),Bulk.Revision,FullRevision);
    TestTrue(TEXT("Bundle that cannot fit remains available in the world"),TooLarge->IsAvailable());
    // Model requests that observed the same revision. The authority processes
    // them in order; only the first may commit, including across item/gold operations.
    Bulk=FCelestInventoryState();Bulk.Definitions.Add(Mana);Bulk.Gold=100;
    TestTrue(TEXT("Prepare ten units for authoritative storage requests"),Bulk.AddItem(Mana.Key,10));
    const FString TransferId=Bulk.Entries[0].InstanceId;
    auto* Storage=World->SpawnActor<ACelestStorageAccess>(Pawn->GetActorLocation()+FVector(0,-150,0),FRotator::ZeroRotator);
    Mode->OpenStorage(PC,Storage);
    if(!TestTrue(TEXT("Synthetic character has valid nearby storage access"),Mode->CanUseStorage(PC))){World->DestroyWorld(false);return false;}
    const int32 SharedRevision=Bulk.Revision;
    Mode->TransferItem(PC,TransferId,true,4,SharedRevision);
    TestEqual(TEXT("First deposit leaves six in inventory"),Bulk.Entries[0].Amount,6);
    if(!TestEqual(TEXT("First deposit creates one storage stack"),Bulk.StorageEntries.Num(),1)){World->DestroyWorld(false);return false;}
    TestEqual(TEXT("Four units committed to storage"),Bulk.StorageEntries[0].Amount,4);
    Mode->TransferItem(PC,TransferId,true,4,SharedRevision);
    Mode->TransferGold(PC,true,50,SharedRevision);
    TestEqual(TEXT("Competing stale item deposit cannot consume another four"),Bulk.Entries[0].Amount,6);
    TestEqual(TEXT("Competing stale deposit cannot duplicate stored items"),Bulk.StorageEntries[0].Amount,4);
    TestEqual(TEXT("Stale gold request from same snapshot cannot change money"),Bulk.Gold,100LL);
    const int32 GoldRevision=Bulk.Revision;
    Mode->TransferGold(PC,true,50,GoldRevision);Mode->TransferGold(PC,true,50,GoldRevision);
    TestEqual(TEXT("Duplicate gold deposit debits once"),Bulk.Gold,50LL);
    TestEqual(TEXT("Duplicate gold deposit credits once"),Bulk.StorageGold,50LL);
    const int32 WithdrawalRevision=Bulk.Revision;const FString StoredId=Bulk.StorageEntries[0].InstanceId;
    Mode->TransferItem(PC,StoredId,false,2,WithdrawalRevision);Mode->TransferItem(PC,StoredId,false,2,WithdrawalRevision);
    TestEqual(TEXT("Duplicate withdrawal credits once"),Bulk.Entries[0].Amount,8);
    TestEqual(TEXT("Duplicate withdrawal leaves two stored"),Bulk.StorageEntries[0].Amount,2);
    Bulk.StorageEntries[0].Amount=499;
    for(int32 I=1;I<64;++I){FCelestInventoryEntry E;E.InstanceId=FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower();E.Slot=I;Bulk.StorageEntries.Add(E);}
    const int32 FullStorageRevision=Bulk.Revision;
    Mode->TransferItem(PC,TransferId,true,2,FullStorageRevision);
    TestEqual(TEXT("Full storage does not partially debit inventory"),Bulk.Entries[0].Amount,8);
    TestEqual(TEXT("Full storage does not partially merge one unit"),Bulk.StorageEntries[0].Amount,499);
    TestEqual(TEXT("Rejected full-storage deposit leaves revision unchanged"),Bulk.Revision,FullStorageRevision);
    Bulk.StorageEntries.SetNum(1);Bulk.StorageEntries[0].Amount=10;Bulk.Entries[0].Amount=499;
    for(int32 I=1;I<64;++I){FCelestInventoryEntry E;E.InstanceId=FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower();E.Slot=I;Bulk.Entries.Add(E);}
    Mode->TransferItem(PC,StoredId,false,2,Bulk.Revision);
    TestEqual(TEXT("Full inventory cannot partially credit a withdrawal"),Bulk.Entries[0].Amount,499);
    TestEqual(TEXT("Full inventory cannot partially consume stored units"),Bulk.StorageEntries[0].Amount,10);
    TestTrue(TEXT("Rejected competing/full transfers leave valid unique item state"),Bulk.IsValid());
    FCelestInventoryState Messy;Messy.Definitions.Add(Mana);Messy.Gold=180;
    for(int32 I=0;I<64;++I)
    {
        FCelestInventoryEntry E;E.InstanceId=FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower();E.DefinitionId=Mana.Key;E.Slot=I;E.Amount=I==0?500:I==56?300:1;Messy.Entries.Add(E);
    }
    const FString FirstFullId=Messy.Entries[0].InstanceId,FirstPartialId=Messy.Entries[1].InstanceId,BoundTailId=Messy.Entries[56].InstanceId;
    TestTrue(TEXT("Bind a fragmented stack that cleanup will merge away"),Messy.AssignItem(BoundTailId,0,0,false));
    TestTrue(TEXT("Cleanup merges even when all 64 slot positions are already compact"),Messy.Compact());
    if(!TestEqual(TEXT("Screenshot-like 64 fragmented stacks become two"),Messy.Entries.Num(),2)){World->DestroyWorld(false);return false;}
    TestEqual(TEXT("Cleanup preserves full 500 stack"),Messy.Entries[0].Amount,500);
    TestEqual(TEXT("Cleanup preserves remaining 362 units"),Messy.Entries[1].Amount,362);
    TestEqual(TEXT("Full stack identity stays stable"),Messy.Entries[0].InstanceId,FirstFullId);
    TestEqual(TEXT("First surviving partial identity stays stable"),Messy.Entries[1].InstanceId,FirstPartialId);
    TestEqual(TEXT("Hotbar follows the merged destination"),Messy.Toolbar[0],FirstPartialId);
    TestEqual(TEXT("Cleanup leaves money unchanged"),Messy.Gold,180LL);
    TestTrue(TEXT("Cleanup leaves valid quantities and hotbar references"),Messy.IsValid());
    TestFalse(TEXT("Already cleaned inventory needs no further action"),Messy.Compact());
    FCelestInventoryState Mixed;Mixed.Definitions={Mana,Heal};
    Mixed.AddItem(Mana.Key,400);Mixed.AddItem(Heal.Key,400);Mixed.AddItem(TEXT("item-x"),2);
    const FString MixedManaId=Mixed.Entries[0].InstanceId,MixedHealId=Mixed.Entries[1].InstanceId;
    Mixed.Split(MixedManaId,false,50,4);Mixed.Split(MixedHealId,false,50,5);
    Mixed.AssignItem(MixedManaId,0,0,false);Mixed.AssignItem(Mixed.Entries[4].InstanceId,0,1,false);
    TestTrue(TEXT("Mixed fragmented items can be cleaned"),Mixed.Compact());
    TestEqual(TEXT("Different potion types and two nonstackable items remain four stacks"),Mixed.Entries.Num(),4);
    TestEqual(TEXT("Mana quantity stays separate"),Mixed.Entries[0].Amount,400);
    TestEqual(TEXT("Heal quantity stays separate"),Mixed.Entries[1].Amount,400);
    TestEqual(TEXT("Existing destination binding remains"),Mixed.Toolbar[0],MixedManaId);
    TestTrue(TEXT("Merged duplicate binding is cleared"),Mixed.Toolbar[1].IsEmpty());
    TestTrue(TEXT("Mixed cleanup preserves valid identities and stack limits"),Mixed.IsValid());
    Messy.StorageEntries=Messy.Entries;for(auto& E:Messy.StorageEntries)E.InstanceId=FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower();
    Messy.StorageEntries[0].Amount=400;Messy.StorageEntries[1].Amount=100;
    TestTrue(TEXT("Storage cleanup also merges compatible stacks"),Messy.CompactStorage());
    TestEqual(TEXT("Storage cleanup produces one 500 stack"),Messy.StorageEntries.Num(),1);
    TestEqual(TEXT("Storage cleanup leaves bag quantity unchanged"),Messy.Entries[1].Amount,362);
    TestEqual(TEXT("Storage cleanup leaves inventory binding unchanged"),Messy.Toolbar[0],FirstPartialId);
    TestFalse(TEXT("Already cleaned storage is idempotent"),Messy.CompactStorage());
    TestTrue(TEXT("Double-click bag with storage open deposits whole stack"),UCelestItemSlotWidget::ResolveItemClick(-1,true,false,true)==ECelestItemClickAction::DepositAll);
    TestTrue(TEXT("Double-click storage withdraws whole stack"),UCelestItemSlotWidget::ResolveItemClick(-2,true,false,true)==ECelestItemClickAction::WithdrawAll);
    TestTrue(TEXT("Shift-click bag asks for deposit quantity"),UCelestItemSlotWidget::ResolveItemClick(-1,true,true,false)==ECelestItemClickAction::DepositAmount);
    TestTrue(TEXT("Shift-click storage asks for withdrawal quantity"),UCelestItemSlotWidget::ResolveItemClick(-2,true,true,false)==ECelestItemClickAction::WithdrawAmount);
    TestTrue(TEXT("Double-click without storage opens actions without consuming"),UCelestItemSlotWidget::ResolveItemClick(-1,false,false,true)==ECelestItemClickAction::OpenActions);
    TestTrue(TEXT("Single click opens inventory actions instead of using or depositing"),UCelestItemSlotWidget::ResolveItemClick(-1,true,false,false)==ECelestItemClickAction::OpenActions);
    TestTrue(TEXT("Single click without storage opens inventory actions"),UCelestItemSlotWidget::ResolveItemClick(-1,false,false,false)==ECelestItemClickAction::OpenActions);
    TestTrue(TEXT("Single click opens stored-item actions without withdrawing"),UCelestItemSlotWidget::ResolveItemClick(-2,true,false,false)==ECelestItemClickAction::OpenActions);
    TestTrue(TEXT("Shift-click without open storage does not transfer"),UCelestItemSlotWidget::ResolveItemClick(-1,false,true,false)==ECelestItemClickAction::None);
    auto* Quantity=NewObject<UCelestQuantityWidget>();Quantity->Initialize();Quantity->NativeOnInitialized();
    Quantity->Configure(TEXT("synthetic-item"),ECelestQuantityAction::Deposit,10,0,-1,TEXT("Manatrank"));
    auto* OkLabel=Cast<UTextBlock>(Quantity->GetWidgetFromName(TEXT("QuantityConfirmLabel")));
    if(TestNotNull(TEXT("Quantity confirmation label exists"),OkLabel))TestEqual(TEXT("Quantity button says OK"),OkLabel->GetText().ToString(),FString(TEXT("OK")));
    Quantity->Amount->SetText(FText::FromString(TEXT("11")));
    TestTrue(TEXT("Repeated Enter is consumed without another confirmation"),Quantity->NativeOnPreviewKeyDown(FGeometry(),FKeyEvent(EKeys::Enter,FModifierKeysState(),0,true,0,0)).IsEventHandled());
    TestTrue(TEXT("Repeated Enter does not submit invalid value"),Quantity->ErrorLabel->GetText().IsEmpty());
    TestTrue(TEXT("Enter uses the same quantity validation as OK"),Quantity->NativeOnPreviewKeyDown(FGeometry(),FKeyEvent(EKeys::Enter,FModifierKeysState(),0,false,0,0)).IsEventHandled());
    TestFalse(TEXT("Invalid Enter quantity leaves a correction message"),Quantity->ErrorLabel->GetText().IsEmpty());
    // Selling uses catalog prices and a live, nearby merchant interaction.
    FCelestInventoryState SaleBag;Mana.bSellable=true;Mana.SellPrice=14;SaleBag.Definitions.Add(Mana);
    FCelestItemDefinition Quest=Heal;Quest.Key=TEXT("quest-tail");Quest.bQuestItem=true;Quest.bSellable=true;Quest.SellPrice=12;SaleBag.Definitions.Add(Quest);
    SaleBag.AddItem(Mana.Key,10);SaleBag.AddItem(Quest.Key,1);const FString SaleId=SaleBag.Entries[0].InstanceId,QuestId=SaleBag.Entries[1].InstanceId;SaleBag.AssignItem(SaleId,0,0,false);
    PS->Progress.Inventory=SaleBag;PS->Health=CelestStats::ClampVital(100,100);Pawn->SetActorLocation({-5000,0,300});
    auto* Merchant=World->SpawnActor<ACelestMerchant>(FVector(-4900,0,300),FRotator::ZeroRotator);
    Mode->SellItem(PC,SaleId,2,0);TestEqual(TEXT("Selling without merchant interaction gives no gold"),PS->Progress.Inventory.Gold,0LL);
    Mode->OpenMerchant(PC,Merchant);TestTrue(TEXT("Nearby merchant passes authoritative proximity and sight checks"),Mode->CanUseMerchant(PC));
    Mode->SellItem(PC,SaleId,2,0);TestEqual(TEXT("Two mana potions pay two catalog prices"),PS->Progress.Inventory.Gold,28LL);TestEqual(TEXT("Only sold units removed"),PS->Progress.Inventory.Entries[0].Amount,8);
    Mode->SellItem(PC,SaleId,2,0);TestEqual(TEXT("Replayed sale revision cannot credit twice"),PS->Progress.Inventory.Gold,28LL);
    const int32 SaleRevision=PS->Progress.Inventory.Revision;Mode->SellItem(PC,QuestId,1,SaleRevision);TestEqual(TEXT("Quest flag prevents sale even if sellable was set"),PS->Progress.Inventory.Revision,SaleRevision);
    Mode->SellItem(PC,SaleId,9,SaleRevision);TestEqual(TEXT("Cannot sell more units than owned"),PS->Progress.Inventory.Gold,28LL);
    Pawn->SetActorLocation({-6000,0,300});Mode->SellItem(PC,SaleId,1,SaleRevision);TestEqual(TEXT("Walking away prevents further sales"),PS->Progress.Inventory.Gold,28LL);
    Pawn->SetActorLocation({-5000,0,300});PS->Progress.Inventory.Gold=9007199254740990LL;Mode->SellItem(PC,SaleId,1,SaleRevision);TestEqual(TEXT("Gold overflow cannot remove items"),PS->Progress.Inventory.Entries[0].Amount,8);
    PS->Progress.Inventory.Gold=28;Mode->SellItem(PC,SaleId,8,SaleRevision);TestEqual(TEXT("Whole stack pays exactly once"),PS->Progress.Inventory.Gold,140LL);TestTrue(TEXT("Selling final units removes dangling hotkey binding"),PS->Progress.Inventory.Toolbar[0].IsEmpty());TestEqual(TEXT("Unsellable quest item remains"),PS->Progress.Inventory.Entries[0].InstanceId,QuestId);
    TestTrue(TEXT("Ordinary consumables can drop without a quest"),CelestLoot::MayReceiveWorldDrop(Mana));
    TestFalse(TEXT("Real quest items cannot drop while active quest eligibility is unimplemented"),CelestLoot::MayReceiveWorldDrop(Quest));
    auto* QuestDrop=World->SpawnActor<ACelestWorldPickup>(Pawn->GetActorLocation()+FVector(0,100,0),FRotator::ZeroRotator);QuestDrop->SetItem(Quest.Key,PS->Character.CharacterId,1);
    const int32 BeforeQuestPickup=PS->Progress.Inventory.Revision;Mode->Pickup(PC,QuestDrop);
    TestEqual(TEXT("Already existing world quest bundle cannot be picked up without a quest"),PS->Progress.Inventory.Revision,BeforeQuestPickup);TestTrue(TEXT("Rejected quest pickup is not claimed or consumed"),QuestDrop->IsAvailable());
    auto* QuestCreature=World->SpawnActor<ACelestCreature>(FVector(-4700,0,300),FRotator::ZeroRotator);QuestCreature->InitializeCreature(1,80,0,1);QuestCreature->bDead=true;QuestCreature->ItemRewardDefinition=Quest.Key;
    auto DropCount=[&](){int32 Count=0;for(TActorIterator<ACelestWorldPickup> It(World);It;++It)if(!It->IsActorBeingDestroyed())++Count;return Count;};
    const int32 BeforeQuestLoot=DropCount();const FString BeforeLootCommand=FCommandLine::Get();FCommandLine::Append(TEXT(" -CelestInventoryTestPickups"));
    Mode->RewardCreature(PC,QuestCreature);FCommandLine::Set(*BeforeLootCommand);
    TestEqual(TEXT("Defeating a configured quest-drop monster creates no quest item without an active quest"),DropCount(),BeforeQuestLoot);
    auto* Wolf = World->SpawnActor<ACelestDevMonster>(FVector(3500,900,300), FRotator::ZeroRotator);
    Wolf->Configure(false, 3);
    Wolf->EnableGrayWolfTamingFixture();
    auto* Tamer = World->SpawnActor<ACelestCharacter>(FVector(3300,900,300), FRotator::ZeroRotator);
    PC->Possess(Tamer);
    Tamer->SetPlayerState(PS);
    Tamer->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    FCelestSkillSummary Tamen;
    Tamen.Number = 133;
    Tamen.Type = TEXT("skill");
    Tamen.bLearnedLevelKnown = true;
    Tamen.LearnedLevel = 1;
    PS->Skills.Add(Tamen);
    FCelestToolbarSkill TamenSlot;
    TamenSlot.Number = Tamen.Number;
    TamenSlot.Bar = 2;
    PS->Progress.ToolbarSkills.Add(TamenSlot);
    PS->Mana = CelestStats::ClampVital(200, 200);
    Tamer->ServerCastToolbarSkill_Implementation(2, 0, Wolf);
    TestFalse(TEXT("A cast without a matching stone cannot start"), Tamer->IsCastingSkill());
    TestNull(TEXT("A cast without a matching stone does not generate aggro"), Wolf->HighestThreatTarget());
    TestFalse(TEXT("Taming requires the matching stone"), Mode->ResolveCreatureTaming(PC, Wolf, 100., 60., 1.));
    FCelestItemDefinition Stone;
    Stone.Key = TEXT("binding-stone-common");
    Stone.Name = TEXT("Gewöhnlicher Bindungsstein");
    Stone.StackLimit = 99;
    PS->Progress.Inventory.Definitions.Add(Stone);
    TestTrue(TEXT("Three test stones fit in the bag"), PS->Progress.Inventory.AddItem(Stone.Key, 3));
    const double HealthBeforeCast = Wolf->Health;
    Tamer->ServerCastToolbarSkill_Implementation(2, 0, Wolf);
    TestTrue(TEXT("Taming can begin against a neutral wolf"), Tamer->IsCastingSkill());
    TestTrue(TEXT("Taming puts the neutral wolf in combat with the caster"),
        Wolf->HighestThreatTarget() == PC && Wolf->Behavior == ECelestDevMonsterState::Chasing);
    TestEqual(TEXT("Starting taming does not damage the wolf"), Wolf->Health, HealthBeforeCast);
    const int32 BeforeTaming = PS->Progress.Inventory.Revision;
    TestTrue(TEXT("At or below ten percent health use the full base chance"),
        FMath::IsNearlyEqual(CelestTaming::Chance(.3, .05, 1), .3) &&
        FMath::IsNearlyEqual(CelestTaming::Chance(.3, .1, 1), .3));
    TestTrue(TEXT("At full health use half of the base chance"),
        FMath::IsNearlyEqual(CelestTaming::Chance(.3, 1., 1), .15));
    TestTrue(TEXT("Interpolate linearly and apply the Tamen rank multiplier"),
        FMath::IsNearlyEqual(CelestTaming::Chance(.3, .55, 1), .225) &&
        FMath::IsNearlyEqual(CelestTaming::Chance(.3, .55, 3), .27));
    auto* DeadWolf = World->SpawnActor<ACelestDevMonster>(FVector(3700,900,300), FRotator::ZeroRotator);
    DeadWolf->Configure(false, 4);
    DeadWolf->EnableGrayWolfTamingFixture();
    DeadWolf->Health = 0.;
    DeadWolf->bDead = true;
    TestFalse(TEXT("A dead wolf aborts even if the configured chance would succeed"),
        Mode->ResolveCreatureTaming(PC, DeadWolf, 100., 60., 1.));
    TestEqual(TEXT("A dead wolf does not consume the stone"), PS->Progress.Inventory.Entries.Last().Amount, 3);
    TestEqual(TEXT("A dead wolf does not consume mana"), PS->Mana.Current, 200.);
    TestEqual(TEXT("A dead wolf does not mutate the inventory"), PS->Progress.Inventory.Revision, BeforeTaming);
    const double HealthBeforeAttempt = Wolf->Health;
    TestTrue(TEXT("Dedicated resolves a failed taming attempt"), Mode->ResolveCreatureTaming(PC, Wolf, 100., 60., 0.));
    TestTrue(TEXT("A failed attempt leaves the wolf alive and visible"), Wolf->IsAlive() && !Wolf->bCorpseHidden);
    TestEqual(TEXT("A failed attempt does not damage the wolf"), Wolf->Health, HealthBeforeAttempt);
    TestEqual(TEXT("A failed roll consumes one stone"), PS->Progress.Inventory.Entries.Last().Amount, 2);
    TestTrue(TEXT("A failed attempt grants no companion"), PS->Progress.Companions.IsEmpty());
    TestTrue(TEXT("Dedicated resolves a successful taming attempt"), Mode->ResolveCreatureTaming(PC, Wolf, 100., 60., 1.));
    if (!TestEqual(TEXT("The catch grants one companion"),PS->Progress.Companions.Num(),1)) return false;
    TestEqual(TEXT("The caught wolf begins at level one"), PS->Snapshot().Companions[0].Level, 1);
    TestEqual(TEXT("The caught wolf fills the first formation slot"), PS->Progress.Companions[0].FormationSlot, 0);
    TestTrue(TEXT("Captured wolf is removed from combat without using the death loot path"), Wolf->bDead && Wolf->bCorpseHidden);
    TestEqual(TEXT("A single stone is consumed"), PS->Progress.Inventory.Entries.Last().Amount, 1);
    TestEqual(TEXT("Each resolved attempt advances revision once"), PS->Progress.Inventory.Revision, BeforeTaming + 2);
    TestFalse(TEXT("Repeating a successful attempt cannot consume another stone"), Mode->ResolveCreatureTaming(PC, Wolf, 100., 60., 1.));
    const FString NamedId=PS->Progress.Companions[0].Id;
    TestFalse(TEXT("Spaces follow the character name restriction"),CelestCompanions::IsValidName(TEXT("Karl Marx")));
    TestFalse(TEXT("Pet names stop at twenty characters"),CelestCompanions::IsValidName(FString::ChrN(21,TEXT('a'))));
    TestTrue(TEXT("Unicode letters follow the character rule"),CelestCompanions::IsValidName(TEXT("Wölfchen")));
    auto* NamePopup=NewObject<UCelestPetNameWidget>();
    NamePopup->Initialize();
    NamePopup->NativeOnInitialized();
    NamePopup->TakeWidget();
    NamePopup->Configure(NamedId,TEXT("Grauwolf"));
    TestEqual(TEXT("Name field begins with the species name"),NamePopup->NameInput->GetText().ToString(),FString(TEXT("Grauwolf")));
    NamePopup->NameInput->SetText(FText::FromString(FString::ChrN(21,TEXT('a'))));
    NamePopup->NameInput->OnTextChanged.Broadcast(NamePopup->NameInput->GetText());
    TestEqual(TEXT("Input field enforces its twenty-character limit"),NamePopup->NameInput->GetText().ToString().Len(),20);
    PC->ServerNameCaughtCompanion_Implementation(NamedId,TEXT("Karl-Marx-der-Dritte"));
    TestEqual(TEXT("The just-caught pet can be named"),PS->Progress.Companions[0].Name,FString(TEXT("Karl-Marx-der-Dritte")));
    PC->ServerNameCaughtCompanion_Implementation(NamedId,TEXT("AndererName"));
    TestEqual(TEXT("Repeated requests cannot rename the confirmed pet"),PS->Progress.Companions[0].Name,FString(TEXT("Karl-Marx-der-Dritte")));
    FString NamedSave;
    FCelestPlayState NamedState;
    NamedState.Inventory=PS->Progress.Inventory;
    NamedState.Companions=PS->Progress.Companions;
    TestTrue(TEXT("Dedicated can serialize a confirmed pet name"),CelestPlayProtocol::SaveBody(FString::ChrN(43,TEXT('x')),1,TEXT("pet-name-test"),false,NamedState,NamedSave));
    TestTrue(TEXT("Save contains the chosen name"),NamedSave.Contains(TEXT("Karl-Marx-der-Dritte")));
    FCelestPlayState Pets=PS->Snapshot();
    FCelestItemDefinition Card;
    Card.Key=CelestCompanions::CardKey(TEXT("world-gray-wolf"));
    Pets.Inventory.Definitions.Add(Card);
    for (int32 Index=0; Index<3; ++Index)
        TestTrue(TEXT("Fangs can fill three formation slots then create a card"),CelestCompanions::Catch(Pets,TEXT("world-gray-wolf")));
    const FString CardId=Pets.Companions.Last().Id;
    TestEqual(TEXT("Overflow card corresponds to the same ID"),Pets.Inventory.Entries.Last().InstanceId,CardId);
    TestTrue(TEXT("Deposit preserves card identity"),Pets.Inventory.Transfer(CardId,true,1));
    TestTrue(TEXT("Stored companion can be saved"),CelestCompanions::IsValid(Pets));
    TestTrue(TEXT("Withdrawal preserves card identity"),Pets.Inventory.Transfer(CardId,false,1));
    TestTrue(TEXT("Moving a card onto an occupied formation slot swaps those companions"),
        CelestCompanions::Move(Pets,CardId,0,INDEX_NONE));
    TestTrue(TEXT("Formation swap keeps one location per pet"),CelestCompanions::IsValid(Pets));
    for (int32 Index=Pets.Inventory.Entries.Num(); Index<Pets.Inventory.Capacity; ++Index)
        TestTrue(TEXT("Fill bag for taming space check"),Pets.Inventory.AddItem(TEXT("item-x"),1));
    TestFalse(TEXT("A full formation and bag reject another catch"),CelestCompanions::CanCatch(Pets,TEXT("world-gray-wolf")));
    auto* FloorActor=World->SpawnActor<AActor>();
    auto* Floor=NewObject<UBoxComponent>(FloorActor);
    FloorActor->SetRootComponent(Floor);
    Floor->InitBoxExtent(FVector(800,800,10));
    Floor->SetCollisionProfileName(TEXT("BlockAll"));
    Floor->RegisterComponent();
    FloorActor->SetActorLocation(FVector(3300,900,-10));
    Tamer->SetActorLocation(FVector(3300,900,96));
    PS->Progress=Pets;
    PS->Mana=CelestStats::ClampVital(200,200);
    PS->Character.ClassKey=TEXT("hunter");
    const FString First=Pets.Companions.FindByPredicate([](const auto& Pet){return Pet.FormationSlot==0;})->Id;
    const FString Second=Pets.Companions.FindByPredicate([](const auto& Pet){return Pet.FormationSlot==1;})->Id;
    PC->ServerNameCaughtCompanion_Implementation(Second,TEXT("SpaeterName"));
    TestTrue(TEXT("An existing pet cannot obtain the one-time naming permission"),
        PS->Progress.Companions.FindByPredicate([&](const auto& Pet){return Pet.Id==Second;})->Name.IsEmpty());
    FCelestSkillSummary CooldownPassive;
    CooldownPassive.Number=123;
    CooldownPassive.Type=TEXT("passive");
    CooldownPassive.bLearnedLevelKnown=true;
    CooldownPassive.LearnedLevel=1;
    CooldownPassive.PassiveCooldownReductions.Add(6.);
    PS->Skills.Add(CooldownPassive);
    TestEqual(TEXT("Ordinary skills still receive passive cooldown reductions"),PS->EffectiveSkillCooldown(5.,1),0.);
    TestTrue(TEXT("Hunter can summon one pet"),Mode->UseCompanion(PC,First,false,5.,PS->EffectiveSkillCooldown(5.,136)));
    TestEqual(TEXT("Summon records a five-second cooldown"),PS->SkillCooldownRemaining(136,World->GetTimeSeconds()),5.);
    TestFalse(TEXT("Hunter cannot summon a second pet"),Mode->CanUseCompanion(PC,Second,false));
    PS->Character.ClassKey=TEXT("adventurer");
    TestTrue(TEXT("Adventurer can summon the second pet"),Mode->UseCompanion(PC,Second,false,5.,5.));
    TestFalse(TEXT("Cannot summon an already active pet"),Mode->CanUseCompanion(PC,Second,false));
    PC->SelectCompanionSlot(1);
    TestEqual(TEXT("Selecting the second card uses the same target as summon and recall"),PC->SelectedCompanionId(),Second);
    PC->SelectCompanionSlot(0);
    TestEqual(TEXT("The first card can be selected again"),PC->SelectedCompanionId(),First);
    TestEqual(TEXT("A formation selection does not set the support focus"),PC->GetCompanionFocus(),INDEX_NONE);
    PC->SetCompanionFocus(1);
    TestEqual(TEXT("The second active pet can be focused"),PC->GetCompanionFocus(),1);
    TestEqual(TEXT("Focusing the second pet preserves the first formation selection"),PC->SelectedCompanionId(),First);
    PC->SetCompanionFocus(2);
    TestEqual(TEXT("A pet in the formation cannot be focused while stowed"),PC->GetCompanionFocus(),1);
    PC->SetCompanionFocus(INDEX_NONE);
    TSet<int32> ActiveCardSlots;
    for (TActorIterator<ACelestCompanionActor> PetActor(World); PetActor; ++PetActor)
        if (PetActor->GetOwner()==PC) ActiveCardSlots.Add(PetActor->GetHudFormationSlot());
    TestTrue(TEXT("Two active pets expose their fixed formation slots to the HUD"),
        ActiveCardSlots.Num()==2 && ActiveCardSlots.Contains(0) && ActiveCardSlots.Contains(1));
    auto PetInSlot=[&](int32 Slot) -> const FCelestCompanionRecord&
    {
        return *PS->Progress.Companions.FindByPredicate([Slot](const auto& Pet){return Pet.FormationSlot==Slot;});
    };
    const FString BeforePetKills=FCommandLine::Get();
    FCommandLine::Append(TEXT(" -CelestInventoryTestPickups"));
    ACelestCompanionActor* ContributingPet=nullptr;
    ACelestCompanionActor* SecondPet=nullptr;
    for (TActorIterator<ACelestCompanionActor> PetActor(World); PetActor; ++PetActor)
    {
        if (PetActor->PetId==First) ContributingPet=*PetActor;
        if (PetActor->PetId==Second) SecondPet=*PetActor;
    }
    TestNotNull(TEXT("First summoned pet can contribute to a kill"),ContributingPet);
    TestNotNull(TEXT("Second summoned pet is present for assist"),SecondPet);
    const auto RewardKill=[&](bool bContributes=false)
    {
        auto* Enemy=World->SpawnActor<ACelestCreature>(FVector(3300,1400,150),FRotator::ZeroRotator);
        Enemy->InitializeCreature(1,80,0,1);
        if (bContributes)
        {
            auto Hit=CelestCombat::HitEvent({1.,0.},1);
            Hit.HitEffects.bGuaranteedHit=true;
            auto* OtherPlayer=World->SpawnActor<ACelestPlayerController>();
            TestTrue(TEXT("Another player lands a direct hit"),Enemy->TakeDamage(1.f,Hit,OtherPlayer,OtherPlayer)>0.f);
            if (ContributingPet && SecondPet)
                TestTrue(TEXT("Another player's hit signals neither pet"),
                    ContributingPet->GetAssistTarget()!=Enemy && SecondPet->GetAssistTarget()!=Enemy);
            OtherPlayer->Destroy();
            Tamer->ServerOrderCompanionAttack_Implementation(Enemy);
            if (ContributingPet)
                TestTrue(TEXT("An attack order signals the first pet before impact"),ContributingPet->GetAssistTarget()==Enemy);
            if (SecondPet)
                TestTrue(TEXT("The same order signals the owner's second pet"),SecondPet->GetAssistTarget()==Enemy);
            Enemy->TakeDamage(1.f,Hit,PC,PC->GetPawn());
            Enemy->bUseMonsterArmor=true;
            Enemy->PhysicalDefense=60.;
            Hit.bHasAttackerRatings=true;
            TestEqual(TEXT("A low-level pet can land a hit fully absorbed by monster armor"),
                Enemy->TakeDamage(1.f,Hit,PC,ContributingPet),0.f);
        }
        Enemy->bDead=true;
        Enemy->ItemRewardDefinition=Quest.Key;
        Mode->RewardCreature(PC,Enemy);
    };
    RewardKill(true);
    TestEqual(TEXT("A landed armor-absorbed hit records a trust kill independently of Zucht"),PetInSlot(0).TrustKills,1);
    TestEqual(TEXT("One kill is less than one percent of trust"),PetInSlot(0).Trust,0);
    TestEqual(TEXT("Other active pets need to contribute to earn trust"),PetInSlot(1).Trust,0);
    TestEqual(TEXT("Without Zucht, the active pet receives no experience"),PetInSlot(0).Experience,int64(0));
    FCelestSkillSummary Breed;
    Breed.Number=138;
    Breed.LearnedLevel=1;
    PS->Skills.Add(Breed);
    for (int32 Kill=0; Kill<3; ++Kill) RewardKill();
    TestEqual(TEXT("Three one-XP kills retain fractional experience"),PetInSlot(0).Experience,int64(330));
    TestEqual(TEXT("Both active pets independently earn XP"),PetInSlot(1).Experience,int64(330));
    TestEqual(TEXT("Inactive pets do not earn experience"),PetInSlot(2).Experience,int64(0));
    for (int32 Kill=0; Kill<3; ++Kill) RewardKill();
    FCommandLine::Set(*BeforePetKills);
    TestEqual(TEXT("Six kills cross the level-two threshold"),PetInSlot(0).Level,2);
    TestEqual(TEXT("The level up awards one pet skill point"),PetInSlot(0).Skillpoints,1);
    TestEqual(TEXT("The fractional remainder carries forward"),PetInSlot(0).Experience,int64(60));
    const auto* WolfDefinition=CelestCompanions::Definition(TEXT("world-gray-wolf"));
    if (!TestNotNull(TEXT("Wolf growth definition exists"),WolfDefinition)) return false;
    const auto Grown=CelestCompanions::StatsAtLevel(*WolfDefinition,2);
    TestTrue(TEXT("Wolf health and attack use the monster multipliers"),
        FMath::IsNearlyEqual(Grown.Health,67.6275) && FMath::IsNearlyEqual(Grown.PhysicalAttack,13.71063476263042));
    TestEqual(TEXT("Kills without contribution did not grant more trust kills"),PetInSlot(0).TrustKills,1);
    TestEqual(TEXT("The next milestone follows the experience table"),PetInSlot(0).ExperienceToNext,int64(12));
    TestEqual(TEXT("Trust at 9 percent has no attribute bonus"),CelestCompanions::TrustAttributeBonus(9),0);
    TestEqual(TEXT("Trust at 10 percent grants one point per attribute"),CelestCompanions::TrustAttributeBonus(10),1);
    TestEqual(TEXT("Full trust grants ten points per attribute"),CelestCompanions::TrustAttributeBonus(100),10);
    const auto Trusted=CelestCompanions::StatsAtLevel(*WolfDefinition,2,10);
    TestTrue(TEXT("Trust increases health, mana and accuracy using the attribute conversions"),
        FMath::IsNearlyEqual(Trusted.Health-Grown.Health,30.) && FMath::IsNearlyEqual(Trusted.Mana-Grown.Mana,30.) &&
        FMath::IsNearlyEqual(Trusted.Accuracy-Grown.Accuracy,1.6));
    if (!TestNotNull(TEXT("First active companion"),ContributingPet) ||
        !TestNotNull(TEXT("Second active companion"),SecondPet)) return false;
    const double BeforeBuffHealth=SecondPet->MaxHealth;
    Tamer->BuffActiveCompanions(75,2,600.);
    Tamer->BuffActiveCompanions(150,1,600.);
    TestEqual(TEXT("Both own pets receive both group buffs without a focus"),SecondPet->SupportBonus().Vitality,4.);
    TestEqual(TEXT("Power of the Pet grants dexterity to the first pet too"),ContributingPet->SupportBonus().Dexterity,2.);
    TestEqual(TEXT("Buff icons publish together with the larger health pool"),SecondPet->GetBuffMask(),uint8(3));
    double BodyExpiry=0.,PetExpiry=0.;
    const auto BodyTooltip=SecondPet->SupportForHud(75,BodyExpiry);
    const auto PetTooltip=SecondPet->SupportForHud(150,PetExpiry);
    TestEqual(TEXT("Body support tooltip shows only its own vitality"),BodyTooltip.Vitality,2.);
    TestEqual(TEXT("Pet support tooltip shows the actual applied rank"),PetTooltip.Dexterity,2.);
    TestTrue(TEXT("Both pet tooltips receive their active expiry"),
        FMath::IsNearlyEqual(BodyExpiry,World->GetTimeSeconds()+600.,.01) &&
        FMath::IsNearlyEqual(PetExpiry,World->GetTimeSeconds()+600.,.01));
    SecondPet->ApplySupportBuff(150,1,610.);
    SecondPet->SupportForHud(150,PetExpiry);
    TestTrue(TEXT("Refreshing a pet buff at the same rank publishes the new expiry"),
        FMath::IsNearlyEqual(PetExpiry,World->GetTimeSeconds()+610.,.01));
    TestEqual(TEXT("Buff vitality raises actual maximum health while staying at full health"),SecondPet->MaxHealth,BeforeBuffHealth+120.);
    TestEqual(TEXT("A larger full pool still displays 100 percent"),SecondPet->GetHealthFraction(),1.f);
    FCelestSkillSummary Transfer;
    Transfer.Number=250;
    Transfer.Type=TEXT("skill");
    Transfer.bLearnedLevelKnown=true;
    Transfer.LearnedLevel=1;
    PS->Skills.Add(Transfer);
    FCelestToolbarSkill TransferBinding;
    TransferBinding.Bar=1;
    TransferBinding.Number=250;
    PS->Progress.ToolbarSkills.Add(TransferBinding);
    PS->Health=CelestStats::ClampVital(200,200);
    PS->Mana=CelestStats::ClampVital(200,200);
    Tamer->ServerCastLifeTransfer_Implementation(1,0,1);
    TestTrue(TEXT("Life Transfer starts on a full-health companion"),Tamer->IsCastingSkill());
    Tamer->CancelSkillCast();
    TestEqual(TEXT("Cancellation before first pulse starts no cooldown"),PS->SkillCooldownRemaining(250,World->GetTimeSeconds()),0.);
    ContributingPet->SetHealth(1.);
    SecondPet->SetHealth(1.);
    Tamer->ServerCastLifeTransfer_Implementation(1,0,1);
    TestEqual(TEXT("Life Transfer costs nothing before first pulse"),PS->Health.Current,200.);
    Tamer->PulseLifeTransfer();
    TestEqual(TEXT("Life Transfer heals only the supplied active slot"),SecondPet->CurrentHealth,41.);
    TestEqual(TEXT("Other companion is untouched"),ContributingPet->CurrentHealth,1.);
    TestEqual(TEXT("One pulse pays health once"),PS->Health.Current,170.);
    TestEqual(TEXT("One pulse pays mana once"),PS->Mana.Current,196.);
    TestTrue(TEXT("First pulse begins cooldown"),PS->SkillCooldownRemaining(250,World->GetTimeSeconds())>0.);
    SecondPet->Heal(1000.);
    TestEqual(TEXT("Overhealing clamps to maximum health"),SecondPet->GetHealthFraction(),1.f);
    Tamer->CancelSkillCast();
    TestTrue(TEXT("Selected pet can be recalled"),Mode->UseCompanion(PC,First,true,5.,PS->EffectiveSkillCooldown(5.,137)));
    TestEqual(TEXT("Recall records its own five-second cooldown"),PS->SkillCooldownRemaining(137,World->GetTimeSeconds()),5.);
    TestTrue(TEXT("Recall leaves the second animal deployed"),Mode->CanUseCompanion(PC,Second,true));
    TestFalse(TEXT("Recall clears the persistent summon state"),PS->Snapshot().Companions.FindByPredicate(
        [&First](const auto& Pet){return Pet.Id==First;})->bSummoned);
    TestTrue(TEXT("The remaining pet keeps its summon state"),PetInSlot(1).bSummoned);
    Mode->RemoveCompanions(PC);
    TestFalse(TEXT("Logout cleanup removes the actor"),Mode->CanUseCompanion(PC,Second,true));
    const auto ManaBeforeRestore=PS->Mana.Current;
    CelestCompanions::RestoreSummoned(PC);
    CelestCompanions::RestoreSummoned(PC);
    TestTrue(TEXT("World entry restores the pet that was summoned"),Mode->CanUseCompanion(PC,Second,true));
    TestFalse(TEXT("World entry leaves the recalled pet in the formation"),Mode->CanUseCompanion(PC,First,true));
    TestEqual(TEXT("Restoring a companion does not spend mana"),PS->Mana.Current,ManaBeforeRestore);
    TestEqual(TEXT("Summon and recall preserve ownership"),PS->Progress.Companions.Num(),Pets.Companions.Num());
    auto* Source=World->SpawnActor<ACelestCreature>();
    Source->InitializeCreature(1,80,0,1);
    Source->Accuracy=350.;
    ACelestCompanionActor* Restored=nullptr;
    for (TActorIterator<ACelestCompanionActor> PetActor(World); PetActor; ++PetActor)
        if (PetActor->PetId==Second && PetActor->IsAlive()) Restored=*PetActor;
    if (!TestNotNull(TEXT("Restored pet can receive a combat hit"),Restored)) return false;
    TestEqual(TEXT("A new summon starts without the previous actor's buffs"),Restored->GetBuffMask(),uint8(0));
    const double RestoredBaseHealth=Restored->MaxHealth;
    Restored->ApplySupportBuff(150,10,600.);
    TestEqual(TEXT("Rebuffing the new summon increases its actual max health"),Restored->MaxHealth,RestoredBaseHealth+600.);
    auto* PetEnemy=World->SpawnActor<ACelestDevMonster>(Restored->GetActorLocation()+FVector(90.,0.,0.),FRotator::ZeroRotator);
    PetEnemy->Configure(true,11);
    PetEnemy->StepAi();
    TestEqual(TEXT("An aggressive monster acquires the nearby pet"),PetEnemy->Behavior,ECelestDevMonsterState::Chasing);
    TestFalse(TEXT("The closer pet is targeted ahead of the player"),PetEnemy->Enemy.IsValid());
    PetEnemy->RegisterCompanionHit(Restored,1.);
    TestFalse(TEXT("Pet retaliation does not lock onto its owner"),PetEnemy->Enemy.IsValid());
    PetEnemy->AddThreat(PC,5.,false);
    TestTrue(TEXT("Player takes the lead on higher threat"),PetEnemy->Enemy.Get()==PC);
    for (int32 Swing=0; Swing<4; ++Swing) PetEnemy->RegisterCompanionHit(Restored,1.);
    TestTrue(TEXT("Equal pet threat keeps the incumbent player"),PetEnemy->Enemy.Get()==PC);
    PetEnemy->RegisterCompanionHit(Restored,1.);
    TestFalse(TEXT("Accumulated pet threat overtakes the player"),PetEnemy->Enemy.IsValid());
    TestEqual(TEXT("Pet hits do not add owner threat"),PetEnemy->Threat.FindChecked(PC).Value,5.);
    Restored->ReceiveMonsterHit(*Source,{20.,0.});
    TestTrue(TEXT("Incoming damage lowers the HUD health fraction"),Restored->GetHealthFraction()<1.f && Restored->IsAlive());
    Restored->ReceiveMonsterHit(*Source,{100000.,0.});
    TestFalse(TEXT("A lethal hit clears the saved summon state"),PetInSlot(1).bSummoned);
    TestFalse(TEXT("A dead pet is no longer an active target"),Mode->CanUseCompanion(PC,Second,true));
    const auto AddObstacle=[&](FVector Location,FVector Extent,FRotator Rotation=FRotator::ZeroRotator)
    {
        auto* Actor=World->SpawnActor<AActor>();
        auto* Box=NewObject<UBoxComponent>(Actor);
        Actor->SetRootComponent(Box);
        Box->InitBoxExtent(Extent);
        Box->SetCollisionProfileName(TEXT("BlockAll"));
        Box->RegisterComponent();
        Actor->SetActorLocationAndRotation(Location,Rotation);
    };
    AddObstacle(FVector(9000,0,-10),FVector(700,500,10));
    AddObstacle(FVector(9000,0,100),FVector(25,150,100));
    AddObstacle(FVector(9100,-125,100),FVector(95,25,100));
    const FVector Start(8820,0,21),Goal(9240,0,21);
    FCollisionQueryParams WalkingQuery;
    TArray<FVector> Path;
    const auto InReach=[&](const FVector& Point)
    {
        return FVector::DistSquared(Point,Goal)<FMath::Square(100.) &&
            !World->LineTraceTestByChannel(Point,Goal,ECC_Visibility,WalkingQuery);
    };
    TestTrue(TEXT("Companion finds a walkable attack position around an L-shaped obstacle"),
        CelestCompanions::FindWalkingPath(*World,Start,Goal,21.,WalkingQuery,InReach,Path));
    TestTrue(TEXT("Path actually goes around the wall"),
        Path.ContainsByPredicate([](const FVector& Point){return FMath::Abs(Point.Y)>150.;}));
    if (!Path.IsEmpty())
    {
        TestTrue(TEXT("The path ends within melee range and line of sight"),InReach(Path.Last()));
        FVector From=Start;
        for (FVector To : Path)
        {
            TestTrue(TEXT("Route segments have ground and clearance"),
                CelestCompanions::WalkStep(*World,From,To,21.,WalkingQuery));
            From=To;
        }
    }
    AddObstacle(FVector(9000,0,100),FVector(25,500,100));
    TestFalse(TEXT("A wall across the entire platform yields no path"),
        CelestCompanions::FindWalkingPath(*World,Start,Goal,21.,WalkingQuery,InReach,Path));
    TestTrue(TEXT("An unreachable route leaves no stale waypoints"),Path.IsEmpty());
    const FRotator RampRotation(38.,0.,0.);
    const FVector RampSurface(11000.,0.,260.);
    AddObstacle(RampSurface-RampRotation.RotateVector(FVector(0,0,12.)),FVector(300.,150.,12.),RampRotation);
    const FVector RampFoot=RampSurface+RampRotation.RotateVector(FVector(-200.,0,0))+FVector(0,0,21.);
    const FVector RampTop=RampSurface+RampRotation.RotateVector(FVector(180.,0,0))+FVector(0,0,21.);
    const auto FindRampRoute=[&](const FVector& From,const FVector& To)
    {
        return CelestCompanions::FindWalkingPath(*World,From,To,21.,WalkingQuery,[&](const FVector& Point)
        {
            return FVector::DistSquared2D(Point,To)<=FMath::Square(50.) && FMath::Abs(Point.Z-To.Z)<=30.;
        },Path);
    };
    TestTrue(TEXT("The pathfinder can walk up a 38-degree ramp"),FindRampRoute(RampFoot,RampTop));
    TestTrue(TEXT("The pathfinder can walk down a 38-degree ramp"),FindRampRoute(RampTop,RampFoot));
    Mode->RemoveCompanions(PC);
    PS->Progress.Companions.Reset();PS->Progress.Inventory.Entries.Reset();PS->Progress.Inventory.StorageEntries.Reset();
    PS->Progress.Inventory.Toolbar.Init(FString{},10);
    PS->bDead=false;PS->Health=CelestStats::ClampVital(500,500);PS->Mana=CelestStats::ClampVital(200,200);
    Tamer->SetActorLocation(FVector(5500,-1000,300));
    FCelestItemDefinition SlimeCard;SlimeCard.Key=TEXT("pet-card-world-blue-slime");SlimeCard.StackLimit=1;
    PS->Progress.Inventory.Definitions.Add(SlimeCard);
    TestTrue(TEXT("A common stone can be prepared for a slime"),PS->Progress.Inventory.AddItem(TEXT("binding-stone-common"),2));
    auto* WildSlime=World->SpawnActor<ACelestDevSlime>(FVector(5650,-1000,300),FRotator::ZeroRotator);WildSlime->Configure(false,5);
    TestTrue(TEXT("Slime taming reuses the normal resolver"),Mode->ResolveCreatureTaming(PC,WildSlime,100.,60.,1.));
    if(!TestEqual(TEXT("Slime capture grants exactly one companion"),PS->Progress.Companions.Num(),1))return false;
    auto& CaughtSlime=PS->Progress.Companions[0];
    TestEqual(TEXT("Level-65 slime is caught as level one"),CaughtSlime.Level,1);
    TestEqual(TEXT("Captured identity is a slime, not a wolf"),CaughtSlime.Variant,FString(TEXT("world-blue-slime")));
    TestTrue(TEXT("Successful capture removes the wild slime without kill loot"),WildSlime->bCorpseHidden);
    const auto* SlimeData=CelestCompanions::Definition(CaughtSlime.Variant);
    if(!TestNotNull(TEXT("The slime has a pet stat definition"),SlimeData))return false;
    auto PortraitPet=CaughtSlime;PortraitPet.Name=TEXT("Slimie");PortraitPet.Level=40;
    TSet<FString> PortraitAssets;
    for(int32 Form=0;Form<4;++Form)
    {
        PortraitPet.Evolution=Form;
        FSlateBrush Brush;
        TestTrue(TEXT("Every slime form resolves to an approved portrait"),CelestItemIconBrush(CelestCompanions::PortraitSource(PortraitPet),Brush));
        if(Brush.GetResourceObject())PortraitAssets.Add(Brush.GetResourceObject()->GetPathName());
        const auto Help=CelestCompanions::PortraitTooltip(PortraitPet);
        TestTrue(TEXT("Custom names never hide the actual evolved type in hover text"),Help.Contains(TEXT("Slimie"))&&Help.Contains(CelestCompanions::SlimeFormName(Form))&&Help.Contains(TEXT("40")));
        FCelestItemDefinition PortraitDefinition;PortraitDefinition.Key=TEXT("pet-card-world-blue-slime");
        const auto View=CelestCompanions::PortraitCard(PortraitDefinition,PortraitPet);
        TestEqual(TEXT("Inventory and storage cards use the same pet portrait as formation"),View.Thumbnail,CelestCompanions::PortraitSource(PortraitPet));
        TestTrue(TEXT("The catalog definition is not mutated for a pet instance"),PortraitDefinition.Thumbnail.IsEmpty());
    }
    TestEqual(TEXT("Base blue and three final evolutions have four distinct portraits"),PortraitAssets.Num(),4);
    const TCHAR* GermanForms[]={TEXT("Slime"),TEXT("Blauer Schleim"),TEXT("Eisen-Slime"),TEXT("Gift-Slime")};
    const TCHAR* EnglishForms[]={TEXT("Slime"),TEXT("Blue Slime"),TEXT("Iron Slime"),TEXT("Poison Slime")};
    for(int32 Form=0;Form<4;++Form)
    {
        TestEqual(TEXT("Slime forms have their approved German names"),FString(CelestCompanions::SlimeFormName(Form)),FString(GermanForms[Form]));
        TestEqual(TEXT("Slime forms have their approved English names"),FString(CelestCompanions::SlimeFormName(Form,TEXT("en"))),FString(EnglishForms[Form]));
        TestTrue(TEXT("Every form has a distinct German and English description"),FString(CelestCompanions::SlimeFormDescription(Form))!=CelestCompanions::SlimeFormDescription(Form,TEXT("en")));
    }
    for(const FString Variant:{FString(TEXT("world-blue-slime")),FString(TEXT("world-gray-wolf"))})
    {
        FCelestPlayState PetSale;
        auto SaleDefinition=SlimeCard;SaleDefinition.Key=CelestCompanions::CardKey(Variant);SaleDefinition.bSellable=true;SaleDefinition.SellPrice=2000;
        PetSale.Inventory.Definitions.Add(SaleDefinition);
        TestTrue(TEXT("Sale fixture catches a real pet"),CelestCompanions::Catch(PetSale,Variant));
        const FString PetSaleId=PetSale.Companions[0].Id;
        TestFalse(TEXT("Formation pets cannot be sold directly"),CelestCompanions::Sell(PetSale,PetSaleId,1));
        TestTrue(TEXT("The owned pet can be moved to the inventory before selling"),CelestCompanions::Move(PetSale,PetSaleId,INDEX_NONE,0));
        TestFalse(TEXT("A pet sale cannot request two units"),CelestCompanions::Sell(PetSale,PetSaleId,2));
        PetSale.Inventory.Gold=9007199254740990LL;
        TestFalse(TEXT("Gold overflow rejects the complete pet sale"),CelestCompanions::Sell(PetSale,PetSaleId,1));
        TestEqual(TEXT("Rejected sale retains the companion record"),PetSale.Companions.Num(),1);
        TestEqual(TEXT("Rejected sale retains its inventory representation"),PetSale.Inventory.Entries.Num(),1);
        PetSale.Inventory.Gold=0;
        TestTrue(TEXT("A pet in storage is not a merchant inventory offer"),PetSale.Inventory.Transfer(PetSaleId,true,1));
        TestFalse(TEXT("Stored pets cannot be sold remotely"),CelestCompanions::Sell(PetSale,PetSaleId,1));
        TestTrue(TEXT("Stored pet can return to inventory"),PetSale.Inventory.Transfer(PetSaleId,false,1));
        TestTrue(TEXT("Selling an owned pet succeeds"),CelestCompanions::Sell(PetSale,PetSaleId,1));
        TestEqual(TEXT("One pet yields exactly 2000 gold"),PetSale.Inventory.Gold,2000LL);
        TestTrue(TEXT("The sold pet and its card are removed together"),PetSale.Companions.IsEmpty()&&PetSale.Inventory.Entries.IsEmpty());
        TestTrue(TEXT("The resulting companion state remains persistable"),CelestCompanions::IsValid(PetSale));
        TestFalse(TEXT("Replaying a pet sale cannot pay twice"),CelestCompanions::Sell(PetSale,PetSaleId,1));
        TestEqual(TEXT("Replayed pet sale preserves gold"),PetSale.Inventory.Gold,2000LL);
    }
    PortraitPet.Evolution=0;PortraitPet.LockedDiet=3;PortraitPet.TrustFeedings=20;
    TestEqual(TEXT("An unfinished evolution keeps its base portrait"),CelestCompanions::PortraitSource(PortraitPet),FString(TEXT("PetPortraits/BlueSlime")));
    // Exercise actual ground movement, including acceleration, arrival and the teleport fallback.
    AddObstacle(FVector(31000,10000,-10),FVector(6500,1500,10));
    const FVector SavedOwnerLocation=Tamer->GetActorLocation();
    const FRotator SavedOwnerRotation=Tamer->GetActorRotation();
    auto* OwnerMovement=Tamer->GetCharacterMovement();
    const FVector SavedOwnerVelocity=OwnerMovement->Velocity;
    const float SavedOwnerMaxSpeed=OwnerMovement->MaxWalkSpeed;
    auto* TravelPet=World->SpawnActor<ACelestCompanionActor>();
    TravelPet->Variant=TEXT("world-blue-slime");TravelPet->bSlimePresentation=true;TravelPet->RefreshSize();
    for(double Speed:{450.,600.,900.})
    {
        Tamer->SetActorLocationAndRotation(FVector(26000,10000,96),FRotator::ZeroRotator);
        OwnerMovement->MaxWalkSpeed=Speed;OwnerMovement->Velocity=FVector(Speed,0,0);
        TravelPet->SetActorLocation(FVector(25890,10090,21));TravelPet->CurrentFollowSpeed=0.;
        double MaximumGap=0.;bool Teleported=false;
        for(int32 Frame=0;Frame<100;++Frame)
        {
            Tamer->AddActorWorldOffset(FVector(Speed*.1,0,0));
            const FVector Follow=Tamer->GetActorLocation()+FVector(-110,90,-75);
            const FVector Before=TravelPet->GetActorLocation();
            const double ChosenSpeed=TravelPet->LocomotionSpeed(*Tamer,false,Follow);
            TravelPet->MoveAlongGround(*Tamer,nullptr,Follow,ChosenSpeed);
            Teleported|=FVector::Dist2D(Before,TravelPet->GetActorLocation())>ChosenSpeed*.1+1.;
            MaximumGap=FMath::Max(MaximumGap,FVector::Dist2D(Tamer->GetActorLocation(),TravelPet->GetActorLocation()));
        }
        TestTrue(TEXT("Walking, running and faster travel retain a nearby follower"),MaximumGap<350.);
        TestFalse(TEXT("Unobstructed travelling never requires a catch-up teleport"),Teleported);
        TestEqual(TEXT("Combat ignores the owner's faster travel speed"),TravelPet->LocomotionSpeed(*Tamer,true,Tamer->GetActorLocation()),300.*SlimeData->MovementSpeed);
        OwnerMovement->Velocity=FVector::ZeroVector;
        const FVector StoppedGoal=Tamer->GetActorLocation()+FVector(-110,90,-75);
        for(int32 Frame=0;Frame<60;++Frame)
            TravelPet->MoveAlongGround(*Tamer,nullptr,StoppedGoal,TravelPet->LocomotionSpeed(*Tamer,false,StoppedGoal));
        TestTrue(TEXT("After the owner stops the pet arrives at its formation position"),FVector::Dist2D(StoppedGoal,TravelPet->GetActorLocation())<=51.);
        const FVector Rest=TravelPet->GetActorLocation();
        TravelPet->MoveAlongGround(*Tamer,nullptr,StoppedGoal,TravelPet->LocomotionSpeed(*Tamer,false,StoppedGoal));
        TestTrue(TEXT("An arrived pet does not oscillate around its owner"),Rest.Equals(TravelPet->GetActorLocation()));
    }
    // Model 10 Hz position packets at several display frame rates, with the real visual hierarchy.
    for(double Speed:{450.,600.,900.})for(int32 Fps:{30,60,120})
    {
        TravelPet->SetActorLocationAndRotation(FVector(26000,10000,21),FRotator::ZeroRotator);
        TravelPet->bVisualMotionInitialized=false;TravelPet->UpdateVisualMotion(0.f);
        double LargestVisibleStep=0.;bool Reversed=false,ChangedAuthority=false;
        for(int32 Frame=0;Frame<Fps*2;++Frame)
        {
            if(Frame%(Fps/10)==0)TravelPet->AddActorWorldOffset(FVector(Speed*.1,0,0));
            const FVector Authority=TravelPet->GetActorLocation(),Previous=TravelPet->DisplayLocation;
            TravelPet->UpdateVisualMotion(1.f/Fps);
            LargestVisibleStep=FMath::Max(LargestVisibleStep,FVector::Dist(Previous,TravelPet->DisplayLocation));
            Reversed|=TravelPet->DisplayLocation.X<Previous.X-.001;
            ChangedAuthority|=!TravelPet->GetActorLocation().Equals(Authority,.001);
        }
        TestTrue(TEXT("Ten Hz server steps become frame-sized visual steps at walking, running and travel speeds"),LargestVisibleStep<=Speed/Fps+.05);
        TestFalse(TEXT("Visual smoothing never reverses steady movement"),Reversed);
        TestFalse(TEXT("Visual smoothing never changes the authoritative actor position"),ChangedAuthority);
        TravelPet->UpdateVisualMotion(.1f);
        TestTrue(TEXT("A stopped visual reaches its confirmed position without drift"),TravelPet->DisplayLocation.Equals(TravelPet->GetActorLocation(),.001));
    }
    TestTrue(TEXT("Slime and wolf share the smoothed visual root"),TravelPet->SlimeBody->GetAttachParent()==TravelPet->VisualRoot&&TravelPet->WolfBody->GetAttachParent()==TravelPet->VisualRoot);
    TestTrue(TEXT("Name labels follow the same visual motion"),TravelPet->Label->GetAttachParent()==TravelPet->VisualRoot);
    TestFalse(TEXT("The extra visual root adds no replicated component"),TravelPet->VisualRoot->GetIsReplicated());
    TravelPet->SetActorRotation(FRotator(0,170,0));TravelPet->bVisualMotionInitialized=false;TravelPet->UpdateVisualMotion(0.f);
    TravelPet->SetActorRotation(FRotator(0,-170,0));TravelPet->UpdateVisualMotion(.05f);
    TestTrue(TEXT("Turning crosses the yaw boundary along the short arc"),FMath::Abs(FMath::Abs(TravelPet->DisplayRotation.Rotator().Yaw)-180.)<.01);
    const FVector BeforeResize=TravelPet->DisplayLocation;
    TravelPet->SetActorScale3D(FVector(.825));TravelPet->UpdateVisualMotion(.02f);
    TestTrue(TEXT("Pet growth does not displace the smoothed world position"),TravelPet->VisualRoot->GetComponentLocation().Equals(BeforeResize,.001));
    TestTrue(TEXT("Visual hierarchy retains the actual body growth scale"),TravelPet->VisualRoot->GetComponentScale().Equals(FVector(.825),.001));
    TravelPet->AddActorWorldOffset(FVector(1000,0,0));TravelPet->UpdateVisualMotion(1.f/60);
    TestTrue(TEXT("Real catch-up teleports snap instead of dragging the body through the world"),TravelPet->VisualRoot->GetComponentLocation().Equals(TravelPet->GetActorLocation(),.001));
    TravelPet->AddActorWorldOffset(FVector(60,0,0));TravelPet->UpdateVisualMotion(.5f);
    TestTrue(TEXT("Long pauses resume at the confirmed position without a visible trail"),TravelPet->DisplayLocation.Equals(TravelPet->GetActorLocation(),.001));
    TravelPet->Destroy();Tamer->SetActorLocationAndRotation(SavedOwnerLocation,SavedOwnerRotation);
    OwnerMovement->Velocity=SavedOwnerVelocity;OwnerMovement->MaxWalkSpeed=SavedOwnerMaxSpeed;
    TestTrue(TEXT("A faster owner produces shorter, bounded movement hops"),CelestCompanions::TravelHopSeconds(900.)<CelestCompanions::TravelHopSeconds(300.)&&CelestCompanions::TravelHopSeconds(900.)>=.42);
    TestEqual(TEXT("Movement hop is modestly higher than the former 24 centimetres"),CelestCompanions::TravelHopHeight(.5),30.);
    TestTrue(TEXT("Movement hop starts and ends on the same ground plane"),FMath::IsNearlyZero(CelestCompanions::TravelHopHeight(0.))&&FMath::IsNearlyZero(CelestCompanions::TravelHopHeight(1.)));
    TestEqual(TEXT("Pet begins with half of 48 health"),SlimeData->Health,24.);
    TestTrue(TEXT("Pet begins with half of 8 attack"),FMath::IsNearlyEqual(SlimeData->PhysicalAttack,4.,1e-8));
    TestEqual(TEXT("Pet retains its 0.65 attack speed"),SlimeData->AttackSpeed,.65);
    FActorSpawnParameters SlimeParams;SlimeParams.Owner=PC;
    auto* SlimePet=World->SpawnActor<ACelestCompanionActor>(FVector(5580,-1000,300),FRotator::ZeroRotator,SlimeParams);
    CaughtSlime.bSummoned=true;SlimePet->Configure(CaughtSlime,Tamer,0);
    TestTrue(TEXT("Summoned slime selects the blue body presentation"),SlimePet->bSlimePresentation&&SlimePet->SlimeBody->IsVisible());
    TestFalse(TEXT("Summoned slime hides the wolf cube"),Cast<UStaticMeshComponent>(SlimePet->GetRootComponent())->IsVisible());
    TestEqual(TEXT("Summoned slime uses its actual pet health"),SlimePet->MaxHealth,24.);
    auto* SlimeVictim=World->SpawnActor<ACelestCreature>(FVector(5680,-1000,300),FRotator::ZeroRotator);SlimeVictim->InitializeCreature(1,500,0,1);
    SlimePet->SetOrderedTarget(SlimeVictim);SlimePet->Step();
    TestTrue(TEXT("Pet slime begins its jump before contact"),SlimePet->SlimeAttackStartedAt>=0);
    TestEqual(TEXT("Pet slime deals no damage during windup"),SlimeVictim->Health,500.);
    // Remove random hit/miss variation from this presentation/once-only regression.
    SlimeVictim->bUseMonsterArmor=false;
    PS->Progress.Companions[0].Trust=100;
    PS->Progress.Companions[0].LegacyTrust=100;
    World->TimeSeconds+=.7;SlimePet->Step();
    TestTrue(TEXT("Slime resolves contact once even if it misses"),SlimePet->bSlimeContactResolved);
    const double SlimeVictimHealth=SlimeVictim->Health;SlimePet->Step();
    TestEqual(TEXT("Same contact cannot deal damage twice"),SlimeVictim->Health,SlimeVictimHealth);
    const FVector OwnerBeforeRetreat=Tamer->GetActorLocation();
    Tamer->SetActorLocation(OwnerBeforeRetreat+FVector(1200,0,0));
    World->TimeSeconds+=9.;
    SlimePet->Step();
    TestTrue(TEXT("Without another owner attack the pet starts a fresh swing after a retreat"),
        SlimePet->SlimeAttackTarget.Get()==SlimeVictim && !SlimePet->bSlimeContactResolved &&
        FMath::IsNearlyEqual(SlimePet->SlimeAttackStartedAt,World->GetTimeSeconds()));
    World->TimeSeconds+=SlimePet->SlimeAttackDuration*.5;
    SlimePet->Step();
    TestTrue(TEXT("The distant owner's pet resolves its own contact"),
        SlimePet->SlimeAttackStartedAt>=0 && SlimePet->bSlimeContactResolved);
    SlimeVictim->bDead=true;
    SlimePet->Step();
    SlimeVictim->bDead=false;
    TestNull(TEXT("The previous engagement is forgotten when the victim dies"),SlimePet->GetAssistTarget());
    Tamer->SetActorLocation(OwnerBeforeRetreat);
    SlimePet->SetOrderedTarget(SlimeVictim);
    Tamer->ServerUpdateAutoAttackTarget_Implementation(Source);
    TestTrue(TEXT("Selecting another enemy keeps the pet on its ordered target"),SlimePet->GetAssistTarget()==SlimeVictim);
    SlimePet->SetOrderedTarget(Source);
    SlimePet->AssistAgainst(SlimeVictim);
    TestTrue(TEXT("Retaliation cannot undo an explicit switch"),SlimePet->GetAssistTarget()==Source);
    Tamer->ServerUpdateAutoAttackTarget_Implementation(nullptr);
    SlimePet->AssistAgainst(SlimeVictim);
    TestNull(TEXT("Deselecting recalls the pet even under attack"),SlimePet->GetAssistTarget());
    SlimePet->SetOrderedTarget(SlimeVictim);
    Tamer->SetActorLocation(OwnerBeforeRetreat+FVector(3000,0,0));
    SlimePet->Step();
    TestNull(TEXT("Leaving the combat radius releases a living target"),SlimePet->GetAssistTarget());
    Tamer->SetActorLocation(OwnerBeforeRetreat);
    const auto BeforeTint=CaughtSlime;
    SlimePet->UpdateSlimeVisual();
    TestTrue(TEXT("An initially visible slime never replays growth"),SlimePet->GrowthStartedAt<0.);
    CaughtSlime.Level=9;SlimePet->UpdateLevel(9);SlimePet->UpdateSlimeVisual();
    TestTrue(TEXT("Growth does not start before the size threshold"),SlimePet->GrowthStartedAt<0.);
    CaughtSlime.Level=10;SlimePet->UpdateLevel(10);SlimePet->UpdateSlimeVisual();
    TestTrue(TEXT("Crossing level ten starts the local mesh transition"),SlimePet->GrowthStartedAt>=0.);
    SlimePet->VisualLevel=0;SlimePet->GrowthStartedAt=-1.;SlimePet->UpdateSlimeVisual();
    TestTrue(TEXT("Initial level ten presentation uses its saved size immediately"),SlimePet->GrowthStartedAt<0.);
    const auto GrowthStart=CelestCompanions::GrowthScale(0.,1.,1.3);
    const auto GrowthCrouch=CelestCompanions::GrowthScale(.25,1.,1.3);
    TestTrue(TEXT("Growth begins at the old visible size"),GrowthStart.Equals(FVector(1./1.3),1e-6));
    TestTrue(TEXT("Growth gently compresses before expanding"),GrowthCrouch.Z<GrowthStart.Z&&GrowthCrouch.X>GrowthStart.X);
    for(int32 Frame=0;Frame<=200;++Frame)
    {
        const auto Scale=CelestCompanions::GrowthScale(Frame/100.,1.,1.3);
        TestTrue(TEXT("Growth stays finite, positive and within the target size"),!Scale.ContainsNaN()&&Scale.GetMin()>0.&&Scale.GetMax()<=1.00001);
    }
    TestTrue(TEXT("Growth settles exactly at the new size"),CelestCompanions::GrowthScale(2.,1.,1.3).Equals(FVector(1.)));
    const FLinearColor BaseSlimeTint=SlimePet->SlimeTint();
    CaughtSlime.Level=10;CaughtSlime.LockedDiet=3;CaughtSlime.TrustFeedings=5;
    SlimePet->UpdateLevel(10);
    TestEqual(TEXT("Bound poison food transmits only its first visible stage"),SlimePet->SlimeEvolution,CelestSlimePoison::FirstAppearance);
    TestEqual(TEXT("Five poison feedings never grant the completed evolution"),CaughtSlime.Evolution,0);
    TestTrue(TEXT("Early poison tint increases green and preserves more blue than the final form"),
        SlimePet->SlimeTint().G>BaseSlimeTint.G&&SlimePet->SlimeTint().B>.3f);
    TestTrue(TEXT("Approved poison materials are installed for runtime"),SlimePet->PoisonSlimeTemplate&&SlimePet->bPoisonMaterial);
    UMaterialInstanceDynamic* FirstPoisonMaterial=SlimePet->SlimeMaterial;
    for(int32 Feed=5;Feed<25;++Feed)
    {
        CaughtSlime.TrustFeedings=Feed;SlimePet->UpdateLevel(10);
        TestEqual(TEXT("Each matching feed has a distinct compact appearance"),SlimePet->SlimeEvolution,CelestSlimePoison::Appearance(Feed));
        TestEqual(TEXT("Partial poison stages preserve the actual base evolution"),CaughtSlime.Evolution,0);
        TestEqual(TEXT("Feeding reuses the existing body material instance"),SlimePet->SlimeMaterial.Get(),FirstPoisonMaterial);
        TestEqual(TEXT("The approved pigment prefix grows without duplicates"),SlimePet->SlimePigments->GetInstanceCount(),CelestSlimePoison::PigmentCount(SlimePet->SlimeEvolution));
        TestEqual(TEXT("The approved air prefix grows without duplicates"),SlimePet->SlimeAir->GetInstanceCount(),CelestSlimePoison::AirCount(SlimePet->SlimeEvolution));
        TestEqual(TEXT("No exterior evolution before the last matching feed"),SlimePet->SlimeMaterial->K2_GetScalarParameterValue(TEXT("FinalForm")),0.f);
        TestTrue(TEXT("Material receives the actual visible feed progress"),FMath::IsNearlyEqual(SlimePet->SlimeMaterial->K2_GetScalarParameterValue(TEXT("PoisonProgress")),CelestSlimePoison::Progress(SlimePet->SlimeEvolution)));
        TestTrue(TEXT("Inner geometry follows the animated body"),SlimePet->SlimeAir->GetAttachParent()==SlimePet->SlimeBody);
    }
    CaughtSlime.LockedDiet=2;SlimePet->UpdateLevel(10);
    TestEqual(TEXT("Bound iron food uses its own preliminary appearance"),SlimePet->SlimeEvolution,uint8(5));
    TestEqual(TEXT("Leaving poison removes its client-only inclusions"),SlimePet->SlimeAir->GetInstanceCount(),0);
    TestTrue(TEXT("Iron preliminary tint reduces blue without applying the final gray form"),
        SlimePet->SlimeTint().B<BaseSlimeTint.B&&SlimePet->SlimeTint().B>.4f);
    CaughtSlime.LockedDiet=1;SlimePet->UpdateLevel(10);
    TestEqual(TEXT("Bound berries use their own preliminary appearance"),SlimePet->SlimeEvolution,uint8(6));
    TestTrue(TEXT("Berry preliminary tint brightens the original blue"),
        SlimePet->SlimeTint().G>BaseSlimeTint.G&&SlimePet->SlimeTint().B>BaseSlimeTint.B);
    TestEqual(TEXT("No preliminary color creates a completed evolution"),CaughtSlime.Evolution,0);
    CaughtSlime.LockedDiet=3;CaughtSlime.Evolution=3;CaughtSlime.TrustFeedings=25;SlimePet->UpdateLevel(10);
    TestEqual(TEXT("Completed poison evolution replaces the preliminary appearance"),SlimePet->SlimeEvolution,uint8(3));
    TestTrue(TEXT("Completed poison slime has a stronger green appearance"),SlimePet->SlimeTint().B<.1f);
    TestEqual(TEXT("Approved final poison has exactly eight dark pigments"),SlimePet->SlimePigments->GetInstanceCount(),8);
    TestEqual(TEXT("Approved final poison has exactly thirty air bubbles"),SlimePet->SlimeAir->GetInstanceCount(),30);
    // The transition must originate in the observed poison branch, not another diet.
    CaughtSlime.Evolution=0;CaughtSlime.TrustFeedings=24;SlimePet->UpdateLevel(10);
    CaughtSlime.Evolution=3;CaughtSlime.TrustFeedings=25;SlimePet->UpdateLevel(10);
    TestTrue(TEXT("The final observed feed starts the local gather and release"),SlimePet->EvolutionStartedAt>=0.);
    World->TimeSeconds+=2.;SlimePet->UpdateSlimeVisual();
    TestEqual(TEXT("Evolution settles at the approved final silhouette"),SlimePet->SlimeMaterial->K2_GetScalarParameterValue(TEXT("FinalForm")),1.f);
    TestTrue(TEXT("Small pets scale the internal drift with their visible body"),FMath::IsNearlyEqual(
        SlimePet->SlimeAirMaterial->K2_GetScalarParameterValue(TEXT("MotionScale")),float(SlimePet->SlimeBody->GetComponentScale().GetMin())));
    auto* ViewerSlime=World->SpawnActor<ACelestCompanionActor>();
    ViewerSlime->bSlimePresentation=true;ViewerSlime->SlimeEvolution=3;ViewerSlime->RefreshSize();
    TestTrue(TEXT("A new viewer reconstructs the final look without care counters or replay"),ViewerSlime->EvolutionStartedAt<0.&&ViewerSlime->SlimeAir->GetInstanceCount()==30);
    TestEqual(TEXT("A joining viewer immediately sees the completed body"),ViewerSlime->SlimeMaterial->K2_GetScalarParameterValue(TEXT("FinalForm")),1.f);
    FTransform FirstBubble;ViewerSlime->SlimeAir->GetInstanceTransform(0,FirstBubble,false);
    TestTrue(TEXT("Runtime geometry retains the approved review coordinates"),FirstBubble.GetLocation().Equals(
        FVector(CelestSlimePoison::Air[0].X,CelestSlimePoison::Air[0].Y,CelestSlimePoison::Air[0].Z),1e-5));
    ViewerSlime->RefreshSlimeEvolution();
    TestEqual(TEXT("Repeated replication does not duplicate inclusions"),ViewerSlime->SlimeAir->GetInstanceCount(),30);
    // A remote viewer reconstructs every presentation using only replicated results.
    ViewerSlime->Level=9;ViewerSlime->RefreshSize();
    TestEqual(TEXT("Pet faces are absent below level ten"),ViewerSlime->SlimeMaterial->K2_GetScalarParameterValue(TEXT("FaceVisible")),0.f);
    ViewerSlime->Level=10;ViewerSlime->RefreshSize();
    TestEqual(TEXT("Pet faces appear at level ten"),ViewerSlime->SlimeMaterial->K2_GetScalarParameterValue(TEXT("FaceVisible")),1.f);
    const FVector AdolescentSize=ViewerSlime->SlimeBody->GetComponentScale();
    ViewerSlime->Level=40;ViewerSlime->RefreshSize();
    TestTrue(TEXT("The body containing the face grows again at forty"),ViewerSlime->SlimeBody->GetComponentScale().GetMin()>AdolescentSize.GetMin());
    for(uint8 Form:{uint8(0),uint8(1),uint8(2),uint8(3)})
    {
        ViewerSlime->SlimeEvolution=Form;ViewerSlime->RefreshSlimeEvolution();
        TestFalse(TEXT("Live pet templates never depend on lookdev assets"),ViewerSlime->SlimeMaterial->Parent->GetPathName().Contains(TEXT("Lookdev")));
        TestEqual(TEXT("Water and poison have thirty spatial bubbles"),ViewerSlime->SlimeAir->GetInstanceCount(),Form==1||Form==3?30:0);
        TestEqual(TEXT("Only poison contains dark pigments"),ViewerSlime->SlimePigments->GetInstanceCount(),Form==3?8:0);
        TestEqual(TEXT("Every mature variant has its face"),ViewerSlime->SlimeMaterial->K2_GetScalarParameterValue(TEXT("FaceVisible")),1.f);
    }
    ViewerSlime->SlimeEvolution=2;ViewerSlime->RefreshSlimeEvolution();
    ViewerSlime->UpdateSlimeExpression(false);ViewerSlime->UpdateSlimeVisual(.5f);
    TestFalse(TEXT("Metal plates remain submerged outside combat"),ViewerSlime->SlimeHeadScutes->IsVisible());
    ViewerSlime->UpdateSlimeExpression(true);ViewerSlime->UpdateSlimeVisual(.5f);
    TestTrue(TEXT("Combat forms the metal head plates"),ViewerSlime->SlimeHeadScutes->IsVisible());
    TestEqual(TEXT("Combat face follows confirmed server state"),ViewerSlime->SlimeMaterial->K2_GetScalarParameterValue(TEXT("FaceExpression")),1.f);
    TestTrue(TEXT("Plates inherit body and face growth"),ViewerSlime->SlimeHeadScutes->GetAttachParent()==ViewerSlime->SlimeBody);
    ViewerSlime->UpdateSlimeExpression(false);ViewerSlime->ConfirmFeeding();ViewerSlime->UpdateSlimeVisual(.5f);
    TestEqual(TEXT("Confirmed food produces a happy face"),ViewerSlime->SlimeFaceExpression,uint8(2));
    ViewerSlime->RejectFeeding();
    TestEqual(TEXT("Rejected food produces a short uncomfortable face"),ViewerSlime->SlimeFaceExpression,uint8(3));
    ViewerSlime->UpdateSlimeExpression(true);
    TestEqual(TEXT("Combat takes priority over reactions"),ViewerSlime->SlimeFaceExpression,uint8(1));
    World->TimeSeconds+=3.;ViewerSlime->UpdateSlimeExpression(false);ViewerSlime->UpdateSlimeVisual(.5f);
    TestEqual(TEXT("Expired reactions return to friendly"),ViewerSlime->SlimeFaceExpression,uint8(0));
    TestFalse(TEXT("Metal plates retract after combat"),ViewerSlime->SlimeHeadScutes->IsVisible());
    const auto* FaceResult=FindFProperty<FByteProperty>(ACelestCompanionActor::StaticClass(),TEXT("SlimeFaceExpression"));
    TestTrue(TEXT("Only a compact face result is replicated"),FaceResult&&FaceResult->HasAnyPropertyFlags(CPF_Net));
    ViewerSlime->Destroy();
    for(int32 Frame=0;Frame<=170;++Frame)
    {
        const FVector Form=CelestSlimePoison::EvolutionScale(Frame/100.);
        TestTrue(TEXT("Evolution compression stays finite and positive"),!Form.ContainsNaN()&&Form.GetMin()>.85&&Form.GetMax()<1.1);
    }
    CaughtSlime=BeforeTint;SlimePet->UpdateLevel(CaughtSlime.Level);
    SlimePet->Destroy();CaughtSlime.bSummoned=false;
    TestTrue(TEXT("Slime card moves from formation to inventory"),CelestCompanions::Move(PS->Progress,CaughtSlime.Id,INDEX_NONE,1));
    TestTrue(TEXT("Slime record/card identity is valid after moving"),CelestCompanions::IsValid(PS->Progress));
    // Independent source caps, pauseable time, legacy preservation and no stacked hunger.
    FCelestCompanionRecord Care;Care.Level=9;
    CelestCompanions::AdvanceHunger(Care,3600000);
    TestEqual(TEXT("Juvenile timer does not run below level ten"),Care.HungerMilliseconds,0);
    Care.Level=10;
    for(int32 I=0;I<250;++I)CelestCompanions::AwardTrustKill(Care);
    TestEqual(TEXT("Two hundred participating kills cap their source at fifty percent"),Care.Trust,50);
    TestEqual(TEXT("Kill counter saturates at two hundred"),Care.TrustKills,200);
    for(int32 I=0;I<25;++I)
    {
        CelestCompanions::AdvanceHunger(Care,3599999);
        TestFalse(TEXT("Feeding cannot advance trust before a complete hour"),CelestCompanions::Feed(Care));
        CelestCompanions::AdvanceHunger(Care,1);
        TestTrue(TEXT("One completed summoned hour allows one feeding"),CelestCompanions::Feed(Care));
        TestFalse(TEXT("Repeated feeding never stacks trust without another hour"),CelestCompanions::Feed(Care));
    }
    TestEqual(TEXT("Twenty five feedings supply the remaining fifty percent"),Care.Trust,100);
    CelestCompanions::AdvanceHunger(Care,7200000);
    TestEqual(TEXT("Missed feeding accumulates no hunger debt"),Care.HungerMilliseconds,3600000);
    TestFalse(TEXT("After twenty five feedings all hunger hints stop"),CelestCompanions::WantsHungerHint(Care));
    TestTrue(TEXT("Feeding remains optional after its trust cap"),CelestCompanions::Feed(Care));
    TestEqual(TEXT("Optional feeding never exceeds the source cap"),Care.TrustFeedings,25);
    FCelestCompanionRecord Legacy;Legacy.Trust=83;CelestCompanions::InitializeCare(Legacy);
    CelestCompanions::AwardTrustKill(Legacy);
    TestEqual(TEXT("Legacy trust above fifty is preserved"),Legacy.Trust,83);
    TestTrue(TEXT("Migrated care remains valid"),CelestCompanions::ValidCare(Legacy));
    {
        const FString NormalCareCommandLine=FCommandLine::Get();
        FCommandLine::Set(*(NormalCareCommandLine+TEXT(" -CelestPetCareTestMinute")));
        TestEqual(TEXT("Opt-in pet test timing is exactly one minute"),CelestCompanions::ActiveHungerIntervalMilliseconds(),60000);
        for(const TCHAR* Species:{TEXT("world-gray-wolf"),TEXT("world-blue-slime")})
        {
            FCelestCompanionRecord MinutePet;MinutePet.Level=10;MinutePet.Variant=Species;
            CelestCompanions::AdvanceHunger(MinutePet,59999);
            TestFalse(TEXT("Test hunger never arrives early"),CelestCompanions::IsHungry(MinutePet));
            CelestCompanions::AdvanceHunger(MinutePet,1);
            TestTrue(TEXT("Both wolf and slime become hungry at sixty seconds"),CelestCompanions::IsHungry(MinutePet));
            const TCHAR* Food=MinutePet.Variant==TEXT("world-gray-wolf")?TEXT("test-pet-meat"):TEXT("berries");
            TestTrue(TEXT("Species food is accepted at the minute boundary"),CelestCompanions::FeedFood(MinutePet,Food));
            TestEqual(TEXT("Feeding resets the test interval"),MinutePet.HungerMilliseconds,0);
        }
        FCelestCompanionRecord ExistingHunger;ExistingHunger.Level=15;ExistingHunger.HungerMilliseconds=180000;
        CelestCompanions::AdvanceHunger(ExistingHunger,100);
        TestTrue(TEXT("A saved elapsed minute is already hungry in test mode"),CelestCompanions::IsHungry(ExistingHunger));
        TestEqual(TEXT("Enabling the test does not erase older elapsed time"),ExistingHunger.HungerMilliseconds,180000);
        FCommandLine::Set(*NormalCareCommandLine);
        TestEqual(TEXT("Normal timing is still one hour"),CelestCompanions::ActiveHungerIntervalMilliseconds(),3600000);
    }
    for(int32 Frame=0;Frame<=116;++Frame)
    {
        const auto Pose=CelestCompanions::FeedingPose(Frame/100.);
        TestTrue(TEXT("The feeding jump stays above the ground with positive scale"),Pose.Height>=0.&&Pose.Scale.GetMin()>0.);
        TestTrue(TEXT("The soft feeding sheen remains bounded"),Pose.Glow>=0.&&Pose.Glow<=1.);
        TestTrue(TEXT("The feeding deformation preserves volume"),FMath::IsNearlyEqual(Pose.Scale.X*Pose.Scale.Y*Pose.Scale.Z,1.,1e-6));
    }
    TestTrue(TEXT("A successful feeding has one higher jump"),CelestCompanions::FeedingPose(.51).Height>51.);
    TestTrue(TEXT("The reaction returns exactly to rest"),CelestCompanions::FeedingPose(1.16).Scale.Equals(FVector(1.))&&CelestCompanions::FeedingPose(1.16).Height==0.);
    for(const TCHAR* Name:{TEXT("CareVersion"),TEXT("TrustKills"),TEXT("TrustFeedings"),TEXT("HungerMilliseconds"),TEXT("LegacyTrust"),
        TEXT("LockedDiet"),TEXT("BerryFeedings"),TEXT("IronFeedings"),TEXT("PoisonFeedings")})
    {
        const auto* Property=FindFProperty<FProperty>(FCelestCompanionRecord::StaticStruct(),Name);
        TestTrue(TEXT("Care execution and persistence fields never replicate"),Property&&Property->HasAnyPropertyFlags(CPF_RepSkip));
    }
    const TSet<FName> ClientPetFields={TEXT("Id"),TEXT("Variant"),TEXT("Name"),TEXT("Level"),TEXT("FormationSlot"),
        TEXT("Experience"),TEXT("Skillpoints"),TEXT("Trust"),TEXT("ExperienceToNext"),TEXT("Evolution")};
    const TSet<FName> DedicatedPetFields={TEXT("bSummoned"),TEXT("CareVersion"),TEXT("TrustKills"),TEXT("TrustFeedings"),
        TEXT("HungerMilliseconds"),TEXT("LegacyTrust"),TEXT("LockedDiet"),TEXT("BerryFeedings"),TEXT("IronFeedings"),TEXT("PoisonFeedings")};
    for(TFieldIterator<FProperty> It(FCelestCompanionRecord::StaticStruct());It;++It)
    {
        TestTrue(TEXT("Every companion field has an explicit replication consumer or exclusion"),
            ClientPetFields.Contains(It->GetFName())||DedicatedPetFields.Contains(It->GetFName()));
        TestEqual(TEXT("Companion replication matches the field contract"),It->HasAnyPropertyFlags(CPF_RepSkip),DedicatedPetFields.Contains(It->GetFName()));
    }
    PS->Progress.Companions.Reset();PS->Progress.Inventory.Entries.Reset();PS->Progress.Inventory.StorageEntries.Reset();
    PS->Progress.Inventory.Toolbar.Init(FString{},10);
    FCelestItemDefinition Meat;Meat.Key=TEXT("test-pet-meat");Meat.Name=TEXT("Fleisch");Meat.StackLimit=500;
    for(int32 Diet=1;Diet<=3;++Diet)
    {
        FCelestCompanionRecord Developing;Developing.Variant=TEXT("world-blue-slime");Developing.Level=75;
        auto Offer=[&](const TCHAR* Food)
        {CelestCompanions::AdvanceHunger(Developing,3600000);return CelestCompanions::FeedFood(Developing,Food);};
        for(int32 I=0;I<4;++I){Offer(TEXT("berries"));Offer(TEXT("iron-ore"));Offer(TEXT("poison-mushroom"));}
        TestEqual(TEXT("Mixed foods below five never grant feeding trust"),Developing.Trust,0);
        TestEqual(TEXT("Mixed foods below five do not lock a direction"),Developing.LockedDiet,0);
        const TCHAR* Chosen=Diet==1?TEXT("berries"):Diet==2?TEXT("iron-ore"):TEXT("poison-mushroom");
        TestTrue(TEXT("Fifth matching food locks its direction"),Offer(Chosen));
        TestEqual(TEXT("The first five matching feedings grant ten percent"),Developing.Trust,10);
        TestEqual(TEXT("The direction matches the first food to five"),Developing.LockedDiet,Diet);
        TestTrue(TEXT("Other hidden food counters are discarded"),Developing.BerryFeedings==0&&Developing.IronFeedings==0&&Developing.PoisonFeedings==0);
        CelestCompanions::AdvanceHunger(Developing,3600000);
        TestFalse(TEXT("Locked slime rejects other food"),CelestCompanions::FeedFood(Developing,Diet==1?TEXT("iron-ore"):TEXT("berries")));
        TestTrue(TEXT("Rejected food never resets hunger"),CelestCompanions::IsHungry(Developing));
        for(int32 I=5;I<25;++I)TestTrue(TEXT("Selected food progresses to evolution"),Offer(Chosen));
        TestEqual(TEXT("Twenty five matching feedings evolve into the selected form"),Developing.Evolution,Diet);
        TestEqual(TEXT("Evolution retains the pet level even when delayed"),Developing.Level,75);
        TestEqual(TEXT("The entire feeding source gives fifty percent trust"),Developing.Trust,50);
        TestTrue(TEXT("All three development paths satisfy the save contract"),CelestCompanions::ValidCare(Developing));
        Offer(Chosen);TestEqual(TEXT("Further feeding never causes another evolution"),Developing.Evolution,Diet);
    }
    PS->Progress.Inventory.Definitions.Add(Meat);
    TestTrue(TEXT("Feeding wolf is created"),CelestCompanions::Catch(PS->Progress,TEXT("world-gray-wolf")));
    auto& FeedingWolf=PS->Progress.Companions[0];FeedingWolf.Level=10;FeedingWolf.bSummoned=true;
    auto* CareActor=World->SpawnActor<ACelestCompanionActor>(FVector(5580,-1000,300),FRotator::ZeroRotator,SlimeParams);
    CareActor->Configure(FeedingWolf,Tamer,0);
    World->TimeSeconds+=1800;CareActor->UpdateCareClock();
    const int32 HalfHour=FeedingWolf.HungerMilliseconds;
    TestTrue(TEXT("Summoned online time advances the persisted timer"),HalfHour>=1799999&&HalfHour<=1800001);
    CareActor->Destroy();
    World->TimeSeconds+=7200;
    CareActor=World->SpawnActor<ACelestCompanionActor>(FVector(5580,-1000,300),FRotator::ZeroRotator,SlimeParams);
    CareActor->Configure(FeedingWolf,Tamer,0);CareActor->UpdateCareClock();
    TestEqual(TEXT("Time without a summoned actor does not advance hunger"),FeedingWolf.HungerMilliseconds,HalfHour);
    World->TimeSeconds+=1801;CareActor->UpdateCareClock();
    TestTrue(TEXT("Timer resumes and reaches hunger"),CelestCompanions::IsHungry(FeedingWolf));
    CareActor->UpdateHungerHint(true);
    TestTrue(TEXT("An idle hungry pet starts its subtle gesture"),CareActor->HungerHintStartedAt>=0);
    TestEqual(TEXT("Gesture begins on the ground"),CareActor->HungerHopOffset(CareActor->HungerHintStartedAt),0.);
    TestTrue(TEXT("First hop is visible"),CareActor->HungerHopOffset(CareActor->HungerHintStartedAt+.275)>17.9);
    TestTrue(TEXT("Second hop is visible"),CareActor->HungerHopOffset(CareActor->HungerHintStartedAt+.975)>17.9);
    TestTrue(TEXT("Feeding stack can be prepared"),PS->Progress.Inventory.AddItem(Meat.Key,2));
    const FString FoodId=PS->Progress.Inventory.Entries.Last().InstanceId;
    const int32 FeedRevision=PS->Progress.Inventory.Revision;
    Mode->FeedCompanion(PC,FeedingWolf.Id,FoodId,FeedRevision-1);
    TestEqual(TEXT("Stale feeding cannot consume food"),PS->Progress.Inventory.Entries.Last().Amount,2);
    TestEqual(TEXT("Rejected feeding has no success animation"),CareActor->FeedingStartedAt,-1.);
    Mode->FeedCompanion(PC,FeedingWolf.Id,FoodId,FeedRevision);
    TestEqual(TEXT("Valid feeding consumes exactly one food"),PS->Progress.Inventory.Entries.Last().Amount,1);
    TestEqual(TEXT("Valid feeding supplies two percent trust"),FeedingWolf.Trust,2);
    TestEqual(TEXT("Feeding resets the timer"),FeedingWolf.HungerMilliseconds,0);
    TestEqual(TEXT("Feeding ends the current hunger gesture"),CareActor->HungerHintStartedAt,-1.);
    TestEqual(TEXT("Only confirmed feeding starts the shared reaction"),CareActor->FeedingStartedAt,World->GetTimeSeconds());
    const double ConfirmedFeedingStart=CareActor->FeedingStartedAt;
    Mode->FeedCompanion(PC,FeedingWolf.Id,FoodId,FeedRevision);
    TestEqual(TEXT("Duplicate feeding cannot consume another item"),PS->Progress.Inventory.Entries.Last().Amount,1);
    TestEqual(TEXT("Duplicate feeding cannot restart the visual reaction"),CareActor->FeedingStartedAt,ConfirmedFeedingStart);
    CareActor->Destroy();
    Merchant->SetActorLocation(Tamer->GetActorLocation()+FVector(100,0,0));
    Mode->OpenMerchant(PC,Merchant);
    PS->Progress.Inventory.Gold=20;
    const int32 PurchaseRevision=PS->Progress.Inventory.Revision;
    Mode->BuyPetMeat(PC,1,PurchaseRevision);
    TestEqual(TEXT("Merchant sells meat at ten gold per unit"),PS->Progress.Inventory.Gold,int64(10));
    Mode->BuyPetMeat(PC,1,PurchaseRevision);
    TestEqual(TEXT("Replayed purchase cannot deduct gold twice"),PS->Progress.Inventory.Gold,int64(10));
    Mode->BuyPetMeat(PC,2,PS->Progress.Inventory.Revision);
    TestEqual(TEXT("Unaffordable purchase changes nothing"),PS->Progress.Inventory.Gold,int64(10));
    for(int32 Kind=0;Kind<4;++Kind)
    {
        auto* Node=World->SpawnActor<ACelestResourceNode>(Tamer->GetActorLocation()+FVector(0,100,0),FRotator::ZeroRotator);
        Node->Configure(Kind);
        FCelestItemDefinition Resource;Resource.Key=Node->ItemKey();Resource.StackLimit=500;
        PS->Progress.Inventory.Definitions.Add(Resource);
        const int32 HarvestRevision=PS->Progress.Inventory.Revision;
        Mode->HarvestResource(PC,Node,HarvestRevision);
        TestFalse(TEXT("A successful harvest depletes the shared node"),Node->IsAvailable());
        const int32 AfterHarvest=PS->Progress.Inventory.Revision;
        Mode->HarvestResource(PC,Node,AfterHarvest);
        TestEqual(TEXT("Another collector cannot duplicate an exhausted resource"),PS->Progress.Inventory.Revision,AfterHarvest);
        if(Kind==3)TestFalse(TEXT("Harvested berry bush remains visible without its berries"),Node->IsHidden());
        TestTrue(TEXT("Every test resource respawns after thirty seconds"),FMath::IsNearlyEqual(World->GetTimerManager().GetTimerRemaining(Node->RespawnTimer),30.f,.01f));
        Node->RespawnResource();
        TestTrue(TEXT("Respawn restores the shared resource"),Node->IsAvailable());
        Node->SetActorLocation(Tamer->GetActorLocation()+FVector(0,1000,0));
        Mode->HarvestResource(PC,Node,AfterHarvest);
        TestTrue(TEXT("Out-of-range harvesting never depletes the node"),Node->IsAvailable());
        Node->SetActorLocation(Tamer->GetActorLocation()+FVector(0,100,0));
        const auto BeforeFullBag=PS->Progress.Inventory;
        while(PS->Progress.Inventory.Entries.Num()<FCelestInventoryState::Capacity)
            if(!PS->Progress.Inventory.AddItem(TEXT("item-x"),1))break;
        // Remove the existing resource stack so a full inventory cannot accept another unit.
        for(auto& Entry:PS->Progress.Inventory.Entries)
            if(Entry.DefinitionId==Resource.Key)Entry.Amount=Resource.StackLimit;
        Mode->HarvestResource(PC,Node,PS->Progress.Inventory.Revision);
        TestTrue(TEXT("Full inventory does not consume a gathering opportunity"),Node->IsAvailable());
        PS->Progress.Inventory=BeforeFullBag;
        Node->Destroy();
    }
    World->DestroyWorld(false);return true;
}
#endif
