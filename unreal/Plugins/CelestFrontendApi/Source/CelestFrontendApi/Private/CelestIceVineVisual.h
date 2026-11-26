#pragma once

#include "Components/ActorComponent.h"
#include "CelestIceVineVisual.generated.h"

struct FCelestCreatureDebuff;
class UDynamicMeshComponent;
class USkeletalMeshComponent;

UCLASS(Transient)
class UCelestIceVineVisual : public UActorComponent
{
    GENERATED_BODY()

public:
    UCelestIceVineVisual();
    static void Preload(const AActor* Viewer);
    static void Sync(AActor* Target, const TArray<FCelestCreatureDebuff>& Debuffs, bool bDead);
    virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    struct FBinding
    {
        UDynamicMeshComponent* Mesh = nullptr;
        FName StartBone;
        FName EndBone;
        FVector Anchor;
        FVector Outward;
        FVector LocalBase;
        FVector LastBase;
        FVector LastAxis;
        double Radius = 0;
        double Length = 0;
        double Angle = 0;
        double LastGrowth = -1;
        double StartFraction = .24;
    };

    bool Start();
    void Deform(FBinding& Vine, double Growth);
    void ResolveFrame(const FBinding& Vine, FVector& Base, FVector& Axis) const;
    TArray<FBinding, TInlineAllocator<3>> Vines;
    TWeakObjectPtr<USkeletalMeshComponent> Body;
    double Started = 0;
    double Until = 0;
    double ReleaseAt = 0;
    bool bThorned = false;
};
