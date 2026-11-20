#include "CelestCompanionActor.h"
#include "CelestRecallProfile.h"
#include "CelestDebuffs.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "TimerManager.h"

bool ACelestCompanionActor::StartPortalRecall()
{
    if(!HasAuthority()||IsRecalling()||!IsAlive()||!bSlimePresentation||SlimeEvolution!=0||Level>=40)return false;
    auto* Profile=LoadObject<UCelestRecallProfile>(nullptr,TEXT("/Game/Creatures/Summoning/DA_BlueSlime_Recall.DA_BlueSlime_Recall"));
    if(!Profile||!Profile->IsUsable())return false;
    UpdateCareClock();CancelSlimeAttack();AssistTarget.Reset();WalkingRoute.Reset();CurrentFollowSpeed=0.;
    RecallProfile=Profile;RecallStartedAt=GetWorld()->GetTimeSeconds();
    const auto Bounds=SlimeBody->CalcBounds(SlimeBody->GetComponentTransform());
    RecallPortalPosition=FVector(Bounds.Origin.X,Bounds.Origin.Y,Bounds.Origin.Z+Bounds.BoxExtent.Z+Profile->PortalHeightOffset);
    // Cancel an unfinished entry cleanly; its cosmetic portal must not overlap recall.
    SummonStartedAt=-1.;SummonProfile=nullptr;
    if(IsValid(ActiveSummonPortal))ActiveSummonPortal->Destroy();ActiveSummonPortal=nullptr;
    SetLifeSpan(Profile->Duration());ForceNetUpdate();RefreshOwnerHud();
    UE_LOG(LogTemp,Display,TEXT("[CelestPortalRecall] start pet=%s duration=%.2f fragments=%d"),*DisplayName,Profile->Duration(),Profile->ParticleCount);
    return true;
}

void ACelestCompanionActor::UpdatePortalRecall()
{
    if(!IsRecalling()||!RecallProfile||GetNetMode()==NM_DedicatedServer)return;
    const auto& P=*RecallProfile;
    const double ServerAge=FMath::Max(0.,CelestDebuffs::Now(this)-RecallStartedAt);
    if(RecallVisualEpoch<0.){RecallVisualEpoch=FPlatformTime::Seconds();RecallVisualInitialAge=ServerAge;}
    // A client frame clamp during loading must not leave a half-dissolved body at server removal.
    const double Age=FMath::Max(ServerAge,RecallVisualInitialAge+FPlatformTime::Seconds()-RecallVisualEpoch);
    ClearPortalMask();if(Label)Label->SetVisibility(false);
    if(!SlimeMaterial)RefreshSlimeEvolution();
    if(!SlimeMaterial)return;
    // A brief, mesh-only farewell nod with Happy Face. No feeding or evolution event.
    const double Nod=Age<P.FarewellDuration?FMath::Square(FMath::Sin(PI*Age/P.FarewellDuration)):0.;
    const double Z=1.-.15*Nod;
    SlimeBody->SetRelativeLocation(FVector(0,0,-40));
    SlimeBody->SetRelativeScale3D(FVector(1./FMath::Sqrt(Z),1./FMath::Sqrt(Z),Z));
    SlimeMaterial->SetScalarParameterValue(TEXT("FaceExpression"),2.f);
    SlimeMaterial->SetScalarParameterValue(TEXT("FaceVisible"),1.f);
    SlimeMaterial->SetScalarParameterValue(TEXT("WobbleCm"),0.f);
    SlimeMaterial->SetScalarParameterValue(TEXT("ImpactDent"),0.f);
    SlimeMaterial->SetScalarParameterValue(TEXT("RecallCellSize"),P.LocalCellSize);
    SlimeMaterial->SetScalarParameterValue(TEXT("RecallDissolveProgress"),P.Progress(Age));
    if(!bRecallVisualsInitialized)
    {
        const auto Layer=[&](const TCHAR* Name,const TCHAR* Shape,const TCHAR* Material,const FVector& Position,const FRotator& Rotation,const FVector& Scale,TObjectPtr<UStaticMeshComponent>& Component,TObjectPtr<UMaterialInstanceDynamic>& Dynamic)
        {
            Component=NewObject<UStaticMeshComponent>(this,Name);Component->SetupAttachment(GetRootComponent());
            Component->SetAbsolute(true,true,true);Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Component->SetCanEverAffectNavigation(false);Component->SetCastShadow(false);
            Component->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),Shape,Shape)));
            Component->RegisterComponent();Component->SetWorldTransform(FTransform(Rotation,Position,Scale));
            auto* Surface=LoadObject<UMaterialInterface>(nullptr,Material);Dynamic=Component->CreateDynamicMaterialInstance(0,Surface);
            if(Dynamic)Dynamic->SetScalarParameterValue(TEXT("Portal Opacity"),0.f);
        };
        Layer(TEXT("RecallMembrane"),TEXT("Plane"),TEXT("/Game/Combat/VFX/SummonPortal/M_SummonPortal_Membrane.M_SummonPortal_Membrane"),RecallPortalPosition,FRotator::ZeroRotator,FVector(1.65,2.47,1),RecallMembrane,RecallMembraneMaterial);
        Layer(TEXT("RecallVolume"),TEXT("Cube"),TEXT("/Game/Combat/VFX/SummonPortal/M_RecallPortal_HorizontalVolume.M_RecallPortal_HorizontalVolume"),RecallPortalPosition,FRotator(0,0,90),FVector(1.76,.30,2.50),RecallVolume,RecallVolumeMaterial);
        const auto Bounds=SlimeBody->CalcBounds(SlimeBody->GetComponentTransform());
        const FVector Center=Bounds.Origin;
        const double Length=FMath::Max(1.,double(RecallPortalPosition.Z-Center.Z));
        Layer(TEXT("RecallBeam"),TEXT("Cylinder"),TEXT("/Game/Combat/VFX/SummonPortal/M_RecallPortal_Beam.M_RecallPortal_Beam"),Center+FVector(0,0,Length*.5),FRotator::ZeroRotator,FVector(.36,.36,Length/100.),RecallBeam,RecallBeamMaterial);
        RecallFragments=NewObject<UInstancedStaticMeshComponent>(this,TEXT("RecallFragments"));
        RecallFragments->SetupAttachment(GetRootComponent());RecallFragments->SetAbsolute(true,true,true);
        RecallFragments->SetCollisionEnabled(ECollisionEnabled::NoCollision);RecallFragments->SetCanEverAffectNavigation(false);RecallFragments->SetCastShadow(false);
        RecallFragments->NumCustomDataFloats=1;
        RecallFragments->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
        RecallFragments->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Creatures/Summoning/M_RecallFragment.M_RecallFragment")));
        RecallFragments->RegisterComponent();RecallFragments->SetWorldTransform(FTransform::Identity);
        for(int32 I=0;I<P.ParticleCount;++I)
        {
            RecallFragments->AddInstance(FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector));
            RecallFragments->SetCustomDataValue(I,0,0.f,false);
        }
        bRecallVisualsInitialized=true;
    }
    const double End=P.Duration();
    const float Fade=float(FMath::Min(FMath::Clamp((Age-P.FarewellDuration)/P.PortalOpenDuration,0.,1.),FMath::Clamp((End-Age)/P.CloseDuration,0.,1.)));
    if(RecallMembraneMaterial)RecallMembraneMaterial->SetScalarParameterValue(TEXT("Portal Opacity"),Fade);
    if(RecallVolumeMaterial)RecallVolumeMaterial->SetScalarParameterValue(TEXT("Portal Opacity"),Fade);
    const double BeamAge=Age-P.FarewellDuration-P.PortalOpenDuration;
    const float BeamFade=BeamAge>=0&&BeamAge<P.BeamDuration?float(FMath::Sin(PI*BeamAge/P.BeamDuration)):0.f;
    if(RecallBeamMaterial)RecallBeamMaterial->SetScalarParameterValue(TEXT("Portal Opacity"),BeamFade);
    if(Age>=P.DissolveAt()&&RecallFragmentStarts.IsEmpty())
        for(const auto& Point:P.SurfacePoints)RecallFragmentStarts.Add(SlimeBody->GetComponentTransform().TransformPosition(Point));
    for(int32 I=0;I<P.ParticleCount;++I)
    {
        const double Birth=P.DissolveAt()+P.DissolveDuration*P.CellThreshold(P.SurfacePoints[I],P.LocalCellSize);
        const double T=(Age-Birth)/P.FragmentTravelDuration;
        const bool Visible=T>=0&&T<1&&!RecallFragmentStarts.IsEmpty();
        const double Q=FMath::Clamp(T,0.,1.);
        FVector Position=FVector::ZeroVector;
        if(Visible)
        {
            const FVector Start=RecallFragmentStarts[I];
            Position=FMath::Lerp(Start,FVector(RecallPortalPosition),Q*Q*(3.-2.*Q));
            Position+=FVector(FMath::Sin(I*2.4+Q*PI*2),FMath::Cos(I*1.7+Q*PI*2),0)*FMath::Sin(Q*PI)*12.*GetSummonSize();
        }
        const double Size=P.LocalCellSize*SlimeBody->GetComponentScale().GetMax()*.48/100.;
        RecallFragments->UpdateInstanceTransform(I,FTransform(FRotator(Q*150+I*19,Q*210+I*31,Q*90),Position,FVector(Visible?Size:0.)),true,false,true);
        // Opacity falls over the final quarter of travel, before the portal closes.
        RecallFragments->SetCustomDataValue(I,0,Visible?float(FMath::Clamp((1.-Q)*4.,0.,1.)):0.f,false);
    }
    RecallFragments->MarkRenderStateDirty();
}
