#include "CelestTrainingTarget.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "DrawDebugHelpers.h"

ACelestTrainingTarget::ACelestTrainingTarget()
{
    bReplicates=true; SetReplicateMovement(true); SetCanBeDamaged(true);
    PrimaryActorTick.bCanEverTick=true;
    auto* Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TrainingCube")); SetRootComponent(Mesh);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(Cube.Succeeded()) Mesh->SetStaticMesh(Cube.Object);
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    Label=CreateDefaultSubobject<UTextRenderComponent>(TEXT("TrainingReadout")); Label->SetupAttachment(Mesh);
    Label->SetRelativeLocation({0,0,150}); Label->SetWorldSize(18);
    Label->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
    RefreshAppearance();
}
void ACelestTrainingTarget::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACelestTrainingTarget,TargetNumber); DOREPLIFETIME(ACelestTrainingTarget,Hits);
    DOREPLIFETIME(ACelestTrainingTarget,Health);
}
void ACelestTrainingTarget::SetTargetNumber(int32 Number)
{ if(HasAuthority()) { TargetNumber=Number; RefreshAppearance(); ForceNetUpdate(); } }
void ACelestTrainingTarget::SetSelected(bool Value) { bSelected=Value; RefreshAppearance(); }
float ACelestTrainingTarget::TakeDamage(float Damage, FDamageEvent const&, AController*, AActor*)
{
    if(!HasAuthority() || !FMath::IsFinite(Damage) || Damage<=0 || Damage>1e12f) return 0;
    // Health is a replicated targeting fixture; reaching zero does not destroy it.
    Health=FMath::Clamp(Health-Damage,0.,MaximumHealth);
    Hits.Count=FMath::Min(Hits.Count+1,1000000000); Hits.LastDamage=Damage; Hits.TotalDamage+=Damage;
    RefreshAppearance(); ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("[CelestTraining] target=%d hit=%d damage=%.2f total=%.2f"),TargetNumber,Hits.Count,Hits.LastDamage,Hits.TotalDamage);
    return Damage;
}
void ACelestTrainingTarget::RefreshAppearance()
{
    if(!Label) return;
    Label->SetText(FText::FromString(FString::Printf(TEXT("%sTRAININGSZIEL %d - UNZERSTOERBAR\nTreffer: %d | Letzter Schaden: %.0f\nGesamtschaden: %.0f\nT: Einzel | G: Flaeche (3,5 m)"),bSelected?TEXT("> "):TEXT(""),TargetNumber,Hits.Count,Hits.LastDamage,Hits.TotalDamage)));
    Label->SetTextRenderColor(bSelected?FColor(255,210,100):FColor(100,220,255));
    Changed.Broadcast();
}
void ACelestTrainingTarget::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if(GetNetMode()==NM_DedicatedServer) return;
    if(bSelected)
    {
        const FBox Bounds=GetComponentsBoundingBox();
        DrawDebugCircle(GetWorld(),FVector(GetActorLocation().X,GetActorLocation().Y,Bounds.Min.Z+3),85,48,FColor(255,210,100),false,-1,0,2,FVector(1,0,0),FVector(0,1,0),false);
    }
    if(auto* PC=UGameplayStatics::GetPlayerController(this,0))
    {
        FVector Camera; FRotator Rotation; PC->GetPlayerViewPoint(Camera,Rotation);
        Label->SetWorldRotation((Camera-Label->GetComponentLocation()).Rotation());
    }
}
void ACelestTrainingTarget::BeginPlay()
{ Super::BeginPlay(); if(GetNetMode()==NM_DedicatedServer) SetActorTickEnabled(false); }
