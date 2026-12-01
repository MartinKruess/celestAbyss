#include "CelestMagicProjectile.h"
#include "CelestProjectileCollision.h"
#include "CelestCometStyle.h"
#include "CelestDruidSkillVisual.h"
#include "CelestDruidPresentation.h"
#include "CelestCreature.h"
#include "CelestCompanionActor.h"
#include "CelestCombatHit.h"
#include "CelestEnergyStrikeImpactVisual.h"
#include "CelestHerbalistVisual.h"
#include "CelestEnergyLoopVisual.h"
#include "CelestWaterSphereVisual.h"
#include "CelestPlayerState.h"
#include "CelestDevMap.h"
#include "CelestSpatialTargets.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Components/SphereComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SplineComponent.h"
#include "GameFramework/GameStateBase.h"
#include "Engine/DamageEvents.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr uint8 LuminosStyle = 10;
constexpr uint8 HolyCrossStyle = 11;
constexpr double LuminosSpeed = 400.;
constexpr double LuminosLifetime = 10.;
constexpr double LuminosRadius = 400.;
constexpr double LuminosWallLookAhead = 400.;
constexpr double LuminosGroundClearance = 100.;
constexpr double LuminosGroundProbeAhead = 125.;
constexpr float LuminosLightIntensity = 180.f;
constexpr float LuminosLightRadius = 320.f;

bool AttachEnergyLoop(AActor& Projectile)
{
    if (Projectile.FindComponentByClass<UNiagaraComponent>())
        return true;
    static TSoftObjectPtr<UNiagaraSystem> System{FSoftObjectPath(CelestEnergyLoop::SystemPath)};
    auto* Asset = System.LoadSynchronous();
    if (!Asset)
        return false;

    auto* Spline = NewObject<USplineComponent>(&Projectile);
    Spline->SetupAttachment(Projectile.GetRootComponent());
    const TArray<FVector> Points{FVector::ZeroVector, FVector(100., 0., 0.)};
    Spline->SetSplinePoints(Points, ESplineCoordinateSpace::Local);
    Spline->RegisterComponent();

    auto* Effect = NewObject<UNiagaraComponent>(&Projectile);
    Effect->SetAutoActivate(false);
    Effect->SetupAttachment(Spline);
    Effect->SetAsset(Asset);
    // The original emitters sample the moving socket at spawn. Their motes
    // retain the world-space flight history of the projectile.
    Effect->SetVariableFloat(TEXT("User.Progress"), 0.f);
    Effect->SetVariableBool(TEXT("User.withHead"), true);
    Effect->RegisterComponent();
    Effect->Activate(true);
    return true;
}
}
ACelestMagicProjectile::ACelestMagicProjectile()
{
    bReplicates=true; SetReplicateMovement(false); SetNetUpdateFrequency(60);
    PrimaryActorTick.bCanEverTick=true;
    Sphere=CreateDefaultSubobject<USphereComponent>(TEXT("ProjectileCollision")); SetRootComponent(Sphere);
    Sphere->InitSphereRadius(8); Sphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    CelestProjectileCollision::Configure(Sphere);
    Orb=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EnergyOrb")); Orb->SetupAttachment(Sphere);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if(Mesh.Succeeded()) Orb->SetStaticMesh(Mesh.Object);
    Orb->SetRelativeScale3D(FVector(CelestMagic::OrbScale)); Orb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Orb->SetCastShadow(false);Orb->SetAffectDistanceFieldLighting(false);
    CometHalo=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CometHalo"));CometHalo->SetupAttachment(Orb);
    if(Mesh.Succeeded())CometHalo->SetStaticMesh(Mesh.Object);
    CometHalo->SetRelativeScale3D(FVector(CelestMagic::CometHaloDiameterCm/CelestMagic::OrbDiameterCm));
    CometHalo->SetCollisionEnabled(ECollisionEnabled::NoCollision);CometHalo->SetCastShadow(false);CometHalo->SetAffectDistanceFieldLighting(false);
    CometTail=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CometTail"));CometTail->SetupAttachment(Sphere);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
    if(Cone.Succeeded())CometTail->SetStaticMesh(Cone.Object);
    CometTail->SetRelativeScale3D(FVector(.035,.035,CelestMagic::CometTailLengthCm/100.));
    CometTail->SetRelativeLocation(FVector(-CelestMagic::CometTailOffsetCm,0,0));
    CometTail->SetRelativeRotation(FRotationMatrix::MakeFromZ(-FVector::ForwardVector).Rotator());
    CometTail->SetCollisionEnabled(ECollisionEnabled::NoCollision);CometTail->SetCastShadow(false);CometTail->SetAffectDistanceFieldLighting(false);
    for(int32 I=0;I<3;++I)
    {
        auto* Spark=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("CometSpark%d"),I));Spark->SetupAttachment(Sphere);
        if(Mesh.Succeeded())Spark->SetStaticMesh(Mesh.Object);
        Spark->SetRelativeScale3D(FVector(.005));Spark->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Spark->SetCastShadow(false);Spark->SetAffectDistanceFieldLighting(false);CometSparks.Add(Spark);
    }
    InitialLifeSpan=4;
}
void ACelestMagicProjectile::BeginPlay()
{
    Super::BeginPlay();
    if(GetNetMode()!=NM_DedicatedServer)
    {
    if(auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Combat/Materials/M_AutoAttackCometCore.M_AutoAttackCometCore")))Orb->SetMaterial(0,Material);
    if(auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Combat/Materials/M_AutoAttackCometGlow.M_AutoAttackCometGlow"))) { CometHalo->SetMaterial(0,Material);for(const auto& Spark:CometSparks)Spark->SetMaterial(0,Material); }
    if(auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Combat/Materials/M_AutoAttackCometTail.M_AutoAttackCometTail")))CometTail->SetMaterial(0,Material);
        ApplyCometPalette();
    }
    PreviousVisualLocation=GetActorLocation();VisualDirection=GetActorForwardVector();
    if(GetInstigator()) Sphere->IgnoreActorWhenMoving(GetInstigator(),true);
}
void ACelestMagicProjectile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{ Super::GetLifetimeReplicatedProps(OutLifetimeProps); DOREPLIFETIME(ACelestMagicProjectile,Flight); }
void ACelestMagicProjectile::ApplyLaunch()
{
    if (Flight.VisualStyle == CelestHerbalist::BallStyle)
        Sphere->SetSphereRadius(CelestHerbalist::BallRadius);
    Path.Build(Flight.Origin,Flight.End,Flight.SurfaceNormal,Flight.Variant);SimulatedAge=0;Travelled=0;DepartureProgress=0;
    LastHomingDirection=(Flight.End-Flight.Origin).GetSafeNormal();ApplyCometPalette();
    if (Flight.VisualStyle == LuminosStyle)
        LuminosVisualRotation = LastHomingDirection.Rotation();
}
void ACelestMagicProjectile::Launch(const FVector& AimPoint,double Damage,uint8 Variant,FVector SurfaceNormal)
{
    if(!HasAuthority() || !FMath::IsFinite(Damage) || Damage<0 || Damage>1e12 || AimPoint.ContainsNaN() || SurfaceNormal.ContainsNaN()) return;
    CombatSource.Capture(GetInstigator());
    DamageSnapshot=Damage; LaunchOrigin=GetActorLocation(); LaunchTime=GetWorld()->GetTimeSeconds();
    if(const auto* Controller=GetInstigatorController())if(const auto* State=Controller->GetPlayerState<ACelestPlayerState>())AttackerLevelSnapshot=State->Progress.Level;
    Flight.Origin=LaunchOrigin; Flight.End=AimPoint; Flight.SurfaceNormal=SurfaceNormal;
    Flight.HomingTarget=nullptr;Flight.MaximumTravel=0;
    SetReplicateMovement(false);
    Flight.ServerTime=LaunchTime;
    Flight.Variant=Variant==CelestMagic::StraightFlightVariant ? Variant : Variant%3;
    Flight.bActive=true;
    ApplyLaunch(); SetLifeSpan(Path.Length/FlightSpeed()+.25); ForceNetUpdate();
    if (Flight.VisualStyle != LuminosStyle)
        UE_LOG(LogTemp,Display,TEXT("[CelestMagic] launch variant=%d origin=%s aim=%s speed=%.2fcm/s pathLength=%.2fcm flight=%.4fs damage=%.4f"),Flight.Variant,*LaunchOrigin.ToString(),*AimPoint.ToString(),FlightSpeed(),Path.Length,Path.Length/FlightSpeed(),DamageSnapshot);
}
void ACelestMagicProjectile::LaunchHoming(const FVector& AimPoint,AActor* Target,double Damage,double AttackRange,uint8 Variant,FVector SurfaceNormal,uint8 VisualStyle)
{
    if(!HasAuthority()||!IsValid(Target)||Target->GetWorld()!=GetWorld()||!FMath::IsFinite(AttackRange)||AttackRange<=0||AttackRange>1000000
        ||!FMath::IsFinite(Damage)||Damage<0||Damage>1e12||AimPoint.ContainsNaN()||SurfaceNormal.ContainsNaN())return;
    const uint8 HerbalistStyle = SourceSkillNumber == 57 ? CelestHerbalist::TargetedStyle :
                                SourceSkillNumber == 69 ? CelestHerbalist::BallStyle : 0;
    const bool bStraight = SourceSkillNumber==CelestDruidVisual::WindSlasher ||
                           SourceSkillNumber==CelestDruidVisual::WindShackles ||
                           SourceSkillNumber==CelestMagic::EnergyStrikeSkill ||
                           HerbalistStyle == CelestHerbalist::TargetedStyle;
    if (HerbalistStyle)
        Flight.VisualStyle = HerbalistStyle;
    Launch(AimPoint,Damage,bStraight ? CelestMagic::StraightFlightVariant : Variant,SurfaceNormal);
    Flight.VisualStyle = HerbalistStyle ? HerbalistStyle : FMath::Min<uint8>(VisualStyle, 3);
    if (SourceSkillNumber == CelestMagic::EnergyStrikeSkill && VisualStyle == CelestMagic::HealerEnergyStrikeStyle)
        Flight.VisualStyle = VisualStyle;
    if (SourceSkillNumber == CelestHealerIce::WaterSphereSkill && WaterCrystal && WaterCrystal->GetStaticMesh())
        Flight.VisualStyle = CelestMagic::WaterSphereStyle;
    if (SourceSkillNumber == CelestDruidVisual::WindSlasher)
        Flight.VisualStyle = CelestDruidVisual::WindProjectileStyle;
    if (SourceSkillNumber == CelestDruidVisual::WindShackles)
        Flight.VisualStyle = CelestDruidVisual::ShacklesProjectileStyle;
    if (SourceSkillNumber == 0 && !WaterCrystal && VisualStyle == CelestEnergyLoop::ProjectileStyle)
        Flight.VisualStyle = VisualStyle;
    ApplyCometPalette();
    Flight.HomingTarget=Target;Flight.MaximumTravel=AttackRange*CelestMagic::PursuitRangeMultiplier;
    SetReplicateMovement(true);SetLifeSpan(Flight.MaximumTravel/FlightSpeed()+.25);ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("[CelestMagic] homing target=%s normalRange=%.2fcm maxTravel=%.2fcm"),*GetNameSafe(Target),AttackRange,Flight.MaximumTravel);
}

double ACelestMagicProjectile::SpecializedSkillSpeed(double Fallback) const
{
    if (Flight.VisualStyle == CelestHerbalist::TargetedStyle)
        return 9000.;
    if (Flight.VisualStyle == CelestHerbalist::BallStyle)
        return 1550.;
    return Fallback;
}

void ACelestMagicProjectile::LaunchLuminos(FVector Direction, AActor* Target, double Damage)
{
    if (!HasAuthority() || Direction.IsNearlyZero())
        return;
    LuminosHeading = Direction.GetSafeNormal();
    LuminosAvoidWallUntil = 0.;
    Flight.VisualStyle = LuminosStyle;
    Launch(GetActorLocation() + LuminosHeading * (LuminosSpeed * LuminosLifetime), Damage,
           CelestMagic::StraightFlightVariant);
    LuminosTarget = Cast<ACelestCreature>(Target);
    SetReplicateMovement(true);
    SetLifeSpan(LuminosLifetime + .05);
    ForceNetUpdate();
    UE_LOG(LogTemp, Display, TEXT("[CelestLuminos] launched at %.0f cm/s, target=%s"), LuminosSpeed, *GetNameSafe(Target));
}

void ACelestMagicProjectile::LaunchHolyCross(FVector AimPoint, double Damage)
{
    Flight.VisualStyle = HolyCrossStyle;
    Launch(AimPoint, Damage, CelestMagic::StraightFlightVariant);
    ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::HolyCrossFlight, GetActorLocation(),
        FMath::Max(.01, Path.Length / FlightSpeed()), this);
}

void ACelestMagicProjectile::AdvanceLuminos(double EndAge)
{
    auto* World = GetWorld();
    auto* Caster = GetInstigator();
    const auto Accept = [&](ACelestCreature* Target)
    {
        if (!IsValid(Target) || !Target->IsAlive() || CelestDevMap::IsInTown(Target))
            return false;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(LuminosSight), false, this);
        Query.AddIgnoredActor(Caster);
        Query.AddIgnoredActor(Target);
        FHitResult Cover;
        return !World->LineTraceSingleByChannel(Cover, GetActorLocation(), Target->GetActorLocation(), ECC_Visibility, Query);
    };
    FCollisionObjectQueryParams Scenery(ECC_WorldStatic);
    Scenery.AddObjectTypesToQuery(ECC_WorldDynamic);
    TArray<FHitResult> SceneryHits;
    EndAge = FMath::Min(EndAge, LuminosLifetime);
    while (SimulatedAge < EndAge && !bImpacted)
    {
        const double Step = FMath::Min(EndAge - SimulatedAge, 1. / 60.);
        SimulatedAge += Step;
        const FVector Position = GetActorLocation();
        auto* Target = LuminosTarget.Get();
        if (SimulatedAge >= NextLuminosSearch)
        {
            NextLuminosSearch = SimulatedAge + .08;
            if (!Accept(Target))
            {
                Target = nullptr;
                double Best = FMath::Square(LuminosRadius);
                for (auto* Candidate : CelestSpatialTargets::Gather(World, Position, LuminosRadius))
                {
                    const double Distance = FVector::DistSquared(Position, Candidate->GetActorLocation());
                    if (Distance <= Best && Accept(Candidate))
                    {
                        Target = Candidate;
                        Best = Distance;
                    }
                }
                LuminosTarget = Target;
            }
        }
        const FVector ToTarget = Target ? Target->GetActorLocation() - Position : FVector::ZeroVector;
        FVector Horizontal = Target ? ToTarget.GetSafeNormal2D() : LuminosHeading.GetSafeNormal2D();
        if (SimulatedAge < LuminosAvoidWallUntil)
            Horizontal = LuminosWallHeading;
        if (Horizontal.IsNearlyZero())
            Horizontal = FRotator(0., LuminosHeading.Rotation().Yaw, 0.).Vector();

        FCollisionQueryParams Steering(SCENE_QUERY_STAT(LuminosSteering), false, this);
        Steering.AddIgnoredActor(Caster);
        Steering.AddIgnoredActor(Target);
        const auto TraceScenery = [&](FVector Start, FVector End, double Radius, FHitResult& Result)
        {
            SceneryHits.Reset();
            if (Radius > 0.)
                World->SweepMultiByObjectType(SceneryHits, Start, End, FQuat::Identity, Scenery,
                    FCollisionShape::MakeSphere(Radius), Steering);
            else
                World->LineTraceMultiByObjectType(SceneryHits, Start, End, Scenery, Steering);
            for (const auto& Hit : SceneryHits)
            {
                const auto* ObstacleActor = Hit.GetActor();
                const auto* Component = Hit.GetComponent();
                if (IsValid(ObstacleActor) && Component && Component->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block
                    && !Cast<ACelestCreature>(ObstacleActor) && !Cast<APawn>(ObstacleActor) && !Cast<ACelestCompanionActor>(ObstacleActor))
                {
                    Result = Hit;
                    return true;
                }
            }
            return false;
        };
        const auto FindGround = [&](FVector Sample, FHitResult& Ground)
        {
            return TraceScenery(Sample, Sample - FVector(0, 0, 350), 0., Ground) && Ground.ImpactNormal.Z >= .65;
        };
        FVector Desired = Target ? ToTarget.GetSafeNormal() : Horizontal;
        FHitResult Ground;
        const bool bHasGround = FindGround(Position, Ground);
        double TerrainSlope = 0.;
        if (bHasGround)
        {
            FHitResult Ahead;
            if (FindGround(Position + Horizontal * LuminosGroundProbeAhead, Ahead))
            {
                const double Rise = Ahead.ImpactPoint.Z - Ground.ImpactPoint.Z;
                // A tall ledge is an obstacle. Anticipate only continuous terrain slopes.
                if (FMath::Abs(Rise) < LuminosGroundProbeAhead * .75)
                    TerrainSlope = Rise / LuminosGroundProbeAhead;
            }
            double ClearanceGoal = LuminosGroundClearance;
            if (Target)
            {
                const double TargetClearance = FMath::Clamp(Target->GetActorLocation().Z - Ground.ImpactPoint.Z, 48., LuminosGroundClearance);
                const double Approach = 1. - FMath::Clamp(ToTarget.Size2D() / 160., 0., 1.);
                ClearanceGoal = FMath::Lerp(ClearanceGoal, TargetClearance, Approach);
            }
            FHitResult Ceiling;
            if (TraceScenery(Position, Position + FVector(0, 0, 150), 0., Ceiling) && Ceiling.ImpactNormal.Z < -.45)
            {
                const double RoomHeight = Ceiling.ImpactPoint.Z - Ground.ImpactPoint.Z;
                ClearanceGoal = FMath::Min(ClearanceGoal, FMath::Max(24., RoomHeight - 45.));
            }
            const double HeightError = Ground.ImpactPoint.Z + ClearanceGoal - Position.Z;
            Desired = (Horizontal + FVector::UpVector * FMath::Clamp(TerrainSlope + HeightError / 135., -.8, .8)).GetSafeNormal();
        }
        const auto Clearance = [&](FVector Direction, double Distance, bool bLookAhead = false, FHitResult* Surface = nullptr)
        {
            FVector Offset = Direction * Distance;
            if (bLookAhead && bHasGround)
            {
                // Follow the estimated slope without extrapolating a temporary dive for four metres.
                const double VerticalSlope = TerrainSlope * FVector::DotProduct(Direction, Horizontal);
                Offset.Z = VerticalSlope * Distance + (Direction.Z - VerticalSlope) * FMath::Min(Distance, 100.);
            }
            FHitResult Hit;
            const bool Blocked = TraceScenery(Position, Position + Offset, bLookAhead ? 24. : Sphere->GetScaledSphereRadius(), Hit);
            if (Surface)
                *Surface = Hit;
            const bool bLeavingOverlap = !bLookAhead && Hit.bStartPenetrating && FVector::DotProduct(Direction, Hit.Normal) > .1;
            return Blocked && !bLeavingOverlap ? Hit.Time * Distance : Distance;
        };
        const double LookAhead = Target ? FMath::Min(LuminosWallLookAhead, ToTarget.Size()) : LuminosWallLookAhead;
        FHitResult Obstacle;
        double Best = Clearance(Desired, LookAhead, true, &Obstacle);
        bool bAdjustingHeight = false;
        if (Best < LookAhead && FMath::Abs(Obstacle.ImpactNormal.Z) >= .45)
        {
            // Skim the floor or underside in the current direction. A vertical surface
            // normal calls for a change in height before considering a U-turn.
            const FVector Bypass = (Horizontal + FVector::UpVector * FMath::Sign(Obstacle.ImpactNormal.Z) * .72).GetSafeNormal();
            if (Clearance(Bypass, 60.) >= 60.)
            {
                Desired = Bypass;
                bAdjustingHeight = true;
            }
        }
        if (Best < LookAhead && !bAdjustingHeight)
        {
            const FVector Forward = Desired;
            bool bChoseWallHeading = false;
            for (const double Angle : {-35., 35., -65., 65., -90., 90., -135., 135., 180.})
            {
                const FVector Candidate = Forward.RotateAngleAxis(Angle, FVector::UpVector);
                const double Score = Clearance(Candidate, LookAhead, true) - FMath::Abs(Angle) * .65;
                if (Score > Best)
                {
                    Best = Score;
                    Desired = Candidate;
                    bChoseWallHeading = true;
                }
            }
            if (bChoseWallHeading)
            {
                LuminosWallHeading = Desired.GetSafeNormal2D();
                LuminosAvoidWallUntil = SimulatedAge + .35;
            }
        }
        LuminosHeading = FMath::RInterpConstantTo(LuminosHeading.Rotation(), Desired.Rotation(), Step, 215.).Vector();
        SetActorRotation(LuminosHeading.Rotation());
        const double Distance = LuminosSpeed * Step;
        if (Clearance(LuminosHeading, Distance) >= Distance && !MoveFlight(Position + LuminosHeading * Distance))
            return;
    }
}

void ACelestMagicProjectile::SetupLuminosVisual()
{
    if (!LuminosParts.IsEmpty())
        return;
    for (const TCHAR* Name : {TEXT("SM_LuminosBody"), TEXT("SM_LuminosLeft"), TEXT("SM_LuminosRight")})
    {
        auto* Piece = NewObject<UStaticMeshComponent>(this);
        Piece->SetupAttachment(GetRootComponent());
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetCastShadow(false);
        const FString AssetPath = FString::Printf(TEXT("/Game/Combat/VFX/LightmageSkills/%s.%s"), Name, Name);
        Piece->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *AssetPath));
        Piece->RegisterComponent();
        Piece->CreateDynamicMaterialInstance(0);
        LuminosParts.Add(Piece);
    }
    LuminosLight = NewObject<UPointLightComponent>(this);
    LuminosLight->SetupAttachment(GetRootComponent());
    LuminosLight->SetMobility(EComponentMobility::Movable);
    LuminosLight->SetCastShadows(false);
    LuminosLight->SetAttenuationRadius(LuminosLightRadius);
    LuminosLight->SetLightColor(FLinearColor(1., .67, .3));
    LuminosLight->SetIntensity(LuminosLightIntensity);
    LuminosLight->RegisterComponent();
}

void ACelestMagicProjectile::RenderLuminos(float DeltaSeconds)
{
    const FRotator Heading = GetActorRotation();
    const double Difference = FMath::FindDeltaAngleDegrees(LuminosVisualRotation.Yaw, Heading.Yaw);
    LuminosVisualRotation = FMath::RInterpTo(LuminosVisualRotation, Heading, DeltaSeconds, 22.);
    LuminosBank = FMath::FInterpTo(LuminosBank, FMath::Clamp(Difference * 4., -20., 20.), DeltaSeconds, 12.);
    LuminosFlapWeight = FMath::FInterpTo(LuminosFlapWeight, FMath::Abs(LuminosBank) > 5. ? 0. : 1., DeltaSeconds, 15.);
    const auto* State = GetWorld()->GetGameState();
    const double Now = State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
    const double Age = FMath::Max(0., Now - Flight.ServerTime);
    const double Phase = FMath::Fmod(Age, 1.12);
    const double Flap = Phase < .60 ? 31. * FMath::Sin(2. * PI * Phase * 5.) * LuminosFlapWeight : 0.;
    const double Fade = FMath::Clamp((LuminosLifetime - Age) / .6, 0., 1.);
    for (int32 I = 0; I < LuminosParts.Num(); ++I)
    {
        FRotator Pose = LuminosVisualRotation;
        Pose.Roll = LuminosBank + (I == 1 ? Flap : I == 2 ? -Flap : 0.);
        auto* Part = LuminosParts[I].Get();
        Part->SetWorldRotation(Pose);
        if (auto* Tint = Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0)))
        {
            if (I)
                Tint->SetScalarParameterValue(TEXT("Brightness"), .78 * Fade);
            else
                Tint->SetVectorParameterValue(TEXT("Tint"), FLinearColor(2.9, 1.26, .24) * Fade);
        }
    }
    if (LuminosLight)
        LuminosLight->SetIntensity(LuminosLightIntensity * Fade * Fade);
}
bool ACelestMagicProjectile::MoveFlight(const FVector& Destination)
{
    const FVector Previous=GetActorLocation();FHitResult Hit;
    Sphere->MoveComponent(Destination-Previous,GetActorQuat(),true,&Hit);
    Travelled+=FVector::Distance(Previous,GetActorLocation());
    if (!Hit.bBlockingHit)
        return true;
    if (Flight.VisualStyle == LuminosStyle)
    {
        const auto* Target = Cast<ACelestCreature>(Hit.GetActor());
        if (!IsValid(Target) || !Target->IsAlive() || CelestDevMap::IsInTown(Target))
            return true;
    }
    Impact(Hit);
    return false;
}
void ACelestMagicProjectile::AdvanceHoming(double EndAge)
{
    if(!HasAuthority()||!Flight.bActive||Flight.MaximumTravel<=0||bImpacted||IsActorBeingDestroyed())return;
    EndAge=FMath::Clamp(EndAge,0.,Flight.MaximumTravel/FlightSpeed());
    // Preserve the authored curved departure. After its final approach begins,
    // pursue the current actor position; the target may be a creature or a pawn.
    const double DepartureLength=Path.Distances.Num()>1?Path.Distances[Path.Distances.Num()-2]:0.;
    while(SimulatedAge<EndAge&&Travelled<Flight.MaximumTravel)
    {
        const double NextAge=FMath::Min(EndAge,SimulatedAge+1./120.);
        double Step=FMath::Min((NextAge-SimulatedAge)*FlightSpeed(),Flight.MaximumTravel-Travelled);SimulatedAge=NextAge;
        if(DepartureProgress<DepartureLength)
        {
            const double DepartureStep=FMath::Min(Step,DepartureLength-DepartureProgress);
            DepartureProgress+=DepartureStep;Step-=DepartureStep;
            if(!MoveFlight(Path.AtDistance(DepartureProgress)))return;
        }
        if(Step>UE_DOUBLE_SMALL_NUMBER)
        {
            if(IsValid(Flight.HomingTarget)&&!Flight.HomingTarget->IsActorBeingDestroyed())
            {
                const FVector Direction=(Flight.HomingTarget->GetActorLocation()-GetActorLocation()).GetSafeNormal();
                if(!Direction.IsNearlyZero())LastHomingDirection=Direction;
            }
            const double Distance=FMath::Min(Step,FMath::Max(0.,Flight.MaximumTravel-Travelled));
            if(!MoveFlight(GetActorLocation()+LastHomingDirection*Distance))return;
        }
    }
    if(Travelled>=Flight.MaximumTravel-1e-6||SimulatedAge>=Flight.MaximumTravel/FlightSpeed())
    {
        UE_LOG(LogTemp,Display,TEXT("[CelestMagic] range_expired position=%s traveled=%.2fcm maxTravel=%.2fcm"),*GetActorLocation().ToString(),Travelled,Flight.MaximumTravel);
        Destroy();
    }
}
void ACelestMagicProjectile::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if (Flight.bActive && Flight.VisualStyle == LuminosStyle)
    {
        if (HasAuthority() && !bImpacted)
            AdvanceLuminos(GetWorld()->GetTimeSeconds() - Flight.ServerTime);
        if (GetNetMode() != NM_DedicatedServer && !IsActorBeingDestroyed())
            RenderLuminos(Seconds);
        return;
    }
    if(GetNetMode()!=NM_DedicatedServer &&
       !WindSlasherFlight.IsValid())
        UpdateCometVisual();
    if(!Flight.bActive || bImpacted) return;
    if(Flight.MaximumTravel>0)
    {
        // Homing position is authoritative and replicated; clients do not chase
        // their own potentially delayed copy of the moving target.
        if(HasAuthority())AdvanceHoming(GetWorld()->GetTimeSeconds()-Flight.ServerTime);
        return;
    }
    double Now=GetWorld()->GetTimeSeconds();
    if(!HasAuthority()) if(auto* State=GetWorld()->GetGameState()) Now=State->GetServerWorldTimeSeconds();
    const double EndAge=FMath::Clamp(Now-Flight.ServerTime,0.,Path.Length/FlightSpeed());
    if(!HasAuthority())
    {
        SetActorLocation(Path.AtDistance(EndAge*FlightSpeed()),false);
        return;
    }
    // Sweep small sections of the actual curve, including after a slow frame.
    while(SimulatedAge<EndAge && !bImpacted)
    {
        SimulatedAge=FMath::Min(EndAge,SimulatedAge+1./120.);
        const FVector Next=Path.AtDistance(SimulatedAge*FlightSpeed());
        if(!MoveFlight(Next))return;
    }
    if(SimulatedAge>=Path.Length/FlightSpeed())
    {
        if (Flight.VisualStyle == HolyCrossStyle)
            ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::HolyCrossImpact, GetActorLocation(), .60);
        UE_LOG(LogTemp,Display,TEXT("[CelestMagic] no_hit endpoint=%s traveled=%.2fcm elapsed=%.4fs"),*GetActorLocation().ToString(),Path.Length,Now-LaunchTime);
        Destroy();
    }
}
void ACelestMagicProjectile::ApplyCometPalette()
{
    if(GetNetMode()==NM_DedicatedServer)return;
    const bool bShowCrystal = Flight.bActive && Flight.VisualStyle == CelestMagic::WaterSphereStyle && WaterCrystal;
    if (WaterCrystal)
    {
        WaterCrystal->SetVisibility(bShowCrystal);
        if (bShowCrystal)
            CelestHealerIce::ApplyPack(WaterCrystal->CreateDynamicMaterialInstance(0), 3, 7);
    }
    const bool bEnergyLoop = Flight.bActive && Flight.VisualStyle == CelestEnergyLoop::ProjectileStyle;
    const bool bHasEnergyLoop = bEnergyLoop && AttachEnergyLoop(*this);
    const bool bHerbalist = Flight.bActive && (Flight.VisualStyle == CelestHerbalist::TargetedStyle ||
                                             Flight.VisualStyle == CelestHerbalist::BallStyle);
    if (bHerbalist && !HerbalistFlight.IsValid())
        HerbalistFlight = ACelestHerbalistVisual::Show(*GetWorld(),
            Flight.VisualStyle == CelestHerbalist::BallStyle ? EHerbalistLook::BallFlight : EHerbalistLook::TargetedBolt,
            Flight.Origin, 3., this, Flight.End, false);
    if (Flight.bActive && Flight.VisualStyle == CelestDruidVisual::WindProjectileStyle && !WindSlasherFlight.IsValid())
    {
        const AGameStateBase* State = GetWorld()->GetGameState();
        const double Now = State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
        WindSlasherFlight = ACelestDruidSkillVisual::WindFlight(*this, LastHomingDirection,
            FMath::Max(0., Now - Flight.ServerTime));
    }
    const bool bShowComet = Flight.bActive && !bShowCrystal && !bHasEnergyLoop && !bHerbalist &&
        !WindSlasherFlight.IsValid() && Flight.VisualStyle != CelestDruidVisual::ShacklesProjectileStyle &&
        Flight.VisualStyle != LuminosStyle && Flight.VisualStyle != HolyCrossStyle;
    if (Flight.bActive && Flight.VisualStyle == LuminosStyle)
        SetupLuminosVisual();
    Orb->SetVisibility(bShowComet, true);
    CometTail->SetVisibility(bShowComet || bHasEnergyLoop);
    for (UStaticMeshComponent* Spark : CometSparks)
        Spark->SetVisibility(bShowComet);
    if (bHasEnergyLoop)
    {
        CelestMagic::TintComet(*CometTail, FLinearColor(.005f, .62f, .83f), FLinearColor(.13f, .95f, 1.2f));
        CometTail->SetRelativeScale3D(FVector(.031, .031, .72));
        return;
    }
    if (!bShowComet)
        return;
    if (Flight.VisualStyle == CelestMagic::HealerEnergyStrikeStyle)
    {
        const FLinearColor HaloHot(.96f,.54f,.09f);
        CelestMagic::TintComet(*Orb,FLinearColor(.88f,.70f,.28f),CelestMagic::StrikeWhite);
        CelestMagic::TintComet(*CometHalo,CelestMagic::StrikeGold,HaloHot);
        CelestMagic::TintComet(*CometTail,CelestMagic::StrikeGold,FLinearColor(.43f,.23f,.022f));
        CometHalo->SetRelativeScale3D(FVector(1.65,1.33,1.33));
        CometTail->SetRelativeScale3D(FVector(.064,.064,.29));
        for (UStaticMeshComponent* Spark : CometSparks)
            CelestMagic::TintComet(*Spark,CelestMagic::StrikeGold,HaloHot);
        return;
    }
    const uint8 CometStyle = bEnergyLoop ? 3 :
        Flight.VisualStyle == CelestDruidVisual::WindProjectileStyle ? 0 : Flight.VisualStyle;
    CelestMagic::ApplyCometStyle(Orb,CometStyle,TEXT("Core"));CelestMagic::ApplyCometStyle(CometHalo,CometStyle,TEXT("Glow"));CelestMagic::ApplyCometStyle(CometTail,CometStyle,TEXT("Tail"));
    for(const auto& Spark:CometSparks)CelestMagic::ApplyCometStyle(Spark,CometStyle,TEXT("Glow"));
}
void ACelestMagicProjectile::UpdateCometVisual()
{
    const FVector Current=GetActorLocation(),Movement=Current-PreviousVisualLocation;
    if(Movement.SizeSquared()>.0001)VisualDirection=Movement.GetSafeNormal();
    PreviousVisualLocation=Current;
    if (Flight.VisualStyle == CelestEnergyLoop::ProjectileStyle && !Orb->IsVisible())
    {
        CometTail->SetWorldLocation(Current-VisualDirection*35.);
        CometTail->SetWorldRotation(FRotationMatrix::MakeFromZ(-VisualDirection).Rotator());
        return;
    }
    if (Flight.VisualStyle == CelestMagic::WaterSphereStyle && WaterCrystal)
    {
        const double Distance = FVector::Distance(Flight.Origin, Current);
        const double Progress = FMath::Min(1., Distance / 42.);
        const double Stretch = FMath::Lerp(1., CelestHealerIce::FlightStretch, Progress);
        const double Front = CelestHealerIce::CrystalFront(*WaterCrystal) * Stretch - Sphere->GetScaledSphereRadius();
        WaterCrystal->SetWorldLocation(Current - VisualDirection * Front * Progress);
        FRotator Rotation = VisualDirection.Rotation();
        Rotation.Roll = FMath::Fmod(325. * Distance / FlightSpeed(), 360.);
        WaterCrystal->SetWorldRotation(Rotation);
        WaterCrystal->SetRelativeScale3D(FVector(Stretch, 1., 1.));
        return;
    }
    // Orient only the cosmetic tail. Never resize registered Lumen primitives.
    const double TailOffset = Flight.VisualStyle == CelestMagic::HealerEnergyStrikeStyle ? 4.0 : CelestMagic::CometTailOffsetCm * VisualScale;
    CometTail->SetWorldLocation(Current-VisualDirection*TailOffset);
    CometTail->SetWorldRotation(FRotationMatrix::MakeFromZ(-VisualDirection).Rotator());
    FVector Side=FVector::CrossProduct(VisualDirection,FVector::UpVector).GetSafeNormal();
    if(Side.IsNearlyZero())Side=FVector::RightVector;
    const FVector Up=FVector::CrossProduct(Side,VisualDirection).GetSafeNormal();
    for(int32 I=0;I<CometSparks.Num();++I)
    {
        const double Phase=FMath::Frac(GetWorld()->GetTimeSeconds()*2.2+I/3.);
        const double Angle=Phase*5.+I*2.094;
        const double Radius=(1.1+.8*Phase)*VisualScale;
        CometSparks[I]->SetWorldLocation(Current-VisualDirection*((2.+2.7*Phase)*VisualScale)+(Side*FMath::Cos(Angle)+Up*FMath::Sin(Angle))*Radius);
    }
}
void ACelestMagicProjectile::Impact(const FHitResult& Hit)
{
    if(!HasAuthority() || bImpacted) return; bImpacted=true;
    const double Elapsed=GetWorld()->GetTimeSeconds()-LaunchTime;
    const double Distance=FVector::Distance(LaunchOrigin,Hit.Location);
    double Applied=0;
    if(auto* Target=Cast<ACelestCreature>(Hit.GetActor()))
    {
        auto Event=CelestCombat::HitEvent({0,DamageSnapshot},AttackerLevelSnapshot);Event.SkillNumber=SourceSkillNumber;Event.Debuffs=DebuffEffects;Event.HitEffects=HitEffects;
        Event.PassiveSource=PassiveSource;Event.PassiveActionId=PassiveActionId;
        const bool bEnergyStrike = Flight.VisualStyle == CelestMagic::HealerEnergyStrikeStyle;
        if (bEnergyStrike)
            Event.ResolvedOutcome = MakeShared<CelestCombat::FHitOutcome>();
        CombatSource.Apply(Event);
        Applied=Target->TakeDamage(static_cast<float>(DamageSnapshot),Event,CombatSource.ActiveController(),this);
        if (bEnergyStrike && Applied > 0)
            ACelestEnergyStrikeImpactVisual::AtImpact(*GetWorld(), Hit.ImpactPoint, LastHomingDirection,
                                                      Event.ResolvedOutcome->bCritical);
        if (Applied > 0 && Flight.VisualStyle == CelestDruidVisual::WindProjectileStyle)
            ACelestDruidSkillVisual::WindImpact(*GetWorld(), Hit.ImpactPoint, LastHomingDirection);
        if (Applied > 0 && !Target->bDead && SourceSkillNumber == CelestDruidVisual::WindShackles)
        {
            const auto* Slow = DebuffEffects.FindByPredicate([](const auto& Effect)
            {
                return Effect.Key == TEXT("wind-shackles-attack-speed");
            });
            if (Slow && Slow->Seconds > 0.)
                ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::ShacklesGrip,
                    ACelestDruidPresentation::Ground(*Target), Slow->Seconds, Target);
        }
    }
    UE_LOG(LogTemp,Display,TEXT("[CelestMagic] impact variant=%d actor=%s position=%s distance=%.2fcm traveled=%.2fcm elapsed=%.4fs applied=%.4f"),Flight.Variant,*GetNameSafe(Hit.GetActor()),*Hit.Location.ToString(),Distance,Travelled,Elapsed,Applied);
    if (Flight.VisualStyle == CelestMagic::WaterSphereStyle)
        ACelestWaterSphereVisual::Shatter(*GetWorld(), Hit.ImpactPoint, LastHomingDirection);
    if (Flight.VisualStyle == HolyCrossStyle)
        ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::HolyCrossImpact, Hit.ImpactPoint, .60);
    if (Flight.VisualStyle == CelestHerbalist::BallStyle)
        ACelestHerbalistVisual::Show(*GetWorld(), EHerbalistLook::BallImpact, Hit.ImpactPoint, .16);
    if (Flight.VisualStyle == CelestHerbalist::TargetedStyle)
    {
        ACelestHerbalistVisual::Show(*GetWorld(), EHerbalistLook::TargetedBolt, LaunchOrigin, .145, nullptr, Hit.ImpactPoint);
        ACelestHerbalistVisual::Show(*GetWorld(), EHerbalistLook::Spark, Hit.ImpactPoint, .18);
    }
    Destroy();
}

ACelestSkillProjectile::ACelestSkillProjectile() { ConfigureLargeSkillVisual(); }
void ACelestMagicProjectile::ConfigureLargeSkillVisual()
{
    WaterCrystal = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WaterCrystal"));
    WaterCrystal->SetupAttachment(Sphere);
    ACelestWaterSphereVisual::ConfigureCrystal(*WaterCrystal);
    WaterCrystal->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    WaterCrystal->SetGenerateOverlapEvents(false);
    WaterCrystal->SetCanEverAffectNavigation(false);
    WaterCrystal->SetCastShadow(false);
    WaterCrystal->SetAffectDistanceFieldLighting(false);
    WaterCrystal->SetVisibility(false);
    VisualScale=2.;
    Orb->SetRelativeScale3D(FVector(CelestMagic::OrbScale*VisualScale));
    CometTail->SetRelativeScale3D(CometTail->GetRelativeScale3D()*VisualScale);
    CometTail->SetRelativeLocation(CometTail->GetRelativeLocation()*VisualScale);
    for(const auto& Spark:CometSparks)Spark->SetRelativeScale3D(Spark->GetRelativeScale3D()*VisualScale);
}
