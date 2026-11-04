#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestSoulVisual.generated.h"

// Local, owner-only presentation. Never creates damage, points or mark state.
UCLASS()
class CELESTFRONTENDAPI_API ACelestSoulVisual : public AActor
{
    GENERATED_BODY()
public:
    ACelestSoulVisual();
    void Follow(class ACelestCharacter* Character);
    void QueueReturn(FVector Position,uint32 Session);
    virtual void Tick(float Seconds) override;
private:
    TWeakObjectPtr<class ACelestCharacter> Source;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> Marker;
    UPROPERTY() TObjectPtr<class UTextRenderComponent> Counter;
    UPROPERTY() TObjectPtr<class USkeletalMeshComponent> Overlay;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Glow;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Clouds;
    struct FWisp {FVector Start;double Born=0,Duration=1.7;int32 Lane=0;};
    TArray<FWisp> Wisps;
    TArray<FVector> Pending;
    double Clock=0,FlushAt=0;
    float GlowAmount=0;
    int32 LastCount=-1;
    uint32 ActiveSession=0;
};
