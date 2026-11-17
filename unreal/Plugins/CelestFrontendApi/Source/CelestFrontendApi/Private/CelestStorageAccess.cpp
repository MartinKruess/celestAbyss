#include "CelestStorageAccess.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"
ACelestStorageAccess::ACelestStorageAccess()
{
    bReplicates=true;
    auto* Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StorageMesh"));SetRootComponent(Mesh);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));if(Cube.Succeeded())Mesh->SetStaticMesh(Cube.Object);
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    auto* Label=CreateDefaultSubobject<UTextRenderComponent>(TEXT("StorageLabel"));Label->SetupAttachment(Mesh);
    Label->SetRelativeLocation({-50,0,100});Label->SetWorldSize(25);Label->SetText(FText::FromString(TEXT("Persönliches Lager · F")));Label->SetTextRenderColor(FColor::Yellow);
}
