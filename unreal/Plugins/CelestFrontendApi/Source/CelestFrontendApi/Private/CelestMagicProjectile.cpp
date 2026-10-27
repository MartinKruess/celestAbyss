#include "CelestMagicProjectile.h"
#include "CelestTrainingTarget.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/GameStateBase.h"
#include "Engine/DamageEvents.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
ACelestMagicProjectile::ACelestMagicProjectile()
{
    bReplicates=true; SetReplicateMovement(false); SetNetUpdateFrequency(60);
    PrimaryActorTick.bCanEverTick=true;
    Sphere=CreateDefaultSubobject<USphereComponent>(TEXT("ProjectileCollision")); SetRootComponent(Sphere);
    Sphere->InitSphereRadius(8); Sphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Sphere->SetCollisionObjectType(ECC_WorldDynamic); Sphere->SetCollisionResponseToAllChannels(ECR_Ignore);
    for(auto Channel:{ECC_WorldStatic,ECC_WorldDynamic,ECC_Pawn}) Sphere->SetCollisionResponseToChannel(Channel,ECR_Block);
    Orb=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EnergyOrb")); Orb->SetupAttachment(Sphere);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if(Mesh.Succeeded()) Orb->SetStaticMesh(Mesh.Object);
    Orb->SetRelativeScale3D(FVector(.16)); Orb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    InitialLifeSpan=4;
}
void ACelestMagicProjectile::BeginPlay()
{
    Super::BeginPlay();
    if(auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Combat/Materials/M_EnergyOrb.M_EnergyOrb"))) Orb->SetMaterial(0,Material);
    if(GetInstigator()) Sphere->IgnoreActorWhenMoving(GetInstigator(),true);
}
void ACelestMagicProjectile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{ Super::GetLifetimeReplicatedProps(OutLifetimeProps); DOREPLIFETIME(ACelestMagicProjectile,Flight); }
void ACelestMagicProjectile::ApplyLaunch()
{ Path.Build(Flight.Origin,Flight.End,Flight.SurfaceNormal,Flight.Variant); SimulatedAge=0; }
void ACelestMagicProjectile::Launch(const FVector& AimPoint,double Damage,uint8 Variant,FVector SurfaceNormal)
{
    if(!HasAuthority() || !FMath::IsFinite(Damage) || Damage<0 || Damage>1e12 || AimPoint.ContainsNaN() || SurfaceNormal.ContainsNaN()) return;
    DamageSnapshot=Damage; LaunchOrigin=GetActorLocation(); LaunchTime=GetWorld()->GetTimeSeconds();
    Flight.Origin=LaunchOrigin; Flight.End=AimPoint; Flight.SurfaceNormal=SurfaceNormal;
    Flight.ServerTime=LaunchTime; Flight.Variant=Variant%3; Flight.bActive=true;
    ApplyLaunch(); SetLifeSpan(Path.Length/CelestMagic::FlightSpeed+.25); ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("[CelestMagic] launch variant=%d origin=%s aim=%s speed=300cm/s pathLength=%.2fcm flight=%.4fs damage=%.4f"),Flight.Variant,*LaunchOrigin.ToString(),*AimPoint.ToString(),Path.Length,Path.Length/CelestMagic::FlightSpeed,DamageSnapshot);
}
void ACelestMagicProjectile::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if(!Flight.bActive || bImpacted) return;
    double Now=GetWorld()->GetTimeSeconds();
    if(!HasAuthority()) if(auto* State=GetWorld()->GetGameState()) Now=State->GetServerWorldTimeSeconds();
    const double EndAge=FMath::Clamp(Now-Flight.ServerTime,0.,Path.Length/CelestMagic::FlightSpeed);
    if(!HasAuthority())
    {
        SetActorLocation(Path.AtDistance(EndAge*CelestMagic::FlightSpeed),false);
        return;
    }
    // Sweep small sections of the actual curve, including after a slow frame.
    while(SimulatedAge<EndAge && !bImpacted)
    {
        SimulatedAge=FMath::Min(EndAge,SimulatedAge+1./120.);
        const FVector Next=Path.AtDistance(SimulatedAge*CelestMagic::FlightSpeed);
        FHitResult Hit;
        Sphere->MoveComponent(Next-GetActorLocation(),GetActorQuat(),true,&Hit);
        if(Hit.bBlockingHit) { Impact(Hit); return; }
    }
    if(SimulatedAge>=Path.Length/CelestMagic::FlightSpeed) Destroy();
}
void ACelestMagicProjectile::Impact(const FHitResult& Hit)
{
    if(!HasAuthority() || bImpacted) return; bImpacted=true;
    const double Elapsed=GetWorld()->GetTimeSeconds()-LaunchTime;
    const double Distance=FVector::Distance(LaunchOrigin,Hit.Location);
    double Applied=0;
    if(auto* Target=Cast<ACelestTrainingTarget>(Hit.GetActor()))
        Applied=Target->TakeDamage(static_cast<float>(DamageSnapshot),FDamageEvent(),GetInstigatorController(),this);
    UE_LOG(LogTemp,Display,TEXT("[CelestMagic] impact variant=%d actor=%s position=%s distance=%.2fcm traveled=%.2fcm elapsed=%.4fs applied=%.4f"),Flight.Variant,*GetNameSafe(Hit.GetActor()),*Hit.Location.ToString(),Distance,SimulatedAge*CelestMagic::FlightSpeed,Elapsed,Applied);
    Destroy();
}
