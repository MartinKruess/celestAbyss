#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestLevelUpVisual.generated.h"

namespace CelestLevelUp
{
    inline bool ShouldCelebrate(int32 Previous,int32 Reached)
    { return Previous>=1 && Reached>Previous && Reached>=15 && Reached<=200; }
}

USTRUCT()
struct FCelestLevelUpStart
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<AActor> Recipient;
    UPROPERTY() int32 Level=0;
    UPROPERTY() double StartedAt=0;
};

// Cosmetic only; the server grants XP before spawning this owner-visible effect.
UCLASS()
class CELESTFRONTENDAPI_API ACelestLevelUpVisual : public AActor
{
    GENERATED_BODY()
public:
    ACelestLevelUpVisual();
    UFUNCTION(BlueprintCallable) void StartForOwner(AActor* Recipient,int32 Level,class APlayerController* Viewer);
    UFUNCTION(BlueprintCallable) void PreviewAt(double Seconds,FVector Camera);
    virtual void Tick(float Seconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
private:
    UPROPERTY(ReplicatedUsing=OnRep_Start) FCelestLevelUpStart StartData;
    UFUNCTION() void OnRep_Start();
    UPROPERTY() TArray<TObjectPtr<class UInstancedStaticMeshComponent>> VisualLayers;
    UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> Materials;
    UPROPERTY() TObjectPtr<class UWidgetComponent> Heading;
    UPROPERTY() TObjectPtr<class UFontFace> HeadingFace;
    TSharedPtr<class SWidget> HeadingContent;
    double Age=0;
    bool bStarted=false;
    bool bPreview=false;
    FVector PreviewCamera;
    void Render();
};
