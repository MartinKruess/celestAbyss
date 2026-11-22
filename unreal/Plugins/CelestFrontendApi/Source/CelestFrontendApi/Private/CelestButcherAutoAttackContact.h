#pragma once

#include "CoreMinimal.h"

class AActor;
class UAnimSequence;

namespace CelestButcherAutoAttack
{
    constexpr double ApproachRange = 110.;

    struct FSwing
    {
        double Start;
        double End;
        double ContactStart;
        double ContactEnd;

        double Length() const { return End - Start; }
    };

    const FSwing& Swing(uint8 Index);
    UAnimSequence* LoadCombo();
    bool SweepBlade(AActor& Target, const FTransform& MeshOrigin, uint8 Index, double From, double To);
}
