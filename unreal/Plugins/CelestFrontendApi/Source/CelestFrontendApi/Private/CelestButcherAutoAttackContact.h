#pragma once

#include "CoreMinimal.h"

class AActor;
class UAnimSequence;

namespace CelestMeleeWeaponContact
{
    enum class EWeapon : uint8 { None, CrystalGreataxe, Greatsword, KnightSword };

    EWeapon WeaponForClass(const FString& ClassKey);
    double ApproachRange(EWeapon Weapon);
    FTransform GreatswordDock();

    struct FSwing
    {
        double Start;
        double End;
        double ContactStart;
        double ContactEnd;

        double Length() const { return End - Start; }
    };

    const FSwing& Swing(EWeapon Weapon, uint8 Index);
    double SwingCycle(EWeapon Weapon, uint8 Index, double AverageCycle);
    UAnimSequence* LoadCombo(EWeapon Weapon);
    bool SweepBlade(EWeapon Weapon, AActor& Target, const FTransform& MeshOrigin, uint8 Index, double From, double To);
}
