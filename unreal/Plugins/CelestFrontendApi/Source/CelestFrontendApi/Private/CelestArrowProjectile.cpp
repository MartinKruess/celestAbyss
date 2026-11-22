#include "CelestArrowProjectile.h"
#include "CelestProjectileCollision.h"
#include "TimerManager.h"
#include "CelestCreature.h"
#include "CelestCombatHit.h"
#include "CelestPlayerState.h"
#include "CelestCharacter.h"
#include "GameFramework/Controller.h"
#include "CelestFireArrowVisual.h"
#include "CelestArrowSkillVisual.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInterface.h"

ACelestArrowProjectile::ACelestArrowProjectile()
{
    bReplicates=true;SetReplicateMovement(true);SetNetUpdateFrequency(60);
    PrimaryActorTick.bCanEverTick=true;InitialLifeSpan=3;
    Tip=CreateDefaultSubobject<USphereComponent>(TEXT("ArrowTip"));SetRootComponent(Tip);
    constexpr float TipRadius = .6f;
    constexpr float ContactPadding = 1.f;
    Tip->InitSphereRadius(TipRadius + ContactPadding);Tip->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    CelestProjectileCollision::Configure(Tip);
    Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ArrowMesh"));Mesh->SetupAttachment(Tip);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Asset(TEXT("/Game/Combat/Projectiles/Arrow/Atlas/SM_Arrow_Atlas.SM_Arrow_Atlas"));
    if(Asset.Succeeded())Mesh->SetStaticMesh(Asset.Object);
    Mesh->SetRelativeLocation(FVector(-CelestArrow::Length,0,0));Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCastShadow(false);Mesh->SetAffectDistanceFieldLighting(false);
    Mesh->SetVisibility(false);
}
void ACelestArrowProjectile::BeginPlay()
{
    Super::BeginPlay();if(GetInstigator())Tip->IgnoreActorWhenMoving(GetInstigator(),true);
    OnRep_Stuck();OnRep_Release();
}
void ACelestArrowProjectile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps)const
{Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(ACelestArrowProjectile,bSoulArrow);DOREPLIFETIME(ACelestArrowProjectile,bVanishOnHit);DOREPLIFETIME(ACelestArrowProjectile,bStuck);DOREPLIFETIME(ACelestArrowProjectile,bFireArrow);DOREPLIFETIME(ACelestArrowProjectile,SkillVisualStyle);DOREPLIFETIME(ACelestArrowProjectile,ReleaseOrigin);DOREPLIFETIME(ACelestArrowProjectile,ReleaseNormal);}
FVector ACelestArrowProjectile::ChooseAim(AActor* Target,FVector From,int32 Sequence)
{
    if(!IsValid(Target))return From;
    const auto* Primitive=Cast<UPrimitiveComponent>(Target->GetRootComponent());
    const FVector Center=Primitive?Primitive->Bounds.Origin:Target->GetActorLocation();
    const FVector Extent=Primitive?Primitive->Bounds.BoxExtent:FVector(30);
    const FVector Forward=(Center-From).GetSafeNormal();
    FVector Side=FVector::CrossProduct(Forward,FVector::UpVector).GetSafeNormal();if(Side.IsNearlyZero())Side=FVector::RightVector;
    const FVector Up=FVector::CrossProduct(Side,Forward).GetSafeNormal();
    const double Radius=FMath::Clamp(Extent.GetMin()*.42,1.,25.);
    const double Angle=double(Sequence)*2.399963229728653;
    const double R=Radius*(.35+.65*FMath::Frac(double(Sequence)*.61803398875));
    return Center+Side*(FMath::Cos(Angle)*R)+Up*(FMath::Sin(Angle)*R);
}
void ACelestArrowProjectile::Launch(AActor* Target,double Damage,int32 Sequence,bool bFire,uint8 Style)
{
    if(!HasAuthority()||!IsValid(Target)||Target->GetWorld()!=GetWorld()||!FMath::IsFinite(Damage)||Damage<0||Damage>1e12)return;
    CombatSource.Capture(GetInstigator());
    TargetActor=Target;DamageSnapshot=Damage;
    if(const auto* Controller=GetInstigatorController())if(const auto* State=Controller->GetPlayerState<ACelestPlayerState>())AttackerLevelSnapshot=State->Progress.Level;
    ReleaseOrigin=GetActorLocation();ReleaseNormal=(ChooseAim(Target,ReleaseOrigin,Sequence)-ReleaseOrigin).GetSafeNormal();
    bFireArrow=bFire;OnRep_Fire();
    SkillVisualStyle=bFire?0:FMath::Min<uint8>(Style,CelestArrowStyle::Ancestor);OnRep_SkillStyle();
    if(GetInstigator())Tip->IgnoreActorWhenMoving(GetInstigator(),true);
    const FVector Aim=ChooseAim(Target,GetActorLocation(),Sequence);
    LocalAim=Target->GetActorTransform().InverseTransformPosition(Aim);
    Direction=(Aim-GetActorLocation()).GetSafeNormal();SetActorRotation(Direction.Rotation());
    UpdateMeshReveal();
    bLaunched=true;SetLifeSpan(CelestArrow::Range*1.5/CelestArrow::Speed+.5);ForceNetUpdate();
}
void ACelestArrowProjectile::Tick(float Seconds)
{Super::Tick(Seconds);if(HasAuthority()&&bLaunched&&!bStuck)Advance(Seconds);UpdateMeshReveal();}
void ACelestArrowProjectile::Advance(double Seconds)
{
    if(!HasAuthority()||bStuck||!bLaunched||!FMath::IsFinite(Seconds)||Seconds<=0)return;
    while(Seconds>1e-8&&!bStuck&&!IsActorBeingDestroyed())
    {
        const double Dt=FMath::Min(Seconds,1./120.);Seconds-=Dt;
        if(TargetActor.IsValid())
        {
            const FVector Aim=TargetActor->GetActorTransform().TransformPosition(LocalAim);
            const FVector NextDirection=(Aim-GetActorLocation()).GetSafeNormal();if(!NextDirection.IsNearlyZero())Direction=NextDirection;
        }
        const double Distance=FMath::Min(Dt*FlightSpeed,CelestArrow::Range*1.5-Travelled);
        if(Distance<=0){Destroy();return;}
        FHitResult Hit;const FVector Before=GetActorLocation();
        Tip->MoveComponent(Direction*Distance,Direction.Rotation().Quaternion(),true,&Hit);
        Travelled+=FVector::Distance(Before,GetActorLocation());
        if(Hit.bBlockingHit){Impact(Hit);return;}
        if(Travelled>=CelestArrow::Range*1.5-1e-6){Destroy();return;}
    }
    UpdateMeshReveal();
}
void ACelestArrowProjectile::Impact(const FHitResult& Hit)
{
    if(!HasAuthority()||bStuck)return;
    bStuck=true;
    const FVector Normal=Hit.ImpactNormal.IsNearlyZero()?-Direction:Hit.ImpactNormal.GetSafeNormal();
    SetActorLocation(Hit.ImpactPoint-Normal*CelestArrow::Penetration,false);
    SetActorRotation(Direction.Rotation());
    if(auto* Component=Hit.GetComponent())AttachToComponent(Component,FAttachmentTransformRules::KeepWorldTransform,Hit.BoneName);
    OnRep_Stuck();
    if(bFireArrow)MulticastFireImpact(Hit.ImpactPoint,Normal);
    if(SkillVisualStyle && SkillVisualStyle != CelestArrowStyle::Ancestor)MulticastSkillImpact(Hit.ImpactPoint,Normal,Hit.GetComponent(),Hit.BoneName,SkillVisualStyle);
    TargetActor.Reset();SetLifeSpan(FMath::Max(CelestArrow::Retention,ExplosionDelay+.1));ForceNetUpdate();
    double Applied=0;
    if(auto* Creature=Cast<ACelestCreature>(Hit.GetActor());Creature&&!bGroundAnchor)
    {
        auto Event=CelestCombat::HitEvent({DamageSnapshot,0},AttackerLevelSnapshot);Event.HitEffects=HitEffects;Event.bGuaranteedCritical=Effects.bGuaranteedCritical||HitEffects.bGuaranteedCritical;Event.SkillNumber=SourceSkillNumber;Event.Debuffs=DebuffEffects;
        if(!bTriggeredArrow){Event.PassiveSource=PassiveSource;Event.PassiveActionId=PassiveActionId;}
        CombatSource.Apply(Event);
        if(SourceSkillNumber==185)
        {
            // Resolve accuracy/block once without applying damage or damage-triggered effects.
            Event=CelestCombat::HitEvent({1.,0},AttackerLevelSnapshot);Event.SkillNumber=185;Event.HitEffects=HitEffects;CombatSource.Apply(Event);
            CelestCombat::FHitOutcome Outcome;
            const double Probe=Creature->ResolveIncomingDamage(1.,Event,CombatSource.ActiveController(),&Outcome);
            if(!Creature->bDead&&!Creature->bDamageImmune&&!Outcome.bMissed&&(Probe>0||Outcome.bBlocked))
                if(CombatSource.IsParticipationActive())if(auto* C=Cast<ACelestCharacter>(GetInstigator()))C->ConfirmSoulHit(Creature,SoulSession,true,Hit.ImpactPoint);
        }
        else Applied=Creature->TakeDamage(float(DamageSnapshot),Event,CombatSource.ActiveController(),this);
        bBoundTargetHit=Applied>0;
        if(Applied>0&&ExplosionDamage>0&&ExplosionDelay>0)
        {
            const TWeakObjectPtr<ACelestCreature> Victim=Creature;
            const double ExtraDamage=ExplosionDamage;
            FTimerHandle ExplosionTimer;
            GetWorldTimerManager().SetTimer(ExplosionTimer,FTimerDelegate::CreateWeakLambda(this,[this,Victim,ExtraDamage]()
            {
                if(!Victim.IsValid()||Victim->bDead)return;
                auto Explosion=CelestCombat::HitEvent({ExtraDamage,0},AttackerLevelSnapshot);
                Explosion.SkillNumber=47;
                CombatSource.Apply(Explosion);Explosion.HitEffects.bGuaranteedHit=true; // The triggering arrow already landed.
                const double AppliedExplosion=Victim->TakeDamage(float(ExtraDamage),Explosion,CombatSource.ActiveController(),this);
                UE_LOG(LogTemp,Display,TEXT("[CelestExplosiveArrow] delayed damage=%.3f"),AppliedExplosion);
            }),ExplosionDelay,false);
        }
        if(Applied>0&&CombatSource.IsParticipationActive())if(auto* C=Cast<ACelestCharacter>(GetInstigator()))C->OnSuccessfulArrow(Creature,Effects,SourceSkillNumber,bBasicAttack,bTriggeredArrow);
    }
    if(bVanishOnHit){if(Applied>0&&ExplosionDamage>0&&ExplosionDelay>0){SetActorHiddenInGame(true);SetLifeSpan(ExplosionDelay+.1);}else Destroy();}
    UE_LOG(LogTemp,Display,TEXT("[CelestArrow] impact actor=%s surface=%s tip=%s penetration=5cm retention=20s damage=%.3f"),*GetNameSafe(Hit.GetActor()),*Hit.ImpactPoint.ToString(),*GetActorLocation().ToString(),Applied);
}
void ACelestArrowProjectile::OnRep_SoulArrow()
{
    if(!bSoulArrow||GetNetMode()==NM_DedicatedServer)return;
    if(auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Combat/VFX/Souls/MI_SoulArrow_Turquoise.MI_SoulArrow_Turquoise")))
        for(int32 I=0;I<Mesh->GetNumMaterials();++I)Mesh->SetMaterial(I,M);
}
void ACelestArrowProjectile::OnRep_Stuck()
{if(bStuck){Tip->SetCollisionEnabled(ECollisionEnabled::NoCollision);SetActorTickEnabled(false);if(bVanishOnHit)Mesh->SetVisibility(false);if(IsValid(FireVisual)){FireVisual->StopFlight();FireVisual=nullptr;}if(IsValid(SkillVisual)){SkillVisual->StopFlight();SkillVisual=nullptr;}}UpdateMeshReveal();}
void ACelestArrowProjectile::OnRep_Fire()
{
    if(GetNetMode()==NM_DedicatedServer||ReleaseNormal.IsNearlyZero()||!bFireArrow||bStuck||IsValid(FireVisual))return;
    FireVisual=GetWorld()->SpawnActor<ACelestFireArrowVisual>(GetActorLocation(),GetActorRotation());
    if(FireVisual)FireVisual->FollowProjectile(this);
}
void ACelestArrowProjectile::MulticastFireImpact_Implementation(FVector Position,FVector Normal)
{
    if(GetNetMode()==NM_DedicatedServer)return;
    if(IsValid(FireVisual)){FireVisual->StopFlight();FireVisual=nullptr;}
    if(auto* Burst=GetWorld()->SpawnActor<ACelestFireArrowVisual>(Position,Normal.Rotation()))Burst->BurstAtSurface(Position,Normal);
}
void ACelestArrowProjectile::OnRep_SkillStyle()
{
    if(GetNetMode()==NM_DedicatedServer||ReleaseNormal.IsNearlyZero()||SkillVisualStyle<1||SkillVisualStyle>CelestArrowStyle::Ancestor||bStuck||bSkillImpactReceived||IsValid(SkillVisual))return;
    SkillVisual=GetWorld()->SpawnActor<ACelestArrowSkillVisual>(GetActorLocation(),GetActorRotation());
    if(SkillVisual)SkillVisual->FollowProjectile(this,SkillVisualStyle);
}
void ACelestArrowProjectile::MulticastSkillImpact_Implementation(FVector Position,FVector Normal,UPrimitiveComponent* Surface,FName Bone,uint8 Style)
{
    bSkillImpactReceived=true;
    if(GetNetMode()==NM_DedicatedServer||Style<1||Style>3)return;
    if(IsValid(SkillVisual)){SkillVisual->StopFlight();SkillVisual=nullptr;}
    if(auto* Burst=GetWorld()->SpawnActor<ACelestArrowSkillVisual>(Position,Normal.Rotation()))Burst->BurstAtSurface(Position,Normal,Surface,Style,Bone);
}
bool ACelestArrowProjectile::GetReleasePlane(FVector& Origin,FVector& Normal)const
{Origin=ReleaseOrigin;Normal=ReleaseNormal;return !Normal.IsNearlyZero();}
void ACelestArrowProjectile::OnRep_Release(){UpdateMeshReveal();OnRep_Fire();OnRep_SkillStyle();}
void ACelestArrowProjectile::UpdateMeshReveal()
{
    if(bVanishOnHit&&bStuck){Mesh->SetVisibility(false);return;}
    if(ReleaseNormal.IsNearlyZero()&&!bStuck){Mesh->SetVisibility(false);return;}
    const double Alignment=FVector::DotProduct(GetActorForwardVector(),ReleaseNormal);
    const double Distance=FMath::Max(0.,FVector::DotProduct(GetActorLocation()-ReleaseOrigin,ReleaseNormal));
    const double Length=bStuck?CelestArrow::Length:FMath::Clamp(Distance/FMath::Max(.01,Alignment),0.,CelestArrow::Length);
    Mesh->SetRelativeScale3D(FVector(FMath::Max(.0001,Length/CelestArrow::Length),1,1));
    Mesh->SetRelativeLocation(FVector(-Length,0,0));Mesh->SetVisibility(Length>.1);
}

void ACelestArrowProjectile::LaunchAnchor(FVector Point)
{
 if(!HasAuthority()||Point.ContainsNaN())return;
 bGroundAnchor=true;FlightSpeed=4000;ReleaseOrigin=GetActorLocation();ReleaseNormal=Direction=(Point-ReleaseOrigin).GetSafeNormal();
 TargetActor.Reset();bLaunched=true;SetActorRotation(Direction.Rotation());SetLifeSpan(3);UpdateMeshReveal();ForceNetUpdate();
 if(GetInstigator())Tip->IgnoreActorWhenMoving(GetInstigator(),true);
}
void ACelestArrowProjectile::AimAtLowestVisible(AActor* Target)
{
 if(!HasAuthority()||!IsValid(Target))return;
 FVector Best=ChooseAim(Target,ReleaseOrigin,0);bool Found=false;
 FCollisionQueryParams Q;Q.AddIgnoredActor(this);if(GetInstigator())Q.AddIgnoredActor(GetInstigator());
 for(int32 I=0;I<32;++I){const FVector P=ChooseAim(Target,ReleaseOrigin,I);FHitResult H;
  if((!Found||P.Z<Best.Z)&&(!GetWorld()->LineTraceSingleByChannel(H,ReleaseOrigin,P,ECC_Visibility,Q)||H.GetActor()==Target)){Best=P;Found=true;}}
 LocalAim=Target->GetActorTransform().InverseTransformPosition(Best);ReleaseNormal=Direction=(Best-ReleaseOrigin).GetSafeNormal();FlightSpeed=4000;SetActorRotation(Direction.Rotation());ForceNetUpdate();
}
