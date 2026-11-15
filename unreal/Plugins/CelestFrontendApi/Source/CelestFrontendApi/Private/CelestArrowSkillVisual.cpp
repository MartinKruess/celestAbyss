#include "CelestArrowSkillVisual.h"
#include "CelestArrowProjectile.h"
#include "CelestPrototypeBow.h"
#include "Components/SceneComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"

ACelestArrowSkillVisual::ACelestArrowSkillVisual()
{
    PrimaryActorTick.bCanEverTick=true;SetActorEnableCollision(false);
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SkillFilaments")));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Game/Combat/Projectiles/Arrow/SkillEffects/M_ArrowFilament.M_ArrowFilament"));
    Core=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("WhiteHotFilaments"));
    Halo=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("ColoredFilamentGlow"));
    for(auto* C:{Core.Get(),Halo.Get()})
    {
        C->SetupAttachment(RootComponent);if(Cylinder.Succeeded())C->SetStaticMesh(Cylinder.Object);
        if(Material.Succeeded())C->SetMaterial(0,Material.Object);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->SetAffectDistanceFieldLighting(false);
        C->SetReceivesDecals(false);C->SetCanEverAffectNavigation(false);
    }
}
void ACelestArrowSkillVisual::Prepare(uint8 Style)
{
    VisualStyle=FMath::Clamp<uint8>(Style,1,CelestArrowStyle::Ancestor);
    if(bReady)return;bReady=true;
    CoreMaterial=Core->CreateDynamicMaterialInstance(0);HaloMaterial=Halo->CreateDynamicMaterialInstance(0);
    const bool Shock=VisualStyle==CelestArrowStyle::Shock;
    const bool Precise=VisualStyle==CelestArrowStyle::Precision;
    if(CoreMaterial){CoreMaterial->SetVectorParameterValue(TEXT("Tint"),(Shock?FLinearColor(.45f,.7f,2.5f):Precise?FLinearColor(2.3f,1.95f,1.25f):FLinearColor(2.4f,1.45f,.42f))*8.f);CoreMaterial->SetScalarParameterValue(TEXT("Opacity"),.9f);}
    if(HaloMaterial){HaloMaterial->SetVectorParameterValue(TEXT("Tint"),(Shock?FLinearColor(.025f,.12f,2.8f):Precise?FLinearColor(1.5f,.65f,.12f):FLinearColor(1.7f,.62f,.065f))*3.f);HaloMaterial->SetScalarParameterValue(TEXT("Opacity"),.16f);}
    if (VisualStyle == CelestArrowStyle::Ancestor)
    {
        if (CoreMaterial)
        {
            CoreMaterial->SetVectorParameterValue(TEXT("Tint"), FLinearColor(.28f, 1.15f, 1.8f));
            CoreMaterial->SetScalarParameterValue(TEXT("Opacity"), .65f);
        }
        if (HaloMaterial)
        {
            HaloMaterial->SetVectorParameterValue(TEXT("Tint"), FLinearColor(.08f, .42f, .85f));
            HaloMaterial->SetScalarParameterValue(TEXT("Opacity"), .12f);
        }
    }
    TArray<FTransform> Empty;Empty.Init(FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector),Capacity);
    Core->AddInstances(Empty,false,false,false);Halo->AddInstances(Empty,false,false,false);
    Motes.Reserve(40);CoreTransforms.Reserve(Capacity);HaloTransforms.Reserve(Capacity);
}
void ACelestArrowSkillVisual::FollowProjectile(AActor* Projectile,uint8 Style)
{
    Prepare(Style);Source=Projectile;bFlying=IsValid(Projectile);bStopped=false;bImpact=false;bPrevious=false;
    Age=0;StoppedAge=0;bCharging=false;
    if(bFlying)
    {
        SetActorLocation(Projectile->GetActorLocation());ReleaseNormal=Projectile->GetActorForwardVector();
        ReleaseOrigin=Projectile->GetActorLocation()-ReleaseNormal*80.;bClipRelease=true;
        if(auto* Arrow=Cast<ACelestArrowProjectile>(Projectile))Arrow->GetReleasePlane(ReleaseOrigin,ReleaseNormal);
    }
}
void ACelestArrowSkillVisual::FollowCast(AActor* Caster,uint8 Style)
{FollowProjectile(Caster,Style);bCharging=true;}
void ACelestArrowSkillVisual::StopFlight()
{
    if(bStopped)return;bFlying=false;bCharging=false;bStopped=true;StoppedAge=0;Source.Reset();SetLifeSpan(.85f);
}
void ACelestArrowSkillVisual::Emit(FVector P,FVector V,float Life)
{
    FMote M{P,V,0,Life};if(Motes.Num()<40)Motes.Add(M);else Motes[Random.RandRange(0,39)]=M;
}
void ACelestArrowSkillVisual::Beam(FVector A,FVector B,double Width,float Strength)
{
    if(CoreTransforms.Num()>=Capacity||Strength<=.001f)return;
    if(bClipRelease&&!bImpact)
    {
        const double DA=FVector::DotProduct(A-ReleaseOrigin,ReleaseNormal)-2.,DB=FVector::DotProduct(B-ReleaseOrigin,ReleaseNormal)-2.;
        if(DA<0&&DB<0)return;
        const FVector OldA=A,OldB=B;
        if(DA<0)A=FMath::Lerp(OldA,OldB,-DA/(DB-DA));
        if(DB<0)B=FMath::Lerp(OldA,OldB,DA/(DA-DB));
    }
    const FVector D=B-A;const double L=D.Size();if(L<.015)return;
    const FQuat Q=FRotationMatrix::MakeFromZ(D/L).ToQuat();
    const double W=Width*2.*FMath::Sqrt(FMath::Clamp(Strength,0.f,1.f));
    CoreTransforms.Emplace(Q,(A+B)*.5,FVector(W/100.,W/100.,L/100.));
    HaloTransforms.Emplace(Q,(A+B)*.5,FVector(W*5./100.,W*5./100.,L/100.));
}
void ACelestArrowSkillVisual::Ring(FVector Center,FVector X,FVector Y,double Radius,int32 Segments,double Width)
{
    for(int32 I=0;I<Segments;++I)
    {
        const double A=I*UE_TWO_PI/Segments,B=(I+1)*UE_TWO_PI/Segments;
        Beam(Center+(X*FMath::Cos(A)+Y*FMath::Sin(A))*Radius,Center+(X*FMath::Cos(B)+Y*FMath::Sin(B))*Radius,Width);
    }
}
void ACelestArrowSkillVisual::BurstAtSurface(FVector Position,FVector Normal,UPrimitiveComponent* Surface,uint8 Style,FName Bone)
{
    Prepare(Style);StopFlight();bImpact=true;SetActorLocation(Position);ImpactNormal=Normal.GetSafeNormal();SurfaceComponent=Surface;SurfaceBone=Bone;
    FVector X,Y;ImpactNormal.FindBestAxisVectors(X,Y);
    const bool Shock=VisualStyle==CelestArrowStyle::Shock;
    for(int32 I=0;I<(Shock?12:30);++I)Emit(Position+ImpactNormal*.7,(Random.VRand()+ImpactNormal*.8)*Random.FRandRange(Shock?15:25,Shock?45:145),Random.FRandRange(.16f,Shock?.25f:.5f));
    if(VisualStyle!=CelestArrowStyle::Shock||!IsValid(Surface))return;
    const FTransform Frame=Surface->GetSocketTransform(Bone,RTS_World);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(CelestShockSurface),false);
    for(int32 Arm=0;Arm<3;++Arm)
    {
        FSurfaceArc Arc;
        const double Angle=Arm*UE_TWO_PI/3.+.4;
        const FVector Tangent=X*FMath::Cos(Angle)+Y*FMath::Sin(Angle);
        const FVector Side=FVector::CrossProduct(ImpactNormal,Tangent);
        Arc.LocalPoints.Add(Frame.InverseTransformPosition(Position+ImpactNormal*.35));
        for(int32 Step=1;Step<=6;++Step)
        {
            const FVector P=Position+Tangent*(15.*Step/6.)+Side*(Step<6?Random.FRandRange(-.85,.85):0.);
            FHitResult Hit;
            if(!Surface->LineTraceComponent(Hit,P+ImpactNormal*15,P-ImpactNormal*15,Query))break;
            Arc.LocalPoints.Add(Frame.InverseTransformPosition(Hit.ImpactPoint+Hit.ImpactNormal*.35));
        }
        if(Arc.LocalPoints.Num()>1)SurfaceArcs.Add(MoveTemp(Arc));
    }
}
void ACelestArrowSkillVisual::Flight(FVector Tip)
{
    FVector Side,Up;Forward.FindBestAxisVectors(Side,Up);
    const double T=Age;
    const double Available=bCharging?16.:FMath::Max(0.,FVector::DotProduct(Tip-ReleaseOrigin,ReleaseNormal)-2.);
    if(Available<.1)return;
    if (VisualStyle == CelestArrowStyle::Ancestor)
    {
        const double Length = FMath::Min(58., Available);
        for (int32 Segment = 0; Segment < 6; ++Segment)
        {
            const double Start = Length * Segment / 6.;
            const double End = Length * (Segment + 1) / 6.;
            const float Strength = 1.f - Segment / 6.f;
            Beam(Tip - Forward * End, Tip - Forward * Start, .14 * Strength, Strength);
        }
        const float ReleaseFlash = FMath::Clamp(1.f - Age / .085f, 0.f, 1.f);
        if (ReleaseFlash > 0.f)
            Beam(Tip - Forward * FMath::Min(8., Available), Tip, .28, ReleaseFlash);
        return;
    }
    if(VisualStyle==CelestArrowStyle::Precision)
    {
        // A straight, needle-bright core and sparse parallel gold threads.
        const double Length=FMath::Min(145.,Available);
        Beam(Tip-Forward*Length,Tip+Forward*2,.24);
        for(int32 I=0;I<4;++I)
        {
            const double A=I*UE_TWO_PI/4.+T*.6;FVector Offset=(Side*FMath::Cos(A)+Up*FMath::Sin(A))*2.8;
            Beam(Tip-Forward*FMath::Min(100.+I*13,Length)+Offset,Tip-Forward*FMath::Min(5.,Length)+Offset*.15,.085);
        }
        Ring(Tip,Side,Up,2.3+FMath::Sin(T*19)*.3,12,.1);
    }
    else if(VisualStyle==CelestArrowStyle::Shock)
    {
        // Independent jagged channels and outward forks, refreshed like electricity.
        const double Frame=FMath::FloorToDouble(T*28),Length=FMath::Min(125.,Available);
        for(int32 Lane=0;Lane<3;++Lane)
        {
            FVector Prev=Tip-Forward*Length;
            for(int32 I=1;I<=10;++I)
            {
                const double D=Length*(1-I/10.);
                const double A=FMath::Sin(Frame*5.13+I*7.17+Lane*1.9),B=FMath::Sin(Frame*3.31+I*4.77+Lane*6.2);
                FVector P=Tip-Forward*D+(Side*A+Up*B)*(I==10?0:3.5+Lane*2);
                Beam(Prev,P,Lane==0?.26:.14);
                if(I==3||I==6||I==8)
                {
                    FVector Fork=P-Forward*7+(Side*B+Up*A)*12;
                    Beam(P,Fork,.105);Beam(Fork,Fork-Forward*8+Up*B*5,.06);
                }
                Prev=P;
            }
        }
    }
    else
    {
        // True 3D nested helices: wide at the rear, converging on the arrowhead.
        const double Length=FMath::Min(175.,Available),RadiusScale=.3+.7*Length/175.;
        Beam(Tip-Forward*Length,Tip+Forward*3,.32);
        for(int32 Strand=0;Strand<3;++Strand)
        {
            FVector Prev=Tip;
            for(int32 I=0;I<=48;++I)
            {
                const double U=I/48.,D=Length*(1-U),Radius=(2.+20.*FMath::Pow(1-U,.65))*RadiusScale;
                const double A=U*UE_TWO_PI*(Strand==0?3.:2.3)+Strand*UE_TWO_PI/3.-T*3.2;
                const FVector P=Tip-Forward*D+(Side*FMath::Cos(A)+Up*FMath::Sin(A))*Radius;
                if(I)Beam(Prev,P,Strand==0?.22:.125);Prev=P;
            }
        }
    }
    // A small moving star at the arrowhead ties the threads to the actual tip.
    if(VisualStyle!=CelestArrowStyle::Shock)
    {
        const double R=VisualStyle==CelestArrowStyle::Reinforced?5.:3.;
        Beam(Tip-Side*R,Tip+Side*R,.13);Beam(Tip-Up*R*.7,Tip+Up*R*.7,.13);
    }
}
void ACelestArrowSkillVisual::ImpactVisual()
{
    const float Fade=FMath::Square(FMath::Max(0.f,1-StoppedAge/.55f));
    const FVector Origin=GetActorLocation();FVector X,Y;ImpactNormal.FindBestAxisVectors(X,Y);
    if(VisualStyle==CelestArrowStyle::Shock&&SurfaceComponent.IsValid())
    {
        const FTransform Frame=SurfaceComponent->GetSocketTransform(SurfaceBone,RTS_World);
        for(const auto& Arc:SurfaceArcs)
        {
            const int32 Visible=FMath::Clamp(FMath::CeilToInt(StoppedAge/.1f*6),1,Arc.LocalPoints.Num()-1);
            for(int32 I=1;I<=Visible;++I)
            {
                const float Flicker=.55+.45*FMath::Abs(FMath::Sin(StoppedAge*95+I*2.3));
                Beam(Frame.TransformPosition(Arc.LocalPoints[I-1]),Frame.TransformPosition(Arc.LocalPoints[I]),.42,Fade*Flicker);
            }
        }
    }
    else if(StoppedAge<.33f)
    {
        const double Radius=(VisualStyle==CelestArrowStyle::Reinforced?28.:12.)*StoppedAge/.33;
        Ring(Origin+ImpactNormal*.5,X,Y,Radius,24,.15*Fade);
        if(VisualStyle==CelestArrowStyle::Reinforced)Ring(Origin+ImpactNormal*.7,X,Y,Radius*.6,20,.12*Fade);
    }
}
void ACelestArrowSkillVisual::Tick(float Seconds){Super::Tick(Seconds);AdvanceVisual(Seconds);}
void ACelestArrowSkillVisual::AdvanceVisual(float Seconds)
{
    if(GetNetMode()==NM_DedicatedServer||!bReady||!FMath::IsFinite(Seconds)||Seconds<=0)return;
    const float Dt=FMath::Min(Seconds,.1f);Age+=Dt;CoreTransforms.Reset();HaloTransforms.Reset();
    if(bFlying&&!Source.IsValid())StopFlight();
    if(bFlying)
    {
        if(auto* Arrow=Cast<ACelestArrowProjectile>(Source.Get()))Arrow->GetReleasePlane(ReleaseOrigin,ReleaseNormal);
        FVector Tip=Source->GetActorLocation();Forward=Source->GetActorForwardVector();
        if(bCharging)
        {
            // Follow the actual nocked arrow rather than an independent point in front of the caster.
            TArray<AActor*> Attached;Source->GetAttachedActors(Attached);ACelestPrototypeBow* Bow=nullptr;
            for(auto* Actor:Attached)if(Actor->ActorHasTag(TEXT("HunterTestBow")))Bow=Cast<ACelestPrototypeBow>(Actor);
            SetActorHiddenInGame(!Bow||Bow->DrawAmount<=.01f);
            if(!Bow||Bow->DrawAmount<=.01f)return;
            Forward=Bow->GetActorForwardVector();ReleaseNormal=Forward;ReleaseOrigin=Bow->ArrowRest->GetComponentLocation();Tip=ReleaseOrigin+Forward*(22.f*Bow->HeightCm/160.f);
        }
        if(!bPrevious){Previous=Tip;bPrevious=true;}
        Flight(Tip);if(VisualStyle!=CelestArrowStyle::Ancestor)Emission+=Dt;
        const float Period=bCharging?.06f:.014f;
        const int32 Count=FMath::Min(8,FMath::FloorToInt(Emission/Period));Emission-=Count*Period;
        for(int32 I=0;I<Count;++I)
        {
            FVector P=FMath::Lerp(Previous,Tip,float(I+1)/FMath::Max(1,Count));
            Emit(P,Random.VRand()*Random.FRandRange(15,70)-Forward*20,Random.FRandRange(.18,.42));
        }
        Previous=Tip;
    }
    if(bStopped){StoppedAge+=Dt;if(bImpact)ImpactVisual();}
    for(auto& M:Motes)
    {
        if(M.Age>=M.Life)continue;M.Age+=Dt;M.Velocity.Z-=70*Dt;M.Position+=M.Velocity*Dt;
        const float Fade=FMath::Max(0.f,1-M.Age/M.Life);
        Beam(M.Position,M.Position+M.Velocity.GetSafeNormal()*(1.2+3*Fade),.16,Fade);
        if(VisualStyle==CelestArrowStyle::Precision&&Fade>.5)
        {
            Beam(M.Position-FVector(0,0,1.3),M.Position+FVector(0,0,1.3),.08,Fade);
            Beam(M.Position-FVector(0,1.3,0),M.Position+FVector(0,1.3,0),.08,Fade);
        }
    }
    const FTransform Hidden(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector);
    const int32 Used=CoreTransforms.Num();CoreTransforms.SetNum(Capacity);HaloTransforms.SetNum(Capacity);
    for(int32 I=Used;I<Capacity;++I)CoreTransforms[I]=HaloTransforms[I]=Hidden;
    Core->BatchUpdateInstancesTransforms(0,CoreTransforms,true,true,true);Halo->BatchUpdateInstancesTransforms(0,HaloTransforms,true,true,true);
    if(bStopped&&StoppedAge>.8f)Destroy();
}
