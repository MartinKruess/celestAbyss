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
    virtual void Configure(bool Aggressive,int32 Number);
    void ConfigureMazeFixture(int32 Number);
    virtual double BasePhysicalAttack() const;
    virtual double BaseAttackSpeed() const;
    bool IsGrayWolfTamingFixture() const { return bGrayWolfTamingFixture; }
    bool IsTamable() const { return *TamingVariant()!=0; }
    uint32 GetTamingLife() const { return TamingLife; }
    void EnableGrayWolfTamingFixture() { bGrayWolfTamingFixture = true; RefreshCreature(); }
    void CompleteTaming();
    virtual const TCHAR* TamingVariant() const;
    virtual void BeginPlay() override;
    virtual void EndPlay(EEndPlayReason::Type Reason) override;
    virtual void RespawnCreature() override;
    virtual float TakeDamage(float Damage,const FDamageEvent& Event,AController* Instigator,AActor* Causer) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual void ForgetThreat(AController* Source) override;
    virtual void AddThreat(AController* Source,double Amount,bool bFromDamage=true) override;
    void StepAi();
    bool Engage(class ACelestPlayerController* Player);
    void RegisterCompanionHit(class ACelestCompanionActor* Pet,double Damage);
    virtual void ClearThreat() override;
    void ReturnHome();
    UPROPERTY(ReplicatedUsing=RefreshCreature) bool bAggressive=false;
    UPROPERTY(ReplicatedUsing=RefreshCreature) ECelestDevMonsterState Behavior=ECelestDevMonsterState::Idle;
    FVector EngagementOrigin=FVector::ZeroVector;
    TWeakObjectPtr<class ACelestPlayerController> Enemy;
protected:
    TWeakObjectPtr<class ACelestCompanionActor> EnemyCompanion;
    virtual void PerformAttack(class ACelestPlayerState* Player,class ACelestCompanionActor* Pet);
    virtual bool UpdatePendingAttack() { return false; }
    virtual void RefreshCreature() override;
    virtual const TCHAR* FixtureDisplayName() const;
private:
    UPROPERTY(ReplicatedUsing=RefreshCreature) bool bGrayWolfTamingFixture=false;
    uint32 TamingLife=0;
    FVector SpawnPoint=FVector::ZeroVector,WanderPoint=FVector::ZeroVector;
    double NextWander=0,NextAttack=0,LastProgress=0,PreviousDistance=0,IgnoreAggroUntil=0;
    FTimerHandle AiTimer;
    TMap<TWeakObjectPtr<class ACelestCompanionActor>,double> CompanionThreat;
    bool SelectThreatTarget();
    bool bConfigured=false;
    bool bMazeFixture=false;
    bool MoveToward(FVector Goal,double Speed);
    bool VisiblePlayer(class ACelestPlayerController* Player) const;
    bool CanTargetCompanion(const class ACelestCompanionActor* Pet) const;
    bool CanSeeCompanion(const class ACelestCompanionActor* Pet) const;
    void EngageCompanion(class ACelestCompanionActor* Pet);
};
