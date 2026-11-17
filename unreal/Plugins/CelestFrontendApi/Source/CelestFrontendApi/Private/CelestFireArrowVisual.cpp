#include "CelestFireArrowVisual.h"
#include "CelestArrowProjectile.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

ACelestFireArrowVisual::ACelestFireArrowVisual()
{
    PrimaryActorTick.bCanEverTick=true;SetActorEnableCollision(false);
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("FireOrigin")));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Quad(TEXT("/Engine/BasicShapes/Plane.Plane"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Flame(TEXT("/Game/Combat/Projectiles/Arrow/Fire/M_FireArrowFlame.M_FireArrowFlame"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Spark(TEXT("/Game/Combat/Projectiles/Arrow/Fire/M_FireArrowSpark.M_FireArrowSpark"));
    for(int32 I=0;I<43;++I)
    {
        auto* Card=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("FireCard%d"),I));
        Card->SetupAttachment(RootComponent);if(Quad.Succeeded())Card->SetStaticMesh(Quad.Object);
        Card->SetCollisionEnabled(ECollisionEnabled::NoCollision);Card->SetCastShadow(false);Card->SetAffectDistanceFieldLighting(false);
        Card->SetVisibility(false);Card->SetReceivesDecals(false);
        if(UMaterialInterface* M=I<11?Flame.Object.Get():Spark.Object.Get())Card->SetMaterial(0,M);
        Cards.Add(Card);
    }
    Particles.SetNum(43);
}
void ACelestFireArrowVisual::FollowProjectile(AActor* Projectile)
{
    Source=Projectile;bFlying=IsValid(Projectile);bStopped=false;bHasPrevious=false;
    if(bFlying){SetActorLocation(Projectile->GetActorLocation());Forward=Projectile->GetActorForwardVector();}
    if(auto* Arrow=Cast<ACelestArrowProjectile>(Projectile))bClipRelease=Arrow->GetReleasePlane(ReleaseOrigin,ReleaseNormal);
}
void ACelestFireArrowVisual::StopFlight()
{
    if(bStopped)return;
    bFlying=false;bStopped=true;StoppedAge=0;Source.Reset();
    for(int32 I=0;I<3;++I)Cards[I]->SetVisibility(false);
    SetLifeSpan(1.1f);
}
void ACelestFireArrowVisual::Emit(FVector Position,FVector Velocity,float Life,float Size,bool bFlame)
{
    // Separate bounded pools retain flame and spark material assignments.
    int32 First=bFlame?3:11,Count=bFlame?8:32;
    int32 Slot=First+(Cursor++%Count);
    Particles[Slot]={Position,Velocity,0,Life,Size,bFlame};
}
void ACelestFireArrowVisual::BurstAtSurface(FVector Position,FVector Normal)
{
    StopFlight();bClipRelease=false;SetActorLocation(Position);Forward=Normal.GetSafeNormal();
    for(int32 I=0;I<24;++I)
    {
        FVector V=(Random.VRand()+Forward*1.5).GetSafeNormal()*Random.FRandRange(100,290);
        Emit(Position+Forward*2,V,Random.FRandRange(.25,.7),Random.FRandRange(2,5),false);
    }
    for(int32 I=0;I<6;++I)Emit(Position+Random.VRand()*5,(Random.VRand()+Forward)*40+FVector(0,0,30),.3f+I*.035f,Random.FRandRange(15,25),true);
}
void ACelestFireArrowVisual::Tick(float DeltaSeconds){Super::Tick(DeltaSeconds);AdvanceVisual(DeltaSeconds);}
void ACelestFireArrowVisual::Draw(int32 Index,FVector Position,FVector Axis,float Length,float Width,float Fade,float Heat)
{
    if(!Materials.IsValidIndex(Index))
    {
        Materials.SetNum(Cards.Num());
    }
    if(!Materials[Index])Materials[Index]=Cards[Index]->CreateDynamicMaterialInstance(0);
    if(!Materials[Index])return;
    FVector Camera=Position+FVector(0,-500,200);
    if(auto* C=UGameplayStatics::GetPlayerCameraManager(this,0))Camera=C->GetCameraLocation();
    const FVector X=Axis.GetSafeNormal();
    FVector Z=(Camera-Position).GetSafeNormal();Z=(Z-X*FVector::DotProduct(X,Z)).GetSafeNormal();
    if(Z.IsNearlyZero())Z=FVector::CrossProduct(X,FVector::UpVector).GetSafeNormal();
    if(Z.IsNearlyZero())Z=FVector::RightVector;
    if(bClipRelease)
    {
        const double Available=FVector::DotProduct(Position-ReleaseOrigin,ReleaseNormal)-2.;
        if(Available<=0){Cards[Index]->SetVisibility(false);return;}
        const FVector Y=FVector::CrossProduct(Z,X).GetSafeNormal();
        const double HalfExtent=(Length*FMath::Abs(FVector::DotProduct(X,ReleaseNormal))+Width*FMath::Abs(FVector::DotProduct(Y,ReleaseNormal)))*.5;
        const double Scale=FMath::Min(1.,Available/FMath::Max(.001,HalfExtent));Length*=Scale;Width*=Scale;
    }
    Cards[Index]->SetWorldLocationAndRotation(Position,FRotationMatrix::MakeFromXZ(X,Z).Rotator());
    Cards[Index]->SetWorldScale3D(FVector(Length/100.,Width/100.,1));
    Materials[Index]->SetScalarParameterValue(TEXT("Fade"),Fade);
    Materials[Index]->SetScalarParameterValue(TEXT("Seed"),Index*.719f);
    Materials[Index]->SetScalarParameterValue(TEXT("Heat"),Heat);
    Cards[Index]->SetVisibility(Fade>.002f);
}
void ACelestFireArrowVisual::AdvanceVisual(float DeltaSeconds)
{
    if(GetNetMode()==NM_DedicatedServer||!FMath::IsFinite(DeltaSeconds)||DeltaSeconds<=0)return;
    const float Dt=FMath::Min(DeltaSeconds,.1f);Clock+=Dt;
    if(bFlying&&!Source.IsValid())StopFlight();
    if(bFlying)
    {
        if(auto* Arrow=Cast<ACelestArrowProjectile>(Source.Get()))bClipRelease=Arrow->GetReleasePlane(ReleaseOrigin,ReleaseNormal);
        FVector Tip=Source->GetActorLocation();Forward=Source->GetActorForwardVector();
        if(!bHasPrevious){Previous=Tip;bHasPrevious=true;}
        // Three independently distorted layers leave the shaft and feathers readable.
        for(int32 I=0;I<3;++I)
        {
            FVector Offset(0,FMath::Sin(Clock*13+I*2)*2,FMath::Cos(Clock*17+I)*2);
            Draw(I,Tip-Forward*(12+I*5)+Offset,Forward,44-I*5,18-I*2,.78f-I*.16f,1.f);
        }
        Emission+=Dt;
        int32 Count=FMath::Min(8,FMath::FloorToInt(Emission/.015f));Emission-=Count*.015f;
        for(int32 I=0;I<Count;++I)
        {
            const FVector P=FMath::Lerp(Previous,Tip,float(I+1)/FMath::Max(1,Count))-Forward*10;
            Emit(P,Random.VRand()*Random.FRandRange(15,55)-Forward*35,.25f+Random.FRand()*.17f,Random.FRandRange(1.5f,3.7f),false);
            Emit(P,Random.VRand()*12-Forward*18,.19f,Random.FRandRange(13,22),true);
        }
        Previous=Tip;
    }
    if(bStopped)StoppedAge+=Dt;
    for(int32 I=3;I<Particles.Num();++I)
    {
        auto& P=Particles[I];if(P.Life<=0)continue;
        P.Age+=Dt;if(P.Age>=P.Life){P.Life=0;Cards[I]->SetVisibility(false);continue;}
        P.Velocity.Z+=(P.bFlame?60:-110)*Dt;P.Position+=P.Velocity*Dt;
        const float Remaining=1-P.Age/P.Life;
        Draw(I,P.Position,P.bFlame?Forward:P.Velocity.GetSafeNormal(),P.Size*(P.bFlame?1.8f:1.f),P.Size*(P.bFlame?.9f:.2f),Remaining*Remaining*(P.bFlame?.42f:1.f),Remaining);
    }
    if(bStopped&&StoppedAge>1.05f)Destroy();
}
