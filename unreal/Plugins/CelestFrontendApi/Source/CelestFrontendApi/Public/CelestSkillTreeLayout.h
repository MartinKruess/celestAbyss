#pragma once
#include "CoreMinimal.h"
#include "CelestSkills.h"
#include "CelestSkillTreeLinks.h"
struct FCelestSkillPlacement { int32 Number=0, Level=0; FVector2D Position; };
struct FCelestSkillLayout { FVector2D Dimensions; TArray<FCelestSkillPlacement> Nodes; };
namespace CelestSkillTree { CELESTFRONTENDAPI_API FCelestSkillLayout Arrange(const TArray<FCelestSkillSummary>& Skills); CELESTFRONTENDAPI_API TArray<FCelestSkillTreeEdge> Connect(const FCelestSkillLayout& Layout,const TArray<FCelestSkillSummary>& Skills); }
