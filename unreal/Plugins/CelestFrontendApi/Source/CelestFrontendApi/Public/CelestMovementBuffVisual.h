#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestSkills.h"
#include "CelestMovementBuffVisual.generated.h"

namespace CelestMovementVisual
{
    constexpr double Duration=1.35;
    constexpr int32 BeamCapacity=512,CardCapacity=192;
    // Buff purpose is independent of movement actions and attack speed.
    inline bool Applies(const FCelestSkillSummary& Skill,const FCelestMovementBuffRank& Rank)
    {
        return (Skill.Type==TEXT("buff")||Skill.Type==TEXT("selfBuff")) && Skill.Number!=188
            && (Rank.MovementPoints>0 || Rank.MovementFraction>0);
    }
    struct FBeam {FVector A,B;double Width;};
    struct FCard {FVector Position;double Size;};
    struct FFrame {TArray<FBeam> Beams;TArray<FCard> Glows,Motes;};
    CELESTFRONTENDAPI_API FFrame Sample(double Age);
}

// One local activation burst. Never replicated or restored from active buffs.
UCLASS()
class CELESTFRONTENDAPI_API ACelestMovementBuffVisual : public AActor
{
    GENERATED_BODY()
public:
    ACelestMovementBuffVisual();
    void Start(class ACharacter* Character);
    virtual void Tick(float Seconds) override;
    UFUNCTION(BlueprintCallable,Category="Celest|Buff Effects") void SetParticleOpacity(float Opacity);
private:
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Core;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Halo;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Glow;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Mote;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> MoteMaterial;
    TWeakObjectPtr<ACharacter> Source;
    double Age=0;
    bool bStarted=false;
    void Render();
};
