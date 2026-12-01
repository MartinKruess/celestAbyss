#include "CelestBatchArea.h"
#include "CelestHerbalistVisual.h"
#include "CelestArrowProjectile.h"
#include "CelestHealerIceVisual.h"
#include "CelestHealerSkillVisual.h"
#include "CelestLightSword.h"
#include "CelestDruidPresentation.h"
#include "CelestHealingVisual.h"
#include "CelestButcherPresentation.h"
#include "CelestSpatialTargets.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestSkillDamage.h"
#include "CelestCombatHit.h"
#include "CelestCombatRange.h"
#include "CelestPhysicalArea.h"
#include "CelestDevMap.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Net/UnrealNetwork.h"
namespace
{
double N(const TSharedPtr<FJsonObject> &P, const TCHAR *K, double Default = 0)
{
    double V;
    return P->TryGetNumberField(K, V) ? V : Default;
}
bool B(const TSharedPtr<FJsonObject> &P, const TCHAR *K)
{
    bool V;
    return P->TryGetBoolField(K, V) && V;
}
FString S(const TSharedPtr<FJsonObject> &P, const TCHAR *K)
{
    FString V;
    P->TryGetStringField(K, V);
    return V;
}
TSharedPtr<FJsonObject> Read(const FString &Text)
{
    TSharedPtr<FJsonObject> P;
    FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), P);
    return P;
}
FCelestAreaPlan CompileAreaPlan(const TSharedPtr<FJsonObject> &Json, int32 Number)
{
    FCelestAreaPlan Out;
    Out.Radius = N(Json, TEXT("radius"));
    Out.MagicalBaseDamage = N(Json, TEXT("magicalBaseDamage"));
    Out.InnerRadius = N(Json, TEXT("innerRadius"));
    Out.Length = N(Json, TEXT("length"));
    Out.Width = N(Json, TEXT("width"));
    Out.Angle = N(Json, TEXT("angle"));
    Out.Duration = N(Json, TEXT("duration"));
    Out.MaxTargets = N(Json, TEXT("maxTargets"));
    Out.Threat = N(Json, TEXT("threat"));
    Out.HealthFraction = N(Json, TEXT("healthFraction"));
    Out.HealFraction = N(Json, TEXT("healFraction"));
    Out.FollowSpeed = N(Json, TEXT("followSpeed"));
    Out.PullRadius = N(Json, TEXT("pullRadius"));
    Out.AlliedMagicBonus = N(Json, TEXT("alliedMagicBonus"));
    Out.FieldIntelligence = N(Json, TEXT("fieldIntelligence"));
    Out.FieldStartSeconds = N(Json, TEXT("fieldStartSeconds"));
    Out.SacrificeMultiplier = N(Json, TEXT("sacrificeMultiplier"));
    Out.Knockback = N(Json, TEXT("knockback"));
    Out.bRandom = B(Json, TEXT("random"));
    Out.bGroupTargets = B(Json, TEXT("groupTargets"));
    Out.bAttackUsesMagic = B(Json, TEXT("attackUsesMagic"));
    Out.bResourceGate = B(Json, TEXT("resourceGate"));
    Out.Shape = S(Json, TEXT("shape"));
    Out.Center = S(Json, TEXT("center"));
    for (const auto &Value : Json->GetArrayField(TEXT("phases")))
    {
        const auto Item = Value->AsObject();
        FCelestAreaPhase Entry;
        Entry.At = N(Item, TEXT("at"));
        Entry.Base = N(Item, TEXT("base"));
        Entry.Multiplier = N(Item, TEXT("multiplier"), 1);
        Entry.bPhysical = B(Item, TEXT("physical"));
        Entry.bAttack = B(Item, TEXT("attack"));
        Entry.Mode = S(Item, TEXT("mode"));
        Out.Phases.Add(Entry);
    }
    for (const auto &Value : Json->GetArrayField(TEXT("effects")))
    {
        const auto Item = Value->AsObject();
        FCelestAreaEffect Entry;
        Entry.Value = N(Item, TEXT("value"));
        Entry.Seconds = N(Item, TEXT("seconds"));
        Entry.Stack = N(Item, TEXT("stack"));
        Entry.Cap = N(Item, TEXT("cap"));
        Entry.bAura = B(Item, TEXT("aura"));
        Entry.Key = S(Item, TEXT("key"));
        Entry.Kind = S(Item, TEXT("kind"));
        Entry.Stat = S(Item, TEXT("stat"));
        Out.Effects.Add(Entry);
    }
    const TSharedPtr<FJsonObject> *Splinters;
    if (Json->TryGetObjectField(TEXT("splinters"), Splinters))
    {
        Out.Splinters.Depth = N(*Splinters, TEXT("depth"));
        Out.Splinters.Near = N(*Splinters, TEXT("near"));
        Out.Splinters.Far = N(*Splinters, TEXT("far"));
        Out.Splinters.Fraction = N(*Splinters, TEXT("fraction"));
        Out.Splinters.Max = int32(N(*Splinters, TEXT("max")));
    }
    if (Out.PullRadius > 0)
    {
        const auto &Zones = Json->GetArrayField(TEXT("pullZones"));
        const auto &Speeds = Json->GetArrayField(TEXT("pullSpeeds"));
        for (int32 I = 0; I < Zones.Num(); ++I)
            Out.PullZones.Add({Zones[I]->AsNumber(), Speeds[I]->AsNumber()});
    }
    Out.bFollowCaster = Number == 99;
    Out.bPlatform = Number == 258;
    Out.bSnapshotFirstPulse = Number == 48 || Number == 212;
    return Out;
}
bool Known(int32 N)
{
    for (int32 V : {8, 9, 31, 40, 48, 56, 62, 99, 101, 106, 109, 110, 112, 117, 118, 127, 180, 211, 212, 213, 216, 217, 219, 227, 235, 239, 256, 258})
        if (N == V)
            return true;
    return false;
}
void Shuffle(TArray<ACelestCreature *> &Targets)
{
    for (int32 I = Targets.Num() - 1; I > 0; --I)
        Targets.Swap(I, FMath::RandRange(0, I));
}
FCollisionQueryParams AreaVisibilityQuery(UWorld *World, const AActor *Area, const AActor *Caster)
{
    FCollisionQueryParams Query(SCENE_QUERY_STAT(CelestBatchArea), false);
    Query.AddIgnoredActor(Area);
    Query.AddIgnoredActor(Caster);
    const auto *Field = Cast<ACelestBatchArea>(Area);
    const FVector Center = Field ? Field->AreaCenter() : Area->GetActorLocation();
    double Radius =
        Field ? FMath::Max(Field->Execution.Radius, Field->Execution.Length + Field->Execution.Width) : 1000;
    if (Field && Field->Primary.IsValid())
        Radius = FMath::Max(Radius, FVector::Dist(Center, Field->Primary->GetActorLocation()) +
                                        Field->Execution.Splinters.SearchRadius());
    CelestSpatialTargets::IgnoreCombatants(World, Center, Center,
                                           FVector(FMath::Max(1., Radius), FMath::Max(1., Radius), 1000), Query);
    return Query;
}
bool VisibleFromArea(UWorld *World, FVector Center, const AActor *Target, const FCollisionQueryParams &Query)
{
    FHitResult Hit;
    return !World->LineTraceSingleByChannel(Hit, Center, Target->GetActorLocation(), ECC_Visibility, Query);
}
} // namespace
bool CelestBatchArea::Validate(const TSharedPtr<FJsonObject> &P, int32 Number)
{
    if (!P.IsValid() || !Known(Number) || N(P, TEXT("version")) != 1 || N(P, TEXT("number")) != Number)
        return false;
    for (const TCHAR *K :
         {TEXT("radius"), TEXT("length"), TEXT("width"), TEXT("angle"), TEXT("maxTargets"), TEXT("followSpeed"),
          TEXT("duration"), TEXT("healFraction"), TEXT("healthFraction"), TEXT("knockback"), TEXT("threat")})
    {
        double V;
        if (!P->TryGetNumberField(K, V) || !FMath::IsFinite(V) || V < 0 || V > 1e9)
            return false;
    }
    if (N(P, TEXT("radius")) > 5000 || N(P, TEXT("length")) > 5000 || N(P, TEXT("width")) > 5000 ||
        N(P, TEXT("angle")) > 180 || N(P, TEXT("maxTargets")) > 100 || N(P, TEXT("duration")) > 120 ||
        N(P, TEXT("healthFraction")) >= 1 || N(P, TEXT("healFraction")) > 1 || N(P, TEXT("followSpeed")) > 2)
        return false;
    if (S(P, TEXT("shape")) != TEXT("circle") && S(P, TEXT("shape")) != TEXT("rectangle") &&
        S(P, TEXT("shape")) != TEXT("cone"))
        return false;
    if (S(P, TEXT("center")) != TEXT("caster") && S(P, TEXT("center")) != TEXT("selectedTarget") &&
        S(P, TEXT("center")) != TEXT("skillCenter"))
        return false;
    if (P->HasField(TEXT("magicalBaseDamage")))
    {
        double Magic;
        if ((Number != CelestButcher::ShockwaveSkill && Number != 212) ||
            !P->TryGetNumberField(TEXT("magicalBaseDamage"), Magic) || !FMath::IsFinite(Magic) ||
            Magic < 0. || Magic > 1e9)
            return false;
    }
    const TArray<TSharedPtr<FJsonValue>> *Phases;
    if (!P->TryGetArrayField(TEXT("phases"), Phases) || Phases->IsEmpty() || Phases->Num() > 64)
        return false;
    if (Number == 101)
    {
        double Intelligence = 0., FieldStart = 0.;
        if (!P->TryGetNumberField(TEXT("fieldIntelligence"), Intelligence) || !FMath::IsFinite(Intelligence) ||
            Intelligence < 13. || Intelligence > 17.5 ||
            !P->TryGetNumberField(TEXT("fieldStartSeconds"), FieldStart) || !FMath::IsNearlyEqual(FieldStart, .52) ||
            !FMath::IsNearlyEqual(N(P, TEXT("radius")), 750.) || N(P, TEXT("duration")) < 10.5 ||
            N(P, TEXT("duration")) > 30.53 || Phases->Num() != 1)
            return false;
    }
    else if (P->HasField(TEXT("fieldIntelligence")) || P->HasField(TEXT("fieldStartSeconds")))
        return false;
    double Previous = -1;
    for (const auto &V : *Phases)
    {
        const TSharedPtr<FJsonObject> *Q;
        if (!V->TryGetObject(Q))
            return false;
        for (const TCHAR *K : {TEXT("at"), TEXT("base"), TEXT("multiplier")})
        {
            double X;
            if (!(*Q)->TryGetNumberField(K, X) || !FMath::IsFinite(X) || X < 0 || X > 1e9)
                return false;
        }
        if (N(*Q, TEXT("at")) < Previous || N(*Q, TEXT("at")) > 120)
            return false;
        Previous = N(*Q, TEXT("at"));
        bool Flag;
        if (!(*Q)->TryGetBoolField(TEXT("physical"), Flag) || !(*Q)->TryGetBoolField(TEXT("attack"), Flag))
            return false;
        const auto Mode = S(*Q, TEXT("mode"));
        if (Number == 101 && (Mode != TEXT("primary") || B(*Q, TEXT("physical")) ||
                              !FMath::IsNearlyEqual(N(*Q, TEXT("at")), .38)))
            return false;
        if (Mode == TEXT("plate") && Number != 256)
            return false;
        if (Mode != TEXT("area") && Mode != TEXT("primary") && Mode != TEXT("plate"))
            return false;
    }
    const TArray<TSharedPtr<FJsonValue>> *Effects;
    if (!P->TryGetArrayField(TEXT("effects"), Effects) || Effects->Num() > 16)
        return false;
    for (const auto &V : *Effects)
    {
        const TSharedPtr<FJsonObject> *E;
        if (!V->TryGetObject(E))
            return false;
        for (const TCHAR *K : {TEXT("value"), TEXT("seconds"), TEXT("stack"), TEXT("cap")})
        {
            double X;
            if (!(*E)->TryGetNumberField(K, X) || !FMath::IsFinite(X) || X < 0 || X > 1e9)
                return false;
        }
    }
    if ((Number == 109 || Number == 127 || Number == 180) && !B(P, TEXT("resourceGate")))
        return false;
    if (Number == 118 || P->HasField(TEXT("pullRadius")))
    {
        double Radius;
        if (!P->TryGetNumberField(TEXT("pullRadius"), Radius) || !FMath::IsFinite(Radius) || Radius <= 0 ||
            Radius > 5000)
            return false;
        const TArray<TSharedPtr<FJsonValue>> *Zones, *Speeds;
        if (!P->TryGetArrayField(TEXT("pullZones"), Zones) || !P->TryGetArrayField(TEXT("pullSpeeds"), Speeds) ||
            Zones->IsEmpty() || Zones->Num() > 16 || Zones->Num() != Speeds->Num())
            return false;
        double Last = 0;
        for (int32 I = 0; I < Zones->Num(); ++I)
        {
            double Boundary, Speed;
            if (!(*Zones)[I]->TryGetNumber(Boundary) || !(*Speeds)[I]->TryGetNumber(Speed) ||
                !FMath::IsFinite(Boundary) || Boundary <= Last || Boundary > 1 || !FMath::IsFinite(Speed) ||
                Speed < 0 || Speed > 2)
                return false;
            Last = Boundary;
        }
        if (Last != 1)
            return false;
    }
    if (Number == 256)
    {
        const TSharedPtr<FJsonObject> *SP;
        if (!P->TryGetObjectField(TEXT("splinters"), SP))
            return false;
        for (const TCHAR *K : {TEXT("near"), TEXT("far"), TEXT("depth"), TEXT("max"), TEXT("fraction")})
        {
            double V;
            if (!(*SP)->TryGetNumberField(K, V) || !FMath::IsFinite(V) || V <= 0 || V > 5000)
                return false;
        }
        const double Maximum = N(*SP, TEXT("max"));
        if (N(*SP, TEXT("fraction")) > 1 || Maximum > 100 || Maximum != FMath::FloorToDouble(Maximum))
            return false;
    }
    return true;
}
bool CelestBatchArea::Contains(const FCelestAreaPlan &P, FVector Center, FVector Forward, FVector Position)
{
    const FVector D = Position - Center;
    const double X = FVector::DotProduct(D, Forward.GetSafeNormal2D()),
                 Y = FVector::DotProduct(D, FVector::CrossProduct(FVector::UpVector, Forward.GetSafeNormal2D()));
    if (FMath::Abs(D.Z) > 250)
        return false;
    if (P.Shape == TEXT("rectangle"))
        return X >= 0 && X <= P.Length && FMath::Abs(Y) <= P.Width * .5;
    if (D.SizeSquared2D() > FMath::Square(P.Radius) || D.SizeSquared2D() < FMath::Square(P.InnerRadius))
        return false;
    return P.Shape != TEXT("cone") || D.IsNearlyZero() ||
           X >= D.Size2D() * FMath::Cos(FMath::DegreesToRadians(P.Angle));
}
bool CelestBatchArea::Contains(const TSharedPtr<FJsonObject> &Json, FVector Center, FVector Forward, FVector Position)
{
    if (!Json.IsValid())
        return false;
    FCelestAreaPlan Plan;
    Plan.Radius = N(Json, TEXT("radius"));
    Plan.InnerRadius = N(Json, TEXT("innerRadius"));
    Plan.Length = N(Json, TEXT("length"));
    Plan.Width = N(Json, TEXT("width"));
    Plan.Angle = N(Json, TEXT("angle"));
    Plan.Duration = N(Json, TEXT("duration"));
    Plan.MaxTargets = N(Json, TEXT("maxTargets"));
    Plan.Threat = N(Json, TEXT("threat"));
    Plan.HealthFraction = N(Json, TEXT("healthFraction"));
    Plan.HealFraction = N(Json, TEXT("healFraction"));
    Plan.FollowSpeed = N(Json, TEXT("followSpeed"));
    Plan.PullRadius = N(Json, TEXT("pullRadius"));
    Plan.AlliedMagicBonus = N(Json, TEXT("alliedMagicBonus"));
    Plan.SacrificeMultiplier = N(Json, TEXT("sacrificeMultiplier"));
    Plan.Knockback = N(Json, TEXT("knockback"));
    Plan.bRandom = B(Json, TEXT("random"));
    Plan.bGroupTargets = B(Json, TEXT("groupTargets"));
    Plan.bAttackUsesMagic = B(Json, TEXT("attackUsesMagic"));
    Plan.bResourceGate = B(Json, TEXT("resourceGate"));
    Plan.Shape = S(Json, TEXT("shape"));
    Plan.Center = S(Json, TEXT("center"));
    return Contains(Plan, Center, Forward, Position);
}
ACelestBatchArea::ACelestBatchArea()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = .05f;
    SetReplicates(false);
    PlatformMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Platform"));
    RootComponent = PlatformMesh;
    PlatformMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PlatformMesh->SetVisibility(false);
}
bool ACelestBatchArea::Initialize(ACelestCharacter *C, ACelestCreature *T, int32 Num, const FCelestProjectileRank &R,
                                  const TSharedPtr<FJsonObject> &P, double Sacrificed, double ManaSpent,
                                  TOptional<FVector> LockedGround)
{
    if (!HasAuthority() || !IsValid(C) || !CelestBatchArea::Validate(P, Num) ||
        (S(P, TEXT("center")) != TEXT("caster") && !IsValid(T)))
        return false;
    auto *State = C->GetPlayerState<ACelestPlayerState>();
    if (!State)
        return false;
    Caster = C;
    Primary = T;
    Number = Num;
    Rank = R;
    Execution = CompileAreaPlan(P, Num);
    SacrificedHealth = Sacrificed;
    SacrificedMana = ManaSpent;
    LifeId = State->CombatLifeId;
    ActionId = State->BeginTargetPassiveAction(Num);
    StartedAt = GetWorld()->GetTimeSeconds();
    if (Execution.bFollowCaster)
    {
        State->UnderworldProtectionUntil = StartedAt + 3;
        State->UnderworldProtectionLifeId = State->CombatLifeId;
    }
    Forward = C->GetActorForwardVector().GetSafeNormal2D();
    SetActorLocation(Execution.Center == TEXT("caster") ? C->GetActorLocation() : T->GetActorLocation());
    if (Num == 211)
    {
        const FVector Aim = T->GetActorLocation() - C->GetActorLocation();
        Forward = Aim.GetSafeNormal2D(SMALL_NUMBER, Forward);
        SetActorLocation(C->GetActorLocation());
        ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::AuroraGather,
            ACelestDruidPresentation::Ground(*C), Execution.Phases[0].At, nullptr, Forward.Rotation().Yaw);
    }
    if (Num == 101)
    {
        const FVector Offset = T->GetActorLocation() - C->GetActorLocation();
        const FVector Direction = Offset.GetSafeNormal2D(SMALL_NUMBER, C->GetActorForwardVector().GetSafeNormal2D());
        LightSwordInitialDown = Direction * .3420201433 - FVector::UpVector * .9396926208;
        LightSwordInitialImpact = ResolveLightSwordImpact();
        LightSwordImpact = LightSwordInitialImpact;
        Execution.Phases[0].At = CelestLightSword::Contact;
        Execution.FieldStartSeconds = CelestLightSword::Plant;
        Execution.Duration += CelestLightSword::Plant - CelestLightSword::LegacyPlant;
        LightSwordStatSource = FName(*FString::Printf(TEXT("light-sword-%u"), GetUniqueID()));
        LightSwordStartedAt = float(StartedAt);
        SetReplicates(true);
        OnRep_LightSwordVisual();
        ForceNetUpdate();
    }
    if (Num == 117)
        SetActorLocation(LockedGround.Get(ACelestDruidPresentation::Ground(*T)) + FVector(0, 0, 8));
    if (Num == 216)
        SetActorLocation(ACelestDruidPresentation::Ground(*C));
    if (Num == 112)
    {
        DruidFloor = ACelestDruidPresentation::Ground(*T);
        StormCloud = ACelestHerbalistVisual::Show(*GetWorld(), EHerbalistLook::Cloud, DruidFloor, Execution.Duration);
    }
    if (Num == 239)
    {
        bFrostShowerVisual = true;
        SetReplicates(true);
        OnRep_FrostShowerVisual();
    }
    if (Execution.bPlatform)
    {
        EffectCenter = GetActorLocation();
        bPlatform = true;
        SetReplicates(true);
        SetReplicateMovement(true);
        PlatformStart =
            GetActorLocation() - FVector(0, 0, C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 62.5);
        SetActorLocation(PlatformStart);
        OnRep_Platform();
        C->SetBase(PlatformMesh);
        ForceNetUpdate();
    }
    if (Num == 9 && IsValid(T))
    {
        const FVector Ground = ACelestDruidPresentation::Ground(*T);
        FVector Center, Extent;
        T->GetActorBounds(false, Center, Extent);
        const double Height = FMath::Max(350., Center.Z + Extent.Z - Ground.Z + 150.);
        ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::Rain, Ground, Execution.Duration,
                                      nullptr, Execution.Radius, Height);
    }
    else if (Num == 213 && IsValid(T))
    {
        const FVector Ground = ACelestDruidPresentation::Ground(*T);
        SetActorLocation(Ground + FVector(0, 0, 8));
        const double Contact = Execution.Phases[0].At;
        ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::PunishingLight, Ground,
                                      Contact + .27, nullptr, Contact);
    }
    else if (Num == 217 && IsValid(T))
    {
        const double Contact = Execution.Phases[0].At;
        ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::DivineNova, GetActorLocation(),
                                      Contact + .50, nullptr, Contact, Execution.Radius);
    }
    else if (Num == 118 && IsValid(T))
    {
        DruidFloor = ACelestDruidPresentation::Ground(*T);
        ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::Vacuum, DruidFloor,
                                      Execution.Duration, nullptr, Execution.PullRadius);
    }
    Tick(0);
    return true;
}

FVector ACelestBatchArea::ResolveLightSwordImpact() const
{
    const auto* Target = Primary.Get();
    const FVector Feet = Target->GetActorLocation() - FVector(0, 0, Target->GetSimpleCollisionHalfHeight());
    FHitResult Floor;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(CelestLightSwordFloor), false, Target);
    const bool bGrounded = GetWorld()->LineTraceSingleByObjectType(Floor, Feet + FVector(0, 0, 60),
        Feet - FVector(0, 0, 200), FCollisionObjectQueryParams(ECC_WorldStatic), Query);
    return (bGrounded ? Floor.ImpactPoint : Feet) + FVector(0, 0, CelestLightSword::TipAtHit);
}

void ACelestBatchArea::UpdateLightSwordAim(double Age)
{
    if (bLightSwordLocked)
        return;
    const FVector Hover = CelestLightSword::HoverTip(LightSwordInitialImpact, LightSwordInitialDown);
    if (const auto* Target = Primary.Get(); IsValid(Target) && !Target->bDead)
    {
        const FVector Aim = ResolveLightSwordImpact();
        if (Aim.Z < Hover.Z - 100. &&
            FVector::DistSquared(Aim, LightSwordInitialImpact) <= FMath::Square(CelestLightSword::MaxAimShift))
            LightSwordImpact = Aim;
    }
    if (Age >= CelestLightSword::Launch)
    {
        bLightSwordLocked = true;
        const FVector Down = (LightSwordImpact - Hover).GetSafeNormal();
        SetActorLocation(LightSwordImpact + Down * (-CelestLightSword::TipAtHit / Down.Z));
        ForceNetUpdate();
    }
}
void ACelestCharacter::StartBatchArea(const FCelestSkillSummary &Skill, const FCelestProjectileRank &Rank,
                                      ACelestCreature *Target)
{
    auto *State = GetPlayerState<ACelestPlayerState>();
    auto Plan = Read(Rank.AreaExecutionJson);
    if (!State || !CelestBatchArea::Validate(Plan, Skill.Number))
        return;
    if (CelestDevMap::IsInTown(this))
        return;
    if (B(Plan, TEXT("resourceGate")))
    {
        if (auto *PC = Cast<ACelestPlayerController>(GetController()))
            PC->ClientInventoryNotice(TEXT("Sonderressource: Anschluss folgt im vereinbarten Ressourcen-Schritt."));
        return;
    }
    if (S(Plan, TEXT("center")) != TEXT("caster") && !ValidateSkillTarget(Target, 1000))
        return;
    if (Skill.Number == 258 && GetMovementBase() && Cast<ACelestBatchArea>(GetMovementBase()->GetOwner()))
        return;
    if (GetVelocity().SizeSquared2D() > 25 || GetCharacterMovement()->IsFalling() ||
        !State->CanPayAttackSkill(Rank.Mana, State->Health.Maximum * N(Plan, TEXT("healthFraction"))))
        return;
    CancelHealingAura();
    CancelMeleeAutoAttack();
    CastingSkill = Skill.Number;
    CastAction.AttackRank = Rank;
    CastAction.Target = Target;
    bWantsToRun = false;
    const bool bButcherShockwave = Skill.Number == CelestButcher::ShockwaveSkill &&
        CelestButcher::IsClass(State->Character.ClassKey);
    const double CastSeconds = bButcherShockwave ? CelestButcher::ShockwaveReleaseSeconds : Rank.CastSeconds;
    BeginSkillAction(CastSeconds);
    if (Target)
        MulticastArrowFacing(Target->GetActorLocation());
    if (Target && Skill.Number == 117)
    {
        CastAction.JudgementGround = ACelestDruidPresentation::Ground(*Target);
        DruidGathering = ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::HeavenJudgement,
            CastAction.JudgementGround, CastSeconds + 2.72, nullptr, CastSeconds, N(Plan, TEXT("radius")));
    }
    if (Target && Skill.Number == 216)
        DruidGathering = ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::HolyDestruction,
            ACelestDruidPresentation::Ground(*this), CastSeconds + .74, Target, CastSeconds);
    if (CastSeconds > 0. && (Skill.Number == 212 || Skill.Number == 219))
        DruidGathering = ACelestDruidPresentation::Show(*GetWorld(),
            Skill.Number == 212 ? EDruidLook::SkyGather : EDruidLook::ManaGather,
            GetActorLocation(), CastSeconds, this);
    if (Skill.Number == 217 && CastSeconds > 0.)
        DruidGathering = ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::NovaGather,
            GetActorLocation(), CastSeconds, this);
    if (bButcherShockwave)
        MulticastButcherShockwaveStart(Skill.Number, float(CastSeconds));
    if (CastSeconds <= 0)
        CompleteBatchArea();
    else
        GetWorldTimerManager().SetTimer(CastAction.Timer, this, &ACelestCharacter::CompleteBatchArea, CastSeconds,
                                        false);
}
void ACelestCharacter::CompleteBatchArea()
{
    if (bBatchEnergyActive)
        return;
    const int32 Num = CastingSkill;
    const auto Rank = CastAction.AttackRank;
    auto P = Read(Rank.AreaExecutionJson);
    auto *State = GetPlayerState<ACelestPlayerState>();
    auto *Target = CastAction.Target.Get();
    const auto *Skill = State ? State->Skills.FindByPredicate([=](const auto &X) { return X.Number == Num; }) : nullptr;
    if (!Num || !State || !Skill || !State->bCharacterLoaded || State->bDead || State->Health.Current <= 0 ||
        !State->CanUseSkill(*Skill) || State->SkillCooldownRemaining(Num, GetWorld()->GetTimeSeconds()) > 0 ||
        !CelestBatchArea::Validate(P, Num) || GetVelocity().SizeSquared2D() > 25 ||
        GetCharacterMovement()->IsFalling() ||
        (S(P, TEXT("center")) != TEXT("caster") && !ValidateSkillTarget(Target, 1000)))
    {
        CancelSkillCast();
        return;
    }
    const double Sacrifice = State->Health.Maximum * N(P, TEXT("healthFraction"));
    const double ManaCost = Num == 219 ? State->Mana.Current : Rank.Mana;
    if (!State->CanPayAttackSkill(ManaCost, Sacrifice))
    {
        CancelSkillCast();
        return;
    }
    FActorSpawnParameters Params;
    Params.Owner = this;
    auto *Area = GetWorld()->SpawnActor<ACelestBatchArea>(GetActorLocation(), FRotator::ZeroRotator, Params);
    if (!Area)
    {
        CancelSkillCast();
        return;
    }
    if (!State->PayAttackSkill(ManaCost, Sacrifice))
    {
        Area->Destroy();
        CancelSkillCast();
        return;
    }
    const double Now = GetWorld()->GetTimeSeconds();
    State->RecordSkillCooldown(Num, State->EffectiveSkillCooldown(Rank.CooldownSeconds, Num), Now);
    bBatchEnergyActive = Num == 99;
    TOptional<FVector> LockedGround;
    if (Num == 117)
        LockedGround = CastAction.JudgementGround;
    if (Num == 117 || Num == 216)
        DruidGathering.Reset(); // The successfully released effect outlives the cast.
    if (!bBatchEnergyActive)
        FinishSkillAction();
    else
    {
        CastAction.Target.Reset();
        GetWorldTimerManager().ClearTimer(CastAction.Timer);
    }
    State->StatsChanged.Broadcast();
    State->ForceNetUpdate();
    if (!Area->Initialize(this, Target, Num, Rank, P, Sacrifice, Num == 219 ? ManaCost : 0., LockedGround))
    {
        Area->Destroy();
        return;
    }
    if (Num == CelestButcher::ShockwaveSkill && CelestButcher::IsClass(State->Character.ClassKey))
        MulticastButcherShockwaveRelease();
    State->TriggerOwnAttackPassives();
}
void ACelestBatchArea::Tick(float Delta)
{
    Super::Tick(Delta);
    if (!!Execution.Phases.IsEmpty())
        return;
    auto *C = Caster.Get();
    auto *State = C ? C->GetPlayerState<ACelestPlayerState>() : nullptr;
    if (!State || !State->bCharacterLoaded || CelestDevMap::IsInTown(C) || State->CombatLifeId != LifeId ||
        ((State->bDead || State->Health.Current <= 0) && !(Execution.bFollowCaster && PhaseIndex > 0)))
    {
        Destroy();
        return;
    }
    const double Age = GetWorld()->GetTimeSeconds() - StartedAt;
    if (Number == 101)
        UpdateLightSwordAim(Age);
    if (Number == 117)
    {
        if (Age < Execution.Duration)
        {
            const auto Visibility = AreaVisibilityQuery(GetWorld(), this, C);
            for (auto* Target : CelestSpatialTargets::Gather(GetWorld(), AreaCenter(), Execution.Radius, 250.))
                if (Target->IsAlive() && !CelestDevMap::IsInTown(Target) &&
                    CelestBatchArea::Contains(Execution, AreaCenter(), Forward, Target->GetActorLocation()) &&
                    VisibleFromArea(GetWorld(), AreaCenter(), Target, Visibility))
                    JudgementTargets.Add(Target);
        }
        for (const auto& Weak : JudgementTargets)
        {
            auto* Target = Weak.Get();
            if (!IsValid(Target) || !Target->IsAlive() || CelestDevMap::IsInTown(Target))
                continue;
            const FVector Position = Target->GetActorLocation();
            const FVector Offset = Position - AreaCenter();
            if (FMath::Abs(Offset.Z) <= 250. && Offset.SizeSquared2D() > FMath::Square(Execution.Radius))
            {
                const FVector Clamped = AreaCenter() + Offset.GetSafeNormal2D() * (Execution.Radius - 1.);
                Target->SetActorLocation(FVector(Clamped.X, Clamped.Y, Position.Z), true);
            }
        }
    }
    if (bPlatform)
    {
        const double Rise = 125 * FMath::Clamp(Age / .85, 0., 1.);
        const FVector DeltaRise(0, 0, Rise - LastRise);
        if (DeltaRise.Z > 0)
        {
            FCollisionQueryParams Query(SCENE_QUERY_STAT(CelestPlatformCeiling), false);
            Query.AddIgnoredActor(C);
            Query.AddIgnoredActor(this);
            FHitResult Hit;
            const auto *Capsule = C->GetCapsuleComponent();
            if (!GetWorld()->SweepSingleByChannel(Hit, C->GetActorLocation(), C->GetActorLocation() + DeltaRise,
                                                  C->GetActorQuat(), ECC_Pawn,
                                                  FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),
                                                                               Capsule->GetScaledCapsuleHalfHeight()),
                                                  Query))
            {
                SetActorLocation(PlatformStart + FVector(0, 0, Rise));
                LastRise = Rise;
            }
        }
    }

    if (Execution.bFollowCaster)
        SetActorLocation(C->GetActorLocation());
    if (Execution.FollowSpeed > 0 && Primary.IsValid())
        SetActorLocation(FMath::VInterpConstantTo(GetActorLocation(), Primary->GetActorLocation(), Delta,
                                                  285 * Execution.FollowSpeed));
    // Keep the Chaos overlap within its useful precision. Eligibility is measured
    // against terrain under each target, so the search must also cover elevation changes.
    constexpr double PullSearchHalfHeight = 100'000.;
    if (Execution.PullRadius > 0 && Age < Execution.Duration)
        for (auto *Target :
             CelestSpatialTargets::Gather(GetWorld(), GetActorLocation(), Execution.PullRadius, PullSearchHalfHeight))
        {
            const double Dist = FVector::Dist2D(Target->GetActorLocation(), GetActorLocation()),
                         Radius = Execution.PullRadius;
            if (!CelestDevMap::IsInTown(Target) && Dist <= Radius && Radius > 0)
            {
                const double Fraction = Dist / Radius;
                Target->ApplyPullStep(GetActorLocation(), 285 * Execution.PullSpeed(Fraction) * Delta);
            }
        }
    if (Execution.AlliedMagicBonus > 0)
    {
        if (Age < Execution.Duration &&
            CelestBatchArea::Contains(Execution, AreaCenter(), Forward, C->GetActorLocation()))
            State->AreaMagicalAttackBonuses.Add(this, Execution.AlliedMagicBonus);
        else
            State->AreaMagicalAttackBonuses.Remove(this);
    }
    if (Execution.FieldIntelligence > 0.)
    {
        // Party membership has no runtime authority yet. A field may affect
        // its owner without treating an unrelated or hostile player as an ally.
        const bool Inside = Age >= Execution.FieldStartSeconds && Age < Execution.Duration &&
            CelestBatchArea::Contains(Execution, AreaCenter(), Forward, C->GetActorLocation());
        if (Inside && !LightSwordBeneficiary.IsValid())
        {
            FCelestStatBonus Intelligence;
            Intelligence.Key = TEXT("intelligence");
            Intelligence.Amount = Execution.FieldIntelligence;
            if (State->SetStatSource(LightSwordStatSource, ECelestBonusSource::Buff, {Intelligence}))
            {
                LightSwordBeneficiary = State;
                State->SetLightSwordBuffEnd(LightSwordStatSource, StartedAt + Execution.Duration);
            }
        }
        else if (!Inside && LightSwordBeneficiary.IsValid())
        {
            LightSwordBeneficiary->SetLightSwordBuffEnd(LightSwordStatSource, 0.);
            LightSwordBeneficiary->RemoveStatSource(LightSwordStatSource);
            LightSwordBeneficiary.Reset();
        }
    }
    const auto &Phases = Execution.Phases;
    if (Number == 112 && Phases.IsValidIndex(PhaseIndex) &&
        Age >= Phases[PhaseIndex].At - CelestHerbalist::Descent)
    {
        PrepareStormWave(Phases[PhaseIndex], PhaseIndex);
        UpdateStormBolts();
    }
    if (Number == 9 && Phases.IsValidIndex(PhaseIndex) && RainPreparedPhase != PhaseIndex &&
        Age >= Phases[PhaseIndex].At - .20)
    {
        RainPreparedPhase = PhaseIndex;
        RainTargets.Reset();
        for (ACelestCreature* Target : PulseTargets(Phases[PhaseIndex]))
        {
            RainTargets.Add(Target);
            ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::RainSteam, Target->GetActorLocation(), .53, Target);
        }
    }
    while (PhaseIndex < Phases.Num() && Phases[PhaseIndex].At <= Age + 1e-6)
    {
        const auto Phase = Phases[PhaseIndex++];
        Pulse(Phase);
    }
    // Auras share damage visibility. Leaving or gaining cover removes only this application.
    const auto &Effects = Execution.Effects;
    if (Effects.ContainsByPredicate([](const auto &Effect) { return Effect.bAura; }))
    {
        const auto AuraQuery = AreaVisibilityQuery(GetWorld(), this, C);
        auto Nearby = CelestSpatialTargets::Gather(
            GetWorld(), AreaCenter(), FMath::Max(Execution.Radius, Execution.Length + Execution.Width), 250);
        for (auto Previous : AuraTargets)
            if (Previous.IsValid())
                Nearby.AddUnique(Previous.Get());
        for (auto *Target : Nearby)
        {
            if (Target->bDead)
                continue;
            const bool Inside =
                Age < Execution.Duration &&
                CelestBatchArea::Contains(Execution, AreaCenter(), Forward, Target->GetActorLocation()) &&
                VisibleFromArea(GetWorld(), AreaCenter(), Target, AuraQuery);
            for (const auto &Value : Effects)
            {
                const auto &Effect = Value;
                if (!Effect.bAura)
                    continue;
                const FName Key(*FString::Printf(TEXT("area-%u-%s"), GetUniqueID(), *Effect.Key));
                if (Inside)
                {
                    FCelestDebuffSpec Spec;
                    Spec.Key = Key;
                    Spec.Kind = *Effect.Kind;
                    Spec.Stat = *Effect.Stat;
                    Spec.Value = Effect.Value;
                    Spec.Seconds = .2;
                    Target->ApplyDebuffEffect(Number, State, C->GetController(), Spec);
                    AuraTargets.Add(Target);
                }
                else
                {
                    const int32 Removed = Target->Debuffs.RemoveAll(
                        [&](const auto &Debuff) { return Debuff.Source == State && Debuff.Key == Key; });
                    if (Removed)
                    {
                        Target->OnRep_Debuffs();
                        Target->ForceNetUpdate();
                    }
                }
            }
        }
    }
    if (PhaseIndex >= Phases.Num() && Age >= FMath::Max(Execution.Duration, Phases.Last().At))
        Destroy();
}
TArray<ACelestCreature*> ACelestBatchArea::PulseTargets(const FCelestAreaPhase& Phase) const
{
    auto *C = Caster.Get();
    TArray<ACelestCreature *> Candidates;
    if (!C)
        return Candidates;
    const auto Mode = Phase.Mode;
    if (Mode == TEXT("primary") || Mode == TEXT("plate"))
    {
        if (Primary.IsValid() && !Primary->bDead &&
            (Number != 101 || FVector::DistSquared2D(LightSwordImpact, Primary->GetActorLocation()) <=
                                FMath::Square(Primary->GetSimpleCollisionRadius())) &&
            (Number != 213 || FVector::DistSquared2D(AreaCenter(), Primary->GetActorLocation()) <=
                                FMath::Square(Primary->GetSimpleCollisionRadius() + 4.)))
            Candidates.Add(Primary.Get());
    }
    else
        for (auto *Target : CelestSpatialTargets::Gather(
                 GetWorld(), AreaCenter(), FMath::Max(Execution.Radius, Execution.Length + Execution.Width), 250))
            if (!Target->bDead &&
                CelestBatchArea::Contains(Execution, AreaCenter(), Forward, Target->GetActorLocation()))
                Candidates.Add(Target);
    const auto Query = AreaVisibilityQuery(GetWorld(), this, C);
    Candidates.RemoveAll([&](ACelestCreature *T)
    {
        if (CelestDevMap::IsInTown(T))
            return true;
        if (Number != 216)
            return !VisibleFromArea(GetWorld(), AreaCenter(), T, Query);
        const int32 Spear = FMath::Clamp(PhaseIndex - 1, 0, 2);
        const FVector From = ACelestDruidPresentation::HolySpearOrigin(AreaCenter(), T->GetActorLocation(), Spear);
        FHitResult Cover;
        return GetWorld()->LineTraceSingleByChannel(Cover, From,
            ACelestArrowProjectile::ChooseAim(T, From, Spear), ECC_Visibility, Query);
    });
    if (Execution.bRandom)
        Shuffle(Candidates);
    const int32 Max = int32(Execution.MaxTargets);
    if (Max > 0 && Candidates.Num() > Max)
        Candidates.SetNum(Max);
    return Candidates;
}

void ACelestBatchArea::PrepareStormWave(const FCelestAreaPhase& Phase, int32 Index)
{
    if (StormPreparedPhase == Index)
        return;
    StormPreparedPhase = Index;
    StormBolts.Reset();
    for (ACelestCreature* Target : PulseTargets(Phase))
    {
        const FVector Position = Target->GetActorLocation();
        const FVector Offset = (Position - DruidFloor) * FVector(1., 1., 0.);
        const FVector Origin = DruidFloor + Offset * 1.16 + FVector(0., 0., 1185.);
        auto* Visual = ACelestHerbalistVisual::Show(*GetWorld(), EHerbalistLook::StormBolt, Origin,
            CelestHerbalist::Descent + .14, Target, CelestHerbalist::Torso(*Target));
        StormBolts.Add({Target, Visual, Position});
    }
}

void ACelestBatchArea::UpdateStormBolts()
{
    for (FStormBolt& Bolt : StormBolts)
    {
        ACelestCreature* Target = Bolt.Target.Get();
        if (!Target && Bolt.Target.IsExplicitlyNull())
            continue;
        const FVector Position = Target ? Target->GetActorLocation() : Bolt.PreviousTarget;
        const bool bTeleported = FVector::DistSquared(Position, Bolt.PreviousTarget) > FMath::Square(450.);
        if (!Target || !Target->IsAlive() || CelestDevMap::IsInTown(Target) || bTeleported ||
            FVector::DistSquared2D(AreaCenter(), Position) > FMath::Square(Execution.Radius * 2.))
        {
            if (auto* Visual = Bolt.Visual.Get())
                Visual->Resolve(Visual->GroundMiss(DruidFloor), true);
            Bolt.Target.Reset();
        }
        else
            Bolt.PreviousTarget = Position;
    }
}

TArray<ACelestCreature*> ACelestBatchArea::ResolveStormWave()
{
    UpdateStormBolts();
    TArray<ACelestCreature*> Targets;
    for (const FStormBolt& Bolt : StormBolts)
        if (auto* Target = Bolt.Target.Get())
        {
            Targets.Add(Target);
            if (auto* Visual = Bolt.Visual.Get())
                Visual->Resolve(CelestHerbalist::Torso(*Target));
        }
    if (!StormBolts.IsEmpty())
        if (auto* Cloud = StormCloud.Get())
            Cloud->FlashCloud();
    StormBolts.Reset();
    return Targets;
}

void ACelestBatchArea::Pulse(const FCelestAreaPhase &Phase)
{
    auto *C = Caster.Get();
    auto *State = C ? C->GetPlayerState<ACelestPlayerState>() : nullptr;
    if (!State)
        return;
    TArray<ACelestCreature*> Candidates;
    if (Number == 112)
    {
        PrepareStormWave(Phase, PhaseIndex - 1);
        Candidates = ResolveStormWave();
    }
    else if (Number == 9 && RainPreparedPhase == PhaseIndex - 1)
    {
        const auto Visibility = AreaVisibilityQuery(GetWorld(), this, C);
        for (const auto& Weak : RainTargets)
            if (auto* Target = Weak.Get(); Target && !Target->bDead && !CelestDevMap::IsInTown(Target) &&
                CelestBatchArea::Contains(Execution, AreaCenter(), Forward, Target->GetActorLocation()) &&
                VisibleFromArea(GetWorld(), AreaCenter(), Target, Visibility))
                Candidates.Add(Target);
    }
    else
        Candidates = PulseTargets(Phase);
    const auto Mode = Phase.Mode;
    const auto Query = AreaVisibilityQuery(GetWorld(), this, C);
    if (Number == 118 && PhaseIndex > 1)
        ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::PressureWave,
            DruidFloor, .72, nullptr, Execution.Radius);
    else if (Number == 219)
        ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::ManaBurst, C->GetActorLocation(), .62, C, Execution.Radius);
    const bool Physical = Phase.bPhysical;
    const double Base = Phase.Base + SacrificedHealth * Execution.SacrificeMultiplier + .30 * SacrificedMana;
    const double Attack = Phase.bAttack
                              ? State->CombatStat(Physical && !Execution.bAttackUsesMagic ? TEXT("physicalAttack")
                                                                                          : TEXT("magicalAttack"))
                              : 0;
    CelestCombat::FDamageParts Raw;
    double Multiplier;
    if (!CelestSkillDamage::Channel(State, Number, Base, Attack, Physical, Raw, Multiplier, Phase.Multiplier))
        return;
    if (Number == 211)
    {
        const FVector Origin = AreaCenter();
        const auto* Target = Primary.Get();
        const double BreakDistance = Target && Candidates.Contains(Primary.Get())
            ? FVector::DotProduct(Target->GetActorLocation() - Origin, Forward)
            : Execution.Length * .75;
        ACelestDruidPresentation::ShowAuroraWave(*GetWorld(), Origin, Forward.Rotation().Yaw,
            Execution.Length, Execution.Width, BreakDistance);
    }
    if (Execution.MagicalBaseDamage > 0.)
    {
        CelestCombat::FDamageParts Magic;
        if (!CelestSkillDamage::Channel(State, Number, Execution.MagicalBaseDamage,
                State->CombatStat(TEXT("magicalAttack")), false, Magic, Multiplier, Phase.Multiplier))
            return;
        Raw.Magical = Magic.Magical;
    }
    if (Execution.bSnapshotFirstPulse)
    {
        if (PhaseIndex == 1)
        {
            SnapshotPhysical = Raw.Physical;
            SnapshotMagical = Raw.Magical;
        }
        else
        {
            Raw.Physical = SnapshotPhysical * Phase.Multiplier;
            Raw.Magical = SnapshotMagical * Phase.Multiplier;
        }
    }
    double Actual = 0;
    auto Hit = [&](ACelestCreature *T, double Factor, bool Main) {
        auto Parts = Raw;
        Parts.Physical *= Factor;
        Parts.Magical *= Factor;
        auto Event = CelestCombat::HitEvent(Parts, State->Progress.Level);
        Event.SkillNumber = Number;
        Event.HitEffects = Rank.HitEffects;
        Event.Debuffs = Rank.Debuffs;
        Event.PassiveSource = State;
        Event.PassiveActionId = ActionId;
        const double Damage = T->TakeDamage(float(Parts.Total()), Event, C->GetController(), C);
        if (Main && Number == 212)
            ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::SkyImpact,
                ACelestDruidPresentation::Ground(*T), .68, nullptr, PhaseIndex > 1 ? 1. : 0.);
        Actual += Damage;
        if (Main && Execution.Threat > 0)
            T->AddThreat(C->GetController(), Execution.Threat, false);
        if (Damage <= 0)
            return;
        const int32 Count = ++HitCounts.FindOrAdd(T);
        if (Execution.Knockback > 0 && !(Execution.bPlatform && PhaseIndex > 1))
            T->ApplyKnockback(AreaCenter(), Execution.Knockback);
        for (const auto &V : Execution.Effects)
        {
            const auto &E = V;
            if (E.bAura || (Execution.bPlatform && PhaseIndex > 1))
                continue;
            FCelestDebuffSpec Spec;
            Spec.Key = *E.Key;
            Spec.Kind = *E.Kind;
            Spec.Stat = *E.Stat;
            Spec.Value = E.Value;
            if (E.Stack > 0)
                Spec.Value = FMath::Min(E.Cap, Spec.Value + (Count - 1) * E.Stack);
            Spec.Seconds = E.Seconds;
            T->ApplyDebuffEffect(Number, State, C->GetController(), Spec);
        }
    };
    const FVector AreaRight = FVector::CrossProduct(FVector::UpVector, Forward);
    const double CenterHalfWidth = Execution.Width * .20;
    for (auto *T : Candidates)
    {
        double Zone = 1.;
        if (Number == 211)
        {
            const double Lateral = FMath::Abs(FVector::DotProduct(T->GetActorLocation() - AreaCenter(), AreaRight));
            if (Lateral > CenterHalfWidth + UE_DOUBLE_SMALL_NUMBER)
                Zone = .5;
        }
        Hit(T, Zone, true);
        if (Mode == TEXT("plate"))
        {
            const FVector Origin = T->GetActorLocation();
            const FVector Dir = (Origin - C->GetActorLocation()).GetSafeNormal2D(),
                          Right = FVector::CrossProduct(FVector::UpVector, Dir);
            TArray<ACelestCreature *> Splinters;
            for (auto *Other :
                 CelestSpatialTargets::Gather(GetWorld(), Origin, Execution.Splinters.SearchRadius(), 250))
            {
                if (Other == T || Other->bDead)
                    continue;
                const FVector D = Other->GetActorLocation() - Origin;
                const double X = FVector::DotProduct(D, Dir), Y = FMath::Abs(FVector::DotProduct(D, Right));
                const auto &SP = Execution.Splinters;
                const double Depth = SP.Depth;
                if (X < 0 || X > Depth || FMath::Abs(D.Z) > 250)
                    continue;
                const double Width = FMath::Lerp(SP.Near, SP.Far, X / Depth);
                const double Gap = 35 + X * .2;
                if (Y >= Gap && Y <= Gap + Width)
                {
                    FHitResult Wall;
                    if (!GetWorld()->LineTraceSingleByChannel(Wall, Origin, Other->GetActorLocation(), ECC_Visibility,
                                                              Query))
                        Splinters.Add(Other);
                }
            }
            Shuffle(Splinters);
            if (Splinters.Num() > Execution.Splinters.Max)
                Splinters.SetNum(Execution.Splinters.Max);
            for (auto *Other : Splinters)
                Hit(Other, Execution.Splinters.Fraction, false);
        }
    }
    if (Execution.HealFraction > 0 &&
        CelestBatchArea::Contains(Execution, AreaCenter(), Forward, C->GetActorLocation()))
    {
        State->ChangeHealth(Actual * Execution.HealFraction);
        if (Number == 9 && Actual > 0.)
        {
            FTimerHandle VisualTimer;
            GetWorldTimerManager().SetTimer(VisualTimer, FTimerDelegate::CreateWeakLambda(C, [C]
            {
                auto* Viewer = Cast<APlayerController>(C->GetController());
                if (!Viewer)
                    return;
                FActorSpawnParameters Params;
                Params.Owner = Viewer;
                Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                if (auto* Healing = C->GetWorld()->SpawnActor<ACelestHealingVisual>(
                        C->GetActorLocation(), FRotator::ZeroRotator, Params))
                    Healing->StartForOwner(C, 0, Viewer);
            }), .12f, false);
        }
    }
    UE_LOG(LogTemp, Display, TEXT("[CelestBatchArea] skill=%d phase=%d targets=%d actual=%.3f"), Number, PhaseIndex,
           Candidates.Num(), Actual);
}
void ACelestBatchArea::EndPlay(const EEndPlayReason::Type Reason)
{
    if (auto* Cloud = StormCloud.Get())
        Cloud->Destroy();
    for (const FStormBolt& Bolt : StormBolts)
        if (auto* Visual = Bolt.Visual.Get())
            Visual->Destroy();
    if (auto* Beneficiary = LightSwordBeneficiary.Get())
    {
        Beneficiary->SetLightSwordBuffEnd(LightSwordStatSource, 0.);
        Beneficiary->RemoveStatSource(LightSwordStatSource);
    }
    auto *C = Caster.Get();
    auto *State = C ? C->GetPlayerState<ACelestPlayerState>() : nullptr;
    if (State && !Execution.Phases.IsEmpty())
        for (auto W : AuraTargets)
            if (auto *T = W.Get())
                for (const auto &V : Execution.Effects)
                {
                    const auto &E = V;
                    if (!E.bAura)
                        continue;
                    const FName Key(*FString::Printf(TEXT("area-%u-%s"), GetUniqueID(), *E.Key));
                    T->Debuffs.RemoveAll([&](const auto &D) { return D.Source == State && D.Key == Key; });
                    T->OnRep_Debuffs();
                    T->ForceNetUpdate();
                }
    if (State)
        State->AreaMagicalAttackBonuses.Remove(this);
    if (C && State && LifeId == State->CombatLifeId && Execution.bFollowCaster && C->bBatchEnergyActive)
    {
        C->bBatchEnergyActive = false;
        C->FinishSkillAction();
        C->ForceNetUpdate();
    }
    if (C && bPlatform && C->GetMovementBase() == PlatformMesh)
        C->SetBase(static_cast<UPrimitiveComponent *>(nullptr));
    Super::EndPlay(Reason);
}

void ACelestBatchArea::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACelestBatchArea, bPlatform);
    DOREPLIFETIME_CONDITION(ACelestBatchArea, bFrostShowerVisual, COND_InitialOnly);
    DOREPLIFETIME_CONDITION(ACelestBatchArea, LightSwordStartedAt, COND_InitialOnly);
    DOREPLIFETIME_CONDITION(ACelestBatchArea, LightSwordInitialImpact, COND_InitialOnly);
    DOREPLIFETIME_CONDITION(ACelestBatchArea, LightSwordInitialDown, COND_InitialOnly);
    DOREPLIFETIME(ACelestBatchArea, LightSwordImpact);
}
void ACelestBatchArea::OnRep_LightSwordVisual()
{
    if (LightSwordStartedAt >= 0. && GetNetMode() != NM_DedicatedServer)
        if (auto* Visual = GetWorld()->SpawnActor<ACelestHealerSkillVisual>())
            Visual->StartLightSword(this, LightSwordStartedAt);
}
void ACelestBatchArea::OnRep_FrostShowerVisual()
{
    if (bFrostShowerVisual && GetNetMode() != NM_DedicatedServer)
        if (auto* Visual = GetWorld()->SpawnActor<ACelestHealerIceVisual>())
            Visual->StartFrostShower(this);
}
void ACelestBatchArea::OnRep_Platform()
{
    if (!bPlatform)
        return;
    PlatformMesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
    PlatformMesh->SetWorldScale3D(FVector(2, 2, 1.25));
    PlatformMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    PlatformMesh->SetVisibility(true);
}
