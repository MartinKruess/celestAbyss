#include "CelestBreathing.h"
#include "CelestButcherPresentation.h"
#include "CelestRoguePresentation.h"
#include "CelestBreathingPose.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimNode_LinkedInputPose.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestArrowProjectile.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "UObject/StrongObjectPtr.h"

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
    uint8 BowState=0;
    float BowDelta=0,BowWeight=0,BowBodyWeight=0;
    TStrongObjectPtr<UAnimSequence> BowPoses[3];
    TArray<FQuat> BowRotations;
    TStrongObjectPtr<UAnimSequence> CrossbowPoses[4];
    uint8 CrossbowState=0,PreviousCrossbowState=0;
    double CrossbowPoseStart=0;
    bool Moving=false,WeaponStowed=false;
    bool MeleeStance=false,WeaponMontage=false,Adventurer=false,Butcher=false,Rogue=false;
    uint8 MeleeState=0;
    TStrongObjectPtr<UAnimSequence> KnightPoses[4];
    TStrongObjectPtr<UAnimSequence> AdventurerPoses[4];
    TStrongObjectPtr<UAnimSequence> ButcherPoses[4];
    TStrongObjectPtr<UAnimSequence> RoguePoses[4];
    bool RoguePosesLoaded=false;
    TStrongObjectPtr<UAnimSequence> RogueRun;
    TArray<FTransform> MeleePrevious;
    TStrongObjectPtr<UAnimSequence> TransitionClip;
    double TransitionPosition=0;
    float TransitionWeight=0;

    void ApplyWeaponTransition(FPoseContext& Output)
    {
        if (!TransitionClip.IsValid() || TransitionWeight <= 0 || WeaponMontage) return;
        FPoseContext Pose(Output); Pose.ResetToRefPose(); FAnimationPoseData Data(Pose);
        TransitionClip->GetAnimationPose(Data,FAnimExtractContext(TransitionPosition,false));
        const auto& Bones=Output.Pose.GetBoneContainer();
        const auto Spine=Bones.GetCompactPoseIndexFromSkeletonIndex(
            TransitionClip->GetSkeleton()->GetReferenceSkeleton().FindBoneIndex(TEXT("spine_01")));
        if (!Spine.IsValid()) return;
        for(int32 I=0;I<Output.Pose.GetNumBones();++I)
        {
            const FCompactPoseBoneIndex Index(I);
            for(auto Parent=Index;Parent.IsValid();Parent=Bones.GetParentBoneIndex(Parent))
                if(Parent==Spine)
                {
                    FTransform Blended;Blended.Blend(Output.Pose[Index],Pose.Pose[Index],TransitionWeight);
                    Output.Pose[Index]=Blended;break;
                }
        }
    }

    virtual void PreUpdate(UAnimInstance* Instance,float DeltaSeconds) override
    {
        FAnimInstanceProxy::PreUpdate(Instance,DeltaSeconds);
        Input=Instance->GetLinkedInputPoseNode();
        Clock+=FMath::Max(0.f,DeltaSeconds);
        BowDelta=FMath::Max(0.f,DeltaSeconds);BowState=0;CrossbowState=0;
        Moving=false;WeaponStowed=false;
        MeleeStance=false;WeaponMontage=false;Adventurer=false;Butcher=false;Rogue=false;
        TransitionClip.Reset();TransitionWeight=0;
        float Remaining=1, Effort=0;
        // Snapshot UObject/montage data on the game thread. Evaluation uses only values.
        if(const auto* Component=Instance->GetSkelMeshComponent())
        {
            if(const auto* C=Cast<ACelestCharacter>(Component->GetOwner()))
            {
                if(const auto* S=C->GetPlayerState<ACelestPlayerState>())
                {
                    TransitionClip.Reset(C->WeaponTransitionClip);
                    TransitionPosition=C->WeaponTransitionPosition;
                    TransitionWeight=C->WeaponTransitionWeight;
                    const FString& ClassKey=S->Character.ClassKey;
                    Adventurer=ClassKey.Equals(TEXT("adventurer"),ESearchCase::IgnoreCase);
                    const bool Knight=ClassKey.Equals(TEXT("knight"),ESearchCase::IgnoreCase);
                    Butcher=CelestButcher::IsClass(ClassKey);
                    Rogue=CelestRogue::IsClass(ClassKey);
                    MeleeStance=Knight||Adventurer||Butcher||Rogue;
                    if(MeleeStance)
                    {
                        MeleeState=FMath::Min<uint8>(C->BowPresentation,3);
                        auto& Poses=Rogue?RoguePoses:Butcher?ButcherPoses:Adventurer?AdventurerPoses:KnightPoses;
                        if(Rogue ? !RoguePosesLoaded : !Poses[0].IsValid())
                        {
                            const TCHAR* KnightPaths[]={TEXT("/Game/Combat/Animations/Knight/Drafts/A_Knight_Idle_Draft"),TEXT("/Game/Combat/Animations/Knight/Drafts/A_Knight_Prepare_GripReview"),TEXT("/Game/Combat/Animations/Knight/Drafts/A_Knight_Ready_GripReview"),TEXT("/Game/Combat/Animations/Knight/Drafts/A_Knight_Fight_GripReview")};
                            const TCHAR* AdventurerPaths[]={TEXT("/Game/Combat/Animations/Adventurer/Stances/A_Adventurer_City_SwordPose"),TEXT("/Game/Combat/Animations/Adventurer/Stances/A_Adventurer_Prepare_SwordPose"),TEXT("/Game/Combat/Animations/Adventurer/Stances/A_Adventurer_Prepare_SwordPose"),TEXT("/Game/Combat/Animations/Adventurer/Stances/A_Adventurer_Fight_SwordPose")};
                            const auto* Paths=Adventurer?AdventurerPaths:KnightPaths;
                            for(int32 I=0;I<4;++I)
                            {
                                const TCHAR* Path = Rogue ? CelestRogue::Stances[I==1?2:I].Clip :
                                    Butcher ? CelestButcher::Stances[I==1?2:I].Clip : Paths[I];
                                Poses[I].Reset(LoadObject<UAnimSequence>(nullptr,Path,nullptr,LOAD_NoWarn));
                            }
                            if (Rogue) RoguePosesLoaded = true;
                            if (Rogue) RogueRun.Reset(LoadObject<UAnimSequence>(nullptr,
                                TEXT("/Game/Combat/Animations/Rogue/Locomotion/A_Rogue_FieldRun"),nullptr,LOAD_NoWarn));
                        }
                    }
                    else if(CelestArrow::IsCrossbowClass(ClassKey))
                    {
                        const uint8 State=C->BowPresentation;
                        const bool CrossbowMoving=C->GetVelocity().SizeSquared2D()>25;
                        CrossbowState=State==0?1:State>=3?4:State==2&&CrossbowMoving?3:2;
                        if(!CrossbowPoses[0].IsValid())
                        {
                            const TCHAR* Paths[]={TEXT("/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Idle_Stowed"),TEXT("/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Idle_Drawn"),TEXT("/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Rifle_Run"),TEXT("/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Fire_Soft")};
                            for(int32 I=0;I<4;++I)CrossbowPoses[I].Reset(LoadObject<UAnimSequence>(nullptr,Paths[I],nullptr,LOAD_NoWarn));
                        }
                    }
                    else if(CelestArrow::IsAutoAttackClass(ClassKey))
                        BowState=C->BowPresentation;
                }
            }
            if(!CrossbowState&&BowState>0&&!BowPoses[0].IsValid())
            {
                const TCHAR* Paths[]={TEXT("/Game/Combat/Animations/Bow/Drafts/A_BowReady_Draft"),TEXT("/Game/Combat/Animations/Bow/ReferenceWork/A_BowPrepare_ReferenceWork"),TEXT("/Game/Combat/Animations/Bow/ReferenceWork/A_BowFight_ReferenceWork")};
                for(int32 I=0;I<3;++I)BowPoses[I].Reset(LoadObject<UAnimSequence>(nullptr,Paths[I],nullptr,LOAD_NoWarn));
            }
            if(const auto* Main=Component->GetAnimInstance())
            {
                for(const auto* Montage:Main->MontageInstances)
                {
                    if(!Montage || !Montage->Montage || Montage->GetWeight()<=0) continue;
                    WeaponMontage=true;
                    BowState=0;CrossbowState=0; // Authored skill/roll montages retain their complete movement.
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
            Moving=Character && (Character->GetVelocity().SizeSquared()>25 || Character->GetCharacterMovement()->IsFalling());
            WeaponStowed=BowState==0;
            ActivityAlpha=FMath::FInterpTo(ActivityAlpha,Moving?0.f:1.f,DeltaSeconds,8.f);
            BowBodyWeight=FMath::FInterpTo(BowBodyWeight,(CrossbowState||BowState>=2)&&!Moving?1.f:0.f,DeltaSeconds,12.f);
        }
        Amount=(Remaining*CelestBreathing::QuietAmount(Clock)+Effort)*ActivityAlpha;
        BowWeight=FMath::FInterpTo(BowWeight,(CrossbowState||BowState>0)?1.f:0.f,DeltaSeconds,12.f);
        if(CrossbowState!=PreviousCrossbowState){CrossbowPoseStart=Clock;BowRotations.Reset();PreviousCrossbowState=CrossbowState;}
    }
    virtual bool Evaluate(FPoseContext& Output) override
    {
        if(!Input) return false;
        Input->Evaluate_AnyThread(Output);
        if(MeleeStance)
        {
            // Skill and autoattack montages own every authored bone. No standing
            // pose is allowed to filter a swing, shield strike or roll.
            if(WeaponMontage){MeleePrevious.Reset();CelestBreathing::Apply(Output.Pose,Amount);return true;}
            if(auto* Clip=Rogue && Moving && MeleeState>0 && RogueRun.IsValid() ? RogueRun.Get() :
                (Rogue?RoguePoses:Butcher?ButcherPoses:Adventurer?AdventurerPoses:KnightPoses)[MeleeState].Get())
            {
                FPoseContext Reference(Output);Reference.ResetToRefPose();FAnimationPoseData Data(Reference);
                // The reviewed Rogue Fight pose is authored at frame zero;
                // its export's final frame is unposed. Hold the approved pose.
                const double PoseTime=Rogue && !Moving && MeleeState==3 ? 0. :
                    FMath::Fmod(Clock,FMath::Max(.001,double(Clip->GetPlayLength())));
                Clip->GetAnimationPose(Data,FAnimExtractContext(PoseTime,false));
                const auto& Bones=Output.Pose.GetBoneContainer();
                const auto Root=Bones.GetCompactPoseIndexFromSkeletonIndex(Clip->GetSkeleton()->GetReferenceSkeleton().FindBoneIndex(TEXT("root")));
                if(Root.IsValid())
                {
                    FTransform Basis=Reference.Pose[Root];Basis.SetTranslation(FVector(0,0,Basis.GetTranslation().Z));
                    for(int32 I=0;I<Output.Pose.GetNumBones();++I)
                    {
                        const FCompactPoseBoneIndex Index(I);
                        if(Bones.GetParentBoneIndex(Index)==Root)Reference.Pose[Index]=Reference.Pose[Index]*Basis;
                    }
                }
                const bool Initialize=MeleePrevious.Num()!=Output.Pose.GetNumBones();
                if(Initialize)MeleePrevious.SetNum(Output.Pose.GetNumBones());
                const auto Spine = Bones.GetCompactPoseIndexFromSkeletonIndex(Clip->GetSkeleton()->GetReferenceSkeleton().FindBoneIndex(TEXT("spine_01")));
                for(int32 I=0;I<Output.Pose.GetNumBones();++I)
                {
                    const FCompactPoseBoneIndex Index(I);
                    const FString Name=Bones.GetReferenceSkeleton().GetBoneName(Bones.GetBoneIndicesArray()[I]).ToString();
                    const bool Finger=Name.StartsWith(TEXT("index_"))||Name.StartsWith(TEXT("middle_"))||Name.StartsWith(TEXT("ring_"))||Name.StartsWith(TEXT("pinky_"))||Name.StartsWith(TEXT("thumb_"));
                    // Moving arms and wrists come from locomotion. Only retain the
                    // authored finger grip; equipment follows its hand/forearm dock.
                    bool bUseStanceWhileMoving = MeleeState >= (Rogue ? 2 : 1) && Finger;
                    if (Moving && (Butcher || Adventurer || Rogue))
                    {
                        bUseStanceWhileMoving = false;
                        if (MeleeState >= 1 && Spine.IsValid())
                        {
                            for (auto Parent = Index; Parent.IsValid(); Parent = Bones.GetParentBoneIndex(Parent))
                            {
                                if (Parent == Spine)
                                {
                                    bUseStanceWhileMoving = true;
                                    break;
                                }
                            }
                        }
                    }
                    if(Index==Root||(Moving&&!bUseStanceWhileMoving))
                    {MeleePrevious[I]=Output.Pose[Index];continue;}
                    if(Initialize)MeleePrevious[I]=Output.Pose[Index];
                    FTransform Blended;Blended.Blend(MeleePrevious[I],Reference.Pose[Index],1.-FMath::Exp(-12.*BowDelta));
                    Output.Pose[Index]=Blended;MeleePrevious[I]=Blended;
                }
            }
            ApplyWeaponTransition(Output);CelestBreathing::Apply(Output.Pose,Amount);return true;
        }
        MeleePrevious.Reset();
        const int32 State=FMath::Clamp(int32(BowState),1,3)-1;
        UAnimSequence* WeaponPose=CrossbowState?CrossbowPoses[CrossbowState-1].Get():BowPoses[State].Get();
        if(BowWeight>.001&&WeaponPose)
        {
            FPoseContext Bow(Output);Bow.ResetToRefPose();FAnimationPoseData Data(Bow);
            const double Position=CrossbowState?FMath::Fmod(FMath::Max(0.,Clock-CrossbowPoseStart),FMath::Max(.001,double(WeaponPose->GetPlayLength()))):0.;
            WeaponPose->GetAnimationPose(Data,FAnimExtractContext(Position,false));
            // Retargeted rifle clips carry pelvis height/orientation on root. The
            // overlay leaves the locomotion root intact, so fold that transform
            // into pelvis instead. Discard root travel to keep running in place.
            if(CrossbowState)
            {
                const auto& WeaponBones=Bow.Pose.GetBoneContainer();
                const FCompactPoseBoneIndex Root=WeaponBones.GetCompactPoseIndexFromSkeletonIndex(WeaponPose->GetSkeleton()->GetReferenceSkeleton().FindBoneIndex(TEXT("root")));
                const FCompactPoseBoneIndex Pelvis=WeaponBones.GetCompactPoseIndexFromSkeletonIndex(WeaponPose->GetSkeleton()->GetReferenceSkeleton().FindBoneIndex(TEXT("pelvis")));
                if(Root.IsValid()&&Pelvis.IsValid())
                {
                    FTransform RootBasis=Bow.Pose[Root];
                    RootBasis.SetTranslation(FVector(0,0,RootBasis.GetTranslation().Z));
                    Bow.Pose[Pelvis]=Bow.Pose[Pelvis]*RootBasis;
                }
            }
            if(BowRotations.Num()!=Output.Pose.GetNumBones())BowRotations.Init(FQuat::Identity,Output.Pose.GetNumBones());
            const auto& Bones=Output.Pose.GetBoneContainer();
            for(int32 I=0;I<Output.Pose.GetNumBones();++I)
            {
                const FCompactPoseBoneIndex Index(I);
                const FString Name=Bones.GetReferenceSkeleton().GetBoneName(Bones.GetBoneIndicesArray()[I]).ToString();
                const bool Body=Name==TEXT("pelvis")||Name.StartsWith(TEXT("spine_"))||Name.StartsWith(TEXT("neck_"))||Name==TEXT("head")||Name.StartsWith(TEXT("thigh_"))||Name.StartsWith(TEXT("calf_"))||Name.StartsWith(TEXT("foot_"))||Name.StartsWith(TEXT("ball_"));
                const bool LowerBody=Name==TEXT("pelvis")||Name.StartsWith(TEXT("thigh_"))||Name.StartsWith(TEXT("calf_"))||Name.StartsWith(TEXT("foot_"))||Name.StartsWith(TEXT("ball_"));
                // Preserve locomotion exactly, including at the first moving frame.
                // A zero target blend alone would still filter these rotations.
                // Lowered outside stance keeps the locomotion torso, neck and head too.
                // Applying a standing torso over a jumping pelvis bends the body backwards.
                // The lowered stance must not raise the idle pelvis above locomotion height.
                // Otherwise starting to walk drops the whole body by the weapon-pose offset.
                if((BowState==1&&LowerBody)||(Moving&&(WeaponStowed||LowerBody||(BowState==1&&Body))))
                {BowRotations[I]=Output.Pose[Index].GetRotation();continue;}
                if(!(Body||Name.StartsWith(TEXT("upperarm_"))||Name.StartsWith(TEXT("lowerarm_"))||Name.StartsWith(TEXT("hand_"))||Name.StartsWith(TEXT("clavicle_"))||Name.StartsWith(TEXT("index_"))||Name.StartsWith(TEXT("middle_"))||Name.StartsWith(TEXT("ring_"))||Name.StartsWith(TEXT("pinky_"))||Name.StartsWith(TEXT("thumb_"))))continue;
                const float Weight=BowWeight*(Body&&(!Moving||LowerBody)?BowBodyWeight:1.f);
                if(Weight<=.001f){BowRotations[I]=Output.Pose[Index].GetRotation();continue;}
                const FQuat Target=FQuat::Slerp(Output.Pose[Index].GetRotation(),Bow.Pose[Index].GetRotation(),Weight).GetNormalized();
                if(BowRotations[I]==FQuat::Identity)BowRotations[I]=Output.Pose[Index].GetRotation();
                BowRotations[I]=FQuat::Slerp(BowRotations[I],Target,1.-FMath::Exp(-(BowState==3?32.:12.)*BowDelta)).GetNormalized();
                Output.Pose[Index].SetRotation(BowRotations[I]);
                Output.Pose[Index].SetTranslation(FMath::Lerp(Output.Pose[Index].GetTranslation(),Bow.Pose[Index].GetTranslation(),Weight));
            }
        }
        else BowRotations.Reset();
        ApplyWeaponTransition(Output);
        CelestBreathing::Apply(Output.Pose,Amount);
        return true;
    }
};

FAnimInstanceProxy* UCelestBreathingAnimInstance::CreateAnimInstanceProxy() { return new FCelestBreathingProxy(this); }
void UCelestBreathingAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) { delete Proxy; }
