#pragma once

#include "CelestBreathing.h"
#include "BonePose.h"

namespace CelestBreathing
{
    struct FSettings
    {
        ECelestBreathStyle Style=ECelestBreathStyle::Quiet;
        float InhaleStart=.15f, InhaleEnd=.45f, ExhaleStart=.55f, ExhaleEnd=.75f, Strength=1.f;
        FSettings()=default;
        explicit FSettings(const UCelestBreathingProfile& P)
            : Style(P.Style), InhaleStart(P.InhaleStart), InhaleEnd(P.InhaleEnd),
              ExhaleStart(P.ExhaleStart), ExhaleEnd(P.ExhaleEnd), Strength(P.Strength) {}
    };
    float QuietAmount(double Seconds);
    float EffortAmount(const FSettings& Settings, float NormalizedPosition);
    void Apply(FCompactPose& Pose, float Amount);
}
