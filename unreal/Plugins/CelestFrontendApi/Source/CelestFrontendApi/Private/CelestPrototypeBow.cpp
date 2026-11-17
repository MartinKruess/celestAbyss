#include "CelestPrototypeBow.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    FTransform Segment(FVector A,FVector B,double XRadius,double YRadius)
    {
        const FVector D=B-A;
        return FTransform(FQuat::FindBetweenNormals(FVector::UpVector,D.GetSafeNormal()),(A+B)*.5,FVector(XRadius/50.,YRadius/50.,D.Size()/100.));
    }
}
ACelestPrototypeBow::ACelestPrototypeBow()
{
    PrimaryActorTick.bCanEverTick=false;bReplicates=false;SetActorEnableCollision(false);
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("BowRoot")));
    Wood=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("WoodLimbs"));
    Leather=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("LeatherGrip"));
    UpperString=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("UpperString"));
    LowerString=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LowerString"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    for(UStaticMeshComponent* C:TArray<UStaticMeshComponent*>{Wood.Get(),Leather.Get(),UpperString.Get(),LowerString.Get()})
    {
        C->SetupAttachment(RootComponent);C->SetMobility(EComponentMobility::Movable);
        if(Cylinder.Succeeded())C->SetStaticMesh(Cylinder.Object);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCanEverAffectNavigation(false);
    }
    // Cosmetic nocked arrow: shaft lies above the closed holding fingers.
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
    auto* Shaft=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NockedArrowShaft"));
    auto* Tip=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NockedArrowTip"));
    for(auto* C:{Shaft,Tip}){C->SetupAttachment(RootComponent);C->SetMobility(EComponentMobility::Movable);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCanEverAffectNavigation(false);}
    if(Cylinder.Succeeded())Shaft->SetStaticMesh(Cylinder.Object);
    if(Cone.Succeeded())Tip->SetStaticMesh(Cone.Object);
    GripLeft=CreateDefaultSubobject<USceneComponent>(TEXT("Grip_LeftHand"));
    SupportRight=CreateDefaultSubobject<USceneComponent>(TEXT("Support_RightHand"));
    StringTop=CreateDefaultSubobject<USceneComponent>(TEXT("String_Top"));
    StringBottom=CreateDefaultSubobject<USceneComponent>(TEXT("String_Bottom"));
    StringPull=CreateDefaultSubobject<USceneComponent>(TEXT("String_Pull"));
    ArrowRest=CreateDefaultSubobject<USceneComponent>(TEXT("Arrow_Rest"));
    for(auto* C:{GripLeft.Get(),SupportRight.Get(),StringTop.Get(),StringBottom.Get(),StringPull.Get(),ArrowRest.Get()})C->SetupAttachment(RootComponent);
}
void ACelestPrototypeBow::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    for(const auto& Pair:TArray<TPair<UStaticMeshComponent*,const TCHAR*>>{
        {Wood,TEXT("/Game/Combat/Weapons/Bows/Prototype/M_BowWood.M_BowWood")},
        {Leather,TEXT("/Game/Combat/Weapons/Bows/Prototype/M_BowLeather.M_BowLeather")}})
        if(auto* M=LoadObject<UMaterialInterface>(nullptr,Pair.Value,nullptr,LOAD_NoWarn))Pair.Key->SetMaterial(0,M);
    Rebuild();SetStringAppearance(StringTint,StringGlow);
}
void ACelestPrototypeBow::SetDrawAmount(float Amount)
{
    DrawAmount=FMath::IsFinite(Amount)?FMath::Clamp(Amount,0.f,1.f):0.f;Rebuild();
}
void ACelestPrototypeBow::Rebuild()
{
    HeightCm=FMath::IsFinite(HeightCm)?FMath::Clamp(HeightCm,80.f,220.f):160.f;
    const double Scale=HeightCm/160.,Half=HeightCm*.5,Draw=FMath::Clamp(double(DrawAmount),0.,1.);
    const double TipX=(-12.-8.*Draw)*Scale,PullX=(-12.-65.*Draw)*Scale;
    // Fixed string length: bending the limbs compensates for the pulled centre.
    const double TipZ=FMath::Sqrt(Half*Half-FMath::Square(TipX-PullX)-FMath::Square(2.6*Scale));
    const FVector Top(TipX,0,TipZ+7*Scale),Bottom(TipX,0,-TipZ+7*Scale),Pull(PullX,2.6*Scale,7*Scale);
    StringTop->SetRelativeLocation(Top);StringBottom->SetRelativeLocation(Bottom);StringPull->SetRelativeLocation(Pull);
    GripLeft->SetRelativeLocation(FVector::ZeroVector);ArrowRest->SetRelativeLocation(FVector(0,2.6*Scale,7*Scale));
    auto Point=[&](double T,int32 Sign){return FVector(TipX*T+10.*Scale*FMath::Sin(PI*T),0,Sign*TipZ*T+7*Scale*T);};
    SupportRight->SetRelativeLocation(Point(.22,1)+FVector(-1.5*Scale,0,0));
    Wood->ClearInstances();Leather->ClearInstances();
    for(int32 Sign:{-1,1})for(int32 I=0;I<32;++I)
    {
        const double T=double(I)/32.,Next=double(I+1)/32.;
        const double Width=Scale*(1.7-1.15*Next);
        Wood->AddInstance(Segment(Point(T,Sign),Point(Next,Sign),.7*Scale,Width));
    }
    for(int32 I=0;I<12;++I)
    {
        const double Z=(-9.+I*1.5)*Scale;
        Leather->AddInstance(Segment(FVector(0,0,Z),FVector(0,0,Z+1.4*Scale),1.05*Scale,2.05*Scale));
    }
    for(auto* Component:GetComponents())if(auto* C=Cast<UStaticMeshComponent>(Component))
    {
        if(C->GetFName()==TEXT("NockedArrowShaft")){C->SetRelativeTransform(Segment(FVector(PullX,2.6*Scale,7*Scale),FVector(20*Scale,2.6*Scale,7*Scale),.22*Scale,.22*Scale));C->SetVisibility(Draw>.01);}
        if(C->GetFName()==TEXT("NockedArrowTip")){C->SetRelativeLocation(FVector(22*Scale,2.6*Scale,7*Scale));C->SetRelativeRotation(FRotator(90,0,0));C->SetRelativeScale3D(FVector(.025,.025,.04)*Scale);C->SetVisibility(Draw>.01);}
    }
    UpperString->SetRelativeTransform(Segment(Top,Pull,.09*Scale,.09*Scale));
    LowerString->SetRelativeTransform(Segment(Pull,Bottom,.09*Scale,.09*Scale));
}
void ACelestPrototypeBow::SetStringAppearance(FLinearColor Tint,float Glow)
{
    StringTint=Tint;StringGlow=FMath::IsFinite(Glow)?FMath::Clamp(Glow,0.f,20.f):0.f;
    if(!StringMaterial)
        if(auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Combat/Weapons/Bows/Prototype/M_BowString.M_BowString"),nullptr,LOAD_NoWarn))
            StringMaterial=UMaterialInstanceDynamic::Create(M,this);
    if(StringMaterial)
    {
        StringMaterial->SetVectorParameterValue(TEXT("Tint"),StringTint);StringMaterial->SetScalarParameterValue(TEXT("Glow"),StringGlow);
        UpperString->SetMaterial(0,StringMaterial);LowerString->SetMaterial(0,StringMaterial);
    }
}
