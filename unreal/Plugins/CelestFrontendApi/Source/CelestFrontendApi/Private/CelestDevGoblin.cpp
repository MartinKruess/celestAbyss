#include "CelestDevGoblin.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ACelestDevGoblin::ACelestDevGoblin()
{
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(
        TEXT("/Game/Creatures/Goblins/ForestGoblin/SM_ForestGoblin.SM_ForestGoblin"));

    GoblinBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GoblinBody"));
    GoblinBody->SetupAttachment(GetRootComponent());
    GoblinBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GoblinBody->SetCanEverAffectNavigation(false);
    if (Mesh.Succeeded())
    {
        GoblinBody->SetStaticMesh(Mesh.Object);
        const FBoxSphereBounds Bounds = Mesh.Object->GetBounds();
        // The same arena floor offset drives movement and respawn of all three fixtures.
        GoblinBody->SetRelativeLocation(FVector(
            -Bounds.Origin.X, -Bounds.Origin.Y, Bounds.BoxExtent.Z - Bounds.Origin.Z - 52.));
        CreatureLabel->SetRelativeLocation(FVector(0, 0, 2. * Bounds.BoxExtent.Z - 52. + 22.));
        GetRootComponent()->SetVisibility(false, false);
    }
}
