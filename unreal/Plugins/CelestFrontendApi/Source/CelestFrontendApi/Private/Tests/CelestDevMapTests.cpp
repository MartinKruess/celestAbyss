#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestDpsMeter.h"
#include "CelestTrainingTarget.h"
#include "CelestDevMonster.h"
#include "CelestDevSlime.h"
#include "CelestDevGoblin.h"
#include "CelestDevMap.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "CelestSlimeMotion.inl"
#include "CelestCharacter.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestCombatHit.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Engine/DamageEvents.h"
#include "TimerManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestDevMapTest,"Celest.DevMap.CombatFixtures",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestDevMapTest::RunTest(const FString&)
{
    FCelestDpsMeter One,Two;One.Add(10,100);One.Add(11,60);Two.Add(11,700);
    TestEqual(TEXT("Direct and periodic hits sum into own meter"),One.Total,160.);
    TestEqual(TEXT("Other player's damage remains separate"),Two.Total,700.);
    TestEqual(TEXT("DPS excludes idle time since the last hit"),One.Dps(12),160.);
    One.Add(12,80);TestEqual(TEXT("DPS uses damage divided by first-to-last-hit duration"),One.Dps(12),120.);
    TestFalse(TEXT("Exactly three seconds without damage ends the series"),One.Active(15));
    TestEqual(TEXT("Ended series retains its total"),One.Total,240.);
    TestEqual(TEXT("Ended series retains its DPS"),One.Dps(15),120.);
    TestEqual(TEXT("Walking to the target or waiting minutes never changes the display"),One.Text(10000),One.Text(12));
    TestEqual(TEXT("Ended series duration stays frozen"),One.Duration(10000),2.);
    One.Add(15,40);TestEqual(TEXT("First hit after the timeout starts from zero"),One.Total,40.);TestEqual(TEXT("New series has a new start"),One.Started,15.);
    One.Add(15.1,-1);TestEqual(TEXT("Invalid damage never replaces the result"),One.Total,40.);
    One.Add(17,60);TestEqual(TEXT("Hit within three seconds extends the current series"),One.Total,100.);
    One.Add(20,7);TestEqual(TEXT("Hit exactly at the three-second boundary starts a new series"),One.Total,7.);
    auto* MapPackage=CreatePackage(TEXT("/Temp/CelestDevMonsterTest/Lvl_ThirdPerson"));
    auto* W=UWorld::CreateWorld(EWorldType::Game,false,NAME_None,MapPackage);W->TimeSeconds=10;
    auto* Block=W->SpawnActor<ACelestTrainingTarget>(FVector(-1100,3700,100),FRotator::ZeroRotator);
    Block->SetTargetNumber(40);Block->ConfigureDpsTarget();
    TestTrue(TEXT("Damage block derives its two-metre size from the existing replicated fixture identity"),Block->GetActorScale3D().Equals(FVector(2)));
    FCelestDamageEvent TrainingHit;
    TrainingHit.HitEffects.ArmorIgnoreFraction = 1.;
    int32 DummyIndex = 0;
    for (int32 Number : {2, 42, 43})
    {
        auto* Dummy = W->SpawnActor<ACelestTrainingTarget>(FVector(-3500 + DummyIndex++ * 300, 1300, 50), FRotator::ZeroRotator);
        Dummy->SetTargetNumber(Number);
        Dummy->ConfigureDpsTarget();
        const double Start = Number == 2 ? 100000. : Number == 42 ? 50000. : 4000.;
        TestEqual(TEXT("Profile shares the same maximum HP"), Dummy->MaxHealth, 100000.);
        TestEqual(TEXT("Profile starts at its configured HP"), Dummy->Health, Start);
        Dummy->TakeDamage(200, TrainingHit, nullptr, nullptr);
        TestEqual(TEXT("Only full-health dummy holds its HP on ordinary hits"), Dummy->Health, Number == 2 ? Start : Start - 200.);
        Dummy->TakeDamage(Start + 500, TrainingHit, nullptr, nullptr);
        TestEqual(TEXT("Depleting hit resets immediately"), Dummy->Health, Start);
        TestTrue(TEXT("Follow-up always sees a living target"), Dummy->IsAlive());
        TestEqual(TEXT("Overkill counted without clamping to remaining HP"), Dummy->Hits.TotalDamage, Start + 700.);
        Dummy->TakeDamage(Start, TrainingHit, nullptr, nullptr);
        TestEqual(TEXT("Exact depletion also resets"), Dummy->Health, Start);
        if (Number == 2)
        {
            for (int32 AttackerLevel : {1, 50, 65})
            {
                const auto Hit = CelestCombat::HitEvent({1000., 0.}, AttackerLevel);
                TestEqual(TEXT("Full dummy mitigates 55% at each attacker level"),
                    Dummy->TakeDamage(1000.f, Hit, nullptr, nullptr), 450.f);
            }
            FCelestDebuffSpec Shred;
            Shred.Key = Shred.Group = TEXT("trainingArmorTest");
            Shred.Kind = TEXT("stat");
            Shred.Stat = TEXT("physicalDefense");
            Shred.Value = .05;
            Shred.Seconds = 10.;
            TestTrue(TEXT("Apply five percent armor shred"), Dummy->ApplyDebuffEffect(19, Block, nullptr, Shred));
            for (int32 AttackerLevel : {65, 1, 50})
            {
                const auto Hit = CelestCombat::HitEvent({1000., 0.}, AttackerLevel);
                TestEqual(TEXT("Shred uses the current attacker's armor baseline"),
                    Dummy->TakeDamage(1000.f, Hit, nullptr, nullptr), 512.5f);
            }
        }
    }
    auto* FloorActor=W->SpawnActor<AActor>();auto* Floor=NewObject<UBoxComponent>(FloorActor);FloorActor->SetRootComponent(Floor);Floor->InitBoxExtent({6000,3000,10});Floor->SetCollisionProfileName(TEXT("BlockAll"));Floor->RegisterComponent();FloorActor->SetActorLocation({3000,0,-10});
    auto* C=W->SpawnActor<ACelestCharacter>(FVector(3500,200,96),FRotator::ZeroRotator);
    auto* PC=W->SpawnActor<ACelestPlayerController>();auto* S=W->SpawnActor<ACelestPlayerState>();PC->SetPlayerState(S);PC->Possess(C);C->SetPlayerState(S);
    S->bCharacterLoaded=true;S->Progress.Level=43;S->Health=CelestStats::ClampVital(10000,10000);S->Character.ClassKey=TEXT("hunter");
    FCelestStatValue Accuracy;Accuracy.Key=TEXT("accuracy");Accuracy.Value=350;S->Stats.Values.Add(Accuracy);
    auto* Neutral=W->SpawnActor<ACelestDevMonster>(FVector(3500,0,52),FRotator::ZeroRotator);Neutral->Configure(false,3);
    TestEqual(TEXT("Monster is level fifty"),Neutral->Level,50);TestEqual(TEXT("Wolf growth provides 2778 HP"),Neutral->Health,2778.);
    Neutral->StepAi();TestEqual(TEXT("Neutral monster ignores a nearby player"),Neutral->Behavior,ECelestDevMonsterState::Idle);
    FDamageEvent Hit;C->SetActorLocation({1800,200,96});
    TestEqual(TEXT("Safe town cannot be used to shoot monsters without retaliation"),Neutral->TakeDamage(100,Hit,PC,C),0.f);TestEqual(TEXT("Town attacks leave health unchanged"),Neutral->Health,2778.);
    C->SetActorLocation({3500,200,96});Neutral->TakeDamage(100,Hit,PC,C);
    TestEqual(TEXT("Damaging a neutral monster starts combat"),Neutral->Behavior,ECelestDevMonsterState::Chasing);
    TestEqual(TEXT("Combat records the current monster position as leash origin"),Neutral->EngagementOrigin,Neutral->GetActorLocation());
    C->SetActorLocation({3500,500,96});const FVector Before=Neutral->GetActorLocation();Neutral->StepAi();
    TestTrue(TEXT("Chasing moves toward the player on the floor"),Neutral->GetActorLocation().Y>Before.Y);
    for(int32 I=0;I<8;++I){W->TimeSeconds+=.1;Neutral->StepAi();}
    C->SetActorLocation({1800,500,96});Neutral->StepAi();
    TestEqual(TEXT("Entering town ends combat even inside thirty metres"),Neutral->Behavior,ECelestDevMonsterState::Returning);
    const double ReturningHealth=Neutral->Health;TestEqual(TEXT("Returning monster ignores further hits"),Neutral->TakeDamage(100,Hit,PC,C),0.f);
    Neutral->StepAi();TestTrue(TEXT("Returning heals quickly"),Neutral->Health>=ReturningHealth);
    C->SetActorLocation({4000,400,96});
    if(!W->GetPlayerControllerIterator())W->AddController(PC);
    auto* Aggressive=W->SpawnActor<ACelestDevMonster>(FVector(4200,400,52),FRotator::ZeroRotator);Aggressive->Configure(true,4);Aggressive->StepAi();
    TestEqual(TEXT("Red monster acquires a nearby visible living player"),Aggressive->Behavior,ECelestDevMonsterState::Chasing);
    C->SetActorLocation({7500,400,96});Aggressive->StepAi();
    TestEqual(TEXT("Thirty-metre leash returns monster outside town too"),Aggressive->Behavior,ECelestDevMonsterState::Returning);
    auto* Dead=W->SpawnActor<ACelestDevMonster>(FVector(4300,-800,52),FRotator::ZeroRotator);Dead->Configure(false,5);auto Lethal=CelestCombat::HitEvent({1e6,0},43);Dead->TakeDamage(1e6,Lethal,nullptr,nullptr);
    TestTrue(TEXT("Test monster can be killed"),Dead->bDead);Dead->RespawnCreature();
    TestFalse(TEXT("Respawn restores living state"),Dead->bDead);TestEqual(TEXT("Respawn restores full wolf health"),Dead->Health,2778.);TestEqual(TEXT("Respawn clears combat target"),Dead->Behavior,ECelestDevMonsterState::Idle);
    TestEqual(TEXT("Respawn returns to the configured spawn point"),Dead->GetActorLocation(),FVector(4300,-800,52));
    auto* Slime=W->SpawnActor<ACelestDevSlime>(FVector(5000,-800,52),FRotator::ZeroRotator);Slime->Configure(false,5);
    TestEqual(TEXT("Only the replacement uses level 65"),Slime->Level,65);
    TestEqual(TEXT("User's 48 HP grows through the shared curve"),Slime->MaxHealth,2702.);
    TestTrue(TEXT("Approved attack uses the same 64 growth steps"),FMath::IsNearlyEqual(Slime->BasePhysicalAttack(),8.*FMath::Pow(1.04,64.),1e-6));
    TestTrue(TEXT("Physical defense uses approved 3.7 base"),FMath::IsNearlyEqual(Slime->PhysicalDefense,3.7*FMath::Pow(1.04,64.),1e-6));
    TestTrue(TEXT("Magical defense uses approved 2.1 base"),FMath::IsNearlyEqual(Slime->MagicalDefense,2.1*FMath::Pow(1.04,64.),1e-6));
    TestEqual(TEXT("Attack speed does not grow with level"),Slime->BaseAttackSpeed(),.65);
    TestEqual(TEXT("Wolf kill reward uses the existing level-50 reference"),Neutral->ExperienceReward,int64(122));

    const auto AddMazeSurface = [&](FVector Location, FRotator Rotation, FName CollisionProfile)
    {
        auto* Actor = W->SpawnActor<AActor>();
        auto* Box = NewObject<UBoxComponent>(Actor);
        Actor->SetRootComponent(Box);
        Box->InitBoxExtent({600., 350., 10.});
        Box->SetCollisionProfileName(CollisionProfile);
        Box->RegisterComponent();
        Actor->SetActorLocationAndRotation(Location, Rotation);
    };
    AddMazeSurface({-2000., 6500., -10.}, {9., 0., 0.}, TEXT("BlockAllDynamic"));
    AddMazeSurface({-2000., 6500., 400.}, {9., 0., 0.}, TEXT("BlockAll"));
    const auto MazeSpawn = CelestDevMap::FindMazeGoblinSpawn(*W, {-2000., 6500., 0.});
    if (TestTrue(TEXT("The marked maze floor is found despite a blocking roof"), MazeSpawn.IsSet()))
    {
        TestTrue(TEXT("The Goblin spawns below the roof with clearance above the sloped floor"),
            MazeSpawn->Z > 60. && MazeSpawn->Z < 70.);
        auto* MazeGoblin = W->SpawnActor<ACelestDevGoblin>(MazeSpawn.GetValue(), FRotator::ZeroRotator);
        if (TestNotNull(TEXT("Maze goblin spawns on the slope"), MazeGoblin))
        {
            MazeGoblin->ConfigureMazeFixture(6);
            C->SetActorLocation({-1720., 6500., 140.}, false);
            MazeGoblin->Engage(PC);
            MazeGoblin->StepAi();
            TestTrue(TEXT("The maze Goblin can take an uphill step"), MazeGoblin->GetActorLocation().X > MazeSpawn->X + 10.);
            C->SetActorLocation({-2280., 6500., 55.}, false);
            const FVector Uphill = MazeGoblin->GetActorLocation();
            MazeGoblin->StepAi();
            TestTrue(TEXT("The maze Goblin can take a downhill step"), MazeGoblin->GetActorLocation().X < Uphill.X - 10.);
        }
    }
    auto* Goblin=W->SpawnActor<ACelestDevGoblin>(FVector(4450,1000,52),FRotator::ZeroRotator);
    if (TestNotNull(TEXT("Forest goblin can spawn in the arena"),Goblin))
    {
        Goblin->Configure(false,4);
        TestFalse(TEXT("Forest goblin does not tame into a wolf"),Goblin->IsTamable());
        TestEqual(TEXT("Forest goblin uses the existing arena health"),Goblin->MaxHealth,Neutral->MaxHealth);
        auto* Body=Goblin->FindComponentByClass<USkeletalMeshComponent>();
        if (TestTrue(TEXT("Forest goblin has its rigged mesh"),Body && Body->GetSkeletalMeshAsset()))
        {
            TestFalse(TEXT("The old box is hidden"),Goblin->GetRootComponent()->IsVisible());
            TestTrue(TEXT("The test creature keeps a collision surface"),Goblin->GetRootComponent()->IsQueryCollisionEnabled());
            TestEqual(TEXT("Only the arena collider handles collision"),Body->GetCollisionEnabled(),ECollisionEnabled::NoCollision);
            TestTrue(TEXT("The rig has a right hand knife mount"),Body->DoesSocketExist(TEXT("weapon_r")));
            TestTrue(TEXT("The rig origin is on the floor"),FMath::IsNearlyZero(Body->GetComponentLocation().Z,.1));
        }
        C->SetActorLocation(FVector(4550,1000,96),false);
        Goblin->Engage(PC);
        W->TimeSeconds+=.6;
        const double BeforeKnife=S->Health.Current;
        Goblin->StepAi();
        TestEqual(TEXT("Starting the knife swing does not deal damage"),S->Health.Current,BeforeKnife);
        Goblin->Accuracy=350;
        W->TimeSeconds+=.52;
        Goblin->StepAi();
        const double AfterKnife=S->Health.Current;
        TestTrue(TEXT("The dedicated resolves the knife strike at contact"),AfterKnife<BeforeKnife);
        Goblin->StepAi();
        TestEqual(TEXT("A knife swing hits at most once"),S->Health.Current,AfterKnife);
    }
    TestEqual(TEXT("Slime uses half of the level-65 reference"),Slime->ExperienceReward,int64(214));
    TestTrue(TEXT("The blue slime is tamable"),Slime->IsTamable());
    TestEqual(TEXT("The blue slime resolves its own pet species"),FString(Slime->TamingVariant()),FString(TEXT("world-blue-slime")));
    TestFalse(TEXT("Slime does not award a gray wolf on taming"),Slime->IsGrayWolfTamingFixture());
    TestTrue(TEXT("Approved slime mesh is installed"),Slime->SlimeBody->GetStaticMesh()!=nullptr);
    TestNotNull(TEXT("Approved jelly material is installed"),Slime->SlimeBody->GetMaterial(0));
    Slime->Accuracy=350; // Guaranteed hit without stochastic regression failures.
    C->SetActorLocation({5000,-700,96});Slime->Engage(PC);
    W->TimeSeconds+=1.;const double BeforeContact=S->Health.Current;Slime->StepAi();
    TestTrue(TEXT("Attack starts its replicated visual phase"),Slime->AttackStartedAt>=0);
    TestEqual(TEXT("Windup never deals damage immediately"),S->Health.Current,BeforeContact);
    const double Start=Slime->AttackStartedAt;
    W->TimeSeconds=Start+.7;Slime->StepAi();
    TestTrue(TEXT("Dedicated contact applies the slime attack"),S->Health.Current<BeforeContact);
    const double AfterContact=S->Health.Current;Slime->StepAi();
    TestEqual(TEXT("Repeated update cannot apply a second contact"),S->Health.Current,AfterContact);
    W->TimeSeconds=Start+1.6;Slime->StepAi();
    // Interrupt the following windup by moving the target outside melee range.
    C->SetActorLocation({5000,100,96});W->TimeSeconds+=.7;Slime->StepAi();
    TestEqual(TEXT("Target leaving melee cancels queued damage"),S->Health.Current,AfterContact);
    FVector Offset,Scale;double Dent=0;
    CelestSlimeMotion::Evaluate(1.,Offset,Scale,Dent);
    TestTrue(TEXT("Approved rebound returns exactly home"),Offset.Equals(FVector(0,0,.25),1e-6));
    TestTrue(TEXT("Rebound restores the original shape"),Scale.Equals(FVector(1),1e-6));
    CelestSlimeMotion::Evaluate(.8/1.8,Offset,Scale,Dent);
    TestTrue(TEXT("Front dent peaks at contact"),Dent>.99);
    Slime->TakeDamage(1e6,Lethal,nullptr,nullptr);TestTrue(TEXT("Slime can die"),Slime->bDead);
    TestTrue(TEXT("Death collapse has a synchronized start"),Slime->DeathStartedAt>=0);
    Slime->RespawnCreature();TestEqual(TEXT("Slime respawns with its own full health"),Slime->Health,2702.);
    TestEqual(TEXT("Respawn clears death presentation"),Slime->DeathStartedAt,-1.);
    W->DestroyWorld(false);return true;
}
#endif
