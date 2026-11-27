#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestSkills.h"
#include "CelestBodyBuffVisual.generated.h"

UENUM()
enum class ECelestBodyBuffStyle : uint8 { None, Attack, Guard, Permafrost, Assimilation, WaterPower };

namespace CelestBodyVisual
{
    constexpr double Duration=1.2;
    constexpr int32 BeamCapacity=512,CardCapacity=192;
    CELESTFRONTENDAPI_API ECelestBodyBuffStyle Select(const FCelestSkillSummary& Skill,const FCelestMovementBuffRank& Rank);
    struct FBeam {FVector A,B;double Width;};
    struct FCard {FVector Position;double Size;};
    struct FWisp {FVector Position;double Width,Height,Strength;};
    struct FFrame {TArray<FBeam> Beams;TArray<FCard> Glows,Stars;TArray<FWisp> Wisps;};
    CELESTFRONTENDAPI_API FFrame Sample(double Age);
    CELESTFRONTENDAPI_API FLinearColor Tint(ECelestBodyBuffStyle Style,bool bHalo=false);
}

// Short activation visual only; the server retains all buff mechanics.
UCLASS()
class CELESTFRONTENDAPI_API ACelestBodyBuffVisual : public AActor
{
    GENERATED_BODY()
public:
    ACelestBodyBuffVisual();
    void Start(class ACharacter* Character,ECelestBodyBuffStyle Style);
    virtual void Tick(float Seconds) override;
private:
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Core;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Halo;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Glow;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Star;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Wisp;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> FlameMaterial;
    TWeakObjectPtr<ACharacter> Source;
    double Age=0;
    bool bStarted=false;
    void Render();
};
