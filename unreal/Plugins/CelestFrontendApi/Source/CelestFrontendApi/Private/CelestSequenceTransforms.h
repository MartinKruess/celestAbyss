#pragma once

#include "Algo/BinarySearch.h"
#include "Channels/MovieSceneDoubleChannel.h"
#include "Channels/MovieSceneChannelProxy.h"
#include "MovieScene.h"
#include "MovieScenePossessable.h"
#include "Sections/MovieScene3DTransformSection.h"
#include "Tracks/MovieScene3DTransformTrack.h"

namespace CelestSequence
{
inline FString BindingName(UMovieScene& Scene, const FGuid& Id)
{
    const auto* Possessable = Scene.FindPossessable(Id);
    return Possessable ? Possessable->GetName() : FString();
}

inline bool SampleTransform(const FMovieSceneBinding& Binding, FFrameTime Time, FTransform& Result, bool bUseShortestRotation = false)
{
    for (const auto* Track : Binding.GetTracks())
    {
        const auto* TransformTrack = Cast<UMovieScene3DTransformTrack>(Track);
        if (!TransformTrack || TransformTrack->GetAllSections().IsEmpty())
            continue;
        const auto* Section = TransformTrack->GetAllSections()[0];
        const auto Channels = Section->GetChannelProxy().GetChannels<FMovieSceneDoubleChannel>();
        if (Channels.Num() < 9)
            return false;

        double Values[] = {0., 0., 0., 0., 0., 0., 1., 1., 1.};
        for (int32 Index = 0; Index < UE_ARRAY_COUNT(Values); ++Index)
            Channels[Index]->Evaluate(Time, Values[Index]);
        FQuat Rotation = FRotator(Values[4], Values[5], Values[3]).Quaternion();
        if (bUseShortestRotation)
        {
            FFrameNumber Before(TNumericLimits<int32>::Lowest());
            FFrameNumber After(TNumericLimits<int32>::Max());
            for (int32 Axis = 3; Axis <= 5; ++Axis)
            {
                const auto Times = Channels[Axis]->GetTimes();
                const int32 Next = Algo::UpperBound(Times, Time.FloorToFrame());
                if (Next > 0)
                    Before = FMath::Max(Before, Times[Next - 1]);
                if (Next < Times.Num())
                    After = FMath::Min(After, Times[Next]);
            }
            if (Before.Value != TNumericLimits<int32>::Lowest() &&
                After.Value != TNumericLimits<int32>::Max() && Before < After)
            {
                auto RotationAt = [&Channels](FFrameNumber Frame)
                {
                    FVector Euler = FVector::ZeroVector;
                    for (int32 Axis = 0; Axis < 3; ++Axis)
                        Channels[Axis + 3]->Evaluate(FFrameTime(Frame), Euler[Axis]);
                    return FQuat::MakeFromEuler(Euler);
                };
                const double Alpha = (Time.AsDecimal() - Before.Value) / (After.Value - Before.Value);
                Rotation = FQuat::Slerp(RotationAt(Before), RotationAt(After), Alpha);
            }
        }
        Result = FTransform(Rotation,
            FVector(Values[0], Values[1], Values[2]), FVector(Values[6], Values[7], Values[8]));
        return true;
    }
    return false;
}
}
