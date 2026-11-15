#pragma once

#include "CoreMinimal.h"

namespace CelestRogue
{
inline bool IsClass(const FString& Key)
{
    return Key.Equals(TEXT("villian"), ESearchCase::IgnoreCase);
}

inline const TCHAR* SkillClip(int32 Skill)
{
    switch (Skill)
    {
    case 17: return TEXT("/Game/Combat/Animations/Rogue/Skills/A_Rogue_BloodBlade.A_Rogue_BloodBlade");
    case 20: return TEXT("/Game/Combat/Animations/Rogue/Skills/A_Rogue_CrossSlash.A_Rogue_CrossSlash");
    case 27:
    case 90: return TEXT("/Game/Combat/Animations/Rogue/Skills/A_Rogue_Thrust.A_Rogue_Thrust");
    case 126: return TEXT("/Game/Combat/Animations/Candidates/DualDaggers/A_DualWield_Spin_Quinn.A_DualWield_Spin_Quinn");
    default: return nullptr;
    }
}

inline constexpr const TCHAR* Dagger = TEXT("/Game/Combat/Weapons/MeleeReview/SM_Melee_Dagger.SM_Melee_Dagger");

struct FDock
{
    const TCHAR* Socket;
    FVector Position;
    FRotator Rotation;
};

struct FStance
{
    const TCHAR* Clip;
    FDock Docks[2];
};

inline const FStance Stances[4] = {
#include "CelestRogueStances.inl"
};
}
