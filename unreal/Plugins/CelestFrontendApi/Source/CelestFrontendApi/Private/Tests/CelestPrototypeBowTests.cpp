#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestPrototypeBow.h"
#include "CelestCharacter.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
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
        TestTrue(TEXT("Nock and arrow rest share one shaft line above the fingers"),FMath::IsNearlyEqual(P.Z,B->ArrowRest->GetRelativeLocation().Z,.001)&&FMath::IsNearlyEqual(P.Y,B->ArrowRest->GetRelativeLocation().Y,.001));
    }
    B->SetDrawAmount(2);TestEqual(TEXT("Draw is bounded"),B->DrawAmount,1.f);
    auto* C=W->SpawnActor<ACelestCharacter>();auto* PC=W->SpawnActor<ACelestPlayerController>();auto* S=W->SpawnActor<ACelestPlayerState>();
    PC->SetPlayerState(S);PC->Possess(C);C->SetPlayerState(S);S->bCharacterLoaded=true;S->Character.ClassKey=TEXT("hunter");S->Health=CelestStats::ClampVital(100,100);
    auto* Quinn=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
    TestNotNull(TEXT("Existing character mesh available"),Quinn);C->GetMesh()->SetSkeletalMeshAsset(Quinn);
    C->ServerSetBowReady_Implementation(true);C->Tick(1.f/60.f);TArray<AActor*> Attached;C->GetAttachedActors(Attached);
    auto* Held=Attached.FindByPredicate([](const auto* A){return A->ActorHasTag(TEXT("HunterTestBow"));});
    TestTrue(TEXT("Hunter receives the test bow"),Held!=nullptr);
    if(Held)TestEqual(TEXT("Bow follows the left hand"),(*Held)->GetRootComponent()->GetAttachSocketName(),FName(TEXT("hand_l")));
    C->Tick(1.f/60.f);Attached.Reset();C->GetAttachedActors(Attached);TestEqual(TEXT("No duplicate bow on later ticks"),Attached.Num(),1);
    C->SetFieldWeaponsDrawn(false);C->ServerSetBowReady_Implementation(false);W->TimeSeconds=10;C->Tick(1.f/60.f);
    TestEqual(TEXT("Bow returns to idle after five seconds"),C->BowPresentation,uint8(0));
    Attached.Reset();C->GetAttachedActors(Attached);
    if(!Attached.IsEmpty())TestEqual(TEXT("Idle bow docks on its back anchor"),Attached[0]->GetRootComponent()->GetAttachParent()->GetFName(),FName(TEXT("Bow_BackAnchor")));
    const double BeforeHealth=S->Health.Current;S->Health.Current-=1;C->Tick(1.f/60.f);
    TestEqual(TEXT("Taking damage draws the bow to ready"),C->BowPresentation,uint8(1));S->Health.Current=BeforeHealth;
    S->Character.ClassKey=TEXT("ritualist");C->Tick(1.f/60.f);Attached.Reset();C->GetAttachedActors(Attached);TestEqual(TEXT("Other classes do not receive a bow"),Attached.Num(),0);
    W->DestroyWorld(false);return true;
}
#endif
