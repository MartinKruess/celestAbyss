#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/NetSerialization.h"
#include "CelestDruidPresentation.generated.h"

class UDynamicMeshComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class USkeletalMeshComponent;
class UStaticMeshComponent;

enum class EDruidLook : uint8
{
    ShacklesGust, ShacklesGrip, SkyGather, SkyImpact, ManaGather, ManaBurst,
    Rain, RainSteam, Vacuum, PressureWave, Elements, PunishingLight, HeavenJudgement, HolyDestruction,
    FaithWings, HolyCrossGather, HolyCrossFlight, HolyCrossImpact, NovaGather, DivineNova,
    AuraSuppression, SanctifiedBarrier, AuroraGather, AuroraWave,
    AuraSuppressionGather, SanctifiedBarrierGather
};

USTRUCT()
struct FDruidVisualStart
{
    GENERATED_BODY()

    UPROPERTY() TObjectPtr<AActor> Subject;
    UPROPERTY() double Started = 0.;
    UPROPERTY() float Duration = 0.f;
    UPROPERTY() float Size = 0.f;
    UPROPERTY() float Height = 0.f;
    // Length, width and break distance in centimeters. Only Aurora Wave uses this.
    UPROPERTY() FVector_NetQuantize10 AuroraGeometry = FVector::ZeroVector;
    UPROPERTY() uint8 Look = 0;
};

UCLASS()
class ACelestDruidPresentation : public AActor
{
    GENERATED_BODY()
public:
    ACelestDruidPresentation();
    static ACelestDruidPresentation* Show(UWorld& World, EDruidLook Look, FVector Point, double Seconds,
                                         AActor* Subject = nullptr, double Size = 0., double Height = 0.);
    static void ShowAuroraWave(UWorld& World, FVector Point, double Yaw, double Length, double Width,
                               double BreakDistance);
    static FVector Ground(const AActor& Actor);
    static FVector HolySpearOrigin(FVector Ground, FVector Target, int32 Index);
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

private:
    static ACelestDruidPresentation* SpawnVisual(UWorld& World, FVector Point, FDruidVisualStart Visual);
    UPROPERTY(ReplicatedUsing=OnRep_Start) FDruidVisualStart Start;
    UFUNCTION() void OnRep_Start();
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pieces;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Tints;
    UPROPERTY() TArray<TObjectPtr<UDynamicMeshComponent>> Streams;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> StreamTints;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Particles;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ParticleTint;
    UPROPERTY() TObjectPtr<class UPointLightComponent> ImpactLight;
    UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> AuraMeshes;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> AuraTints;
    TArray<FVector4> Seeds;
    double LastStreamAge = -1.;
    FVector LastGust = FVector::ZeroVector;
    FVector GustDirection = FVector::ForwardVector;
    FVector EffectGround = FVector::ZeroVector;

    void Add(const TCHAR* Mesh, const TCHAR* Material, double Mode = 0.);
    void AddStream(const TCHAR* Material);
    void AddParticles(const TCHAR* Material, int32 Count);
    void Place(int32 Index, FVector Point, FVector Scale, FRotator Rotation, double Age, double Visibility);
    void RenderSky(double Age);
    void RenderMana(double Age);
    void RenderRain(double Age);
    void RenderVacuum(double Age);
    void RenderShackles(double Age);
    void RenderElements(double Age);
    void RenderPunishingLight(double Age);
    void RenderHeavenJudgement(double Age);
    void RenderHolyDestruction(double Age);
    void RenderFaithWings(double Age);
    void RenderHolyCross(double Age);
    void RenderDivineNova(double Age);
    void RenderAuraSuppression(double Age);
    void RenderSanctifiedBarrier(double Age);
    void RenderAuroraGather(double Age);
    void RenderAuroraWave(double Age);
    void SetAtlasTile(int32 Index, int32 X, int32 Y, int32 Width, int32 Height);
};
