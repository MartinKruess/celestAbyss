#if WITH_DEV_AUTOMATION_TESTS
#include "CelestCreature.h"
#include "CelestIceVineVisual.h"
#include "Components/BoxComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestIceVineVisualTest, "Celest.Skills.IceVines.Visual",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCelestIceVineVisualTest::RunTest(const FString&)
{
    auto* World = UWorld::CreateWorld(EWorldType::Game, false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    World->InitializeActorsForPlay(FURL());
    World->GetWorldSettings()->NotifyBeginPlay();
    World->BeginPlay();
    World->TimeSeconds = 10;
    auto* Ground = World->SpawnActor<AActor>();
    auto* Floor = NewObject<UBoxComponent>(Ground);
    Ground->SetRootComponent(Floor);
    Floor->InitBoxExtent({1000, 1000, 10});
    Floor->SetCollisionProfileName(TEXT("BlockAll"));
    Floor->RegisterComponent();
    Ground->SetActorLocation({0, 0, -10});
    auto* Target = World->SpawnActor<ACelestCreature>({0, 0, 55}, FRotator::ZeroRotator);
    auto* Attacker = World->SpawnActor<AActor>();

    FCelestDebuffSpec Root;
    Root.Key = TEXT("test-root");
    Root.Kind = TEXT("root");
    Root.Seconds = 2;
    Target->ApplyDebuffEffect(53, Attacker, nullptr, Root);
    TestNull(TEXT("Other roots do not show Ice Vines"), Target->FindComponentByClass<UCelestIceVineVisual>());
    TestTrue(TEXT("Server accepts Ice Vines root"), Target->ApplyDebuffEffect(30, Attacker, nullptr, Root));
    auto* Visual = Target->FindComponentByClass<UCelestIceVineVisual>();
    if (TestNotNull(TEXT("Confirmed root creates client visual"), Visual))
    {
        const auto Step = [&](double Delta) {
            World->TimeSeconds += Delta;
            Visual->TickComponent(float(Delta), LEVELTICK_All, &Visual->PrimaryComponentTick);
        };
        TArray<UDynamicMeshComponent*> Meshes;
        Target->GetComponents(Meshes);
        if (TestTrue(TEXT("One to three prepared meshes"), Meshes.Num() > 0 && Meshes.Num() <= 3))
        {
            auto* Mesh = Meshes[0];
            const int32 Triangles = Mesh->GetMesh()->TriangleCount();
            TestTrue(TEXT("First visual starts hidden"), !Mesh->IsVisible());
            Step(.22);
            const int32 Tip = Mesh->GetMesh()->MaxVertexID() - 1;
            const FVector EarlyTip = Mesh->GetMesh()->GetVertex(Tip);
            Step(.5);
            const FVector HeldTip = Mesh->GetMesh()->GetVertex(Tip);
            TestTrue(TEXT("Vine grows along the curve"), Mesh->IsVisible() && !EarlyTip.Equals(HeldTip, 10));
            const FVector Anchor = Mesh->GetComponentLocation();
            TestTrue(TEXT("Stem is anchored on the floor"), FMath::Abs(Anchor.Z) < .1);
            Step(.05);
            TestTrue(TEXT("Stationary target keeps held geometry"), HeldTip == Mesh->GetMesh()->GetVertex(Tip));
            Target->SetActorLocation({12, 0, 55});
            Step(.05);
            TestTrue(TEXT("Anchor stays put when target moves"), Mesh->GetComponentLocation().Equals(Anchor, .1));
            TestTrue(TEXT("Tip follows target"), !HeldTip.Equals(Mesh->GetMesh()->GetVertex(Tip), 1));
            TestEqual(TEXT("Growth and movement keep mesh topology"), Mesh->GetMesh()->TriangleCount(), Triangles);

            TArray<FVector> BaseVertices;
            for (const int32 Id : Mesh->GetMesh()->VertexIndicesItr())
                BaseVertices.Add(Mesh->GetMesh()->GetVertex(Id));
            auto ThornedRoot = Root;
            ThornedRoot.bThornedIceVines = true;
            Target->ApplyDebuffEffect(30, Attacker, nullptr, ThornedRoot);
            Step(.05);
            int32 Index = 0, ThornVertices = 0;
            for (const int32 Id : Mesh->GetMesh()->VertexIndicesItr())
                ThornVertices += !Mesh->GetMesh()->GetVertex(Id).Equals(BaseVertices[Index++], 1);
            TestTrue(TEXT("The confirmed thorned variant adds visible geometry"), ThornVertices > 0);
            Target->ApplyDebuffEffect(30, Attacker, nullptr, Root);
            Step(.05);
            Index = 0;
            bool bBaseRestored = true;
            for (const int32 Id : Mesh->GetMesh()->VertexIndicesItr())
                bBaseRestored &= Mesh->GetMesh()->GetVertex(Id).Equals(BaseVertices[Index++], .01);
            TestTrue(TEXT("A plain root restores the plain shape"), bBaseRestored);
        }
        Target->ApplyDebuffEffect(30, Attacker, nullptr, Root);
        TestTrue(TEXT("Reapplication extends the existing visual"), Target->FindComponentByClass<UCelestIceVineVisual>() == Visual);
        Step(2.1);
        Step(.2);
        TestNull(TEXT("Expiry removes the visual"), Target->FindComponentByClass<UCelestIceVineVisual>());
        Target->GetComponents(Meshes);
        TestEqual(TEXT("Expiry also removes render components"), Meshes.Num(), 0);
    }
    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(false);
    return true;
}
#endif
