#include "CelestCompanionActor.h"
#include "CelestSummonProfile.h"
#include "CelestCompanionState.h"
#include "CelestDebuffs.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"

float ACelestCompanionActor::GetSummonSize() const
{
    return float(CelestCompanions::SizeAtLevel(Level));
}

bool ACelestCompanionActor::StartPortalSummon(const FVector& Forward)
{
    // Only the normal, non-giant blue body has an approved entry for this first pass.
    if(!HasAuthority()||!bSlimePresentation||SlimeEvolution!=0||Level>=40||Forward.ContainsNaN())return false;
    auto* Profile=LoadObject<UCelestSummonProfile>(nullptr,
        TEXT("/Game/Creatures/Summoning/DA_BlueSlime_Summon.DA_BlueSlime_Summon"));
    if(!Profile||!Profile->IsUsable()||Forward.GetSafeNormal2D().IsNearlyZero())return false;
    SummonProfile=Profile;SummonStartedAt=GetWorld()->GetTimeSeconds();SummonYaw=Forward.Rotation().Yaw;
    const FVector Normal=FRotator(0,SummonYaw,0).Vector();
    SummonPlaneGround=GetActorLocation()-Normal*Profile->ExitDistance*GetSummonSize()-FVector(0,0,20.*GetSummonSize());
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("[CelestPortalSummon] start pet=%s profile=%s seconds=%.2f"),*DisplayName,*Profile->GetName(),Profile->Duration);
    return true;
}

FTransform ACelestCompanionActor::PortalSummonTransform() const
{
    // Existing portal membrane lies in its local X/Z plane; local +Y is the exit normal.
    return FTransform(FRotator(0,SummonYaw-90.,0),SummonPlaneGround);
}

void ACelestCompanionActor::AttachSummonPortal(ACelestCompanionPortal* Portal)
{
    ActiveSummonPortal=Portal;
}

void ACelestCompanionActor::ClearPortalMask()
{
    for(const auto& Material:SummonMaskedMaterials)
        if(Material)Material->SetScalarParameterValue(TEXT("PortalMaskEnabled"),0.f);
    SummonMaskedMaterials.Reset();bPortalMaskActive=false;
    if(Label)Label->SetVisibility(true);
}

void ACelestCompanionActor::UpdatePortalSummon()
{
    if(!SummonProfile||SummonStartedAt<0)return;
    const double Age=FMath::Max(0.,CelestDebuffs::Now(this)-SummonStartedAt);
    const auto Pose=SummonProfile->Evaluate(Age);
    if(!Pose.bActive)
    {
        if(bPortalMaskActive)
        {
            ClearPortalMask();HopStartedAt=LastMovedAt=-1.;
            VisualMovementSpeed=ObservedMovementSpeed=0.;MovementSampleDistance=MovementSampleSeconds=0.;
        }
        return;
    }
    if(!SlimeMaterial)RefreshSlimeEvolution();
    const double Size=GetSummonSize();
    const FRotator Rotation(0,SummonYaw,0);
    const FVector Center=FVector(SummonPlaneGround)+FVector(0,0,Size*SummonProfile->OpeningHeight*.5);
    if(Age>=SummonProfile->LandAt&&bPortalMaskActive)ClearPortalMask();
    if(Age<SummonProfile->LandAt&&!bPortalMaskActive&&SlimeMaterial)
    {
        // This body's surface already has a private MID. Never change its shared parent.
        SummonMaskedMaterials.Add(SlimeMaterial);
        for(const auto& Material:SummonMaskedMaterials)
        {
            Material->SetVectorParameterValue(TEXT("PortalPosition"),FLinearColor(Center.X,Center.Y,Center.Z,0));
            const FVector N=Rotation.Vector();
            Material->SetVectorParameterValue(TEXT("PortalForwardVector"),FLinearColor(N.X,N.Y,N.Z,0));
            Material->SetVectorParameterValue(TEXT("PortalOpening"),FLinearColor(SummonProfile->OpeningWidth*Size,SummonProfile->OpeningHeight*Size,0,0));
            Material->SetScalarParameterValue(TEXT("PortalMaskEnabled"),1.f);
        }
        bPortalMaskActive=true;
    }
    VisualRoot->SetWorldLocationAndRotation(FVector(SummonPlaneGround)+FVector(0,0,20.*Size)+Rotation.RotateVector(Pose.Offset*Size),Rotation);
    SlimeBody->SetRelativeScale3D(Pose.Scale);
    // The familiar Happy Face is a cosmetic landing reaction, never a feeding event.
    if(SlimeMaterial)
    {
        SlimeMaterial->SetScalarParameterValue(TEXT("FaceExpression"),Pose.bHappy?2.f:float(SlimeFaceExpression));
        SlimeMaterial->SetScalarParameterValue(TEXT("FaceVisible"),Pose.bHappy||Level>=10?1.f:0.f);
    }
    if(Label)Label->SetVisibility(Age>=SummonProfile->LandAt);
}
