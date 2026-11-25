#pragma once

#include "CoreMinimal.h"

class UWorld;
class AActor;
struct FCelestSkillSummary;

namespace CelestDevMap
{
    bool IsInTown(const AActor* Actor);
    bool IsHostileSkill(const FCelestSkillSummary& Skill);
    bool IsTown(const UWorld& World, const FVector& Position);
}
