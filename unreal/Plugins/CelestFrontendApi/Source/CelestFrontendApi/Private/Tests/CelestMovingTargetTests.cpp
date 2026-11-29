#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestTrainingTarget.h"
#include "CelestMagicProjectile.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestMovingTargetTest,"Celest.MovingTarget.Core",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestMovingTargetTest::RunTest(const FString&)
{
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    auto* Static=World->SpawnActor<ACelestTrainingTarget>(FVector(2000,0,100),FRotator::ZeroRotator);
    const FVector StaticHome=Static->GetActorLocation();
    Static->OnProjectileLaunchedFrom(StaticHome-FVector(300,0,0));Static->Tick(.5f);
    TestTrue(TEXT("Ordinary target does not move in response to a shot"),Static->GetActorLocation().Equals(StaticHome,.01));
    // Reproduce the live-map failure: the scripted cube starts in contact with
    // overlapping floor collision. Its own slide must not be swept against it.
    auto* Floor=World->SpawnActor<AActor>();auto* FloorCollision=NewObject<UBoxComponent>(Floor);
    Floor->SetRootComponent(FloorCollision);FloorCollision->InitBoxExtent(FVector(1000,1000,10));
    FloorCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);FloorCollision->SetCollisionResponseToAllChannels(ECR_Block);
    FloorCollision->RegisterComponent();Floor->SetActorLocation(FVector(0,0,90));
    auto* Target=World->SpawnActor<ACelestTrainingTarget>(FVector(0,0,100),FRotator::ZeroRotator);
    Target->ConfigureProjectileMovementTest();
    const FVector Home=Target->GetActorLocation();
    TestTrue(TEXT("Moving fixture replicates its movement"),Target->IsReplicatingMovement());
    Target->OnProjectileLaunchedFrom(Home-FVector(300,0,0));
    TestTrue(TEXT("Release begins a slide without teleporting first"),Target->GetActorLocation().Equals(Home,.01));
    Target->Tick(.25f);
    TestTrue(TEXT("Halfway through slide target moved one metre away from shooter"),Target->GetActorLocation().Equals(Home+FVector(100,0,0),.01));
    TestTrue(TEXT("Scripted slide retains collision for projectile hits"),Cast<UPrimitiveComponent>(Target->GetRootComponent())->GetCollisionResponseToChannel(ECC_WorldDynamic)==ECR_Block);
    Target->OnProjectileLaunchedFrom(Home-FVector(300,0,0));Target->Tick(.25f);
    TestTrue(TEXT("Second shot during a slide cannot extend the two-metre move"),Target->GetActorLocation().Equals(Home+FVector(200,0,0),.01));
    Target->Tick(.5f);
    TestTrue(TEXT("Fixture waits at retreated point for projectile observation"),Target->GetActorLocation().Equals(Home+FVector(200,0,0),.01));
    Target->Tick(1.5f);Target->Tick(.5f);
    TestTrue(TEXT("Fixture returns to its original point for repeatable shots"),Target->GetActorLocation().Equals(Home,.01));
    Target->OnProjectileLaunchedFrom(Home+FVector(0,300,0));Target->Tick(.5f);
    TestTrue(TEXT("Retreat direction follows shooter position rather than a fixed world axis"),Target->GetActorLocation().Equals(Home+FVector(0,-200,0),.01));
    auto* Side=World->SpawnActor<ACelestTrainingTarget>(FVector(0,1000,100),FRotator::ZeroRotator);
    const FVector SideHome=Side->GetActorLocation();Side->ConfigureProjectileMovementTest(true);
    Side->OnProjectileLaunchedFrom(SideHome-FVector(300,0,0));Side->Tick(.5f);
    TestTrue(TEXT("Optional side-step fixture moves perpendicular to the shot direction"),Side->GetActorLocation().Equals(SideHome+FVector(0,200,0),.01));
    TestEqual(TEXT("Sliding alone does not register a hit"),Target->Hits.Count,0);
    TestEqual(TEXT("Sliding alone does not reduce health"),Target->Health,1000.);
    auto* Moving=World->SpawnActor<ACelestTrainingTarget>(FVector(1300,2000,100),FRotator::ZeroRotator);
    auto* Pursuer=World->SpawnActor<ACelestMagicProjectile>(FVector(1000,2000,100),FRotator::ZeroRotator);
    const FVector OriginalRoot=Pursuer->GetActorLocation(),OriginalScale=Pursuer->Orb->GetComponentScale();
    TestTrue(TEXT("Comet core has its actual sphere mesh"),Pursuer->Orb->GetStaticMesh()!=nullptr);
    TestTrue(TEXT("Comet tail has its actual cone mesh"),Pursuer->CometTail->GetStaticMesh()!=nullptr);
    if(Pursuer->Orb->GetStaticMesh() && Pursuer->CometTail->GetStaticMesh())
    {
        const double CoreDiameter=Pursuer->Orb->GetStaticMesh()->GetBounds().BoxExtent.X*2*OriginalScale.X;
        const double TailHalfLength=Pursuer->CometTail->GetStaticMesh()->GetBounds().BoxExtent.Z*Pursuer->CometTail->GetComponentScale().Z;
        TestTrue(TEXT("Actual core mesh is six centimetres across"),FMath::IsNearlyEqual(CoreDiameter,6.,.01));
        TestTrue(TEXT("Core front to tail tip spans about eight centimetres"),FMath::IsNearlyEqual(CoreDiameter*.5+CelestMagic::CometTailOffsetCm+TailHalfLength,8.,.1));
    }
    Pursuer->PreviousVisualLocation=OriginalRoot-FVector(1,0,0);Pursuer->UpdateCometVisual();
    TestTrue(TEXT("Tail stays behind forward movement"),Pursuer->CometTail->GetComponentLocation().Equals(OriginalRoot-FVector(CelestMagic::CometTailOffsetCm,0,0),.01));
    Pursuer->PreviousVisualLocation=OriginalRoot-FVector(0,1,0);Pursuer->UpdateCometVisual();
    TestTrue(TEXT("Tail follows changed pursuit direction"),Pursuer->CometTail->GetComponentLocation().Equals(OriginalRoot-FVector(0,CelestMagic::CometTailOffsetCm,0),.01));
    TestTrue(TEXT("Visual update cannot move the projectile root"),Pursuer->GetActorLocation().Equals(OriginalRoot,.001));
    TestTrue(TEXT("Visual update never resizes the live core"),Pursuer->Orb->GetComponentScale().Equals(OriginalScale,.001));
    TestFalse(TEXT("Small unlit tail does not allocate distance-field lighting"),Pursuer->CometTail->bAffectDistanceFieldLighting);
    TestEqual(TEXT("Tail never changes combat collision"),Pursuer->CometTail->GetCollisionEnabled(),ECollisionEnabled::NoCollision);
    const TCHAR* PaletteNames[]={TEXT("Herbalist"),TEXT("Ritualist"),TEXT("Luminet"),TEXT("Healer")};
    for(uint8 Style=0;Style<4;++Style)
    {
        Pursuer->Flight.VisualStyle=Style;Pursuer->ApplyCometPalette();
        for(auto* Part:{Pursuer->Orb.Get(),Pursuer->CometHalo.Get(),Pursuer->CometTail.Get()})
            TestTrue(FString::Printf(TEXT("%s loads the actual %s preset"),*Part->GetName(),PaletteNames[Style]),Part->GetMaterial(0)&&Part->GetMaterial(0)->GetName().Contains(PaletteNames[Style]));
    }
    Pursuer->Flight.VisualStyle=0;Pursuer->ApplyCometPalette();
    Pursuer->LaunchHoming(Moving->GetActorLocation(),Moving,42,500);
    TestEqual(TEXT("Five metre normal range allows 7.5 metres total pursuit"),Pursuer->Flight.MaximumTravel,750.);
    TestTrue(TEXT("Homing movement comes from the authority"),Pursuer->IsReplicatingMovement());
    Moving->SetActorLocation(FVector(1500,2000,100));Pursuer->AdvanceHoming(360./CelestMagic::FlightSpeed);
    TestTrue(TEXT("Pursuit continues beyond the old fixed endpoint"),Pursuer->GetActorLocation().X>1300);
    TestFalse(TEXT("Old aimpoint no longer ends a homing shot"),Pursuer->IsActorBeingDestroyed());
    Moving->SetActorLocation(FVector(1500,2200,100));Pursuer->AdvanceHoming(420./CelestMagic::FlightSpeed);
    TestTrue(TEXT("Pursuer steers towards a sideways-moving target"),Pursuer->GetActorLocation().Y>2000);
    Moving->SetActorLocation(FVector(4000,2200,100));Pursuer->AdvanceHoming(10.);
    TestTrue(TEXT("Target teleporting away cannot cause infinite pursuit"),Pursuer->IsActorBeingDestroyed());
    TestTrue(TEXT("Total curved/redirected travel stays inside 750cm budget"),Pursuer->Travelled<=750.0001);
    TestEqual(TEXT("Escaping beyond pursuit budget does not receive damage"),Moving->Hits.Count,0);
    World->DestroyWorld(false);return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestLuminosFlightTest, "Celest.Skills.LuminosFlight",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCelestLuminosFlightTest::RunTest(const FString&)
{
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    World->TimeSeconds = 10.;
    auto* SideEnemy=World->SpawnActor<ACelestTrainingTarget>(FVector(620, 250, 110),FRotator::ZeroRotator);
    auto* Luminos=World->SpawnActor<ACelestSkillProjectile>(FVector(0, 0, 110),FRotator::ZeroRotator);
    Luminos->LaunchLuminos(FVector::ForwardVector,nullptr,42.);
    TestTrue(TEXT("A miss expires after ten seconds plus teardown time"),FMath::IsNearlyEqual(Luminos->GetLifeSpan(), 10.05f, .01f));
    World->TimeSeconds = 10.30;
    Luminos->Tick(.30f);
    TestTrue(TEXT("An untargeted Luminos flies straight at 4 m/s while the side target is out of range"),
        Luminos->GetActorLocation().Equals({120,0,110},.01));
    World->TimeSeconds = 10.90;
    Luminos->Tick(.60f);
    TestTrue(TEXT("Luminos bends toward the in-range enemy without snapping"),Luminos->GetActorLocation().Y>0. &&
        Luminos->GetActorLocation().Y<250.);
    World->TimeSeconds = 12.2;
    Luminos->Tick(1.3f);
    TestTrue(TEXT("The free flight eventually makes contact"),Luminos->IsActorBeingDestroyed());
    TestEqual(TEXT("The side target is contacted once"),SideEnemy->Hits.Count,1);

    const auto AddScenery = [&](FVector Center, FVector Extent, FRotator Rotation, ECollisionChannel ObjectType = ECC_WorldStatic)
    {
        auto* Actor = World->SpawnActor<AActor>();
        auto* Box = NewObject<UBoxComponent>(Actor);
        Actor->SetRootComponent(Box);
        Box->InitBoxExtent(Extent);
        Box->SetCollisionObjectType(ObjectType);
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->SetCollisionResponseToAllChannels(ECR_Block);
        Box->RegisterComponent();
        Actor->SetActorLocationAndRotation(Center, Rotation);
    };
    for (double Tilt : {-12., 12.})
    {
        const double Lane = Tilt < 0. ? 4000. : 7000.;
        AddScenery({600., Lane, 0.}, {1250., 450., 20.}, {Tilt, 0., 0.});
        const auto GroundHeight = [&](FVector Position)
        {
            FHitResult Floor;
            const bool bHit = World->LineTraceSingleByObjectType(Floor, Position + FVector(0, 0, 500),
                Position - FVector(0, 0, 500), FCollisionObjectQueryParams(ECC_WorldStatic));
            TestTrue(TEXT("The slope fixture has a floor under the route"), bHit);
            return Floor.ImpactPoint.Z;
        };
        const FVector Start(0., Lane, GroundHeight({0., Lane, 0.}) + 185.);
        const double StartTime = World->TimeSeconds;
        auto* Flyer = World->SpawnActor<ACelestSkillProjectile>(Start, FRotator::ZeroRotator);
        Flyer->LaunchLuminos(FVector::ForwardVector, nullptr, 42.);
        World->TimeSeconds = StartTime + .8;
        Flyer->Tick(.8f);
        const FVector Early = Flyer->GetActorLocation();
        TestTrue(TEXT("The high bird lowers back toward one metre above the slope"),
            FMath::Abs(Early.Z - GroundHeight(Early) - 100.) < 18.);
        World->TimeSeconds = StartTime + 2.;
        Flyer->Tick(1.2f);
        const FVector Later = Flyer->GetActorLocation();
        TestTrue(TEXT("The bird moves along the slope and keeps about one metre clearance"),
            Later.X > 650. && FMath::Abs(Later.Y - Lane) < .1 &&
            FMath::Abs(Later.Z - GroundHeight(Later) - 100.) < 12.);
        TestTrue(TEXT("Flight follows the rise or fall of the ground"), (Later.Z - Early.Z) * Tilt > 0.);
    }

    constexpr double CoveredLane = 10000.;
    AddScenery({0., CoveredLane, -15.}, {1300., 500., 15.}, FRotator::ZeroRotator);
    AddScenery({0., CoveredLane, 210.}, {1300., 500., 15.}, FRotator::ZeroRotator);
    AddScenery({350., CoveredLane, 90.}, {15., 65., 100.}, FRotator::ZeroRotator);
    auto* BehindWall = World->SpawnActor<ACelestTrainingTarget>(FVector(385., CoveredLane, 110.), FRotator::ZeroRotator);
    auto* WallFlyer = World->SpawnActor<ACelestSkillProjectile>(FVector(0., CoveredLane, 100.), FRotator::ZeroRotator);
    WallFlyer->LaunchLuminos(FVector::ForwardVector, nullptr, 42.);
    World->TimeSeconds += .2;
    WallFlyer->Tick(.2f);
    const FVector Turning = WallFlyer->GetActorLocation();
    TestTrue(TEXT("A wall 3.5 m ahead triggers a turn before contact"), FMath::Abs(Turning.Y - CoveredLane) > 10.);
    TestTrue(TEXT("The ceiling is not treated as the floor"), FMath::IsNearlyEqual(Turning.Z, 100., 1.));
    TestEqual(TEXT("The target behind the wall does not receive a hit through cover"), BehindWall->Hits.Count, 0);

    auto* LowerEnemy = World->SpawnActor<ACelestTrainingTarget>(FVector(225., 13000., 190.), FRotator::ZeroRotator);
    auto* HighFlyer = World->SpawnActor<ACelestSkillProjectile>(FVector(0., 13000., 500.), FRotator::ZeroRotator);
    HighFlyer->LaunchLuminos(FVector::ForwardVector, nullptr, 42.);
    World->TimeSeconds += 1.6;
    HighFlyer->Tick(1.6f);
    TestEqual(TEXT("Free flight acquires a lower creature inside the four metre sphere"), LowerEnemy->Hits.Count, 1);

    constexpr double LowRoofLane = 16000.;
    AddScenery({0., LowRoofLane, -10.}, {1000., 500., 10.}, FRotator::ZeroRotator, ECC_WorldDynamic);
    AddScenery({0., LowRoofLane, 150.}, {1000., 500., 10.}, FRotator::ZeroRotator, ECC_WorldDynamic);
    auto* UnderRoof = World->SpawnActor<ACelestSkillProjectile>(FVector(0., LowRoofLane, 130.), FRotator::ZeroRotator);
    UnderRoof->LaunchLuminos(FVector(1., 0., .55), nullptr, 42.);
    World->TimeSeconds += .7;
    UnderRoof->Tick(.7f);
    const auto BelowRoof = UnderRoof->GetActorLocation();
    TestTrue(TEXT("A low movable roof makes Luminos descend and continue forward"), BelowRoof.X > 180. &&
        BelowRoof.Z < 115. && FMath::Abs(BelowRoof.Y - LowRoofLane) < 5.);

    constexpr double LowSlopeLane = 19000.;
    AddScenery({0., LowSlopeLane, -20.}, {1000., 500., 20.}, FRotator(12., 0., 0.), ECC_WorldDynamic);
    auto* NearFloor = World->SpawnActor<ACelestSkillProjectile>(FVector(0., LowSlopeLane, 17.), FRotator::ZeroRotator);
    NearFloor->LaunchLuminos(FVector::ForwardVector, nullptr, 42.);
    World->TimeSeconds += .7;
    NearFloor->Tick(.7f);
    const auto OverSlope = NearFloor->GetActorLocation();
    TestTrue(TEXT("A launch close to the movable uphill floor recovers without a U-turn"), OverSlope.X > 135. &&
        OverSlope.Z > 75. && FMath::Abs(OverSlope.Y - LowSlopeLane) < 5.);
    World->DestroyWorld(false);return true;
}
#endif
