#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestDamageNumbers.h"
#include "CelestCreature.h"
#include "CelestDamagePreviewArea.h"
#include "CelestDamagePreviewTarget.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestDamageNumberTest,"Celest.DamageNumbers.Targets",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestDamageNumberTest::RunTest(const FString&)
{
    FDamageEvent Direct;FCelestDamageEvent Dot;Dot.bPeriodic=true;
    TestFalse(TEXT("Ordinary future engine attacks default to direct"),CelestDamageNumbers::Periodic(Direct));
    TestTrue(TEXT("Periodic damage retains separate display channel"),CelestDamageNumbers::Periodic(Dot));
    TestEqual(TEXT("Immediately visible"),CelestDamageNumbers::Opacity(0),1.f);
    TestEqual(TEXT("No early fade"),CelestDamageNumbers::Opacity(2.5f),1.f);
    TestEqual(TEXT("Independent final half-second fade"),CelestDamageNumbers::Opacity(2.75f),.5f);
    TestEqual(TEXT("Invisible after three seconds"),CelestDamageNumbers::Opacity(3),0.f);
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    auto* Creature=World->SpawnActor<ACelestCreature>();Creature->InitializeCreature(1,80,0,0);
    TestEqual(TEXT("Lethal damage is actual remaining health"),Creature->TakeDamage(200,Direct,nullptr,nullptr),80.f);
    TestEqual(TEXT("Dead targets produce no additional damage"),Creature->TakeDamage(200,Dot,nullptr,nullptr),0.f);
    auto* Area=World->SpawnActor<ACelestDamagePreviewArea>(FVector(3500,0,0),FRotator::ZeroRotator);
    Area->DispatchBeginPlay();
    int32 Count=0,Pulses=0,XXL=0,Dots=0;FBox PulseBounds(ForceInit);
    for(TActorIterator<ACelestDamagePreviewTarget> It(World);It;++It)
    {
        ++Count;It->ConfigureAppearance();
        if(It->PreviewMode==1)
        {
            ++XXL;TestEqual(TEXT("XXL has sixfold height and fivefold width"),It->GetActorScale3D(),FVector(5,5,6));
            TestTrue(TEXT("XXL anchor below its head"),It->GetDamageNumberAnchor().Z<It->GetActorLocation().Z+300);
            TestEqual(TEXT("XXL receives regular attacks"),It->TakeDamage(123,Direct,nullptr,nullptr),123.f);
        }
        if(It->PreviewMode==2)
        {
            ++Pulses;Dots+=It->bPeriodicPreview?1:0;
            PulseBounds+=Cast<UStaticMeshComponent>(It->GetRootComponent())->Bounds.GetBox();
            const int32 Before=It->Hits.Count;It->Pulse();
            TestEqual(TEXT("Each area fixture processes an independent real damage event"),It->Hits.Count,Before+1);
            for(int32 Hit=0;Hit<12;++Hit)It->Pulse();
            TestEqual(TEXT("Preview continues after nominal health reaches zero"),It->Hits.Count,Before+13);
            TestFalse(TEXT("Preview cannot be killed or generate rewards"),It->bDead);
        }
    }
    TestEqual(TEXT("Ten targets including normal and XXL"),Count,10);TestEqual(TEXT("One XXL"),XXL,1);
    TestEqual(TEXT("Eight automatic targets"),Pulses,8);TestEqual(TEXT("Four periodic and four direct fixtures"),Dots,4);
    TestTrue(TEXT("Area spans twelve metres in both directions"),PulseBounds.GetSize().Equals(FVector(1200,1200,100),.1));
    World->DestroyWorld(false);return true;
}
#endif
