#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestHealingVisual.generated.h"

namespace CelestHealingVisual
{
    CELESTFRONTENDAPI_API double Strength(double Age,bool bRecovery,double Duration=15);
    CELESTFRONTENDAPI_API FLinearColor Tint(int32 Style);
    CELESTFRONTENDAPI_API FLinearColor CrossTint(int32 Style);
    CELESTFRONTENDAPI_API double Envelope(double Age,int32 Style,int32 Layer);
    CELESTFRONTENDAPI_API int32 StyleForSkill(int32 Number);
}

USTRUCT()
struct FCelestHealingVisualStart
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<AActor> Recipient;
    UPROPERTY() int32 Style=0;
    UPROPERTY() double StartedAt=0;
    UPROPERTY() double Duration=15;
};

// Cosmetic recipient effect: never changes animation, movement or gameplay.
UCLASS()
class CELESTFRONTENDAPI_API ACelestHealingVisual : public AActor
{
    GENERATED_BODY()
public:
    ACelestHealingVisual();
    // Style: 0 healing, 1 divine, 2 Aurora's Kiss, 3 recovery.
    UFUNCTION(BlueprintCallable) void Start(AActor* Recipient,int32 Style=0,double Duration=15);
    UFUNCTION(BlueprintCallable) void PreviewAt(double Seconds,FVector Camera);
    void StartAssimilation(AActor* Recipient);
    virtual void Tick(float Seconds) override;
    void StartForOwner(AActor* Recipient,int32 Style,class APlayerController* Viewer,double Duration=15);
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
private:
    UPROPERTY(ReplicatedUsing=OnRep_Start) FCelestHealingVisualStart ReplicatedStart;
    UFUNCTION() void OnRep_Start();
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Veil;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Glow;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Spark;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Symbol;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> VeilMaterial;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> GlowMaterial;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> SparkMaterial;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> SymbolMaterial;
    TWeakObjectPtr<AActor> Target;
    double Age=0,Duration=15;
    int32 Style=0;
    bool bStarted=false,bPreview=false,bAssimilation=false;
    FVector PreviewCamera=FVector(300,-200,160);
    void Render();
    void RenderRecovery(FVector Origin,double Scale,FVector Camera);
};
