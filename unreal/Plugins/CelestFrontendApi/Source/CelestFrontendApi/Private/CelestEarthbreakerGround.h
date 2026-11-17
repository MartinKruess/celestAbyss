#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "GameFramework/Actor.h"
#include "CelestEarthbreakerGround.generated.h"

class ACelestCharacter;
class ULevelSequence;
class UStaticMeshComponent;
struct FMovieSceneBinding;

USTRUCT()
struct FCelestEarthbreakerPlate
{
    GENERATED_BODY()

    UPROPERTY() uint8 Index = 0;
    UPROPERTY() FVector_NetQuantize10 Position = FVector::ZeroVector;
    UPROPERTY() FVector_NetQuantizeNormal Normal = FVector::UpVector;
};

USTRUCT()
struct FCelestEarthbreakerGroundState
{
    GENERATED_BODY()

    UPROPERTY() double StartedAt = 0.;
    UPROPERTY() TArray<FCelestEarthbreakerPlate> Plates;
};

UCLASS()
class ACelestEarthbreakerGround : public AActor
{
    GENERATED_BODY()

public:
    ACelestEarthbreakerGround();
    static void Spawn(ACelestCharacter* Caster, double ServerTime);

    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    UFUNCTION() void OnRep_GroundState();

    UPROPERTY(ReplicatedUsing=OnRep_GroundState) FCelestEarthbreakerGroundState GroundState;
    UPROPERTY() TObjectPtr<ULevelSequence> Sequence;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Meshes;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Depression;
    TArray<const FMovieSceneBinding*> Tracks;
    TArray<FTransform> GroundOffsets;
};
