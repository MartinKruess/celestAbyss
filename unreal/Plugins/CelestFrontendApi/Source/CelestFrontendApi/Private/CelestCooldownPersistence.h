#pragma once
#include "CelestSkills.h"
#include "Misc/DateTime.h"

namespace CelestCooldowns
{
inline double UtcSeconds()
{const auto Now=FDateTime::UtcNow();return double(Now.ToUnixTimestamp())+Now.GetMillisecond()/1000.;}
inline bool ValidSaved(const FCelestSkillCooldown& C)
{return C.Number>0&&FMath::IsFinite(C.Duration)&&FMath::IsFinite(C.StartsAt)&&FMath::IsFinite(C.Until)
    &&C.Duration>=0&&C.Duration<=86400&&C.StartsAt>=0&&C.Until<=4102444800.&&C.Until>=C.StartsAt
    &&FMath::Abs(C.Until-C.StartsAt-C.Duration)<=.01;}
inline TArray<FCelestSkillCooldown> Save(const TArray<FCelestSkillCooldown>& Runtime,double Now,double Utc)
{
    TArray<FCelestSkillCooldown> Result;
    for(auto C:Runtime)if(C.Until>Now)
    {C.Until=Utc+C.Until-Now;C.StartsAt=C.Until-C.Duration;Result.Add(C);}
    return Result;
}
inline TArray<FCelestSkillCooldown> Restore(const TArray<FCelestSkillCooldown>& Saved,double Now,double Utc)
{
    TArray<FCelestSkillCooldown> Result;
    for(auto C:Saved)if(ValidSaved(C)&&C.Until>Utc)
    {C.StartsAt=Now+C.StartsAt-Utc;C.Until=Now+C.Until-Utc;Result.Add(C);}
    return Result;
}
}
