#include "CelestMerchant.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"
ACelestMerchant::ACelestMerchant()
{
    bReplicates=true;
    auto* Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MerchantCube"));SetRootComponent(Mesh);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));if(Cube.Succeeded())Mesh->SetStaticMesh(Cube.Object);
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    auto* Label=CreateDefaultSubobject<UTextRenderComponent>(TEXT("MerchantLabel"));Label->SetupAttachment(Mesh);Label->SetRelativeLocation({-50,0,110});Label->SetWorldSize(23);
    Label->SetText(FText::FromString(TEXT("Testhaendler · F\nGegenstaende verkaufen")));Label->SetTextRenderColor(FColor(240,200,100));
}
