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
    case 17: return TEXT("/Game/Combat/Animations/Rogue/Skills/A_RogueSkill_017_Game.A_RogueSkill_017_Game");
    case 20: return TEXT("/Game/Combat/Animations/Rogue/Skills/A_RogueSkill_020_Game.A_RogueSkill_020_Game");
    case 27:
        return TEXT("/Game/Combat/Animations/Rogue/Skills/A_Rogue_Thrust.A_Rogue_Thrust");
    case 65: return TEXT("/Game/Combat/Animations/Rogue/Skills/A_RogueSkill_065_Game.A_RogueSkill_065_Game");
    case 70: return TEXT("/Game/Combat/Animations/Rogue/Skills/A_RogueSkill_070_Game.A_RogueSkill_070_Game");
    case 90: return TEXT("/Game/Combat/Animations/Rogue/Skills/A_RogueSkill_090_Game.A_RogueSkill_090_Game");
    case 92: return TEXT("/Game/Combat/Animations/Rogue/Skills/A_RogueSkill_092_Game.A_RogueSkill_092_Game");
    case 115: return TEXT("/Game/Combat/Animations/Rogue/Skills/A_RogueSkill_115_Game.A_RogueSkill_115_Game");
    case 126: return TEXT("/Game/Combat/Animations/Candidates/DualDaggers/A_DualWield_Spin_Quinn.A_DualWield_Spin_Quinn");
    default: return nullptr;
    }
}

// The charge starts the gesture when movement begins, not during its preparation.
inline bool ShouldStartSkillClip(int32 Skill, bool bAreaPaid, bool bShadowChargeAuthorized)
{
    return SkillClip(Skill) && (Skill != 65 || bAreaPaid) &&
        (Skill != 90 || bShadowChargeAuthorized);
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
