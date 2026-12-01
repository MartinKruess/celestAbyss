#pragma once
#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "GameFramework/Actor.h"
#include "CelestSkills.h"
#include "CelestAreaPlan.h"
#include "CelestBatchArea.generated.h"
namespace CelestBatchArea
{
 CELESTFRONTENDAPI_API bool Validate(const TSharedPtr<FJsonObject>& Plan,int32 Number);
 CELESTFRONTENDAPI_API bool Contains(const FCelestAreaPlan& Plan,FVector Center,FVector Forward,FVector Position);
 CELESTFRONTENDAPI_API bool Contains(const TSharedPtr<FJsonObject>& Plan,FVector Center,FVector Forward,FVector Position);
}
UCLASS()
class CELESTFRONTENDAPI_API ACelestBatchArea : public AActor
{
 GENERATED_BODY()
public:
 ACelestBatchArea();
 bool Initialize(class ACelestCharacter* C,class ACelestCreature* T,int32 N,const FCelestProjectileRank& R,
                 const TSharedPtr<FJsonObject>& P,double Sacrificed,double ManaSpent=0.,TOptional<FVector> LockedGround={});
 virtual void Tick(float DeltaSeconds) override;
 virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
 UPROPERTY(ReplicatedUsing=OnRep_Platform) bool bPlatform=false;
 UFUNCTION() void OnRep_Platform();
 UPROPERTY(ReplicatedUsing=OnRep_FrostShowerVisual) bool bFrostShowerVisual=false;
 UFUNCTION() void OnRep_FrostShowerVisual();
 UPROPERTY(ReplicatedUsing=OnRep_LightSwordVisual) float LightSwordStartedAt = -1.f;
 UPROPERTY(Replicated) FVector_NetQuantize LightSwordInitialImpact = FVector::ZeroVector;
 UPROPERTY(Replicated) FVector_NetQuantizeNormal LightSwordInitialDown = FVector::DownVector;
 UPROPERTY(Replicated) FVector_NetQuantize LightSwordImpact = FVector::ZeroVector;
 UFUNCTION() void OnRep_LightSwordVisual();
 UPROPERTY() TObjectPtr<class UStaticMeshComponent> PlatformMesh;
 FVector PlatformStart,EffectCenter;
 FVector DruidFloor = FVector::ZeroVector;
 FVector AreaCenter() const { return bPlatform?EffectCenter:GetActorLocation(); }
 double LastRise=0;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 void Pulse(const FCelestAreaPhase& Phase);
 TArray<class ACelestCreature*> PulseTargets(const FCelestAreaPhase& Phase) const;
 FCelestAreaPlan Execution;
 TWeakObjectPtr<class ACelestCharacter> Caster;
 TWeakObjectPtr<class ACelestCreature> Primary;
 FCelestProjectileRank Rank;
 FVector Forward;
 int32 Number=0,PhaseIndex=0;
 uint64 LifeId=0,ActionId=0;
 double StartedAt=0,SacrificedHealth=0;
 double SacrificedMana=0;
 double SnapshotPhysical=0,SnapshotMagical=0;
 TMap<TWeakObjectPtr<class ACelestCreature>,int32> HitCounts;
 TSet<TWeakObjectPtr<class ACelestCreature>> AuraTargets;
 TSet<TWeakObjectPtr<class ACelestCreature>> JudgementTargets;
 TArray<TWeakObjectPtr<class ACelestCreature>> RainTargets;
 int32 RainPreparedPhase = INDEX_NONE;
 struct FStormBolt
 {
     TWeakObjectPtr<class ACelestCreature> Target;
     TWeakObjectPtr<class ACelestHerbalistVisual> Visual;
     FVector PreviousTarget;
 };
 TArray<FStormBolt> StormBolts;
 TWeakObjectPtr<class ACelestHerbalistVisual> StormCloud;
 int32 StormPreparedPhase = INDEX_NONE;
 void PrepareStormWave(const FCelestAreaPhase& Phase, int32 Index);
 void UpdateStormBolts();
 TArray<class ACelestCreature*> ResolveStormWave();
 TWeakObjectPtr<class ACelestPlayerState> LightSwordBeneficiary;
 FName LightSwordStatSource;
 bool bLightSwordLocked = false;
 FVector ResolveLightSwordImpact() const;
 void UpdateLightSwordAim(double Age);
};
