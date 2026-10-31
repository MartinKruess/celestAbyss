#include "CelestDamagePreviewArea.h"
#include "CelestDamagePreviewTarget.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"

ACelestDamagePreviewArea::ACelestDamagePreviewArea()
{
    bReplicates=true;
    auto* Root=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));SetRootComponent(Root);
    auto* Floor=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TestFloor"));Floor->SetupAttachment(Root);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(Cube.Succeeded())Floor->SetStaticMesh(Cube.Object);
    Floor->SetRelativeScale3D(FVector(30,24,.5));Floor->SetRelativeLocation(FVector(0,0,-25));Floor->SetCollisionProfileName(TEXT("BlockAll"));
    auto* Label=CreateDefaultSubobject<UTextRenderComponent>(TEXT("Title"));Label->SetupAttachment(Root);
    Label->SetRelativeLocation(FVector(-1300,0,180));Label->SetWorldRotation(FRotator(0,180,0));Label->SetWorldSize(28);
    Label->SetText(FText::FromString(TEXT("SCHADENSZAHLEN-TEST\nEinzelziel / XXL / 8 Ziele auf 12 x 12 m\nAutomatische Treffer sind nur Anzeigetests")));
}
void ACelestDamagePreviewArea::BeginPlay()
{
    Super::BeginPlay();if(!HasAuthority())return;
    auto Spawn=[this](FVector Offset,uint8 Mode,int32 Number,bool Periodic)
    {
        const FVector Position=GetActorLocation()+Offset;
        const FTransform Transform(FRotator::ZeroRotator,Position);
        auto* Target=GetWorld()->SpawnActorDeferred<ACelestDamagePreviewTarget>(ACelestDamagePreviewTarget::StaticClass(),Transform,this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if(!Target)return;
        Target->PreviewMode=Mode;Target->bPeriodicPreview=Periodic;Target->SetTargetNumber(Number);
        Target->FinishSpawning(Transform);
    };
    Spawn(FVector(-1100,-600,50),0,20,false);
    Spawn(FVector(-800,600,300),1,21,false);
    for(int32 I=0;I<8;++I)
        Spawn(FVector(0+(I%4)*(1100./3),I<4?-550:550,50),2,22+I,I>=4);
}
