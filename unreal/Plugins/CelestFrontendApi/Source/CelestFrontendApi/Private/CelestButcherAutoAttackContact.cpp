#include "CelestButcherAutoAttackContact.h"
#include "CelestButcherPresentation.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"

namespace
{
    // Three cutting passes in the reviewed 4.2-second combo. The old equal
    // thirds put the last contact after the actual downward strike.
    constexpr CelestButcherAutoAttack::FSwing Swings[] = {
        {0., 1.40, .89, 1.09},
        {1.40, 2.05, 1.55, 1.71},
        {2.05, 4.20, 2.57, 2.76}
    };

    // Blade bounds in SM_CrystalGreataxe coordinates, excluding the pommel.
    // The source OBJ's upper cutting edge spans x +/-42.883065 and
    // z 37.379032..100.524194; the head is 6.4 cm thick.
    const FVector BladeCenter(0., 0., 68.951613);
    const FVector BladeHalfExtent(42.883065, 3.2, 31.572581);
    constexpr double ContactPadding = 1.;
    constexpr double SampleRate = 120.;

    FTransform HandPose(const UAnimSequence& Clip, double Time)
    {
        const FReferenceSkeleton& Skeleton = Clip.GetSkeleton()->GetReferenceSkeleton();
        FTransform Pose = FTransform::Identity;
        const FAnimExtractContext Context(Time, false);
        for (int32 Bone = Skeleton.FindBoneIndex(TEXT("hand_r")); Bone != INDEX_NONE; Bone = Skeleton.GetParentIndex(Bone))
        {
            FTransform Local;
            Clip.GetBoneTransform(Local, FSkeletonPoseBoneIndex(Bone), Context, false);
            Pose = Pose * Local;
        }
        return Pose;
    }

    struct FContactMotion
    {
        TArray<FTransform> Poses[UE_ARRAY_COUNT(Swings)];

        explicit FContactMotion(const UAnimSequence& Clip)
        {
            const auto& Dock = CelestButcher::Stances[3];
            const FQuat Rotation = Dock.Rotation.Quaternion();
            const FTransform Blade(Rotation, Dock.Position + Rotation.RotateVector(
                BladeCenter + FVector(0., 0., CelestButcher::GripShiftCentimeters)));
            for (int32 Index = 0; Index < UE_ARRAY_COUNT(Swings); ++Index)
            {
                const auto& Swing = Swings[Index];
                const int32 Steps = FMath::CeilToInt((Swing.ContactEnd - Swing.ContactStart) * SampleRate);
                auto& Samples = Poses[Index];
                Samples.Reserve(Steps + 1);
                for (int32 Step = 0; Step <= Steps; ++Step)
                {
                    const double Time = FMath::Lerp(Swing.ContactStart, Swing.ContactEnd, double(Step) / Steps);
                    Samples.Add(Blade * HandPose(Clip, Time));
                }
            }
        }
    };

    FTransform Sample(const TArray<FTransform>& Poses, double Fraction)
    {
        const double Index = FMath::Clamp(Fraction, 0., 1.) * (Poses.Num() - 1);
        const int32 Low = FMath::FloorToInt(Index);
        FTransform Pose;
        Pose.Blend(Poses[Low], Poses[FMath::Min(Low + 1, Poses.Num() - 1)], Index - Low);
        return Pose;
    }
}

const CelestButcherAutoAttack::FSwing& CelestButcherAutoAttack::Swing(uint8 Index)
{
    return Swings[Index % UE_ARRAY_COUNT(Swings)];
}

UAnimSequence* CelestButcherAutoAttack::LoadCombo()
{
    static TWeakObjectPtr<UAnimSequence> Clip;
    if (!Clip.IsValid())
        Clip = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Combat/Animations/Adventurer/Candidates/A_Standing_Melee_Combo_Attack_Ver_2.A_Standing_Melee_Combo_Attack_Ver_2"));
    return Clip.Get();
}

bool CelestButcherAutoAttack::SweepBlade(AActor& Target, const FTransform& MeshOrigin, uint8 Index, double From, double To)
{
    static TUniquePtr<FContactMotion> Motion;
    if (!Motion)
    {
        const auto* Clip = LoadCombo();
        if (!Clip || !Clip->GetSkeleton() || Clip->GetSkeleton()->GetReferenceSkeleton().FindBoneIndex(TEXT("hand_r")) == INDEX_NONE)
            return false;
        Motion = MakeUnique<FContactMotion>(*Clip);
    }

    const auto& Phase = Swing(Index);
    const auto& Poses = Motion->Poses[Index % UE_ARRAY_COUNT(Swings)];
    const double Window = Phase.ContactEnd - Phase.ContactStart;
    const int32 Steps = FMath::Max(1, FMath::CeilToInt((To - From) * SampleRate));
    const auto Shape = FCollisionShape::MakeBox(BladeHalfExtent * MeshOrigin.GetScale3D().GetAbs() + FVector(ContactPadding));
    TInlineComponentArray<UPrimitiveComponent*> Components(&Target);
    FTransform Previous = Sample(Poses, (From - Phase.ContactStart) / Window) * MeshOrigin;
    for (int32 Step = 1; Step <= Steps; ++Step)
    {
        const double Time = FMath::Lerp(From, To, double(Step) / Steps);
        const FTransform Current = Sample(Poses, (Time - Phase.ContactStart) / Window) * MeshOrigin;
        const FQuat Rotation = FQuat::Slerp(Previous.GetRotation(), Current.GetRotation(), .5);
        for (auto* Component : Components)
        {
            if (!Component->IsQueryCollisionEnabled() || Component->GetCollisionResponseToChannel(ECC_Visibility) != ECR_Block)
                continue;
            FHitResult Hit;
            if (Component->OverlapComponent(Current.GetLocation(), Current.GetRotation(), Shape) ||
                Component->SweepComponent(Hit, Previous.GetLocation(), Current.GetLocation(), Rotation, Shape))
                return true;
        }
        Previous = Current;
    }
    return false;
}
