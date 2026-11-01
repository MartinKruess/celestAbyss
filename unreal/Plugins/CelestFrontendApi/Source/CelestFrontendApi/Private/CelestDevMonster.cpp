#include "CelestDevMonster.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "CelestCombatRange.h"
#include "CelestDevMapConfig.inl"

ACelestDevMonster::ACelestDevMonster()
{
    if(auto* Mesh=Cast<UStaticMeshComponent>(GetRootComponent()))Mesh->SetMobility(EComponentMobility::Movable);
    SetReplicateMovement(true);SetNetUpdateFrequency(20);RespawnSeconds=CelestDevMap::respawnSeconds;CorpseSeconds=3;
}
void ACelestDevMonster::Configure(bool Aggressive,int32 Number)
{
    if(!HasAuthority())return;
    bAggressive=Aggressive;TargetNumber=Number;bUseMonsterArmor=true;
    PhysicalDefense=CelestDevMap::physicalDefense;MagicalDefense=CelestDevMap::magicalDefense;
    InitializeCreature(CelestDevMap::Level,CelestDevMap::maxHealth,0,1);
    SpawnPoint=GetActorLocation();HomeTransform=GetActorTransform();WanderPoint=SpawnPoint;EngagementOrigin=SpawnPoint;bConfigured=true;
    NextWander=GetWorld()->GetTimeSeconds()+1;LastProgress=GetWorld()->GetTimeSeconds();RefreshCreature();
}
void ACelestDevMonster::BeginPlay()
{Super::BeginPlay();if(HasAuthority())GetWorldTimerManager().SetTimer(AiTimer,this,&ACelestDevMonster::StepAi,.1f,true);}
void ACelestDevMonster::EndPlay(EEndPlayReason::Type Reason)
{GetWorldTimerManager().ClearTimer(AiTimer);Super::EndPlay(Reason);}
void ACelestDevMonster::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(ACelestDevMonster,bAggressive);DOREPLIFETIME(ACelestDevMonster,Behavior);}
bool ACelestDevMonster::VisiblePlayer(ACelestPlayerController* Player) const
{
    const auto* S=Player?Player->GetPlayerState<ACelestPlayerState>():nullptr;APawn* Pawn=Player?Player->GetPawn():nullptr;
    if(!S||!S->bCharacterLoaded||S->Health.Current<=0||S->IsStealthed()||!Pawn||Pawn->GetActorLocation().X<CelestDevMap::cityBoundaryX)return false;
    FHitResult Hit;FCollisionQueryParams Q;Q.AddIgnoredActor(this);
    return !GetWorld()->LineTraceSingleByChannel(Hit,GetActorLocation(),Pawn->GetActorLocation(),ECC_Visibility,Q)||Hit.GetActor()==Pawn;
}
bool ACelestDevMonster::Engage(ACelestPlayerController* Player)
{
    const auto* State=Player?Player->GetPlayerState<ACelestPlayerState>():nullptr;APawn* Pawn=Player?Player->GetPawn():nullptr;
    if(!HasAuthority()||!bConfigured||bDead||Behavior==ECelestDevMonsterState::Returning||!State||!State->bCharacterLoaded||State->Health.Current<=0||State->IsStealthed()||!Pawn||Pawn->GetActorLocation().X<CelestDevMap::cityBoundaryX)return false;
    if(Behavior==ECelestDevMonsterState::Idle){EngagementOrigin=GetActorLocation();NextAttack=GetWorld()->GetTimeSeconds()+.5;}
    Enemy=Player;Behavior=ECelestDevMonsterState::Chasing;LastProgress=GetWorld()->GetTimeSeconds();PreviousDistance=1e9;RefreshCreature();ForceNetUpdate();return true;
}
void ACelestDevMonster::ReturnHome()
{
    if(!HasAuthority()||bDead)return;
    ClearThreat();Enemy.Reset();Behavior=ECelestDevMonsterState::Returning;Debuffs.Reset();OnRep_Debuffs();LastProgress=GetWorld()->GetTimeSeconds();PreviousDistance=1e9;RefreshCreature();ForceNetUpdate();
}
float ACelestDevMonster::TakeDamage(float Damage,const FDamageEvent& Event,AController* Source,AActor* Causer)
{
    if(Behavior==ECelestDevMonsterState::Returning)return 0;
    if(const auto* PC=Cast<ACelestPlayerController>(Source))if(PC->GetPawn()&&PC->GetPawn()->GetActorLocation().X<CelestDevMap::cityBoundaryX)return 0;
    const float Applied=Super::TakeDamage(Damage,Event,Source,Causer);
    if(Applied>0&&!bDead&&Behavior==ECelestDevMonsterState::Idle)Engage(Cast<ACelestPlayerController>(Source));
    return Applied;
}
bool ACelestDevMonster::MoveToward(FVector Goal,double Speed)
{
    const FVector Here=GetActorLocation(),Direction=(Goal-Here).GetSafeNormal2D();
    if(Direction.IsNearlyZero()||Speed<=0)return false;
    for(double Angle:{0.,45.,-45.,90.,-90.})
    {
        FVector Next=Here+Direction.RotateAngleAxis(Angle,FVector::UpVector)*FMath::Min(Speed*.1,FVector::Dist2D(Here,Goal));
        if(Next.X<CelestDevMap::cityBoundaryX+50||Next.X>5600||FMath::Abs(Next.Y)>1700)continue;
        if(Behavior==ECelestDevMonsterState::Chasing&&FVector::Dist2D(Next,EngagementOrigin)>CelestDevMap::leashRadiusCentimeters)continue;
        FHitResult Ground;FCollisionQueryParams Q;Q.AddIgnoredActor(this);
        if(!GetWorld()->LineTraceSingleByChannel(Ground,Next+FVector(0,0,100),Next-FVector(0,0,140),ECC_WorldStatic,Q)||Ground.ImpactNormal.Z<.9||FMath::Abs(Ground.ImpactPoint.Z+52-Here.Z)>45)continue;
        Next.Z=Ground.ImpactPoint.Z+52;FHitResult Hit;SetActorLocation(Next,true,&Hit);
        if(FVector::DistSquared2D(Here,GetActorLocation())>1){SetActorRotation(Direction.Rotation());return true;}
    }
    return false;
}
void ACelestDevMonster::StepAi()
{
    if(!HasAuthority()||!bConfigured||bDead||IsBeingKnockedBack())return;
    const double Now=GetWorld()->GetTimeSeconds(),Speed=300*CelestDevMap::movementSpeed*GetMovementMultiplier();
    if(Behavior==ECelestDevMonsterState::Returning)
    {
        Health=FMath::Min(MaxHealth,Health+MaxHealth*CelestDevMap::returnHealFractionPerSecond*.1);
        const double Distance=FVector::Dist2D(GetActorLocation(),EngagementOrigin);
        if(Distance<40){Health=MaxHealth;Behavior=ECelestDevMonsterState::Idle;IgnoreAggroUntil=Now+2;NextWander=Now+2;WanderPoint=GetActorLocation();}
        else {MoveToward(EngagementOrigin,300*CelestDevMap::movementSpeed);if(Distance<PreviousDistance-5){PreviousDistance=Distance;LastProgress=Now;}if(Now-LastProgress>8){SetActorLocation(EngagementOrigin,false);PreviousDistance=0;}}
        RefreshCreature();ForceNetUpdate();return;
    }
    if(Behavior==ECelestDevMonsterState::Idle)
    {
        if(bAggressive&&Now>=IgnoreAggroUntil)
        {
            ACelestPlayerController* Best=nullptr;double Closest=CelestDevMap::aggroRadiusCentimeters;
            for(auto It=GetWorld()->GetPlayerControllerIterator();It;++It)if(auto* PC=Cast<ACelestPlayerController>(It->Get()))if(PC->GetPawn())
            {const double D=FVector::Dist(GetActorLocation(),PC->GetPawn()->GetActorLocation());if(D<Closest&&VisiblePlayer(PC)){Closest=D;Best=PC;}}
            if(Best){Engage(Best);return;}
        }
        if(Now>=NextWander)
        {const double Angle=FMath::FRandRange(0.,2*PI),Radius=FMath::FRandRange(80.,CelestDevMap::wanderRadiusCentimeters);WanderPoint=SpawnPoint+FVector(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,0);WanderPoint.X=FMath::Clamp(WanderPoint.X,2400.,4900.);WanderPoint.Y=FMath::Clamp(WanderPoint.Y,-1400.,1400.);NextWander=Now+FMath::FRandRange(3.,6.);}
        if(FVector::Dist2D(GetActorLocation(),WanderPoint)>30)MoveToward(WanderPoint,Speed*.5);
        return;
    }
    if(auto* Preferred=Cast<ACelestPlayerController>(HighestThreatTarget()))if(Preferred!=Enemy.Get())Engage(Preferred);
    auto* PC=Enemy.Get();auto* S=PC?PC->GetPlayerState<ACelestPlayerState>():nullptr;APawn* Pawn=PC?PC->GetPawn():nullptr;
    if(!S||!S->bCharacterLoaded||S->Health.Current<=0||S->IsStealthed()||!Pawn||Pawn->GetActorLocation().X<CelestDevMap::cityBoundaryX
        ||FVector::Dist2D(Pawn->GetActorLocation(),EngagementOrigin)>CelestDevMap::leashRadiusCentimeters||FVector::Dist2D(GetActorLocation(),EngagementOrigin)>CelestDevMap::leashRadiusCentimeters)
    {ReturnHome();return;}
    FVector Surface;const double Distance=CelestCombatRange::FacingSurface(Pawn,GetActorLocation(),Surface)?FVector::Distance(GetActorLocation(),Surface):FVector::Distance(GetActorLocation(),Pawn->GetActorLocation());
    if(IsStunned()){LastProgress=Now;return;}
    if(Distance>130)
    {MoveToward(Pawn->GetActorLocation(),Speed);if(Distance<PreviousDistance-5){PreviousDistance=Distance;LastProgress=Now;}if(Now-LastProgress>3)ReturnHome();}
    else
    {
        LastProgress=Now;PreviousDistance=Distance;
        if(Now>=NextAttack&&VisiblePlayer(PC))
        {AttackPlayer(S,{CelestDevMap::physicalAttack,0});NextAttack=Now+1./FMath::Max(.05,CelestDevMap::attackSpeed*GetAttackSpeedMultiplier());}
    }
}
void ACelestDevMonster::RespawnCreature()
{Super::RespawnCreature();ClearThreat();if(!bDead){Behavior=ECelestDevMonsterState::Idle;Enemy.Reset();SpawnPoint=GetActorLocation();WanderPoint=SpawnPoint;IgnoreAggroUntil=GetWorld()->GetTimeSeconds()+2;RefreshCreature();}}
void ACelestDevMonster::RefreshCreature()
{
    Super::RefreshCreature();if(!CreatureLabel)return;
    CreatureLabel->SetText(FText::FromString(FString::Printf(TEXT("%s Testwolf · Level %d\n%.0f / %.0f HP%s"),bAggressive?TEXT("Aggressiver"):TEXT("Neutraler"),Level,Health,MaxHealth,Behavior==ECelestDevMonsterState::Returning?TEXT(" · kehrt zurueck"):bDead?TEXT(" · tot"):TEXT(""))));
    CreatureLabel->SetTextRenderColor(bAggressive?FColor(245,75,75):FColor(235,225,180));
}
