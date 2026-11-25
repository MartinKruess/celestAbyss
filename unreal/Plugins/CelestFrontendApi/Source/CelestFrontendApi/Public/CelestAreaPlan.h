#pragma once
#include "CoreMinimal.h"

// Validated once at admission to an area actor; execution never reparses JSON.
struct FCelestAreaPhase
{
    double At = 0;
    double Base = 0;
    double Multiplier = 1;
    bool bPhysical = false;
    bool bAttack = false;
    FString Mode;
};

struct FCelestAreaEffect
{
    double Value = 0;
    double Seconds = 0;
    double Stack = 0;
    double Cap = 0;
    bool bAura = false;
    FString Key;
    FString Kind;
    FString Stat;
};

struct FCelestAreaSplinters
{
    double Depth = 0;
    double Near = 0;
    double Far = 0;
    double Fraction = 0;
    int32 Max = 0;
    double SearchRadius() const
    {
        return FMath::Sqrt(FMath::Square(Depth) + FMath::Square(35 + Depth * .2 + FMath::Max(Near, Far)));
    }
};

struct FCelestAreaPullZone
{
    double OuterFraction = 0;
    double SpeedMultiplier = 0;
};

struct FCelestAreaPlan
{
    double Radius = 0;
    double MagicalBaseDamage = 0;
    double InnerRadius = 0;
    double Length = 0;
    double Width = 0;
    double Angle = 0;
    double Duration = 0;
    double MaxTargets = 0;
    double Threat = 0;
    double HealthFraction = 0;
    double HealFraction = 0;
    double FollowSpeed = 0;
    double PullRadius = 0;
    double AlliedMagicBonus = 0;
    double FieldIntelligence = 0;
    double FieldStartSeconds = 0;
    double SacrificeMultiplier = 0;
    double Knockback = 0;
    bool bRandom = false;
    bool bGroupTargets = false;
    bool bAttackUsesMagic = false;
    bool bResourceGate = false;
    FString Shape;
    FString Center;
    TArray<FCelestAreaPhase> Phases;
    TArray<FCelestAreaEffect> Effects;
    TArray<FCelestAreaPullZone> PullZones;
    FCelestAreaSplinters Splinters;
    bool bFollowCaster = false, bPlatform = false, bSnapshotFirstPulse = false;
    double PullSpeed(double Fraction) const
    {
        for (const auto &Zone : PullZones)
            if (Fraction <= Zone.OuterFraction)
                return Zone.SpeedMultiplier;
        return 0;
    }
};
