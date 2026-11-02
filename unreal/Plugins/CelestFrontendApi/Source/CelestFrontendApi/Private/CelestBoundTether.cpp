#include "CelestBoundTether.h"
#include "CelestArrowProjectile.h"
#include "CelestCreature.h"
#include "CelestPlayerState.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
ACelestBoundTether::ACelestBoundTether()
{
 bReplicates=true;PrimaryActorTick.bCanEverTick=true;SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
 Rope=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Rope"));Rope->SetupAttachment(RootComponent);Rope->SetCollisionEnabled(ECollisionEnabled::NoCollision);Rope->SetCastShadow(false);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));if(Shape.Succeeded())Rope->SetStaticMesh(Shape.Object);
 static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Game/Combat/Weapons/Bows/Prototype/M_BowString.M_BowString"));if(Material.Succeeded())Rope->SetMaterial(0,Material.Object);
}
void ACelestBoundTether::Initialize(ACelestCreature* Creature,ACelestPlayerState* State,ACelestArrowProjectile* Body,ACelestArrowProjectile* Ground,FVector Point,const FCelestProjectileRank& Rank)
{
 check(HasAuthority());Radius=Rank.BoundRadius;MaxSeconds=Rank.BoundMaxSeconds;SmallSlow=Rank.BoundSmallSlow;MediumSlow=Rank.BoundMediumSlow;Target=Creature;Source=State;SourceLife=State->CombatLifeId;BodyArrow=Body;GroundArrow=Ground;Anchor=Point;FlightDeadline=GetWorld()->GetTimeSeconds()+3;
 Creature->BoundTethers.Add(this);ForceNetUpdate();
}
double ACelestBoundTether::MovementSlow()const
{
 const auto* T=Target.Get();const auto* S=Source.Get();
 if(!bActive||!T||T->bDead||!S||S->bDead||S->CombatLifeId!=SourceLife||GetWorld()->GetTimeSeconds()>=Until||FVector::DistSquared2D(T->GetActorLocation(),Anchor)>FMath::Square(Radius)||T->bBoss)return 0;
 return T->TetherSize==ECelestTetherSize::Small?SmallSlow:T->TetherSize==ECelestTetherSize::Medium?MediumSlow:0;
}
void ACelestBoundTether::Tick(float Seconds)
{
 Super::Tick(Seconds);
 if(HasAuthority())
 {
  auto* T=Target.Get();auto* S=Source.Get();const double Now=GetWorld()->GetTimeSeconds();
  if(!T||T->bDead||!S||S->bDead||!S->bCharacterLoaded||S->CombatLifeId!=SourceLife||!IsValid(BodyArrow)||!IsValid(GroundArrow)){Destroy();return;}
  if(!bActive)
  {
   if(Now>=FlightDeadline){Destroy();return;}
   if(BodyArrow->HasImpacted()&&GroundArrow->HasImpacted())
   {
    if(!BodyArrow->bBoundTargetHit||!BodyArrow->IsAttachedTo(T)||FVector::DistSquared(GroundArrow->GetActorLocation(),Anchor)>400||T->bBoss||T->TetherSize==ECelestTetherSize::Large||FVector::DistSquared2D(T->GetActorLocation(),Anchor)>FMath::Square(Radius)){Destroy();return;}
    bActive=true;Until=Now+MaxSeconds;ForceNetUpdate();
   }
  }
  else if(Now>=Until||FVector::DistSquared2D(T->GetActorLocation(),Anchor)>FMath::Square(Radius)||T->bBoss||T->TetherSize==ECelestTetherSize::Large){Destroy();return;}
 }
 if(GetNetMode()==NM_DedicatedServer)return;
 Rope->ClearInstances();if(!IsValid(BodyArrow)||!IsValid(GroundArrow))return;
 const FVector A=GroundArrow->GetActorLocation(),B=BodyArrow->GetActorLocation();
 const double Sag=bActive?FMath::Clamp((150-FVector::Dist(A,B))*.15,0.,15.):3.;
 FVector Previous=A;
 for(int32 I=1;I<=12;++I){const double T=I/12.;const FVector Next=FMath::Lerp(A,B,T)-FVector(0,0,4*T*(1-T)*Sag);const FVector D=Next-Previous;
  Rope->AddInstance(FTransform(FQuat::FindBetweenNormals(FVector::UpVector,D.GetSafeNormal()),(Previous+Next)*.5,FVector(.015,.015,D.Size()/100.)),true);Previous=Next;}
}
void ACelestBoundTether::EndPlay(const EEndPlayReason::Type Reason)
{
 if(HasAuthority()){if(auto* T=Target.Get())T->BoundTethers.Remove(this);if(IsValid(BodyArrow))BodyArrow->Destroy();if(IsValid(GroundArrow))GroundArrow->Destroy();}
 Super::EndPlay(Reason);
}
void ACelestBoundTether::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps)const
{Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(ACelestBoundTether,BodyArrow);DOREPLIFETIME(ACelestBoundTether,GroundArrow);DOREPLIFETIME(ACelestBoundTether,bActive);}
