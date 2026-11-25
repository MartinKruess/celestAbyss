#include "CelestDevSlime.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCompanionActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "CelestDevMap.h"
#include "CelestDevMapConfig.inl"
#include "CelestSlimeMotion.inl"
#include "CelestCombatRange.h"

ACelestDevSlime::ACelestDevSlime()
{
    if(auto* Collision=Cast<UStaticMeshComponent>(GetRootComponent()))Collision->SetVisibility(false,false);
    SlimeBody=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SlimeBody"));
    SlimeBody->SetupAttachment(GetRootComponent());
    SlimeBody->SetRelativeLocation(FVector(0,0,-50));
    SlimeBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SlimeBody->SetCanEverAffectNavigation(false);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Body(TEXT("/Game/Creatures/Slimes/Prototype/SM_Slime_Body.SM_Slime_Body"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Jelly(TEXT("/Game/Creatures/Slimes/Prototype/MI_Slime_Blue.MI_Slime_Blue"));
    if(Body.Succeeded())SlimeBody->SetStaticMesh(Body.Object);
    if(Jelly.Succeeded())SlimeBody->SetMaterial(0,Jelly.Object);
}
void ACelestDevSlime::Configure(bool Aggressive,int32 Number)
{
    Super::Configure(Aggressive,Number);
    if(!HasAuthority())return;
    PhysicalDefense=CelestDevMap::slime_physicalDefense;
    MagicalDefense=CelestDevMap::slime_magicalDefense;
    InitializeCreature(CelestDevMap::SlimeLevel,CelestDevMap::slime_maxHealth,0,CelestDevMap::slimeExperience);
}
double ACelestDevSlime::BasePhysicalAttack() const { return CelestDevMap::slime_physicalAttack; }
double ACelestDevSlime::BaseAttackSpeed() const { return CelestDevMap::slime_attackSpeed; }
void ACelestDevSlime::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACelestDevSlime,AttackStartedAt);
    DOREPLIFETIME(ACelestDevSlime,AttackDuration);
    DOREPLIFETIME(ACelestDevSlime,DeathStartedAt);
}
void ACelestDevSlime::PerformAttack(ACelestPlayerState* Player,ACelestCompanionActor* Pet)
{
    if(!HasAuthority()||!IsAlive()||IsStunned()||GetAttackSpeedMultiplier()<=0)return;
    AActor* Target=Pet?static_cast<AActor*>(Pet):Player?Player->GetPawn():nullptr;
    if(!IsValid(Target))return;
    SetActorRotation(FRotator(0,(Target->GetActorLocation()-GetActorLocation()).Rotation().Yaw,0));
    PendingPlayer=Player;PendingPet=Pet;bContactResolved=false;
    AttackStartedAt=GetWorld()->GetTimeSeconds();
    AttackDuration=1./FMath::Max(.05,BaseAttackSpeed()*GetAttackSpeedMultiplier());
    ForceNetUpdate();
}
void ACelestDevSlime::CancelAttack()
{
    PendingPlayer.Reset();PendingPet.Reset();bContactResolved=true;AttackStartedAt=-1;ForceNetUpdate();
}
bool ACelestDevSlime::UpdatePendingAttack()
{
    if(AttackStartedAt<0)return false;
    auto* Player=PendingPlayer.Get();auto* Pet=PendingPet.Get();
    AActor* Target=Pet?static_cast<AActor*>(Pet):Player?Player->GetPawn():nullptr;
    if(!IsValid(Target)||!IsAlive()||IsStunned()||IsBeingKnockedBack()||Behavior!=ECelestDevMonsterState::Chasing||
        (Player&&(!Enemy.IsValid()||Enemy->GetPlayerState<ACelestPlayerState>()!=Player))||(Pet&&Pet!=EnemyCompanion.Get())||
        GetAttackSpeedMultiplier()<=0||(Player&&(!Player->bCharacterLoaded||Player->Health.Current<=0||Player->IsStealthed()))||
        (Pet&&!Pet->IsAlive())||CelestDevMap::IsInTown(Target)||
        FVector::Dist2D(GetActorLocation(),Target->GetActorLocation())>250.||
        FVector::Dist2D(GetActorLocation(),EngagementOrigin)>CelestDevMap::leashRadiusCentimeters)
    {CancelAttack();return false;}
    const double Elapsed=GetWorld()->GetTimeSeconds()-AttackStartedAt;
    if(Elapsed>=AttackDuration){CancelAttack();return false;}
    if(!bContactResolved&&Elapsed>=AttackDuration*(.74/1.8))
    {
        // The dedicated resolves contact once, with fresh target/range/visibility checks.
        bContactResolved=true;
        FHitResult Hit;FCollisionQueryParams Query;Query.AddIgnoredActor(this);Query.AddIgnoredActor(Target);
        FVector Surface;
        const double Distance=Player&&CelestCombatRange::FacingSurface(Target,GetActorLocation(),Surface)?
            FVector::Dist(GetActorLocation(),Surface):FVector::Dist(GetActorLocation(),Target->GetActorLocation());
        if(Distance<=130.&&!GetWorld()->LineTraceSingleByChannel(Hit,GetActorLocation(),Target->GetActorLocation(),ECC_Visibility,Query))
            Super::PerformAttack(Player,Pet);
    }
    return true;
}
void ACelestDevSlime::Defeated(AController* Source,AActor* Causer)
{
    CancelAttack();DeathStartedAt=GetWorld()->GetTimeSeconds();
    Super::Defeated(Source,Causer);
}
void ACelestDevSlime::RespawnCreature()
{
    if(HasAuthority()){CancelAttack();DeathStartedAt=-1;}
    Super::RespawnCreature();
}
void ACelestDevSlime::RefreshCreature()
{
    Super::RefreshCreature();
    if(CreatureLabel)CreatureLabel->SetText(FText::FromString(FString::Printf(TEXT("%sSlime · Level %d\n%.0f / %.0f HP%s"),
        bSelected?TEXT("> "):TEXT(""),Level,Health,MaxHealth,bDead?TEXT(" · tot"):TEXT(""))));
}
void ACelestDevSlime::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if(GetNetMode()==NM_DedicatedServer||!SlimeBody)return;
    if(!SlimeMaterial)SlimeMaterial=SlimeBody->CreateDynamicMaterialInstance(0);
    const double Now=CelestDebuffs::Now(this);
    if(!LastVisualPosition.IsNearlyZero()&&FVector::DistSquared2D(LastVisualPosition,GetActorLocation())>FMath::Square(Seconds*15.))
        LastMovedAt=Now;
    if(HopStartedAt<0&&Now-LastMovedAt<.2)HopStartedAt=Now;
    if(HopStartedAt>=0&&Now-HopStartedAt>=.8)
    {
        if(Now-LastMovedAt<.2)HopStartedAt+=FMath::FloorToDouble((Now-HopStartedAt)/.8)*.8;
        else HopStartedAt=-1;
    }
    FVector Offset(0,0,.25),Scale(1);double Dent=0;
    if(bDead)
    {
        const double Q=FMath::Clamp((Now-DeathStartedAt)/1.5,0.,1.);const double Smooth=Q*Q*(3.-2.*Q);
        Scale=FVector(1.+.68*Smooth,1.+.60*Smooth,1.-.945*Smooth);
    }
    else if(AttackStartedAt>=0&&AttackDuration>0&&Now>=AttackStartedAt&&Now-AttackStartedAt<AttackDuration)
        CelestSlimeMotion::Evaluate((Now-AttackStartedAt)/AttackDuration,Offset,Scale,Dent);
    else if(HopStartedAt>=0)
    {
        const double Q=FMath::Clamp((Now-HopStartedAt)/.8,0.,1.);Offset.Z+=24.*FMath::Sin(PI*Q);
        const double Z=1.+.1*FMath::Sin(PI*Q);Scale=FVector(1./FMath::Sqrt(Z),1./FMath::Sqrt(Z),Z);
    }
    SlimeBody->SetRelativeLocation(Offset+FVector(0,0,-50));SlimeBody->SetRelativeScale3D(Scale);
    if(SlimeMaterial)SlimeMaterial->SetScalarParameterValue(TEXT("ImpactDent"),Dent);
    LastVisualPosition=GetActorLocation();
}
