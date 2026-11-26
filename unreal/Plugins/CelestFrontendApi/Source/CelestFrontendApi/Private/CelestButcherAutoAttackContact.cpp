#include "CelestButcherAutoAttackContact.h"
#include "CelestButcherPresentation.h"
#include "CelestKnightPose.h"
#include "CelestCombatRange.h"
#include "CelestRoguePresentation.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"

namespace
{
    using namespace CelestMeleeWeaponContact;
    constexpr double ContactPadding = 1.;
    constexpr double SampleRate = 120.;
    constexpr int32 SwingCount = 3;

    struct FWeaponMotion
    {
        const TCHAR* ClipPath;
        FTransform Dock;
        FVector BladeCenter;
        FVector BladeHalfExtent;
        FSwing Swings[SwingCount];
        double Reach;
    };

    const FWeaponMotion& Profile(EWeapon Weapon)
    {
        const auto& AxeDock = CelestButcher::Stances[3];
        static const TCHAR* TwoHandClip = TEXT("/Game/Combat/Animations/Adventurer/Candidates/A_Standing_Melee_Combo_Attack_Ver_2.A_Standing_Melee_Combo_Attack_Ver_2");
        // Only the steel that forms the blade, measured from the three source models.
        static const FWeaponMotion Profiles[] = {
            {TwoHandClip, FTransform(AxeDock.Rotation, AxeDock.Position + AxeDock.Rotation.RotateVector(
                FVector(0., 0., CelestButcher::GripShiftCentimeters))),
                FVector(0., 0., 68.951613), FVector(42.883065, 3.2, 31.572581),
                {{0., 1.40, .89, 1.09}, {1.40, 2.05, 1.55, 1.71}, {2.05, 4.20, 2.57, 2.76}}, 130.},
            {TwoHandClip, GreatswordDock(), FVector(0., 0., 69.), FVector(4.1, 1.05, 53.),
                {{0., 1.40, .93, 1.12}, {1.40, 2.05, 1.56, 1.72}, {2.05, 4.20, 2.56, 2.77}}, 135.},
            {TEXT("/Game/Combat/Animations/Shield/A_OneHand_ClubCombo_Quinn.A_OneHand_ClubCombo_Quinn"),
                CelestKnightPose::Dock(3, false), FVector(0., 0., 47.), FVector(2.85, .85, 39.),
                {{0., .93, .55, .71}, {.93, 1.85, 1.24, 1.40}, {1.85, 3.6333333, 2.12, 2.28}}, 110.}
        };
        return Profiles[int32(Weapon) - 1];
    }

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
        TArray<FTransform> Poses[SwingCount];

        FContactMotion(const UAnimSequence& Clip, const FWeaponMotion& Profile)
        {
            const FTransform Blade = FTransform(Profile.BladeCenter) * Profile.Dock;
            for (int32 Index = 0; Index < SwingCount; ++Index)
            {
                const auto& Swing = Profile.Swings[Index];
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

CelestMeleeWeaponContact::EWeapon CelestMeleeWeaponContact::WeaponForClass(const FString& Key)
{
    if (CelestButcher::IsClass(Key))
        return EWeapon::CrystalGreataxe;
    if (Key.Equals(TEXT("adventurer"), ESearchCase::IgnoreCase))
        return EWeapon::Greatsword;
    if (Key.Equals(TEXT("knight"), ESearchCase::IgnoreCase))
        return EWeapon::KnightSword;
    return EWeapon::None;
}

double CelestCombatRange::ForAutoAttack(const FString& Key)
{
    if (!CelestMeleeAuto::IsClass(Key))
        return ForClass(Key);
    if (CelestRogue::IsClass(Key))
        return 80.;
    return CelestMeleeWeaponContact::ApproachRange(CelestMeleeWeaponContact::WeaponForClass(Key));
}

double CelestMeleeWeaponContact::ApproachRange(EWeapon Weapon)
{
    return Weapon == EWeapon::None ? CelestMeleeAuto::Range : Profile(Weapon).Reach;
}

FTransform CelestMeleeWeaponContact::GreatswordDock()
{
    return FTransform(FRotator(-7.139466, -89.655490, -11.026072), FVector(-5.334180, .749573, -6.240226));
}

const CelestMeleeWeaponContact::FSwing& CelestMeleeWeaponContact::Swing(EWeapon Weapon, uint8 Index)
{
    return Profile(Weapon).Swings[Index % SwingCount];
}

double CelestMeleeWeaponContact::SwingCycle(EWeapon Weapon, uint8 Index, double AverageCycle)
{
    if (Weapon != EWeapon::KnightSword)
        return AverageCycle;
    // Each step keeps its authored share of the combo. Attack speed still sets the total.
    const auto& Swings = Profile(Weapon).Swings;
    return AverageCycle * SwingCount * Swing(Weapon, Index).Length() /
        (Swings[SwingCount - 1].End - Swings[0].Start);
}

UAnimSequence* CelestMeleeWeaponContact::LoadCombo(EWeapon Weapon)
{
    static TWeakObjectPtr<UAnimSequence> Clips[int32(EWeapon::KnightSword)];
    auto& Clip = Clips[int32(Weapon) - 1];
    if (!Clip.IsValid())
        Clip = LoadObject<UAnimSequence>(nullptr, Profile(Weapon).ClipPath);
    return Clip.Get();
}

bool CelestMeleeWeaponContact::SweepBlade(EWeapon Weapon, AActor& Target, const FTransform& MeshOrigin,
                                        uint8 Index, double From, double To)
{
    static TUniquePtr<FContactMotion> Motions[int32(EWeapon::KnightSword)];
    auto& Motion = Motions[int32(Weapon) - 1];
    const auto& WeaponProfile = Profile(Weapon);
    if (!Motion)
    {
        const auto* Clip = LoadCombo(Weapon);
        if (!Clip || !Clip->GetSkeleton() || Clip->GetSkeleton()->GetReferenceSkeleton().FindBoneIndex(TEXT("hand_r")) == INDEX_NONE)
            return false;
        Motion = MakeUnique<FContactMotion>(*Clip, WeaponProfile);
    }

    const auto& Phase = Swing(Weapon, Index);
    const auto& Poses = Motion->Poses[Index % SwingCount];
    const double Window = Phase.ContactEnd - Phase.ContactStart;
    const int32 Steps = FMath::Max(1, FMath::CeilToInt((To - From) * SampleRate));
    const auto Shape = FCollisionShape::MakeBox(WeaponProfile.BladeHalfExtent * MeshOrigin.GetScale3D().GetAbs() + FVector(ContactPadding));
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
