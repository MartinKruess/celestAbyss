#pragma once
#include "CoreMinimal.h"
#include "CelestCreature.h"
#include "CelestDevMonster.generated.h"

UENUM()
enum class ECelestDevMonsterState:uint8 { Idle,Chasing,Returning };

UCLASS()
class CELESTFRONTENDAPI_API ACelestDevMonster : public ACelestCreature
{
    GENERATED_BODY()
public:
    ACelestDevMonster();
    void Configure(bool Aggressive,int32 Number);
    virtual void BeginPlay() override;
    virtual void EndPlay(EEndPlayReason::Type Reason) override;
    virtual void RespawnCreature() override;
    virtual float TakeDamage(float Damage,const FDamageEvent& Event,AController* Instigator,AActor* Causer) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual void ForgetThreat(AController* Source) override;
    virtual void AddThreat(AController* Source,double Amount,bool bFromDamage=true) override;
    void StepAi();
    bool Engage(class ACelestPlayerController* Player);
    void ReturnHome();
    UPROPERTY(ReplicatedUsing=RefreshCreature) bool bAggressive=false;
    UPROPERTY(ReplicatedUsing=RefreshCreature) ECelestDevMonsterState Behavior=ECelestDevMonsterState::Idle;
    FVector EngagementOrigin=FVector::ZeroVector;
    TWeakObjectPtr<class ACelestPlayerController> Enemy;
private:
    FVector SpawnPoint=FVector::ZeroVector,WanderPoint=FVector::ZeroVector;
    double NextWander=0,NextAttack=0,LastProgress=0,PreviousDistance=0,IgnoreAggroUntil=0;
    FTimerHandle AiTimer;
    bool bConfigured=false;
    bool MoveToward(FVector Goal,double Speed);
    bool VisiblePlayer(class ACelestPlayerController* Player) const;
    virtual void RefreshCreature() override;
};
