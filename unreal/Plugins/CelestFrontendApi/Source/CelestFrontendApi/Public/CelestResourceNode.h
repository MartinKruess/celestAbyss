#pragma once
#include "GameFramework/Actor.h"
#include "CelestResourceNode.generated.h"

// Small shared, renewable resource fixtures. Rules and inventory mutation stay on the Dedicated.
UCLASS()
class CELESTFRONTENDAPI_API ACelestResourceNode : public AActor
{
    GENERATED_BODY()
public:
    ACelestResourceNode();
    void Configure(int32 Kind);
    bool IsAvailable() const { return !bDepleted&&!IsActorBeingDestroyed(); }
    FString ItemKey() const;
    bool Claim();
    static constexpr double SelectionRange=1200.;
    static constexpr double GatherRange=250.;
    static constexpr double ArrivalRange=175.;
    FVector InteractionPoint() const { return GetActorLocation()+FVector(0,0,60); }
    FString ResourceName() const;
    bool VisibleWithin(const class APawn* Pawn,double Range) const;
    bool CanGather(const class APawn* Pawn) const { return VisibleWithin(Pawn,GatherRange); }
    static ACelestResourceNode* InView(const class APawn* Pawn,const FVector& ViewDirection);
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
private:
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestInventorySliceTest;
#endif
    UPROPERTY(ReplicatedUsing=RefreshAppearance) int32 ResourceKind=0;
    UPROPERTY(ReplicatedUsing=RefreshAppearance) bool bDepleted=false;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Parts;
    UPROPERTY() TObjectPtr<class UTextRenderComponent> Label;
    UFUNCTION() void RefreshAppearance();
    void RespawnResource();
    FTimerHandle RespawnTimer;
};
