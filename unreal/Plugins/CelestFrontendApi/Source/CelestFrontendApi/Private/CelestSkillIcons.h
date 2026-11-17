#pragma once
#include "CoreMinimal.h"
#include "Engine/Texture2D.h"

// Generated from reviewed skill IDs, never from type, order, or the icon filename.
inline const TCHAR* CelestAssignedSkillIconPath(int32 Number)
{
    switch (Number)
    {
#include "CelestAssignedSkillIcons.inl"
    default: return nullptr;
    }
}

inline UTexture2D* CelestSkillIcon(int32 Number)
{
    if (const TCHAR* Path=CelestAssignedSkillIconPath(Number))
        if (auto* Texture=LoadObject<UTexture2D>(nullptr,Path,nullptr,LOAD_NoWarn)) return Texture;
    // Preserve the existing generic art for skills without an approved icon.
    const TCHAR* Fallback=Number%2?TEXT("/Game/UI/Icons/Skills/T_SkillPhysical.T_SkillPhysical"):TEXT("/Game/UI/Icons/Skills/T_SkillMagical.T_SkillMagical");
    return LoadObject<UTexture2D>(nullptr,Fallback,nullptr,LOAD_NoWarn);
}
