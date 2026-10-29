#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestFireArrowVisual.generated.h"

// Local cosmetic particles only. No replication, collision, light or damage.
UCLASS()
class CELESTFRONTENDAPI_API ACelestFireArrowVisual : public AActor
{
    GENERATED_BODY()
public:
    ACelestFireArrowVisual();
    virtual void Tick(float DeltaSeconds) override;
    UFUNCTION(BlueprintCallable) void FollowProjectile(AActor* Projectile);
    UFUNCTION(BlueprintCallable) void StopFlight();
    UFUNCTION(BlueprintCallable) void BurstAtSurface(FVector Position,FVector Normal);
    UFUNCTION(BlueprintCallable) void AdvanceVisual(float DeltaSeconds);
private:
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestArrowTest;
#endif
    struct FParticle {FVector Position,Velocity;float Age=0,Life=0,Size=0;bool bFlame=false;};
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Cards;
    UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> Materials;
    TArray<FParticle> Particles;
    TWeakObjectPtr<AActor> Source;
    FRandomStream Random{7319};
    FVector Previous=FVector::ZeroVector,Forward=FVector::ForwardVector;
    FVector ReleaseOrigin=FVector::ZeroVector,ReleaseNormal=FVector::ForwardVector;
    bool bClipRelease=false;
    float Clock=0,Emission=0,StoppedAge=0;
    bool bFlying=false,bStopped=false,bHasPrevious=false;
    int32 Cursor=3;
    void Emit(FVector Position,FVector Velocity,float Life,float Size,bool bFlame);
    void Draw(int32 Index,FVector Position,FVector Axis,float Length,float Width,float Fade,float Heat);
};
