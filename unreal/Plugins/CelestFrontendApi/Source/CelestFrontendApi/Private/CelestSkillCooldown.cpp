#include "CelestPlayerState.h"

void ACelestPlayerState::RecordSkillCooldown(int32 Number, double Duration, double Now, double StartsAt)
{
    if (!HasAuthority() || Number <= 0 || !FMath::IsFinite(Duration) || Duration < 0 || !FMath::IsFinite(Now) ||
        !FMath::IsFinite(StartsAt))
        return;
    const double Until = (StartsAt > 0 ? StartsAt : Now) + Duration;
    if (!FMath::IsFinite(Until))
        return;
    SkillCooldowns.RemoveAll([=](const auto &Existing) { return Existing.Number == Number || Existing.Until <= Now; });
    FCelestSkillCooldown Cooldown;
    Cooldown.Number = Number;
    Cooldown.Duration = Duration;
    Cooldown.StartsAt = StartsAt;
    Cooldown.Until = Until;
    SkillCooldowns.Add(Cooldown);
}
