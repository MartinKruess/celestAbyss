#include "CelestCompanionActor.h"
#include "CelestDevMap.h"
#include "CelestDevMonster.h"
#include "CelestTargeting.h"
#include "CelestCharacter.h"
#include "CelestCompanionState.h"
#include "CelestCompanionCare.h"
#include "CelestCompanionCareVisual.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "CelestCompanionNavigation.h"
#include "CelestCompanionLocomotion.h"
#include "CelestCombatRange.h"
#include "CelestCreature.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestGameMode.h"
#include "DrawDebugHelpers.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "CelestSlimePoisonVisual.h"
#include "CelestSlimePoisonLayout.h"
#include "Components/CapsuleComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "CelestSlimeMotion.inl"
#include "CelestSummonProfile.h"

namespace
{
#include "CelestCompanionSupportRanks.inl"
    constexpr double CompanionAttackRange=160.;
}

ACelestCompanionActor::ACelestCompanionActor()
{
    // Resolve first-use recall resources with the class, before a short recall is in flight.
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> RecallPixels(TEXT("/Game/Creatures/Summoning/M_RecallFragment.M_RecallFragment"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> RecallMembraneAsset(TEXT("/Game/Combat/VFX/SummonPortal/M_SummonPortal_Membrane.M_SummonPortal_Membrane"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> RecallVolumeAsset(TEXT("/Game/Combat/VFX/SummonPortal/M_RecallPortal_HorizontalVolume.M_RecallPortal_HorizontalVolume"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> RecallBeamAsset(TEXT("/Game/Combat/VFX/SummonPortal/M_RecallPortal_Beam.M_RecallPortal_Beam"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> RecallPlaneAsset(TEXT("/Engine/BasicShapes/Plane.Plane"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> RecallCylinderAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    bReplicates=true;
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bAllowTickOnDedicatedServer=false;
    SetReplicateMovement(true);
    auto* Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CompanionMesh"));
    SetRootComponent(Mesh);
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Shape.Succeeded()) Mesh->SetStaticMesh(Shape.Object);
    Mesh->SetVisibility(false,false); // The child body is visible even before the first client RepNotify.
    VisualRoot=CreateDefaultSubobject<USceneComponent>(TEXT("PetVisualRoot"));
    VisualRoot->SetupAttachment(Mesh);
    VisualRoot->SetMobility(EComponentMobility::Movable);
    WolfBody=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WolfBody"));
    WolfBody->SetupAttachment(VisualRoot);
    WolfBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    WolfBody->SetCanEverAffectNavigation(false);
    if(Shape.Succeeded())WolfBody->SetStaticMesh(Shape.Object);
    Mesh->SetRelativeScale3D(FVector(.65,.4,.4));
    SlimeBody=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SlimeBody"));
    SlimeBody->SetupAttachment(VisualRoot);
    SlimeBody->SetRelativeLocation(FVector(0,0,-40));
    SlimeBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SlimeBody->SetCanEverAffectNavigation(false);
    SlimeBody->SetVisibility(false);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SlimeMesh(TEXT("/Game/Creatures/Slimes/Prototype/SM_Slime_Body.SM_Slime_Body"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> SlimeJelly(TEXT("/Game/Creatures/Slimes/Pets/MI_Pet_Blue.MI_Pet_Blue"));
    if(SlimeMesh.Succeeded())SlimeBody->SetStaticMesh(SlimeMesh.Object);
    if(SlimeJelly.Succeeded()){BlueSlimeTemplate=SlimeJelly.Object;SlimeBody->SetMaterial(0,BlueSlimeTemplate);}
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> PoisonJelly(TEXT("/Game/Creatures/Slimes/Pets/MI_Pet_Poison.MI_Pet_Poison"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Pigment(TEXT("/Game/Creatures/Slimes/Poison/M_Poison_Pigments.M_Poison_Pigments"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Air(TEXT("/Game/Creatures/Slimes/Poison/M_Poison_Air.M_Poison_Air"));
    if(PoisonJelly.Succeeded())PoisonSlimeTemplate=PoisonJelly.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Metal(TEXT("/Game/Creatures/Slimes/Pets/MI_Pet_Metal.MI_Pet_Metal"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Water(TEXT("/Game/Creatures/Slimes/Pets/MI_Pet_Water.MI_Pet_Water"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> WaterAir(TEXT("/Game/Creatures/Slimes/Pets/M_Pet_WaterAir.M_Pet_WaterAir"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Scutes(TEXT("/Game/Creatures/Slimes/Pets/SM_Pet_Metal_HeadScutes.SM_Pet_Metal_HeadScutes"));
    if(Metal.Succeeded())MetalSlimeTemplate=Metal.Object;
    if(Water.Succeeded())WaterSlimeTemplate=Water.Object;
    if(Air.Succeeded())PoisonAirTemplate=Air.Object;
    if(WaterAir.Succeeded())WaterAirTemplate=WaterAir.Object;
    SlimeHeadScutes=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SlimeHeadScutes"));
    SlimeHeadScutes->SetupAttachment(SlimeBody);
    SlimeHeadScutes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SlimeHeadScutes->SetCanEverAffectNavigation(false);
    SlimeHeadScutes->SetCastShadow(false);
    SlimeHeadScutes->SetVisibility(false);
    if(Scutes.Succeeded())SlimeHeadScutes->SetStaticMesh(Scutes.Object);
    SlimePigments=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("SlimePigments"));
    SlimeAir=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("SlimeAir"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    for(auto* Inclusions:{SlimePigments.Get(),SlimeAir.Get()})
    {
        Inclusions->SetupAttachment(SlimeBody);
        Inclusions->SetMobility(EComponentMobility::Movable);
        Inclusions->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Inclusions->SetCanEverAffectNavigation(false);
        Inclusions->SetCastShadow(false);Inclusions->SetVisibility(false);
        Inclusions->SetBoundsScale(1.3f);
        if(Sphere.Succeeded())Inclusions->SetStaticMesh(Sphere.Object);
    }
    if(Pigment.Succeeded())SlimePigments->SetMaterial(0,Pigment.Object);
    if(Air.Succeeded())SlimeAir->SetMaterial(0,Air.Object);
    SlimeBody->SetBoundsScale(1.2f);
    Label=CreateDefaultSubobject<UTextRenderComponent>(TEXT("CompanionName"));
    Label->SetupAttachment(VisualRoot);
    Label->SetAbsolute(false,false,true);
    Label->SetRelativeLocation(FVector(0,0,90));
    Label->SetHorizontalAlignment(EHTA_Center);
    Label->SetWorldSize(22.);
    Label->SetTextRenderColor(FColor(120,220,240));
}

void ACelestCompanionActor::Configure(const FCelestCompanionRecord& Record, ACelestCharacter* Pawn,int32 Index)
{
    OwnerPawn=Pawn;
    PetId=Record.Id;
    HudFormationSlot=Record.FormationSlot;
    Variant=Record.Variant;
    bSlimePresentation=Variant==TEXT("world-blue-slime");
    Side=Index==0 ? 1 : -1;
    UpdateLevel(Record.Level);
    LastCloseToOwner=GetWorld()->GetTimeSeconds();
    LastCareAt=LastCloseToOwner;bCareClockStarted=true;
    GetWorldTimerManager().SetTimer(StepTimer,this,&ACelestCompanionActor::Step,.1f,true,1.f);
}

void ACelestCompanionActor::UpdateLevel(int32 NewLevel)
{
    UpdateCareClock(); // Time before reaching level 10 never becomes eligible retroactively.
    if (HasAuthority())
    {
        const double Delta=20.*(CelestCompanions::SizeAtLevel(NewLevel)-CelestCompanions::SizeAtLevel(Level));
        if (Delta!=0.) AddActorWorldOffset(FVector(0,0,Delta));
    }
    if(HasAuthority()&&bLevelInitialized&&NewLevel>Level)HappyUntil=GetWorld()->GetTimeSeconds()+2.4;
    bLevelInitialized=true;
    Level=NewLevel;
    RefreshSize();
    if (const auto* Data=CelestCompanions::Definition(Variant))
    {
        DisplayName=Data->Name;
        const auto* Pawn=OwnerPawn.Get();
        const auto* State=Pawn ? Pawn->GetPlayerState<ACelestPlayerState>() : nullptr;
        const auto* Record=State ? State->Progress.Companions.FindByPredicate([this](const auto& Entry){return Entry.Id==PetId;}) : nullptr;
        SlimeEvolution=Record?uint8(Record->Evolution):0;
        // Poison 32..51 represents the visible stages 5..24; 3 is the final form.
        // Reuse the display byte, without replicating the care record to viewers.
        if(Record&&SlimeEvolution==0&&Record->LockedDiet==3)SlimeEvolution=CelestSlimePoison::Appearance(Record->TrustFeedings);
        if(Record&&SlimeEvolution==0&&Record->LockedDiet==2)SlimeEvolution=5;
        if(Record&&SlimeEvolution==0&&Record->LockedDiet==1)SlimeEvolution=6;
        if(bSlimePresentation)RefreshSlimeEvolution();
        const FString Name=Record ? CelestCompanions::DisplayName(*Record) : FString(Data->Type);
        DisplayName=Name;
        RefreshCombatHealth(Record ? Record->Trust : 0);
    }
    RefreshName();
    ForceNetUpdate();
}

void ACelestCompanionActor::RefreshSize()
{
    SetActorScale3D((bSlimePresentation?FVector(.5):FVector(.65,.4,.4))*CelestCompanions::SizeAtLevel(Level));
    if(auto* Mesh=Cast<UStaticMeshComponent>(GetRootComponent()))Mesh->SetVisibility(false,false);
    WolfBody->SetVisibility(!bSlimePresentation,false);
    SlimeBody->SetVisibility(bSlimePresentation,false);
    RefreshSlimeEvolution();
    if(GetWorld()&&GetNetMode()!=NM_DedicatedServer)UpdatePortalSummon();
}

void ACelestCompanionActor::RefreshName()
{
    Label->SetText(FText::FromString(DisplayName));
}

void ACelestCompanionActor::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if(GetNetMode()!=NM_DedicatedServer)UpdateVisualMotion(Seconds);
    if(bSlimePresentation&&GetNetMode()!=NM_DedicatedServer){UpdateSlimeVisual(Seconds);if(IsRecalling())UpdatePortalRecall();else UpdatePortalSummon();}
    else if(GetNetMode()!=NM_DedicatedServer)
    {
        const double Now=CelestDebuffs::Now(this);
        const auto Pose=CelestCompanions::FeedingPose(FeedingStartedAt<0?-1.:Now-FeedingStartedAt);
        const bool Feeding=FeedingStartedAt>=0&&Now>=FeedingStartedAt&&Now-FeedingStartedAt<CelestCompanions::FeedingReactionSeconds;
        WolfBody->SetRelativeLocation(FVector(0,0,Feeding?Pose.Height:HungerHopOffset(Now)));
        WolfBody->SetRelativeScale3D(Pose.Scale);
    }
    if (auto* Viewer=GetWorld()->GetFirstPlayerController())
    {
        FVector Camera;
        FRotator Rotation;
        Viewer->GetPlayerViewPoint(Camera,Rotation);
        Label->SetWorldRotation((Camera-Label->GetComponentLocation()).Rotation());
        const auto* Player=Cast<ACelestPlayerController>(Viewer);
        if (Player && Player->IsLocalController() && Player==GetOwner() && HudFormationSlot>=0 &&
            Player->GetCompanionFocus()==HudFormationSlot)
        {
            const double Size=CelestCompanions::SizeAtLevel(Level);
            const FVector Center=(bVisualMotionInitialized?DisplayLocation:GetActorLocation())-FVector(0,0,20.*Size-2.);
            DrawDebugCircle(GetWorld(),Center,45.*Size,40,FColor(216,183,125),false,-1,0,2,
                FVector::ForwardVector,FVector::RightVector,false);
        }
    }
}

void ACelestCompanionActor::UpdateVisualMotion(float Seconds)
{
    if(GetNetMode()==NM_DedicatedServer)return;
    const FVector Target=GetActorLocation();
    const FQuat Rotation=GetActorQuat();
    // Summoning, real catch-up teleports and long pauses must never draw a flight through the world.
    const bool Snap=!bVisualMotionInitialized||Seconds>.35f||FVector::DistSquared(Target,VisualTargetLocation)>FMath::Square(600.);
    if(Snap)
    {
        bVisualMotionInitialized=true;VisualMotionElapsed=.1;
        DisplayLocation=VisualFromLocation=VisualTargetLocation=Target;
        DisplayRotation=VisualFromRotation=VisualTargetRotation=Rotation;
    }
    else
    {
        if(!Target.Equals(VisualTargetLocation,.01)||!Rotation.Equals(VisualTargetRotation,1e-5))
        {
            // Use cached world coordinates: the parent has already moved when a packet arrives.
            VisualFromLocation=DisplayLocation;VisualFromRotation=DisplayRotation;
            VisualTargetLocation=Target;VisualTargetRotation=Rotation;VisualMotionElapsed=0.;
        }
        VisualMotionElapsed=FMath::Min(.1,VisualMotionElapsed+FMath::Max(0.,double(Seconds)));
        const double Alpha=VisualMotionElapsed/.1;
        DisplayLocation=FMath::Lerp(VisualFromLocation,VisualTargetLocation,Alpha);
        DisplayRotation=FQuat::Slerp(VisualFromRotation,VisualTargetRotation,Alpha).GetNormalized();
    }
    VisualRoot->SetWorldLocationAndRotation(DisplayLocation,DisplayRotation,false,nullptr,ETeleportType::TeleportPhysics);
}

void ACelestCompanionActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACelestCompanionActor,DisplayName);
    DOREPLIFETIME(ACelestCompanionActor,Level);
    DOREPLIFETIME(ACelestCompanionActor,bSlimePresentation);
    DOREPLIFETIME(ACelestCompanionActor,RecallProfile);
    DOREPLIFETIME(ACelestCompanionActor,RecallStartedAt);
    DOREPLIFETIME(ACelestCompanionActor,RecallPortalPosition);
    DOREPLIFETIME(ACelestCompanionActor,SummonProfile);
    DOREPLIFETIME(ACelestCompanionActor,SummonStartedAt);
    DOREPLIFETIME(ACelestCompanionActor,SummonPlaneGround);
    DOREPLIFETIME(ACelestCompanionActor,SummonYaw);
    DOREPLIFETIME(ACelestCompanionActor,SlimeAttackStartedAt);
    DOREPLIFETIME(ACelestCompanionActor,SlimeAttackDuration);
    DOREPLIFETIME(ACelestCompanionActor,SlimeEvolution);
    DOREPLIFETIME(ACelestCompanionActor,SlimeFaceExpression);
    DOREPLIFETIME(ACelestCompanionActor,HungerHintStartedAt);
    DOREPLIFETIME(ACelestCompanionActor,FeedingStartedAt);
    DOREPLIFETIME_CONDITION(ACelestCompanionActor,HudFormationSlot,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ACelestCompanionActor,HealthFraction,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ACelestCompanionActor,SupportRanks,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ACelestCompanionActor,BodySupportEndsAt,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ACelestCompanionActor,PetSupportEndsAt,COND_OwnerOnly);
}

uint8 ACelestCompanionActor::ActiveSupportRanks() const
{
    const double Now=GetWorld()->GetTimeSeconds();
    const int32 Body=BodyBuff.EndsAt>Now ? BodyBuff.Rank : 0;
    const int32 Pet=PetBuff.EndsAt>Now ? PetBuff.Rank : 0;
    return Body | (Pet<<4);
}

CelestCompanions::FSupportBonus ACelestCompanionActor::SupportBonus() const
{
    if(IsRecalling())return {};
    static_assert(UE_ARRAY_COUNT(BodyBuffRanks)<=15 && UE_ARRAY_COUNT(PetBuffRanks)<=15);
    const uint8 Ranks=HasAuthority() ? ActiveSupportRanks() : SupportRanks;
    const int32 BodyRank=Ranks&15;
    const int32 PetRank=Ranks>>4;
    const auto Body=BodyRank ? BodyBuffRanks[BodyRank-1] : FBodyBuffRank{};
    const auto Pet=PetRank ? PetBuffRanks[PetRank-1] : FPetBuffRank{};
    return {Body.Strength,Body.Vitality+Pet.Vitality,Pet.Dexterity,Pet.Wisdom};
}

CelestCompanions::FSupportBonus ACelestCompanionActor::SupportForHud(int32 Number, double& EndsAt) const
{
    EndsAt = 0.;
    if (Number == 75)
    {
        const int32 Rank = SupportRanks & 15;
        if (Rank < 1 || Rank > UE_ARRAY_COUNT(BodyBuffRanks))
            return {};
        EndsAt = BodySupportEndsAt;
        const auto& Buff = BodyBuffRanks[Rank-1];
        return {Buff.Strength, Buff.Vitality, 0., 0.};
    }
    if (Number == 150)
    {
        const int32 Rank = SupportRanks >> 4;
        if (Rank < 1 || Rank > UE_ARRAY_COUNT(PetBuffRanks))
            return {};
        EndsAt = PetSupportEndsAt;
        const auto& Buff = PetBuffRanks[Rank-1];
        return {0., Buff.Vitality, Buff.Dexterity, Buff.Wisdom};
    }
    return {};
}

void ACelestCompanionActor::RefreshSupport(int32 Trust)
{
    const uint8 Ranks = ActiveSupportRanks();
    const float BodyEndsAt = Ranks & 15 ? float(BodyBuff.EndsAt) : 0.f;
    const float PetEndsAt = Ranks >> 4 ? float(PetBuff.EndsAt) : 0.f;
    const bool bChanged = Ranks != SupportRanks || BodyEndsAt != BodySupportEndsAt || PetEndsAt != PetSupportEndsAt;
    SupportRanks = Ranks;
    BodySupportEndsAt = BodyEndsAt;
    PetSupportEndsAt = PetEndsAt;
    RefreshCombatHealth(Trust);
    if (bChanged) { ForceNetUpdate(); RefreshOwnerHud(); }
}

void ACelestCompanionActor::RefreshCombatHealth(int32 Trust)
{
    const auto* Data=CelestCompanions::Definition(Variant);
    if (!Data) return;
    const double NewMax=CelestCompanions::StatsAtLevel(*Data,Level,Trust,SupportBonus()).Health;
    if (NewMax==MaxHealth) return;
    const double Difference=NewMax-MaxHealth;
    MaxHealth=NewMax;
    SetHealth(CurrentHealth+FMath::Max(0.,Difference));
}

void ACelestCompanionActor::ApplySupportBuff(int32 Number,int32 Rank,double Duration)
{
    if (!HasAuthority() || !IsAlive() || (Number!=75 && Number!=150) ||
        Rank<1 || Rank>(Number==75 ? UE_ARRAY_COUNT(BodyBuffRanks) : UE_ARRAY_COUNT(PetBuffRanks)) ||
        !FMath::IsFinite(Duration) || Duration<=0.) return;
    auto& Buff=Number==75 ? BodyBuff : PetBuff;
    Buff={Rank,GetWorld()->GetTimeSeconds()+Duration};
    const auto* Pawn=OwnerPawn.Get();
    const auto* State=Pawn ? Pawn->GetPlayerState<ACelestPlayerState>() : nullptr;
    const auto* Record=State ? State->Progress.Companions.FindByPredicate([this](const auto& Entry){return Entry.Id==PetId;}) : nullptr;
    if (Record) RefreshSupport(Record->Trust);
}

void ACelestCompanionActor::SetHealth(double Value)
{
    CurrentHealth=FMath::Clamp(Value,0.,MaxHealth);
    const float Fraction=MaxHealth>0. ? CurrentHealth/MaxHealth : 0.;
    if (HealthFraction==Fraction) return;
    HealthFraction=Fraction;
    ForceNetUpdate();
    RefreshOwnerHud();
}

void ACelestCompanionActor::Heal(double Amount)
{
    if (HasAuthority() && IsAlive() && FMath::IsFinite(Amount) && Amount>0.)
    {
        SetHealth(CurrentHealth+Amount);
        if (auto* Player=Cast<ACelestPlayerController>(GetOwner()))
            Player->ClientDamageNumber(this,GetActorLocation()+FVector(0,0,65),Amount,false,false,false,true);
    }
}

void ACelestCompanionActor::ReceiveMonsterHit(ACelestCreature& Source,const CelestCombat::FDamageParts& Damage)
{
    if (!HasAuthority() || !IsAlive() || !Source.IsAlive() || Source.IsStunned()) return;
    auto* Player=Cast<ACelestPlayerController>(GetOwner());
    auto* State=Player ? Player->GetPlayerState<ACelestPlayerState>() : nullptr;
    auto* Record=State ? State->Progress.Companions.FindByPredicate([this](const auto& Entry){return Entry.Id==PetId;}) : nullptr;
    const auto* Data=CelestCompanions::Definition(Variant);
    if (!Record || !Data) return;
    const auto Stats=CelestCompanions::StatsAtLevel(*Data,Level,Record->Trust,SupportBonus());
    CelestCombat::FRatings Ratings;
    Ratings.Dodge=Stats.Dodge;
    Ratings.Block=Stats.Block;
    CelestCombat::FDefenseProfile Defense;
    Defense.Armor=CelestCombat::EArmorRule::Player;
    Defense.Physical=Stats.PhysicalDefense;
    Defense.Magical=Stats.MagicalDefense;
    CelestCombat::FDamageParts Result;
    CelestCombat::FHitOutcome Outcome;
    const double Now=GetWorld()->GetTimeSeconds();
    const CelestCombat::FDamageParts Weakened{
        Damage.Physical*(1.-CelestDebuffs::Reduction(Source.Debuffs,TEXT("physicalAttack"),Now)),
        Damage.Magical*(1.-CelestDebuffs::Reduction(Source.Debuffs,TEXT("magicalAttack"),Now))};
    if (!CelestCombat::ResolveAttack(Weakened,Source.Level,Source.GetCombatRatings(),Ratings,{},Defense,Result,Outcome,
        CelestCombat::RandomRoll(),CelestCombat::RandomRoll(),CelestCombat::RandomRoll())) return;
    if (Result.Total()<=0.) return;
    const double Applied=FMath::Min(CurrentHealth,Result.Total());
    SetHealth(CurrentHealth-Applied);
    Player->ClientDamageNumber(this,GetActorLocation()+FVector(0,0,65),Applied,false,true,Outcome.bCritical);
    if (IsAlive()) { AssistAgainst(&Source); return; }
    Record->bSummoned=false;
    Destroy();
    if (auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>()) Mode->SaveLifecycle(Player);
}

void ACelestCompanionActor::RefreshOwnerHud()
{
    if (const auto* Player=Cast<APlayerController>(GetOwner()))
        if (auto* State=Player->GetPlayerState<ACelestPlayerState>()) State->StatsChanged.Broadcast();
}

void ACelestCompanionActor::OnRep_Owner()
{
    Super::OnRep_Owner();
    RefreshOwnerHud();
}

void ACelestCompanionActor::EndPlay(EEndPlayReason::Type Reason)
{
    ClearPortalMask();
    if(HasAuthority()&&IsValid(ActiveSummonPortal))ActiveSummonPortal->Destroy();
    UpdateCareClock();
    GetWorldTimerManager().ClearTimer(StepTimer);
    const int32 OldSlot=HudFormationSlot;
    HudFormationSlot=INDEX_NONE;
    if (auto* Player=Cast<ACelestPlayerController>(GetOwner()); Player && Player->IsLocalController() &&
        OldSlot!=INDEX_NONE && Player->GetCompanionFocus()==OldSlot)
        Player->SetCompanionFocus(INDEX_NONE);
    RefreshOwnerHud();
    Super::EndPlay(Reason);
}

void ACelestCompanionActor::SetOrderedTarget(ACelestCreature* Target)
{
    bHasOwnerOrder=true;
    if (SlimeAttackStartedAt>=0 && SlimeAttackTarget.Get()!=Target) CancelSlimeAttack();
    AssistTarget=Target;
}

void ACelestCompanionActor::AssistAgainst(ACelestCreature* Target)
{
    if(IsRecalling() || bHasOwnerOrder)return;
    AssistTarget=Target;
}

ACelestCreature* ACelestCompanionActor::GetAssistTarget() const
{
    auto* Target=AssistTarget.Get();
    return Target && Target->IsAlive() ? Target : nullptr;
}

void ACelestCompanionActor::Step()
{
    if(!HasAuthority())return;
    UpdateCareClock();
    auto* Pawn=OwnerPawn.Get();
    auto* Controller=Pawn ? Pawn->GetController() : nullptr;
    const auto* State=Pawn ? Pawn->GetPlayerState<ACelestPlayerState>() : nullptr;
    const auto* Data=CelestCompanions::Definition(Variant);
    if (!Controller || !State || !State->bCharacterLoaded || State->bDead || !Data) { Destroy(); return; }
    const auto* Pet=State->Progress.Companions.FindByPredicate([this](const auto& Entry){return Entry.Id==PetId;});
    if (!Pet) { Destroy(); return; }
    if(IsRecalling())return;
    const double Now=GetWorld()->GetTimeSeconds();
    // No following or attacking before the confirmed entry and landing reaction end.
    if(SummonProfile&&SummonStartedAt>=0&&Now<SummonStartedAt+SummonProfile->Duration)return;
    const bool CombatAllowed = !CelestDevMap::IsInTown(Pawn) && !CelestDevMap::IsInTown(this);
    if (!CombatAllowed && SlimeAttackStartedAt >= 0) CancelSlimeAttack();
    auto* Target=GetAssistTarget();
    if (Target && FVector::DistSquared(Target->GetActorLocation(),Pawn->GetActorLocation())>
        FMath::Square(CelestTargeting::ReleaseRange)) Target=nullptr;
    if (!CombatAllowed || CelestDevMap::IsInTown(Target)) Target=nullptr;
    if (auto* Monster=Cast<ACelestDevMonster>(Target); Monster && Monster->Behavior==ECelestDevMonsterState::Returning)
        Target=nullptr;
    if (!Target && SlimeAttackStartedAt>=0) CancelSlimeAttack();
    AssistTarget=Target;
    const bool Combat=SlimeAttackStartedAt>=0&&Now<SlimeAttackStartedAt+SlimeAttackDuration;
    UpdateSlimeExpression(Combat || Target!=nullptr);
    RefreshSupport(Pet->Trust);
    const auto Stats=CelestCompanions::StatsAtLevel(*Data,Level,Pet->Trust,SupportBonus());
    const auto ApplyAttack=[&](ACelestCreature* Victim)
    {
        const CelestCombat::FDamageParts Damage{Stats.PhysicalAttack,Data->MagicalAttack>0 ? Stats.MagicalAttack : 0.};
        auto Hit=CelestCombat::HitEvent(Damage,Level);
        Hit.bHasAttackerRatings=true;
        Hit.AttackerRatings.Accuracy=Stats.Accuracy;
        Hit.AttackerRatings.Crit=Data->Crit;
        Hit.AttackerRatings.CriticalDamageBonus=Data->CritDamage;
        Hit.AttackerRatings.Penetration=Stats.Penetration;
        Victim->TakeDamage(Damage.Total(),Hit,Controller,this);
    };
    if(bSlimePresentation&&SlimeAttackStartedAt>=0)
    {
        const double Age=Now-SlimeAttackStartedAt;
        auto* Victim=SlimeAttackTarget.Get();
        if(Age>=SlimeAttackDuration)CancelSlimeAttack();
        else if(!bSlimeContactResolved&&(CelestDevMap::IsInTown(Victim)||!IsValid(Victim)||!Victim->IsAlive()||
            !CelestCombatRange::VisibleWithin(this,Victim,CompanionAttackRange)))
            CancelSlimeAttack();
        else
        {
            if(!bSlimeContactResolved&&Age>=SlimeAttackDuration*(.74/1.8))
            {bSlimeContactResolved=true;ApplyAttack(Victim);}
            return;
        }
    }
    if(Target)UpdateHungerHint(false);
    const FVector Follow=Pawn->GetActorLocation()-Pawn->GetActorForwardVector()*110.+Pawn->GetActorRightVector()*90.*Side;
    if (Target && Target==UnreachableTarget.Get() && Now<RetryUnreachableAt &&
        FVector::DistSquared(Target->GetActorLocation(),UnreachableTargetLocation)<FMath::Square(120.))
        Target=nullptr;
    if (Target && CelestCombatRange::VisibleWithin(this,Target,CompanionAttackRange))
    {
        WalkingRoute.Reset();
        FailedPathSearches=0;
        NextPathSearch=0.;
        if (Now<NextAttack || Data->AttackSpeed<=0.) return;
        SetActorRotation((Target->GetActorLocation()-GetActorLocation()).GetSafeNormal2D().Rotation());
        NextAttack=Now+1./Stats.AttackSpeed;
        if(bSlimePresentation)
        {
            SlimeAttackTarget=Target;bSlimeContactResolved=false;
            SlimeAttackStartedAt=Now;SlimeAttackDuration=1./Stats.AttackSpeed;ForceNetUpdate();
        }
        else ApplyAttack(Target);
        return;
    }
    const FVector Before=GetActorLocation();
    MoveAlongGround(*Pawn,Target,Follow,LocomotionSpeed(*Pawn,Target!=nullptr,Follow));
    UpdateHungerHint(!Target&&Pawn->GetVelocity().SizeSquared2D()<1.&&FVector::DistSquared2D(Before,GetActorLocation())<.01);
}

void ACelestCompanionActor::UpdateCareClock()
{
    if(!HasAuthority()||!bCareClockStarted)return;
    const double Now=GetWorld()->GetTimeSeconds();
    const int32 Elapsed=int32(FMath::Clamp(FMath::FloorToDouble((Now-LastCareAt)*1000.),0.,3600000.));
    LastCareAt+=FMath::Max(0.,FMath::FloorToDouble((Now-LastCareAt)*1000.))/1000.;
    auto* Pawn=OwnerPawn.Get();
    auto* State=Pawn?Pawn->GetPlayerState<ACelestPlayerState>():nullptr;
    auto* Pet=State?State->Progress.Companions.FindByPredicate([this](const auto& Entry){return Entry.Id==PetId;}):nullptr;
    if(!Pet||!State->bCharacterLoaded||State->bDead||!IsAlive())return;
    // The presence of this authority actor defines summoned online time, including the final recall fraction.
    const bool WasHungry=CelestCompanions::IsHungry(*Pet);
    if(Level>=10)CelestCompanions::AdvanceHunger(*Pet,Elapsed);
    else CelestCompanions::InitializeCare(*Pet);
    if(!WasHungry&&CelestCompanions::IsHungry(*Pet))LastHungerHintAt=-1.;
    if(!CelestCompanions::WantsHungerHint(*Pet)&&HungerHintStartedAt>=0)
    {HungerHintStartedAt=-1;ForceNetUpdate();}
    if(Now>=NextCareDebugAt&&FParse::Param(FCommandLine::Get(),TEXT("CelestPetCareDebug")))
    {
        NextCareDebugAt=Now+30.;
        UE_LOG(LogTemp,Display,TEXT("PET_CARE %s level=%d elapsedMs=%d intervalMs=%d kills=%d feedings=%d trust=%d"),
            *PetId,Pet->Level,Pet->HungerMilliseconds,CelestCompanions::ActiveHungerIntervalMilliseconds(),Pet->TrustKills,Pet->TrustFeedings,Pet->Trust);
    }
}

void ACelestCompanionActor::UpdateHungerHint(bool bIdle)
{
    auto* Pawn=OwnerPawn.Get();
    const auto* State=Pawn?Pawn->GetPlayerState<ACelestPlayerState>():nullptr;
    const auto* Pet=State?State->Progress.Companions.FindByPredicate([this](const auto& Entry){return Entry.Id==PetId;}):nullptr;
    const double Now=GetWorld()->GetTimeSeconds();
    if(!bIdle||!Pet||!CelestCompanions::WantsHungerHint(*Pet))
    {if(HungerHintStartedAt>=0){HungerHintStartedAt=-1;ForceNetUpdate();}return;}
    if(LastHungerHintAt<0||Now-LastHungerHintAt>=30.)
    {LastHungerHintAt=Now;HungerHintStartedAt=Now;ForceNetUpdate();}
}

double ACelestCompanionActor::HungerHopOffset(double Now) const
{
    const double Age=Now-HungerHintStartedAt;
    if(HungerHintStartedAt<0||Age<0||Age>=1.4)return 0.;
    // Two small, separated hops; presentation only, no root/collision movement.
    const double Phase=Age<.7?Age:Age-.7;
    return Phase<.55?18.*FMath::Square(FMath::Sin(PI*Phase/.55)):0.;
}

void ACelestCompanionActor::CancelSlimeAttack()
{
    SlimeAttackTarget.Reset();bSlimeContactResolved=true;SlimeAttackStartedAt=-1;ForceNetUpdate();
}

void ACelestCompanionActor::ConfirmFeeding()
{
    if(!HasAuthority())return;
    FeedingStartedAt=GetWorld()->GetTimeSeconds();
    HappyUntil=FeedingStartedAt+2.4;
    UncomfortableUntil=-1.;
    UpdateSlimeExpression(SlimeFaceExpression==1);
    HungerHintStartedAt=-1.;ForceNetUpdate();
}

void ACelestCompanionActor::RejectFeeding()
{
    if(!HasAuthority())return;
    UncomfortableUntil=GetWorld()->GetTimeSeconds()+1.8;
    UpdateSlimeExpression(SlimeFaceExpression==1);
}

void ACelestCompanionActor::UpdateSlimeExpression(bool bCombat)
{
    if(!HasAuthority())return;
    const double Now=GetWorld()->GetTimeSeconds();
    const uint8 Next=bCombat?1:Now<UncomfortableUntil?3:Now<HappyUntil?2:0;
    if(Next!=SlimeFaceExpression){SlimeFaceExpression=Next;ForceNetUpdate();}
}

void ACelestCompanionActor::UpdateSlimeVisual(float Seconds)
{
    if(!SlimeMaterial)RefreshSlimeEvolution();
    const double Now=CelestDebuffs::Now(this);
    const double TargetSize=CelestCompanions::SizeAtLevel(Level);
    if(VisualLevel>0&&CelestCompanions::SizeAtLevel(VisualLevel)<TargetSize)
    {GrowthFromSize=CelestCompanions::SizeAtLevel(VisualLevel);GrowthStartedAt=Now;}
    VisualLevel=Level;
    const FVector VisiblePosition=bVisualMotionInitialized?DisplayLocation:GetActorLocation();
    const double Travel=LastVisualPosition.IsNearlyZero()?0.:FVector::Dist2D(LastVisualPosition,VisiblePosition);
    if(Travel>1.)LastMovedAt=Now;
    // Average replicated position updates rather than treating each network step as a speed spike.
    if(Seconds>0.)
    {
        MovementSampleSeconds+=Seconds;
        if(Travel<500.)MovementSampleDistance+=Travel;
        else {MovementSampleDistance=0.;HopStartedAt=-1.;}
        if(MovementSampleSeconds>=.15)
        {
            ObservedMovementSpeed=MovementSampleDistance/MovementSampleSeconds;
            MovementSampleDistance=MovementSampleSeconds=0.;
        }
        VisualMovementSpeed=FMath::FInterpTo(VisualMovementSpeed,ObservedMovementSpeed,double(Seconds),6.);
    }
    if(HopStartedAt<0&&Now-LastMovedAt<.2)
    {HopStartedAt=Now;MovementHopSeconds=CelestCompanions::TravelHopSeconds(VisualMovementSpeed);}
    if(HopStartedAt>=0&&Now-HopStartedAt>=MovementHopSeconds)
    {
        if(Now-LastMovedAt<.2)
        {
            const double Phase=FMath::Fmod(Now-HopStartedAt,MovementHopSeconds)/MovementHopSeconds;
            MovementHopSeconds=CelestCompanions::TravelHopSeconds(VisualMovementSpeed);
            HopStartedAt=Now-Phase*MovementHopSeconds;
        }
        else HopStartedAt=-1;
    }
    FVector Offset(0,0,.25),Scale(1);double Dent=0;
    const auto Feeding=CelestCompanions::FeedingPose(FeedingStartedAt<0?-1.:Now-FeedingStartedAt);
    if(SlimeAttackStartedAt>=0&&SlimeAttackDuration>0&&Now>=SlimeAttackStartedAt&&Now-SlimeAttackStartedAt<SlimeAttackDuration)
        CelestSlimeMotion::Evaluate((Now-SlimeAttackStartedAt)/SlimeAttackDuration,Offset,Scale,Dent);
    else if(FeedingStartedAt>=0&&Now>=FeedingStartedAt&&Now-FeedingStartedAt<CelestCompanions::FeedingReactionSeconds)
    {Offset.Z+=Feeding.Height;Scale=Feeding.Scale;}
    else if(HopStartedAt>=0)
    {
        const double Q=FMath::Clamp((Now-HopStartedAt)/MovementHopSeconds,0.,1.);Offset.Z+=CelestCompanions::TravelHopHeight(Q);
        const double Z=1.+.1*FMath::Sin(PI*Q);Scale=FVector(1./FMath::Sqrt(Z),1./FMath::Sqrt(Z),Z);
    }
    else Offset.Z+=HungerHopOffset(Now);
    // The final feeding becomes a mesh-only gather/release, not two stacked hops.
    if(EvolutionStartedAt>=0.&&Now-EvolutionStartedAt<CelestSlimePoison::EvolutionSeconds&&
        !(SlimeAttackStartedAt>=0&&Now-SlimeAttackStartedAt<SlimeAttackDuration))
    {Offset=FVector(0,0,.25);Scale=CelestSlimePoison::EvolutionScale(Now-EvolutionStartedAt);}
    Scale*=CelestCompanions::GrowthScale(GrowthStartedAt<0.?-1.:Now-GrowthStartedAt,GrowthFromSize,TargetSize);
    MetalCombatAlpha=FMath::FInterpConstantTo(MetalCombatAlpha,SlimeFaceExpression==1?1.f:0.f,Seconds,2.5f);
    if(VisualSlimeStyle==2)Scale*=FVector(1.06,1.06,FMath::Lerp(.82,.86,double(MetalCombatAlpha)));
    SlimeBody->SetRelativeLocation(Offset+FVector(0,0,-40));SlimeBody->SetRelativeScale3D(Scale);
    SlimeHeadScutes->SetVisibility(bSlimePresentation&&VisualSlimeStyle==2&&MetalCombatAlpha>.001f);
    SlimeHeadScutes->SetRelativeScale3D(FVector(1,1,FMath::Lerp(.65,1.,double(MetalCombatAlpha))));
    if(SlimeMaterial)SlimeMaterial->SetScalarParameterValue(TEXT("ImpactDent"),Dent*(SlimeEvolution==2?.25:1.));
    if(SlimeMaterial)
    {
        SlimeMaterial->SetScalarParameterValue(TEXT("FaceVisible"),bSlimePresentation&&Level>=10?1.f:0.f);
        SlimeMaterial->SetScalarParameterValue(TEXT("FaceExpression"),SlimeFaceExpression);
        if(VisualSlimeStyle==2)SlimeMaterial->SetScalarParameterValue(TEXT("Roughness"),FMath::Lerp(.46f,.30f,MetalCombatAlpha));
        if(VisualSlimeStyle==3)SlimeMaterial->SetScalarParameterValue(TEXT("InnerLight"),.30f+float(Feeding.Glow*.15));
        if(bPoisonMaterial)
        {
            SlimeMaterial->SetScalarParameterValue(TEXT("FinalForm"),SlimeEvolution==3?
                CelestSlimePoison::FormAlpha(EvolutionStartedAt<0.?-1.:Now-EvolutionStartedAt):0.f);
            SlimeMaterial->SetScalarParameterValue(TEXT("InnerLight"),.25f+.25f*CelestSlimePoison::Progress(SlimeEvolution)+float(Feeding.Glow*.15));
        }
        else SlimeMaterial->SetVectorParameterValue(TEXT("JellyColor"),FMath::Lerp(SlimeTint(),FLinearColor(.65,.88,1.),float(Feeding.Glow*.45)));
    }
    const float MotionScale=SlimeBody->GetComponentScale().GetMin();
    if(SlimePigmentMaterial)SlimePigmentMaterial->SetScalarParameterValue(TEXT("MotionScale"),MotionScale);
    if(SlimeAirMaterial)SlimeAirMaterial->SetScalarParameterValue(TEXT("MotionScale"),MotionScale);
    LastVisualPosition=VisiblePosition;
}

void ACelestCompanionActor::RefreshSlimeEvolution()
{
    if(GetNetMode()==NM_DedicatedServer)return;
    const bool Poison=bSlimePresentation&&CelestSlimePoison::Feedings(SlimeEvolution)>0&&PoisonSlimeTemplate;
    if(bSlimePresentation&&VisualSlimeAppearance!=INDEX_NONE&&
        ((CelestSlimePoison::Feedings(uint8(VisualSlimeAppearance))>0&&VisualSlimeAppearance!=3&&SlimeEvolution==3)||
         (VisualSlimeAppearance==5&&SlimeEvolution==2)||(VisualSlimeAppearance==6&&SlimeEvolution==1)))
        EvolutionStartedAt=CelestDebuffs::Now(this);
    if(bSlimePresentation)VisualSlimeAppearance=SlimeEvolution;
    if(SlimeEvolution<1||SlimeEvolution>3)EvolutionStartedAt=-1.;
    const uint8 Style=Poison?1:SlimeEvolution==2?2:SlimeEvolution==1?3:0;
    if(!SlimeMaterial||VisualSlimeStyle!=Style)
    {
        bPoisonMaterial=Poison;
        VisualSlimeStyle=Style;
        UMaterialInterface* Surface=Style==1?PoisonSlimeTemplate.Get():Style==2?MetalSlimeTemplate.Get():Style==3?WaterSlimeTemplate.Get():BlueSlimeTemplate.Get();
        SlimeBody->SetMaterial(0,Surface);
        SlimeAirMaterial=nullptr;
        SlimeAir->SetMaterial(0,Style==3?WaterAirTemplate.Get():PoisonAirTemplate.Get());
        SlimeMaterial=SlimeBody->CreateDynamicMaterialInstance(0);
        SlimeHeadScutes->SetMaterial(0,SlimeMaterial);
    }
    RefreshSlimeInclusions();
    SlimeHeadScutes->SetVisibility(bSlimePresentation&&Style==2&&MetalCombatAlpha>.001f);
    if(!SlimeMaterial)return;
    SlimeMaterial->SetScalarParameterValue(TEXT("FaceVisible"),bSlimePresentation&&Level>=10?1.f:0.f);
    SlimeMaterial->SetScalarParameterValue(TEXT("FaceExpression"),SlimeFaceExpression);
    if(Poison)
    {
        const float Progress=CelestSlimePoison::Progress(SlimeEvolution);
        SlimeMaterial->SetVectorParameterValue(TEXT("ReviewColor"),FLinearColor(.025,.27,.62));
        SlimeMaterial->SetScalarParameterValue(TEXT("PoisonProgress"),Progress);
        SlimeMaterial->SetScalarParameterValue(TEXT("PoisonTransmission"),Progress);
        SlimeMaterial->SetScalarParameterValue(TEXT("InnerLight"),.25f+.25f*Progress);
        SlimeMaterial->SetScalarParameterValue(TEXT("FinalForm"),SlimeEvolution==3?
            CelestSlimePoison::FormAlpha(EvolutionStartedAt<0.?-1.:CelestDebuffs::Now(this)-EvolutionStartedAt):0.f);
        SlimeMaterial->SetScalarParameterValue(TEXT("CenterOpacity"),.50f);
        SlimeMaterial->SetScalarParameterValue(TEXT("RimOpacity"),.86f);
    }
    else SlimeMaterial->SetVectorParameterValue(TEXT("JellyColor"),SlimeTint());
    SlimeMaterial->SetScalarParameterValue(TEXT("Roughness"),SlimeEvolution==2?.46:.16);
}

void ACelestCompanionActor::RefreshSlimeInclusions()
{
    const auto Update=[&](UInstancedStaticMeshComponent* Component,const CelestSlimePoison::FInclusion* Points,int32 Desired)
    {
        if(Component->GetInstanceCount()>Desired)Component->ClearInstances();
        for(int32 Index=Component->GetInstanceCount();Index<Desired;++Index)
        {
            const auto& P=Points[Index];
            Component->AddInstance(FTransform(FQuat::Identity,FVector(P.X,P.Y,P.Z),FVector(P.RX,P.RY,P.RZ)/50.));
        }
        Component->SetVisibility(Desired>0,false);
    };
    Update(SlimePigments,CelestSlimePoison::Pigments,bPoisonMaterial?CelestSlimePoison::PigmentCount(SlimeEvolution):0);
    Update(SlimeAir,CelestSlimePoison::Air,bPoisonMaterial?CelestSlimePoison::AirCount(SlimeEvolution):VisualSlimeStyle==3?30:0);
    SlimeBody->SetTranslucentSortPriority(bPoisonMaterial||VisualSlimeStyle==3?1:0);
    if(bPoisonMaterial&&!SlimePigmentMaterial)SlimePigmentMaterial=SlimePigments->CreateDynamicMaterialInstance(0);
    if((bPoisonMaterial||VisualSlimeStyle==3)&&!SlimeAirMaterial)SlimeAirMaterial=SlimeAir->CreateDynamicMaterialInstance(0);
}

FLinearColor ACelestCompanionActor::SlimeTint() const
{
    if(CelestSlimePoison::Feedings(SlimeEvolution)>0)return FMath::Lerp(FLinearColor(.025f,.27f,.62f),FLinearColor(.12f,.38f,.014f),CelestSlimePoison::Progress(SlimeEvolution));
    if(SlimeEvolution==5)return FMath::Lerp(FLinearColor(.025f,.27f,.62f),FLinearColor(.27f,.3f,.34f),.3f);
    if(SlimeEvolution==6)return FMath::Lerp(FLinearColor(.025f,.27f,.62f),FLinearColor(.11f,.42f,.75f),.3f);
    return SlimeEvolution==3?FLinearColor(.12,.48,.055):SlimeEvolution==2?FLinearColor(.27,.3,.34):
        SlimeEvolution==1?FLinearColor(.11,.42,.75):FLinearColor(.025,.27,.62);
}

double ACelestCompanionActor::LocomotionSpeed(const ACelestCharacter& Pawn,bool bCombat,const FVector& Follow)
{
    const auto* Data=CelestCompanions::Definition(Variant);
    const double CombatSpeed=Data?300.*Data->MovementSpeed:300.;
    if(bCombat){CurrentFollowSpeed=CombatSpeed;return CombatSpeed;}
    // Actual authoritative velocity includes running and movement buffs without
    // mistaking the configured maximum for the owner's current walking tempo.
    const double OwnerSpeed=Pawn.GetVelocity().Size2D();
    const double Desired=CelestCompanions::FollowSpeed(CombatSpeed,OwnerSpeed,FVector::Dist2D(GetActorLocation(),Follow));
    CurrentFollowSpeed=CelestCompanions::FollowAcceleration(CurrentFollowSpeed,Desired,.1);
    return CurrentFollowSpeed;
}

void ACelestCompanionActor::MoveAlongGround(ACelestCharacter& Pawn,ACelestCreature* Target,const FVector& Follow,double Speed)
{
    const FVector Here=GetActorLocation();
    const double Now=GetWorld()->GetTimeSeconds();
    const double GroundOffset=1.+20.*CelestCompanions::SizeAtLevel(Level);
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);
    Params.AddIgnoredActor(&Pawn);
    auto& World=*GetWorld();
    FVector Goal=Target ? Target->GetActorLocation() : Follow;
    if (!Target)
    {
        const double ExpectedZ=Pawn.GetActorLocation().Z-Pawn.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+GroundOffset;
        Goal.Z=ExpectedZ;
        if (!CelestCompanions::PlaceOnGround(World,Goal,GroundOffset,Params) || FMath::Abs(Goal.Z-ExpectedZ)>45.)
        {
            Goal=FVector(Pawn.GetActorLocation().X,Pawn.GetActorLocation().Y,ExpectedZ);
            FVector Projected=Goal;
            if (CelestCompanions::PlaceOnGround(World,Projected,GroundOffset,Params) && FMath::Abs(Projected.Z-ExpectedZ)<=45.)
                Goal=Projected;
        }
    }
    const double OwnerDistance=FVector::Dist2D(Here,Pawn.GetActorLocation());
    if (OwnerDistance<350. || Target) LastCloseToOwner=Now;
    if (!Target && (OwnerDistance>2200. || (WalkingRoute.IsEmpty() && OwnerDistance>900. && Now-LastCloseToOwner>8.)))
    {
        FVector Safe=Goal;
        if (CelestCompanions::PlaceOnGround(World,Safe,GroundOffset,Params) &&
            !World.LineTraceTestByChannel(Pawn.GetActorLocation(),Safe,ECC_WorldStatic,Params))
        {
            SetActorLocation(Safe);
            WalkingRoute.Reset();
            LastCloseToOwner=Now;
            return;
        }
    }
    if (bRouteForCombat!=(Target!=nullptr) || RouteTarget.Get()!=Target ||
        FVector::DistSquared(RouteGoal,Goal)>FMath::Square(100.))
    {
        WalkingRoute.Reset();
        if (RouteTarget.Get()!=Target) FailedPathSearches=0;
        bRouteForCombat=Target!=nullptr;
        RouteTarget=Target;
        RouteGoal=Goal;
    }
    const auto CanStop=[&](const FVector& Point)
    {
        if (!Target) return FVector::DistSquared2D(Point,Goal)<=FMath::Square(50.) &&
            FMath::Abs(Point.Z-Goal.Z)<=30.;
        if (FVector::DistSquared(Point,Goal)>FMath::Square(CompanionAttackRange+100.)) return false;
        FVector Surface;
        if (!CelestCombatRange::FacingSurface(Target,Point,Surface) ||
            FVector::DistSquared(Point,Surface)>FMath::Square(CompanionAttackRange-12.)) return false;
        FHitResult Hit;
        return !World.LineTraceSingleByChannel(Hit,Point,Surface+(Surface-Point).GetSafeNormal(),
            ECC_Visibility,Params) || Hit.GetActor()==Target;
    };
    if (!Target && CanStop(Here)) { WalkingRoute.Reset(); return; }
    const auto Advance=[&](const FVector& Waypoint)
    {
        const FVector Heading=(Waypoint-Here).GetSafeNormal2D();
        const double Distance=FVector::Dist2D(Here,Waypoint);
        if (Distance<1.) return false;
        FVector Next=Here+Heading*FMath::Min(Distance,Speed*.1);
        if (!CelestCompanions::WalkStep(World,Here,Next,GroundOffset,Params)) return false;
        SetActorLocationAndRotation(Next,Heading.Rotation());
        if (!Target && FVector::Dist2D(Next,Pawn.GetActorLocation())<OwnerDistance-5.) LastCloseToOwner=Now;
        return true;
    };
    if (WalkingRoute.IsValidIndex(WalkingWaypoint))
    {
        if (FVector::DistSquared2D(Here,WalkingRoute[WalkingWaypoint])<FMath::Square(5.)) ++WalkingWaypoint;
        if (WalkingRoute.IsValidIndex(WalkingWaypoint) && Advance(WalkingRoute[WalkingWaypoint])) return;
        WalkingRoute.Reset();
    }
    if (Advance(Goal)) { FailedPathSearches=0; return; }
    if (Now<NextPathSearch) return;
    NextPathSearch=Now+.6;
    WalkingWaypoint=0;
    if (CelestCompanions::FindWalkingPath(World,Here,Goal,GroundOffset,Params,CanStop,WalkingRoute))
    {
        FailedPathSearches=0;
        Advance(WalkingRoute[0]);
        return;
    }
    if (Target && ++FailedPathSearches>=3)
    {
        UnreachableTarget=Target;
        UnreachableTargetLocation=Goal;
        RetryUnreachableAt=Now+5.;
        FailedPathSearches=0;
    }
}

ACelestCompanionPortal::ACelestCompanionPortal()
{
    bReplicates=true;
    SetReplicateMovement(true);
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("PortalOrigin")));
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bAllowTickOnDedicatedServer=false;
}

void ACelestCompanionPortal::Initialize(bool bIsRecall,UCelestSummonProfile* Profile,double Start,float Size)
{
    bRecall=bIsRecall;
    ExitProfile=bIsRecall?nullptr:Profile;StartedAt=Start;ProfileSize=Size;
}

void ACelestCompanionPortal::BeginPlay()
{
    Super::BeginPlay();
    if (HasAuthority()) SetLifeSpan(bRecall ? 2.8f : ExitProfile ? ExitProfile->Duration+.3f : 2.45f);
    if (GetNetMode()==NM_DedicatedServer) return;
    const FVector Center(0,0,ExitProfile ? ExitProfile->OpeningHeight*ProfileSize*.5 : bRecall ? 200. : 127.);
    const double Width=ExitProfile?ExitProfile->OpeningWidth*ProfileSize/165.:1.;
    const double Height=ExitProfile?ExitProfile->OpeningHeight*ProfileSize/247.:1.;
    AddLayer(TEXT("Plane"),TEXT("M_SummonPortal_Membrane"),Center,
        FRotator(0,0,bRecall ? 0. : 90.),FVector(1.65*Width,2.47*Height,1),0);
    AddLayer(TEXT("Cube"),bRecall ? TEXT("M_RecallPortal_HorizontalVolume") : TEXT("M_SummonPortal_Volume"),
        Center,FRotator(0,0,bRecall ? 90. : 0.),FVector(1.76*Width,.30,2.50*Height),1);
    if (bRecall)
        AddLayer(TEXT("Cylinder"),TEXT("M_RecallPortal_Beam"),FVector(0,0,100),
            FRotator::ZeroRotator,FVector(.36,.36,2.),0);
}

void ACelestCompanionPortal::AddLayer(const TCHAR* Shape,const TCHAR* Material,const FVector& Location,
    const FRotator& Rotation,const FVector& Scale,int32 SortPriority)
{
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),Shape,Shape));
    auto* Surface=LoadObject<UMaterialInterface>(nullptr,
        *FString::Printf(TEXT("/Game/Combat/VFX/SummonPortal/%s.%s"),Material,Material));
    if (!Mesh || !Surface) return;
    auto* Layer=NewObject<UStaticMeshComponent>(this);
    Layer->SetupAttachment(GetRootComponent());
    Layer->SetRelativeTransform(FTransform(Rotation,Location,Scale));
    Layer->SetStaticMesh(Mesh);
    Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Layer->SetCastShadow(false);
    Layer->TranslucencySortPriority=SortPriority;
    Layer->RegisterComponent();
    auto* Dynamic=Layer->CreateDynamicMaterialInstance(0,Surface);
    if (Dynamic)
    {
        Dynamic->SetScalarParameterValue(TEXT("Portal Opacity"),0.f);
        PortalMaterials.Add(Dynamic);
    }
}

void ACelestCompanionPortal::Tick(float Seconds)
{
    Super::Tick(Seconds);
    VisualAge=ExitProfile&&StartedAt>=0?float(FMath::Max(0.,CelestDebuffs::Now(this)-StartedAt)):VisualAge+Seconds;
    const float End=bRecall ? 2.8f : ExitProfile ? ExitProfile->Duration+.3f : 2.45f;
    const float Fade=FMath::Min(FMath::Clamp(VisualAge/.23f,0.f,1.f),FMath::Clamp((End-VisualAge)/.32f,0.f,1.f));
    for (const auto& Layer : PortalMaterials) Layer->SetScalarParameterValue(TEXT("Portal Opacity"),Fade);
}

void ACelestCompanionPortal::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(ACelestCompanionPortal,bRecall,COND_InitialOnly);
    DOREPLIFETIME_CONDITION(ACelestCompanionPortal,ExitProfile,COND_InitialOnly);
    DOREPLIFETIME_CONDITION(ACelestCompanionPortal,StartedAt,COND_InitialOnly);
    DOREPLIFETIME_CONDITION(ACelestCompanionPortal,ProfileSize,COND_InitialOnly);
}
