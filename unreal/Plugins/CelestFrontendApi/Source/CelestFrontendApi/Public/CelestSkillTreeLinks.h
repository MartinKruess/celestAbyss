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

// One active celebration and one coalesced confirmation, independent of frame rate.
struct FCelestSkillCelebration
{
    int32 ActiveTarget=0, QueuedTarget=0;
    double Started=-1000, ReadyAt=0;
    void Confirm(int32 Target,double Now) { QueuedTarget=Target; ReadyAt=Now+.35; }
    bool Advance(double Now)
    {
        if (ActiveTarget && Now-Started>=2.75) ActiveTarget=0;
        if (!ActiveTarget && QueuedTarget && Now>=ReadyAt)
        { ActiveTarget=QueuedTarget; QueuedTarget=0; Started=Now; }
        return ActiveTarget || QueuedTarget;
    }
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
