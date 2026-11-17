#include "CelestSoulVisual.h"
#include "CelestCharacter.h"
#include "CelestCreature.h"
#include "CelestDebuffs.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/CapsuleComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

ACelestSoulVisual::ACelestSoulVisual()
{
    PrimaryActorTick.bCanEverTick=true;bReplicates=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    Marker=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SoulMarker"));Marker->SetupAttachment(RootComponent);
    Counter=CreateDefaultSubobject<UTextRenderComponent>(TEXT("SoulCount"));Counter->SetupAttachment(RootComponent);
    Counter->SetHorizontalAlignment(EHTA_Center);Counter->SetWorldSize(9);Counter->SetTextRenderColor(FColor(55,255,186));
    Counter->SetCastShadow(false);
    Overlay=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SoulBodyGlow"));Overlay->SetupAttachment(RootComponent);
    Overlay->SetCollisionEnabled(ECollisionEnabled::NoCollision);Overlay->SetCastShadow(false);
    for(int32 I=0;I<25;++I)
    {
        auto* C=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Cloud%d"),I));C->SetupAttachment(RootComponent);Clouds.Add(C);
    }
}
void ACelestSoulVisual::Follow(ACelestCharacter* Character)
{
    if(!IsValid(Character)||!Character->IsLocallyControlled()||Character->GetNetMode()==NM_DedicatedServer){Destroy();return;}
    Source=Character;SetOwner(Character);
    auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto* CloudMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Combat/VFX/Souls/M_SoulReturnCloud.M_SoulReturnCloud"));
    Marker->SetStaticMesh(Plane);Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);Marker->SetCastShadow(false);Marker->SetVisibility(false);
    Marker->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Combat/VFX/Souls/MI_SoulMarker_Turquoise.MI_SoulMarker_Turquoise")));
    Marker->SetWorldScale3D(FVector(.45,.45,1));
    for(int32 I=0;I<Clouds.Num();++I)
    {
        auto* C=Clouds[I].Get();C->SetStaticMesh(Plane);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->SetVisibility(false);
        if(auto* M=C->CreateDynamicMaterialInstance(0,CloudMaterial)){M->SetScalarParameterValue(TEXT("Seed"),I*.173);M->SetScalarParameterValue(TEXT("Opacity"),.85);}
    }
    auto* Mesh=Character->GetMesh();Overlay->SetSkeletalMesh(Mesh->GetSkeletalMeshAsset());
    Overlay->AttachToComponent(Mesh,FAttachmentTransformRules::SnapToTargetNotIncludingScale);Overlay->SetLeaderPoseComponent(Mesh);
    Glow=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Combat/VFX/Souls/M_SoulReservoirGlow.M_SoulReservoirGlow")),this);
    if(Glow){Glow->SetScalarParameterValue(TEXT("Glow"),0);for(int32 I=0;I<Overlay->GetNumMaterials();++I)Overlay->SetMaterial(I,Glow);}
}
void ACelestSoulVisual::QueueReturn(FVector Position,uint32 Session)
{
    if(Position.ContainsNaN())return;
    if(Session!=ActiveSession){Pending.Reset();Wisps.Reset();ActiveSession=Session;}
    if(Pending.Num()+Wisps.Num()<25){if(Pending.IsEmpty())FlushAt=Clock+.65;Pending.Add(Position);}
}
void ACelestSoulVisual::Tick(float Seconds)
{
    Super::Tick(Seconds);Clock+=Seconds;
    auto* C=Source.Get();if(!C||!C->IsLocallyControlled()){Destroy();return;}
    auto* PC=Cast<APlayerController>(C->GetController());if(!PC)return;
    FVector Camera;FRotator View;PC->GetPlayerViewPoint(Camera,View);
    const FVector Right=FRotationMatrix(View).GetUnitAxis(EAxis::Y)*-1,Up=FRotationMatrix(View).GetUnitAxis(EAxis::Z);
    const FRotator Billboard=FRotationMatrix::MakeFromXY(Right,Up).Rotator();
    const bool Active=IsValid(C->SoulMarkedTarget)&&CelestDebuffs::Now(C)<=C->SoulMarkUntil+1.5;
    Counter->SetVisibility(Active);
    Counter->SetWorldLocation(C->GetActorLocation()-Right*38+FVector(0,0,-12));
    Counter->SetWorldRotation((Camera-Counter->GetComponentLocation()).Rotation());
    if(LastCount!=C->SoulCount){LastCount=C->SoulCount;Counter->SetText(FText::FromString(FString::Printf(TEXT("%d / 25"),LastCount)));}
    Marker->SetVisibility(Active&&CelestDebuffs::Now(C)<C->SoulMarkUntil&&!C->SoulMarkedTarget->bDead);
    if(Marker->IsVisible())
    {
        const auto* Primitive=Cast<UPrimitiveComponent>(C->SoulMarkedTarget->GetRootComponent());
        const FVector Center=Primitive?Primitive->Bounds.Origin:C->SoulMarkedTarget->GetActorLocation();
        const double Top=Primitive?Primitive->Bounds.BoxExtent.Z:50.;
        Marker->SetWorldLocation(Center+FVector(0,0,Top+15+22.05));Marker->SetWorldRotation(Billboard);
    }
    const int32 Count=Active?C->SoulCount:0;
    const float Level=Count<5?0:Count<10?.18:Count<15?.38:Count<20?.68:1;
    GlowAmount=FMath::Lerp(GlowAmount,Level,float(1-FMath::Exp(-Seconds/.18)));
    if(Glow){Glow->SetScalarParameterValue(TEXT("Glow"),GlowAmount);const FVector Foot=C->GetActorLocation()-FVector(0,0,C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());Glow->SetVectorParameterValue(TEXT("Origin"),FLinearColor(Foot.X,Foot.Y,Foot.Z));}
    Overlay->SetVisibility(GlowAmount>.001&&C->GetMesh()->IsVisible());
    if(!Pending.IsEmpty()&&Clock>=FlushAt)
    {
        for(int32 I=0;I<Pending.Num();++I)Wisps.Add({Pending[I],Clock+I*.07,1.7+(I%5)*.07,I%5});Pending.Reset();
    }
    Wisps.RemoveAll([this](const auto& W){return Clock>W.Born+W.Duration;});
    const FVector Chest=C->GetActorLocation()+FVector(0,0,24);
    for(int32 I=0;I<Clouds.Num();++I)
    {
        auto* Cloud=Clouds[I].Get();const bool Visible=Wisps.IsValidIndex(I)&&Clock>=Wisps[I].Born;Cloud->SetVisibility(Visible);if(!Visible)continue;
        const auto& W=Wisps[I];const double U=FMath::Clamp((Clock-W.Born)/W.Duration,0.,1.);
        auto Path=[&](double V){const double S=V*V*(3-2*V),A=FMath::Sin(PI*V);return FMath::Lerp(W.Start,Chest,S)+FVector(0,A*((W.Lane-2)*19+12*FMath::Sin(V*4+W.Lane)),A*(32+(W.Lane%3)*19));};
        const FVector P=Path(U),D=Path(FMath::Min(1.,U+.01))-Path(FMath::Max(0.,U-.01));
        const double Angle=FMath::Atan2(FVector::DotProduct(D,Up),FVector::DotProduct(D,Right));
        Cloud->SetWorldLocation(P);Cloud->SetWorldRotation(FRotationMatrix::MakeFromXY(Right*FMath::Cos(Angle)+Up*FMath::Sin(Angle),Up*FMath::Cos(Angle)-Right*FMath::Sin(Angle)).Rotator());
        const double Size=FMath::Max(.01,(.85+.18*FMath::Sin(W.Lane*2.4))*FMath::Min3(1.,U/.14,(1-U)/.18));Cloud->SetWorldScale3D(FVector(.55*Size,.42*Size,1));
    }
}
