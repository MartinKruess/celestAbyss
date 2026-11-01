#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestPrototypeBow.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestPrototypeBowTest,"Celest.Weapon.PrototypeBow",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestPrototypeBowTest::RunTest(const FString&)
{
    auto* W=UWorld::CreateWorld(EWorldType::Game,false);auto* B=W->SpawnActor<ACelestPrototypeBow>();
    TestFalse(TEXT("Cosmetic bow does not replicate execution data"),B->GetIsReplicated());
    for(float Height:{100.f,160.f,200.f})for(float Draw:{0.f,.5f,1.f})
    {
        B->HeightCm=Height;B->SetDrawAmount(Draw);
        const FVector T=B->StringTop->GetRelativeLocation(),P=B->StringPull->GetRelativeLocation(),D=B->StringBottom->GetRelativeLocation();
        TestTrue(TEXT("String keeps the same length at every size and draw"),FMath::IsNearlyEqual(FVector::Dist(T,P)+FVector::Dist(P,D),double(Height),.001));
        TestTrue(TEXT("Both hands have distinct stable attachment points"),!B->GripLeft->GetRelativeLocation().Equals(B->SupportRight->GetRelativeLocation()));
        TestTrue(TEXT("Arrow rest stays above the holding hand"),B->ArrowRest->GetRelativeLocation().Z>0);
    }
    B->SetDrawAmount(2);TestEqual(TEXT("Draw is bounded"),B->DrawAmount,1.f);
    W->DestroyWorld(false);return true;
}
#endif
