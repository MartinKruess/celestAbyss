#include "CelestDevGoblin.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "CelestCombatRange.h"
#include "CelestCompanionActor.h"
#include "CelestDebuffs.h"
#include "CelestDevMap.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr double ContactPhase = .47;
constexpr double MeleeRange = 130.;
constexpr float WalkSpeed = 142.5f;
constexpr float JogSpeed = 285.f;
}

ACelestDevGoblin::ACelestDevGoblin()
{
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Mesh(
        TEXT("/Game/Creatures/Goblins/ForestGoblin/Animation/SKM_ForestGoblin.SKM_ForestGoblin"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Idle(
        TEXT("/Game/Creatures/Goblins/ForestGoblin/Animation/A_ForestGoblin_Idle.A_ForestGoblin_Idle"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Walk(
        TEXT("/Game/Creatures/Goblins/ForestGoblin/Animation/A_ForestGoblin_Walk.A_ForestGoblin_Walk"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Jog(
        TEXT("/Game/Creatures/Goblins/ForestGoblin/Animation/A_ForestGoblin_Jog.A_ForestGoblin_Jog"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Attack(
        TEXT("/Game/Creatures/Goblins/ForestGoblin/Animation/A_ForestGoblin_Attack.A_ForestGoblin_Attack"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Dagger(
        TEXT("/Game/Combat/Weapons/MeleeReview/SM_Melee_Dagger.SM_Melee_Dagger"));

    IdleAnimation = Idle.Object;
    WalkAnimation = Walk.Object;
    JogAnimation = Jog.Object;
    AttackAnimation = Attack.Object;
    GoblinBody = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("GoblinPresentation"));
    GoblinBody->SetupAttachment(GetRootComponent());
    GoblinBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GoblinBody->SetCanEverAffectNavigation(false);
    GoblinBody->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    GoblinBody->bEnableUpdateRateOptimizations = true;
    if (Mesh.Succeeded())
    {
        GoblinBody->SetSkeletalMeshAsset(Mesh.Object);
        // The arena collider is centered 52 cm above ground; the rig root is at the feet.
        GoblinBody->SetRelativeLocation(FVector(0, 0, -52));
        CreatureLabel->SetRelativeLocation(FVector(0, 0, 150));
        GetRootComponent()->SetVisibility(false, false);
    }

    auto* Knife = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GoblinKnife"));
    Knife->SetupAttachment(GoblinBody, TEXT("weapon_r"));
    Knife->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Knife->SetCanEverAffectNavigation(false);
    Knife->SetRelativeRotation(FRotator(-110, 0, 0));
    Knife->SetRelativeScale3D(FVector(.62));
    if (Dagger.Succeeded())
        Knife->SetStaticMesh(Dagger.Object);
}

void ACelestDevGoblin::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACelestDevGoblin, AttackStartedAt);
    DOREPLIFETIME(ACelestDevGoblin, AttackDuration);
}

void ACelestDevGoblin::PerformAttack(ACelestPlayerState* Player, ACelestCompanionActor* Pet)
{
    if (!HasAuthority() || !IsAlive() || AttackStartedAt >= 0. || (!Player && !Pet))
        return;
    const auto* Target = Pet ? static_cast<AActor*>(Pet) : Player->GetPawn();
    const double Speed = GetAttackSpeedMultiplier();
    if (!IsValid(Target) || Speed <= 0.)
        return;

    SetActorRotation(FRotator(0, (Target->GetActorLocation() - GetActorLocation()).Rotation().Yaw, 0));
    PendingPlayer = Player;
    PendingPet = Pet;
    bContactResolved = false;
    AttackStartedAt = GetWorld()->GetTimeSeconds();
    const double ClipSeconds = AttackAnimation ? AttackAnimation->GetPlayLength() : 1.;
    AttackDuration = static_cast<float>(FMath::Min(ClipSeconds / Speed, .95 / FMath::Max(.05, BaseAttackSpeed() * Speed)));
    ForceNetUpdate();
}

void ACelestDevGoblin::CancelAttack()
{
    PendingPlayer.Reset();
    PendingPet.Reset();
    AttackStartedAt = -1.;
    AttackDuration = 0.f;
    bContactResolved = false;
    ForceNetUpdate();
}

bool ACelestDevGoblin::UpdatePendingAttack()
{
    if (AttackStartedAt < 0.)
        return false;

    auto* Player = PendingPlayer.Get();
    auto* Pet = PendingPet.Get();
    auto* Target = Pet ? static_cast<AActor*>(Pet) : Player ? Player->GetPawn() : nullptr;
    const double Elapsed = GetWorld()->GetTimeSeconds() - AttackStartedAt;
    if (!IsValid(Target) || !IsAlive() || IsStunned() || IsBeingKnockedBack() ||
        Behavior != ECelestDevMonsterState::Chasing || GetAttackSpeedMultiplier() <= 0. ||
        (Player && (!Enemy.IsValid() || Enemy->GetPlayerState<ACelestPlayerState>() != Player ||
                    !Player->bCharacterLoaded || Player->Health.Current <= 0. || Player->IsStealthed())) ||
        (Pet && (!Pet->IsAlive() || EnemyCompanion.Get() != Pet)) || CelestDevMap::IsInTown(Target))
    {
        CancelAttack();
        return false;
    }

    if (Elapsed >= AttackDuration * ContactPhase && !bContactResolved)
    {
        bContactResolved = true;
        FVector Surface;
        const FVector Origin = GetActorLocation();
        const FVector End = Player && CelestCombatRange::FacingSurface(Target, Origin, Surface) ? Surface : Target->GetActorLocation();
        if (FVector::Dist(Origin, End) <= MeleeRange)
        {
            FHitResult Hit;
            FCollisionQueryParams Query;
            Query.AddIgnoredActor(this);
            if (!GetWorld()->LineTraceSingleByChannel(Hit, Origin, End, ECC_Visibility, Query) || Hit.GetActor() == Target)
                Super::PerformAttack(Player, Pet);
        }
    }
    if (Elapsed >= AttackDuration)
    {
        CancelAttack();
        return false;
    }
    return true;
}

void ACelestDevGoblin::Defeated(AController* Source, AActor* Causer)
{
    CancelAttack();
    Super::Defeated(Source, Causer);
}

void ACelestDevGoblin::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if (GetNetMode() == NM_DedicatedServer || !GoblinBody)
        return;

    const double Now = CelestDebuffs::Now(this);
    const FVector Position = GetActorLocation();
    const double Delta = bHasVisualPosition ? FVector::Dist2D(Position, LastVisualPosition) : 0.;
    bHasVisualPosition = true;
    LastVisualPosition = Position;
    if (Delta > .45)
    {
        // The server moves arena fixtures at 100 ms intervals.
        const double Interval = LastVisualMoveAt < 0. ? .10 : FMath::Clamp(Now - LastVisualMoveAt, .075, .135);
        VisualSpeed = Delta < 65. ? static_cast<float>(Delta / Interval) : 0.f;
        LastVisualMoveAt = Now;
    }
    else if (Now - LastVisualMoveAt > .18)
        VisualSpeed = 0.f;

    const double AttackAge = Now - AttackStartedAt;
    const bool bAttacking = !bDead && AttackStartedAt >= 0. && AttackDuration > 0.f &&
        AttackAge >= 0. && AttackAge < AttackDuration && AttackAnimation;
    if (GetNetMode() == NM_Client)
    {
        const FVector Goal = Position - FVector(0, 0, 52);
        const FVector Current = GoblinBody->GetComponentLocation();
        const bool bSnap = bAttacking || FVector::DistSquared(Current, Goal) > FMath::Square(65.);
        GoblinBody->SetWorldLocation(bSnap ? Goal : FMath::VInterpTo(Current, Goal, Seconds, 15.f));
    }
    const bool bMoving = !bDead && !IsStunned() && VisualSpeed > 30.f;
    UAnimSequence* Desired = bAttacking ? AttackAnimation.Get() : !bMoving ? IdleAnimation.Get() :
        VisualSpeed > 215.f ? JogAnimation.Get() : WalkAnimation.Get();
    if (!Desired)
        return;
    auto* Instance = GoblinBody->GetSingleNodeInstance();
    if (!Instance || Instance->GetAnimationAsset() != Desired)
    {
        const bool bSwitchingGait = bMoving && !bAttacking && Instance &&
            (Instance->GetAnimationAsset() == WalkAnimation.Get() || Instance->GetAnimationAsset() == JogAnimation.Get());
        const float Phase = bSwitchingGait ? Instance->GetCurrentTime() / Instance->GetLength() : 0.f;
        GoblinBody->PlayAnimation(Desired, !bAttacking);
        if (bSwitchingGait)
            GoblinBody->SetPosition(Phase * Desired->GetPlayLength(), false);
        Instance = GoblinBody->GetSingleNodeInstance();
    }
    if (!Instance)
        return;
    if (bAttacking)
    {
        Instance->SetPlaying(false);
        Instance->SetPosition(Desired->GetPlayLength() * static_cast<float>(AttackAge / AttackDuration), false);
    }
    else
    {
        Instance->SetPlaying(!bDead);
        const float BaseSpeed = Desired == JogAnimation.Get() ? JogSpeed : WalkSpeed;
        Instance->SetPlayRate(bMoving ? FMath::Clamp(VisualSpeed / BaseSpeed, .60f, 1.30f) : 1.f);
    }
}
