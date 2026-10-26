#include "CelestWorldPickup.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
ACelestWorldPickup::ACelestWorldPickup()
{
    bReplicates = true; SetReplicateMovement(true);
    auto* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemXMesh")); SetRootComponent(Mesh);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) Mesh->SetStaticMesh(Cube.Object);
    RewardLabel=CreateDefaultSubobject<UTextRenderComponent>(TEXT("RewardLabel")); RewardLabel->SetupAttachment(Mesh);
    RewardLabel->SetAbsolute(false,false,true); RewardLabel->SetRelativeLocation(FVector(0,0,80));
    RewardLabel->SetWorldSize(28); RewardLabel->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
    RefreshAppearance();
    Mesh->SetRelativeScale3D(FVector(.28)); Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
bool ACelestWorldPickup::Claim()
{
    if (!HasAuthority() || !IsAvailable()) return false;
    bClaimed = true; return true;
}

void ACelestWorldPickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{ Super::GetLifetimeReplicatedProps(OutLifetimeProps); DOREPLIFETIME(ACelestWorldPickup,bExperienceReward); }
void ACelestWorldPickup::SetExperienceReward(bool Value)
{ if (HasAuthority()) { bExperienceReward=Value; RefreshAppearance(); ForceNetUpdate(); } }
void ACelestWorldPickup::RefreshAppearance()
{
    if (RewardLabel) { RewardLabel->SetText(FText::FromString(bExperienceReward?TEXT("Y"):TEXT("X"))); RewardLabel->SetTextRenderColor(bExperienceReward?FColor(80,230,196):FColor(245,195,90)); }
}
