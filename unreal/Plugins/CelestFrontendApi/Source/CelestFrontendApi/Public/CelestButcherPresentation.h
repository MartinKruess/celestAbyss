#pragma once

#include "CoreMinimal.h"

namespace CelestButcher
{
inline constexpr int32 ChargedStrikeSkill = 11;
inline constexpr float ChargedStrikeHold = .30f;
inline constexpr float ChargedStrikePose = 37.f / 60.f;
inline constexpr float ChargedStrikeContact = ChargedStrikeHold + 12.f / 60.f;
inline constexpr int32 ShockwaveSkill = 227;
inline constexpr double GripShiftCentimeters = 10.;
inline constexpr double ShockwaveReleaseSeconds = 90. / 60.;
inline constexpr int32 EarthquakeSkill = 38;
inline constexpr int32 EarthbreakerSkill = 39;
inline constexpr int32 SkullsplitterSkill = 89;
inline constexpr int32 GroundSlamSkill = 96;
inline constexpr int32 ExecutionerSkill = 234;
inline constexpr double GroundSlamReleaseSeconds = 49. / 60.;

inline bool UsesAxeJump(int32 SkillNumber)
{
    return SkillNumber == EarthbreakerSkill || SkillNumber == SkullsplitterSkill;
}

inline bool UsesDirectStrikePresentation(int32 SkillNumber)
{
    return SkillNumber == SkullsplitterSkill || SkillNumber == ExecutionerSkill || SkillNumber == ChargedStrikeSkill;
}

inline bool IsGroundSlam(int32 SkillNumber)
{
    return SkillNumber == EarthquakeSkill || SkillNumber == EarthbreakerSkill || SkillNumber == GroundSlamSkill;
}

inline bool IsClass(const FString& ClassKey)
{
    return ClassKey.Equals(TEXT("butcher"), ESearchCase::IgnoreCase);
}

inline const TCHAR* AttackClip(int32 SkillNumber)
{
    switch (SkillNumber)
    {
    case 77: return TEXT("A_Great_Sword_Slash_2");
    case 87: return TEXT("A_Great_Sword_High_Spin_Attack");
    default: return nullptr;
    }
}

struct FStance
{
    const TCHAR* Clip;
    const TCHAR* Socket;
    FVector Position;
    FRotator Rotation;
};

// Docks from ArtSource/Weapons/CrystalGreataxe/stances.json.
// Both neutral poses carry the axe on the back. The play map uses Field.
inline const FStance Stances[] = {
    {TEXT("/Game/Combat/Animations/CrystalGreataxe/Stances/A_CrystalGreataxe_City"),
     TEXT("spine_03"), FVector(-31.867049,-19.815977,.426687), FRotator(67.502007,170.118042,-3.288362)},
    {TEXT("/Game/Combat/Animations/CrystalGreataxe/Stances/A_CrystalGreataxe_Field"),
     TEXT("spine_03"), FVector(-31.735718,-20.289616,.440440), FRotator(67.501984,170.117996,-3.288366)},
    {TEXT("/Game/Combat/Animations/CrystalGreataxe/Stances/A_CrystalGreataxe_Prepare"),
     TEXT("hand_r"), FVector(-4.010101,3.199109,-12.858887), FRotator(-6.190248,150.628922,11.580960)},
    {TEXT("/Game/Combat/Animations/CrystalGreataxe/Stances/A_CrystalGreataxe_Fight"),
     TEXT("hand_r"), FVector(-4.010116,3.199105,-12.858877), FRotator(-7.139405,-89.655548,-11.026069)}
};
}
