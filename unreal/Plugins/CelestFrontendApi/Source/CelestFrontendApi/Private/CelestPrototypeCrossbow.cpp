#include "CelestPrototypeCrossbow.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    FTransform Beam(FVector A,FVector B,double Width,double Depth)
    {
        const FVector D=B-A;
        return FTransform(FQuat::FindBetweenNormals(FVector::UpVector,D.GetSafeNormal()),(A+B)*.5,FVector(Width/100.,Depth/100.,D.Size()/100.));
    }
}
ACelestPrototypeCrossbow::ACelestPrototypeCrossbow()
{
    bReplicates=false;PrimaryActorTick.bCanEverTick=false;SetActorEnableCollision(false);
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("CrossbowRoot")));
    Wood=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("WoodStock"));
    Metal=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("MetalLimbsAndFittings"));
    Cord=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Bowstring"));
    Bolt=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("LoadedBolt"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    for(auto* C:{Wood.Get(),Metal.Get(),Cord.Get(),Bolt.Get()}){
        C->SetupAttachment(RootComponent);C->SetMobility(EComponentMobility::Movable);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCanEverAffectNavigation(false);
        C->SetCastShadow(C!=Cord.Get());
        if(Cube.Succeeded())C->SetStaticMesh(Cube.Object);
    }
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
    if(Sphere.Succeeded())Wood->SetStaticMesh(Sphere.Object);
    if(Cylinder.Succeeded()){Cord->SetStaticMesh(Cylinder.Object);Bolt->SetStaticMesh(Cylinder.Object);}
    auto* Head=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoltHead"));Head->SetupAttachment(RootComponent);
    Head->SetMobility(EComponentMobility::Movable);Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);Head->SetCanEverAffectNavigation(false);
    if(Cone.Succeeded())Head->SetStaticMesh(Cone.Object);
    GripRight=CreateDefaultSubobject<USceneComponent>(TEXT("Grip_RightHand"));
    SupportLeft=CreateDefaultSubobject<USceneComponent>(TEXT("Support_LeftHand"));
    Shoulder=CreateDefaultSubobject<USceneComponent>(TEXT("Shoulder_Rest"));
    BoltRest=CreateDefaultSubobject<USceneComponent>(TEXT("Bolt_Rest"));
    Muzzle=CreateDefaultSubobject<USceneComponent>(TEXT("Muzzle"));
    StringCatch=CreateDefaultSubobject<USceneComponent>(TEXT("String_Catch"));
    for(auto* C:{GripRight.Get(),SupportLeft.Get(),Shoulder.Get(),BoltRest.Get(),Muzzle.Get(),StringCatch.Get()})C->SetupAttachment(RootComponent);
}
void ACelestPrototypeCrossbow::SetSoulEnergy(bool Enabled)
{
    if(Enabled==bSoulEnergy)return;
    if(Enabled)
    {
        OriginalSoulCord=Cord->GetMaterial(0);OriginalSoulBolt=Bolt->GetMaterial(0);
        if(auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Combat/VFX/Souls/MI_SoulString_Turquoise.MI_SoulString_Turquoise")))Cord->SetMaterial(0,M);
        if(auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Combat/VFX/Souls/MI_SoulArrow_Turquoise.MI_SoulArrow_Turquoise")))Bolt->SetMaterial(0,M);
    }
    else {Cord->SetMaterial(0,OriginalSoulCord);Bolt->SetMaterial(0,OriginalSoulBolt);}
    bSoulEnergy=Enabled;
}
void ACelestPrototypeCrossbow::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if(auto* RoundedStock=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")))Wood->SetStaticMesh(RoundedStock);
    for(const auto& Pair:TArray<TPair<UInstancedStaticMeshComponent*,const TCHAR*>>{
        {Wood,TEXT("M_CrossbowWood")},{Metal,TEXT("M_CrossbowMetal")},{Cord,TEXT("M_CrossbowString")},{Bolt,TEXT("M_CrossbowBolt")}}){
        const FString Path=FString(TEXT("/Game/Combat/Weapons/Crossbows/Prototype/"))+Pair.Value;
        if(auto* Material=LoadObject<UMaterialInterface>(nullptr,*Path,nullptr,LOAD_NoWarn))Pair.Key->SetMaterial(0,Material);
    }
    Rebuild();
}
void ACelestPrototypeCrossbow::SetDrawAmount(float Amount)
{
    DrawAmount=FMath::IsFinite(Amount)?FMath::Clamp(Amount,0.f,1.f):0.f;Rebuild();
}
void ACelestPrototypeCrossbow::Rebuild()
{
    DrawAmount=FMath::IsFinite(DrawAmount)?FMath::Clamp(DrawAmount,0.f,1.f):0.f;
    Wood->ClearInstances();Metal->ClearInstances();Cord->ClearInstances();Bolt->ClearInstances();
    auto Box=[](UInstancedStaticMeshComponent* C,FVector Center,FVector Size){C->AddInstance(FTransform(FQuat::Identity,Center,Size/100.));};
    // Rounded, tapered wooden forms; ample space beneath the stock for the forearm.
    // Nominal body length: 84 cm from rear stock (-33) to front stirrup (51).
    // Remove 11 cm at the rear only; keep the hand dock, grip and front assembly fixed.
    constexpr double RearTrimCm=11.0;
    Wood->AddInstance(Beam(FVector(-44+RearTrimCm,0,1),FVector(34,0,3),5.6,6.2));
    Wood->AddInstance(Beam(FVector(-8,-3,-2),FVector(-9,-3,-15),3.4,4.2));
    Wood->AddInstance(Beam(FVector(-2,0,-1.5),FVector(34,0,-1.5),4.8,4.0));
    // Small concave butt pad: 12 cm high and 5 cm wide, rather than a solid slab.
    for(int32 I=0;I<28;++I){
        const double Z0=-6+12.*I/28.,Z1=-6+12.*(I+1)/28.;
        const FVector A(-41.5+RearTrimCm-2.0*FMath::Square(Z0/6),0,Z0),B(-41.5+RearTrimCm-2.0*FMath::Square(Z1/6),0,Z1);
        const FVector D=(B-A).GetSafeNormal();Wood->AddInstance(Beam(A-D*.35,B+D*.35,2.3,5.0));
    }
    // Fine paired guide rails and a compact trigger/string catch housing.
    for(int32 Side:{-1,1})Box(Metal,FVector(10,Side*2.1,5.1),FVector(72,.55,.8));
    Box(Metal,FVector(-12,0,5.2),FVector(7,5,2.2));
    Box(Metal,FVector(29,0,3),FVector(6,7,5));
    const double TipX=24-5*DrawAmount,PullX=24-40*DrawAmount;
    for(int32 Side:{-1,1}){
        FVector Last(30,Side*3.5,6);
        for(int32 I=1;I<=28;++I){const double T=I/28.;const FVector Next(30+(TipX-30)*T-5*FMath::Sin(PI*T),Side*(3.5+34.5*T),6);
            Metal->AddInstance(Beam(Last,Next,.9,2.7-1.6*T));Last=Next;}
        Cord->AddInstance(Beam(Last,FVector(PullX,0,6),.18,.18));
    }
    // Rounded open foot stirrup, with no large block around the bolt channel.
    FVector Last(31,-5.5,0);
    for(int32 I=1;I<=32;++I){const double T=PI*I/32.;const FVector Next(31+20*FMath::Sin(T),-5.5*FMath::Cos(T),0);
        Metal->AddInstance(Beam(Last,Next,.75,.75));Last=Next;}
    // Open trigger: the compact grip sits inside the hand, without a surrounding guard.
    Metal->AddInstance(Beam(FVector(-3,-3,-3),FVector(-3.8,-3,-6),.45,.6));
    GripRight->SetRelativeLocation(FVector(-8.5,-3,-8.5));SupportLeft->SetRelativeLocation(FVector(23,0,-4));
    Shoulder->SetRelativeLocation(FVector(-43+RearTrimCm,0,0));BoltRest->SetRelativeLocation(FVector(10,0,6));
    Muzzle->SetRelativeLocation(FVector(51,0,6));StringCatch->SetRelativeLocation(FVector(PullX,0,6));
    if(bLoaded){
        Bolt->AddInstance(Beam(FVector(PullX,0,6),FVector(51,0,6),.5,.5));
        for(int32 Side:{-1,1})Box(Metal,FVector(PullX+6,Side*.7,6),FVector(7,.18,1.8));
    }
    for(auto* C:GetComponents())if(auto* Head=Cast<UStaticMeshComponent>(C);Head&&Head->GetFName()==TEXT("BoltHead")){
        Head->SetRelativeTransform(FTransform(FQuat::FindBetweenNormals(FVector::UpVector,FVector::ForwardVector),FVector(53.5,0,6),FVector(.02,.02,.05)));
        Head->SetMaterial(0,Metal->GetMaterial(0));Head->SetVisibility(bLoaded);
    }
}
