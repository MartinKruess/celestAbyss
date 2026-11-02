#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestSkills.h"
#include "CelestBoundTether.generated.h"
UCLASS()
class CELESTFRONTENDAPI_API ACelestBoundTether:public AActor
{
 GENERATED_BODY()
public:
 ACelestBoundTether();
 void Initialize(class ACelestCreature* Creature,class ACelestPlayerState* State,class ACelestArrowProjectile* Body,class ACelestArrowProjectile* Ground,FVector Point,const FCelestProjectileRank& Rank);
 virtual void Tick(float Seconds)override;
 virtual void EndPlay(const EEndPlayReason::Type Reason)override;
 virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out)const override;
 double MovementSlow()const;
 UPROPERTY(Replicated) TObjectPtr<class ACelestArrowProjectile> BodyArrow;
 UPROPERTY(Replicated) TObjectPtr<class ACelestArrowProjectile> GroundArrow;
 UPROPERTY(Replicated) bool bActive=false;
 TWeakObjectPtr<class ACelestCreature> Target;
 TWeakObjectPtr<class ACelestPlayerState> Source;
 FVector Anchor=FVector::ZeroVector;
 uint64 SourceLife=0;
 double Until=0,FlightDeadline=0,Radius=150,MaxSeconds=3,SmallSlow=.4,MediumSlow=.2;
private:
 UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Rope;
};
