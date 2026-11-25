#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "CelestHealerSkillVisual.generated.h"

UENUM()
enum class ECelestTamingVisualPhase : uint8 { Channel, Success, Failure, Cancel };

UCLASS()
class UCelestFreezeVisual : public UActorComponent
{
    GENERATED_BODY()
public:
    UCelestFreezeVisual();
    static void Sync(AActor* Target, const TArray<struct FCelestCreatureDebuff>& Debuffs, bool bDead);
    virtual void TickComponent(float Seconds, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    UPROPERTY() TObjectPtr<class UMeshComponent> Mesh;
    UPROPERTY() TObjectPtr<class UMaterialInterface> Previous;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Ice;
    double StartedAt = 0., FrozenUntil = 0., BurnStartedAt = 0., BurnUntil = 0.;
    void RestoreOverlay();
};

UCLASS()
class CELESTFRONTENDAPI_API ACelestHealerSkillVisual : public AActor
{
    GENERATED_BODY()
public:
    ACelestHealerSkillVisual();
    void StartLightSword(AActor* Field, double ServerReleasedAt);
    void StartTaming(AActor* Caster, AActor* Creature, double CastSeconds);
    void EndTaming(ECelestTamingVisualPhase Phase, FVector GroundCenter);
    virtual void Tick(float Seconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> Sword;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> Ground;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Sparks;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> SwordMaterial;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> GroundMaterial;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> SparkMaterial;
    UPROPERTY() TObjectPtr<class USkeletalMeshComponent> TamingGlow;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> TamingBodyMaterial;
    UPROPERTY() TObjectPtr<AActor> Holy;
    TWeakObjectPtr<AActor> Anchor;
    TWeakObjectPtr<AActor> TamingCaster;
    TWeakObjectPtr<USkeletalMeshComponent> TamingBody;
    FVector Center = FVector::ZeroVector;
    double StartedAt = 0., Duration = 0.;
    bool bTaming = false, bHolyAttempted = false;
    ECelestTamingVisualPhase Outcome = ECelestTamingVisualPhase::Channel;

    void SetupParticles(const FLinearColor& Tint, int32 Count);
    void RenderLightSword(double Age);
    void RenderTaming(double Age);
};
