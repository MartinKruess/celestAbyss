#include "CelestBodyBuffVisual.h"
#include "CelestPlayerState.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"

ACelestBodyBuffVisual::ACelestBodyBuffVisual()
{
    PrimaryActorTick.bCanEverTick=true;SetActorEnableCollision(false);bReplicates=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("BodyBuffBurst")));
    Core=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Core"));
    Halo=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Halo"));
    Glow=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Glow"));
    Star=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Star"));
    Wisp=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Wisp"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Beam(TEXT("/Game/Combat/SelfBuffs/Drafts/M_SelfBuffBeam.M_SelfBuffBeam"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlowMat(TEXT("/Game/Combat/SelfBuffs/Drafts/M_SelfBuffGlow.M_SelfBuffGlow"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Ember(TEXT("/Game/Combat/SelfBuffs/Drafts/M_PhysicalBuffEmber.M_PhysicalBuffEmber"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Flame(TEXT("/Game/Combat/SelfBuffs/Drafts/M_PhysicalBuffVeil.M_PhysicalBuffVeil"));
    for(auto* C:{Core.Get(),Halo.Get(),Glow.Get(),Star.Get(),Wisp.Get()})
    {
        C->SetupAttachment(RootComponent);C->SetMobility(EComponentMobility::Movable);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);
        C->SetAffectDistanceFieldLighting(false);C->SetReceivesDecals(false);C->SetCanEverAffectNavigation(false);
        const bool bBeam=C==Core||C==Halo;
        if(bBeam&&Cylinder.Succeeded())C->SetStaticMesh(Cylinder.Object);
        if(!bBeam&&Plane.Succeeded())C->SetStaticMesh(Plane.Object);
        if(bBeam&&Beam.Succeeded())C->SetMaterial(0,Beam.Object);
        if(C==Glow&&GlowMat.Succeeded())C->SetMaterial(0,GlowMat.Object);
        if(C==Star&&Ember.Succeeded())C->SetMaterial(0,Ember.Object);
        if(C==Wisp&&Flame.Succeeded())C->SetMaterial(0,Flame.Object);
    }
}
void ACelestBodyBuffVisual::Start(ACharacter* Character,ECelestBodyBuffStyle Style)
{
    if(bStarted)return;
    if(!IsValid(Character)||GetNetMode()==NM_DedicatedServer||Style==ECelestBodyBuffStyle::None){Destroy();return;}
    bStarted=true;Source=Character;SetOwner(Character);
    for(auto* C:{Core.Get(),Halo.Get(),Glow.Get(),Star.Get(),Wisp.Get()})
    {
        TArray<FTransform> Empty;Empty.Init(FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector),
            C==Core||C==Halo?CelestBodyVisual::BeamCapacity:CelestBodyVisual::CardCapacity);
        C->AddInstances(Empty,false,false,false);
        if(auto* M=C->CreateDynamicMaterialInstance(0))
        {
            M->SetVectorParameterValue(TEXT("Tint"),CelestBodyVisual::Tint(Style,C==Halo));
            M->SetScalarParameterValue(TEXT("Fade"),C==Halo?.12f:.85f);
            if(C==Wisp)FlameMaterial=M;
        }
    }
    SetLifeSpan(float(CelestBodyVisual::Duration));Render();
}
void ACelestBodyBuffVisual::Tick(float Seconds)
{
    Super::Tick(Seconds);if(!bStarted)return;
    const auto* Character=Source.Get();const auto* State=Character?Character->GetPlayerState<ACelestPlayerState>():nullptr;
    Age+=FMath::Max(0.f,Seconds);
    if(!IsValid(Character)||Character->IsActorBeingDestroyed()||(State&&State->Health.Current<=0)||Age>=CelestBodyVisual::Duration){Destroy();return;}
    Render();
}
void ACelestBodyBuffVisual::Render()
{
    const auto* Character=Source.Get();if(!Character)return;
    const FVector Up=FVector::UpVector,Right=Character->GetActorRightVector(),Forward=Character->GetActorForwardVector();
    const FVector Origin=Character->GetActorLocation()-Up*Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const double Scale=Character->GetActorScale3D().GetAbsMax();SetActorLocation(Origin);
    auto WorldPoint=[&](const FVector& P){return Origin+(Right*P.X+Forward*P.Y+Up*P.Z)*Scale;};
    FVector Camera=Origin+Forward*315-Right*105+Up*153;
    if(const auto* PC=GetWorld()->GetFirstPlayerController())if(PC->PlayerCameraManager)Camera=PC->PlayerCameraManager->GetCameraLocation();
    if(FlameMaterial)
    {
        auto Color=[](const FVector& V){return FLinearColor(float(V.X),float(V.Y),float(V.Z),1.f);};
        FlameMaterial->SetVectorParameterValue(TEXT("EffectOrigin"),Color(Origin));
        FlameMaterial->SetVectorParameterValue(TEXT("EffectRight"),Color(Right));
        FlameMaterial->SetVectorParameterValue(TEXT("EffectForward"),Color(Forward));
        FlameMaterial->SetScalarParameterValue(TEXT("EffectScale"),float(Scale));
        FlameMaterial->SetScalarParameterValue(TEXT("Age"),float(Age));
    }
    const auto F=CelestBodyVisual::Sample(Age);TArray<FTransform> Cores,Halos,Glows,Stars,Wisps;
    for(const auto& B:F.Beams)
    {
        const FVector A=WorldPoint(B.A),End=WorldPoint(B.B),D=End-A;
        const double L=D.Size();if(L<.001)continue;const FQuat Q=FRotationMatrix::MakeFromZ(D).ToQuat();
        Cores.Emplace(Q,(A+End)*.5,FVector(B.Width*2*Scale/100,B.Width*2*Scale/100,L/100));
        Halos.Emplace(Q,(A+End)*.5,FVector(B.Width*8*Scale/100,B.Width*8*Scale/100,L/100));
    }
    auto Cards=[&](const auto& Items,TArray<FTransform>& Out)
    {
        for(const auto& P:Items)
        {
            const FVector Position=WorldPoint(P.Position),Normal=Camera-Position;
            const FQuat Q=FRotationMatrix::MakeFromZX(Normal,FVector(-Normal.Y,Normal.X,0)).ToQuat();
            Out.Emplace(Q,Position,FVector(P.Size*Scale/100,P.Size*Scale/100,1));
        }
    };
    Cards(F.Glows,Glows);Cards(F.Stars,Stars);
    for(const auto& P:F.Wisps)
    {
        const FVector Position=WorldPoint(P.Position),Normal=Camera-Position;
        const FVector Radial=(Position-Origin).GetSafeNormal2D(),DesiredUp=Up*.9877+Radial*.1564;
        const FQuat Q=FRotationMatrix::MakeFromZX(Normal,FVector::CrossProduct(DesiredUp,Normal)).ToQuat();
        Wisps.Emplace(Q,Position,FVector(P.Width*P.Strength*Scale/100,P.Height*Scale/100,1));
    }
    auto Submit=[](UInstancedStaticMeshComponent* C,TArray<FTransform>& Values,int32 Capacity)
    {
        while(Values.Num()<Capacity)Values.Emplace(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector);
        C->BatchUpdateInstancesTransforms(0,Values,true,true,true);
    };
    Submit(Core,Cores,CelestBodyVisual::BeamCapacity);Submit(Halo,Halos,CelestBodyVisual::BeamCapacity);
    Submit(Glow,Glows,CelestBodyVisual::CardCapacity);Submit(Star,Stars,CelestBodyVisual::CardCapacity);Submit(Wisp,Wisps,CelestBodyVisual::CardCapacity);
}
