#include "CelestBreathing.h"
#include "CelestBreathingPose.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimNode_LinkedInputPose.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace CelestBreathing
{
    static float Ease(float Start, float End, float Position)
    {
        if(End<=Start) return Position>=End ? 1.f : 0.f;
        const float T=FMath::Clamp((Position-Start)/(End-Start),0.f,1.f);
        return T*T*T*(T*(T*6.f-15.f)+10.f);
    }
    float QuietAmount(double Seconds)
    {
        // Four seconds per breath. This clock never restarts for a new spell.
        return .25f * (.5f-.5f*FMath::Cos(2.*PI*FMath::Fmod(Seconds,4.)/4.));
    }
    float EffortAmount(const FSettings& P, float Position)
    {
        if(P.Style!=ECelestBreathStyle::Charging && P.Style!=ECelestBreathStyle::Forceful) return 0.f;
        if(!FMath::IsFinite(Position) || !FMath::IsFinite(P.Strength) ||
           !FMath::IsFinite(P.InhaleStart) || !FMath::IsFinite(P.InhaleEnd) ||
           !FMath::IsFinite(P.ExhaleStart) || !FMath::IsFinite(P.ExhaleEnd) ||
           P.InhaleStart<0 || P.InhaleEnd<=P.InhaleStart || P.ExhaleStart<P.InhaleEnd ||
           P.ExhaleEnd<=P.ExhaleStart || P.ExhaleEnd>1) return 0.f;
        const float Scale=P.Style==ECelestBreathStyle::Charging ? .65f : 1.f;
        return Scale*FMath::Clamp(P.Strength,0.f,2.f)*Ease(P.InhaleStart,P.InhaleEnd,Position)*(1-Ease(P.ExhaleStart,P.ExhaleEnd,Position));
    }

    void Apply(FCompactPose& Pose, float Amount)
    {
        if(!FMath::IsFinite(Amount) || FMath::IsNearlyZero(Amount)) return;
        const auto& Bones=Pose.GetBoneContainer();
        auto Index=[&](const TCHAR* Name)
        {
            return Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Bones.GetPoseBoneIndexForBoneName(FName(Name))));
        };
        const auto Chest=Index(TEXT("spine_03")), Lower=Index(TEXT("spine_02"));
        const auto ArmR=Index(TEXT("upperarm_r")), ArmL=Index(TEXT("upperarm_l"));
        if(!Chest.IsValid() || !Lower.IsValid() || !ArmR.IsValid() || !ArmL.IsValid()) return;
        // Component-space directions come from the incoming rig, not its actor rotation.
        FCSPose<FCompactPose> CS;
        CS.InitPose(Pose);
        FVector Right=CS.GetComponentSpaceTransform(ArmR).GetTranslation()-CS.GetComponentSpaceTransform(ArmL).GetTranslation();
        Right.Z=0;
        if(!Right.Normalize()) return;
        const FVector Up=FVector::UpVector, Forward=FVector::CrossProduct(Right,Up).GetSafeNormal();
        auto Turn=[&](FCompactPoseBoneIndex Bone, float Degrees)
        {
            FCSPose<FCompactPose> Current; Current.InitPose(Pose);
            const auto Parent=Bones.GetParentBoneIndex(Bone);
            const FQuat ParentQ=Parent.IsValid() ? Current.GetComponentSpaceTransform(Parent).GetRotation() : FQuat::Identity;
            const FQuat WorldQ=FQuat(Right,FMath::DegreesToRadians(Degrees*Amount))*Current.GetComponentSpaceTransform(Bone).GetRotation();
            Pose[Bone].SetRotation((ParentQ.Inverse()*WorldQ).GetNormalized());
        };
        Turn(Lower,-.45f*.45f);
        Turn(Chest,-.45f*.55f);
        FCSPose<FCompactPose> Expanded; Expanded.InitPose(Pose);
        const auto Parent=Bones.GetParentBoneIndex(Chest);
        const FQuat ParentQ=Parent.IsValid() ? Expanded.GetComponentSpaceTransform(Parent).GetRotation() : FQuat::Identity;
        Pose[Chest].AddToTranslation(ParentQ.UnrotateVector((Up*.30+Forward*.08)*Amount));
        const auto Head=Index(TEXT("head"));
        if(Head.IsValid()) Turn(Head,.20f);
        // Both arms inherit the same chest change; relative two-handed grips stay intact.
        // Feet, pelvis, root, finger rotations and foot IK are never modified.
        // Parent marker first: ik_hand_r/l can be children of ik_hand_gun.
        const TCHAR* Markers[]={TEXT("ik_hand_gun"),TEXT("ik_hand_r"),TEXT("ik_hand_l")};
        const TCHAR* Hands[]={TEXT("hand_r"),TEXT("hand_r"),TEXT("hand_l")};
        for(int32 I=0;I<3;++I)
        {
            const auto Marker=Index(Markers[I]), Hand=Index(Hands[I]);
            if(!Marker.IsValid() || !Hand.IsValid()) continue;
            FCSPose<FCompactPose> Final; Final.InitPose(Pose);
            const auto MarkerParent=Bones.GetParentBoneIndex(Marker);
            const FTransform ParentTransform=MarkerParent.IsValid() ? Final.GetComponentSpaceTransform(MarkerParent) : FTransform::Identity;
            Pose[Marker]=Final.GetComponentSpaceTransform(Hand).GetRelativeTransform(ParentTransform);
        }
    }
}

struct FCelestBreathingProxy : FAnimInstanceProxy
{
    explicit FCelestBreathingProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}
    FAnimNode_LinkedInputPose* Input=nullptr;
    double Clock=0;
    float Amount=0, ActivityAlpha=1;

    virtual void PreUpdate(UAnimInstance* Instance,float DeltaSeconds) override
    {
        FAnimInstanceProxy::PreUpdate(Instance,DeltaSeconds);
        Input=Instance->GetLinkedInputPoseNode();
        Clock+=FMath::Max(0.f,DeltaSeconds);
        float Remaining=1, Effort=0;
        // Snapshot UObject/montage data on the game thread. Evaluation uses only values.
        if(const auto* Component=Instance->GetSkelMeshComponent())
        {
            if(const auto* Main=Component->GetAnimInstance())
            {
                for(const auto* Montage:Main->MontageInstances)
                {
                    if(!Montage || !Montage->Montage || Montage->GetWeight()<=0) continue;
                    for(const auto& Track:Montage->Montage->SlotAnimTracks)
                    {
                        const auto* Segment=Track.AnimTrack.GetSegmentAtTime(Montage->GetPosition());
                        if(!Segment) continue;
                        float Position=0;
                        const auto* Source=Segment->GetAnimationData(Montage->GetPosition(),Position);
                        if(!Source) continue;
                        for(const auto* Meta:Source->GetMetaData())
                        {
                            if(const auto* Profile=Cast<UCelestBreathingProfile>(Meta))
                            {
                                if(Profile->Style!=ECelestBreathStyle::Quiet)
                                {
                                    const float Weight=FMath::Min(Remaining,FMath::Clamp(Montage->GetWeight(),0.f,1.f));
                                    Remaining-=Weight;
                                    Effort+=Weight*CelestBreathing::EffortAmount(CelestBreathing::FSettings(*Profile),Position/FMath::Max(Source->GetPlayLength(),SMALL_NUMBER));
                                }
                                break;
                            }
                        }
                    }
                }
            }
            const auto* Character=Cast<ACharacter>(Component->GetOwner());
            const bool Moving=Character && (Character->GetVelocity().SizeSquared()>25 || Character->GetCharacterMovement()->IsFalling());
            ActivityAlpha=FMath::FInterpTo(ActivityAlpha,Moving?0.f:1.f,DeltaSeconds,8.f);
        }
        Amount=(Remaining*CelestBreathing::QuietAmount(Clock)+Effort)*ActivityAlpha;
    }
    virtual bool Evaluate(FPoseContext& Output) override
    {
        if(!Input) return false;
        Input->Evaluate_AnyThread(Output);
        CelestBreathing::Apply(Output.Pose,Amount);
        return true;
    }
};

FAnimInstanceProxy* UCelestBreathingAnimInstance::CreateAnimInstanceProxy() { return new FCelestBreathingProxy(this); }
void UCelestBreathingAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) { delete Proxy; }
