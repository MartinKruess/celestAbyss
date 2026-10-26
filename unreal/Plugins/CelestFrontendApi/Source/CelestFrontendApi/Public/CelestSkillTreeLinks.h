#pragma once
#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "CelestSkillTreeLinks.generated.h"

struct FCelestSkillTreeEdge
{
    FVector2D Start,End;
    int32 Target=0,Depth=0;
    TArray<FVector2D> Route;
    TArray<FVector2D> Junctions;
};

// Decorative draft connections, never interpreted as learning requirements.
UCLASS()
class CELESTFRONTENDAPI_API UCelestSkillTreeLinks : public UWidget
{
    GENERATED_BODY()
public:
    TArray<FCelestSkillTreeEdge> Edges;
    int32 Selected=0, AnimationTarget=0;
    TMap<int32,FVector2D> NodePositions;
    FVector2D Dimensions={840,1000};
    void Preview();
protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
};
