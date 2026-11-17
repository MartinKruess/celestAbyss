#include "CelestMovementBuffVisual.h"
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

ACelestMovementBuffVisual::ACelestMovementBuffVisual()
{
    PrimaryActorTick.bCanEverTick=true;SetActorEnableCollision(false);bReplicates=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("MovementBuffBurst")));
    Core=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Core"));
    Halo=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Halo"));
    Glow=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Glow"));
    Mote=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Mote"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> BeamMaterial(TEXT("/Game/Combat/SelfBuffs/Drafts/M_SelfBuffBeam.M_SelfBuffBeam"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlowMaterial(TEXT("/Game/Combat/SelfBuffs/Drafts/M_SelfBuffGlow.M_SelfBuffGlow"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> ParticleMaterial(TEXT("/Game/Combat/SelfBuffs/Drafts/M_MovementBuffMoteSoft.M_MovementBuffMoteSoft"));
    for(auto* C:{Core.Get(),Halo.Get(),Glow.Get(),Mote.Get()})
    {
        C->SetupAttachment(RootComponent);C->SetMobility(EComponentMobility::Movable);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);
        C->SetAffectDistanceFieldLighting(false);C->SetReceivesDecals(false);C->SetCanEverAffectNavigation(false);
        const bool bBeam=C==Core||C==Halo;
        if(bBeam&&Cylinder.Succeeded())C->SetStaticMesh(Cylinder.Object);
        if(!bBeam&&Plane.Succeeded())C->SetStaticMesh(Plane.Object);
        if(bBeam&&BeamMaterial.Succeeded())C->SetMaterial(0,BeamMaterial.Object);
        if(C==Glow&&GlowMaterial.Succeeded())C->SetMaterial(0,GlowMaterial.Object);
        if(C==Mote&&ParticleMaterial.Succeeded())C->SetMaterial(0,ParticleMaterial.Object);
    }
}
void ACelestMovementBuffVisual::Start(ACharacter* Character)
{
    if(bStarted)return;
    if(!IsValid(Character)||GetNetMode()==NM_DedicatedServer){Destroy();return;}
    bStarted=true;Source=Character;SetOwner(Character);
    for(auto* C:{Core.Get(),Halo.Get(),Glow.Get(),Mote.Get()})
    {
        TArray<FTransform> Empty;Empty.Init(FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector),
            C==Core||C==Halo?CelestMovementVisual::BeamCapacity:CelestMovementVisual::CardCapacity);
        C->AddInstances(Empty,false,false,false);
        if(auto* Material=C->CreateDynamicMaterialInstance(0))
        {
            Material->SetVectorParameterValue(TEXT("Tint"),C==Halo?FLinearColor(2.8f,1.35f,.12f):FLinearColor(3.5f,2.f,.22f));
            Material->SetScalarParameterValue(TEXT("Fade"),C==Halo?.12f:.85f);
            if(C==Mote){MoteMaterial=Material;SetParticleOpacity(.72f);}
        }
    }
    // All transforms follow the source explicitly, including after movement resumes.
    SetLifeSpan(float(CelestMovementVisual::Duration));Render();
}
void ACelestMovementBuffVisual::SetParticleOpacity(float Opacity)
{if(MoteMaterial&&FMath::IsFinite(Opacity))MoteMaterial->SetScalarParameterValue(TEXT("Opacity"),FMath::Clamp(Opacity,0.f,1.f));}
void ACelestMovementBuffVisual::Tick(float Seconds)
{
    Super::Tick(Seconds);if(!bStarted)return;
    const auto* Character=Source.Get();
    const auto* State=Character?Character->GetPlayerState<ACelestPlayerState>():nullptr;
    Age+=FMath::Max(0.f,Seconds);
    if(!IsValid(Character)||Character->IsActorBeingDestroyed()||(State&&State->Health.Current<=0)||Age>=CelestMovementVisual::Duration)
    {Destroy();return;}
    Render();
}
void ACelestMovementBuffVisual::Render()
{
    const auto* Character=Source.Get();if(!Character)return;
    const FVector Up=FVector::UpVector,Right=Character->GetActorRightVector(),Forward=Character->GetActorForwardVector();
    const FVector Origin=Character->GetActorLocation()-Up*Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const double Scale=Character->GetActorScale3D().GetAbsMax();
    SetActorLocation(Origin);
    auto WorldPoint=[&](const FVector& P){return Origin+(Right*P.X+Forward*P.Y+Up*P.Z)*Scale;};
    FVector Camera=Origin+Forward*315+Right*(-105)+Up*153;
    if(const auto* PC=GetWorld()->GetFirstPlayerController())if(PC->PlayerCameraManager)Camera=PC->PlayerCameraManager->GetCameraLocation();
    if(MoteMaterial)
    {
        MoteMaterial->SetVectorParameterValue(TEXT("EffectOrigin"),FLinearColor(float(Origin.X),float(Origin.Y),float(Origin.Z),1.f));
        MoteMaterial->SetVectorParameterValue(TEXT("EffectRight"),FLinearColor(float(Right.X),float(Right.Y),float(Right.Z),1.f));
        MoteMaterial->SetVectorParameterValue(TEXT("EffectForward"),FLinearColor(float(Forward.X),float(Forward.Y),float(Forward.Z),1.f));
        MoteMaterial->SetScalarParameterValue(TEXT("EffectScale"),float(Scale));
    }
    auto Frame=CelestMovementVisual::Sample(Age);
    TArray<FTransform> Cores,Halos,Glows,Motes;
    Cores.Reserve(CelestMovementVisual::BeamCapacity);Halos.Reserve(CelestMovementVisual::BeamCapacity);
    for(const auto& B:Frame.Beams)
    {
        const FVector A=WorldPoint(B.A),End=WorldPoint(B.B),D=End-A;
        const double L=D.Size();if(L<.001)continue;
        const FQuat Q=FRotationMatrix::MakeFromZX(D,FVector(D.Y,-D.X,0)).ToQuat();
        Cores.Emplace(Q,(A+End)*.5,FVector(B.Width*2*Scale/100,.10*Scale/100,L*1.03/100));
        Halos.Emplace(Q,(A+End)*.5,FVector(B.Width*6*Scale/100,.14*Scale/100,L*1.05/100));
    }
    auto Cards=[&](const auto& Items,TArray<FTransform>& Out)
    {
        for(const auto& P:Items)
        {
            const FVector Position=WorldPoint(P.Position);
            const FQuat Q=FRotationMatrix::MakeFromZ(Camera-Position).ToQuat();
            Out.Emplace(Q,Position,FVector(P.Size*Scale/100,P.Size*Scale/100,1));
        }
    };
    Cards(Frame.Glows,Glows);Cards(Frame.Motes,Motes);
    auto Submit=[](UInstancedStaticMeshComponent* Component,TArray<FTransform>& Transforms,int32 Capacity)
    {
        const FTransform Hidden(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector);
        while(Transforms.Num()<Capacity)Transforms.Add(Hidden);
        Component->BatchUpdateInstancesTransforms(0,Transforms,true,true,true);
    };
    Submit(Core,Cores,CelestMovementVisual::BeamCapacity);Submit(Halo,Halos,CelestMovementVisual::BeamCapacity);
    Submit(Glow,Glows,CelestMovementVisual::CardCapacity);Submit(Mote,Motes,CelestMovementVisual::CardCapacity);
}
