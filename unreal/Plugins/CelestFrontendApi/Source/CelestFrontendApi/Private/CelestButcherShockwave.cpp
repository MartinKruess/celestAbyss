#include "CelestCharacter.h"
#include "CelestButcherPresentation.h"
#include "CelestSequenceTransforms.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LevelSequence.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "TimerManager.h"

using CelestSequence::BindingName;
using CelestSequence::SampleTransform;

namespace
{
constexpr TCHAR Folder[] = TEXT("/Game/Combat/Animations/CrystalGreataxe/Skill227BladeUpDown/");
constexpr TCHAR HighJumpFolder[] = TEXT("/Game/Combat/Animations/CrystalGreataxe/Skill227HighJumpPreview/");
constexpr float HighJumpContact = 81.f / 60.f;
constexpr TCHAR AdventurerAttackFolder[] = TEXT("/Game/Combat/Animations/Adventurer/Candidates/");
constexpr float ReviewedGroundJumpRate = 1.5f;
constexpr float ReviewedGroundJumpContact = 54.f / 60.f;

bool UsesReviewedGroundJump(int32 SkillNumber)
{
    return SkillNumber == CelestButcher::EarthbreakerSkill || SkillNumber == CelestButcher::EarthquakeSkill;
}

float PresentationContact(int32 SkillNumber)
{
    if (SkillNumber == CelestButcher::ShockwaveSkill)
        return HighJumpContact;
    const float GroundContact = float(CelestButcher::GroundSlamReleaseSeconds);
    return UsesReviewedGroundJump(SkillNumber) ? ReviewedGroundJumpContact : GroundContact;
}

constexpr TCHAR SlamFolder[] = TEXT("/Game/Combat/Animations/CrystalGreataxe/Schmetterschlag/");
constexpr TCHAR EarthbreakerFolder[] = TEXT("/Game/Combat/Animations/CrystalGreataxe/Erdbrecher/");
constexpr TCHAR ExecutionerFolder[] = TEXT("/Game/Combat/Animations/CrystalGreataxe/ZornDesHenkers_TiefesAusholen/");
constexpr TCHAR WeaponEnergyFolder[] = TEXT("/Game/Combat/VFX/WeaponEnergy/");
constexpr TCHAR StoneFolder[] = TEXT("/Game/Combat/Animations/CrystalGreataxe/Erdbrecher/Boden/");
constexpr TCHAR ExecutionerAuraBinding[] = TEXT("234 Waffen-Aura");
constexpr TCHAR ExecutionerTrailBinding[] = TEXT("234 VFX Schneidenschleier");
const FGuid ChargedGlowKey(11, 0, 0, 1);
constexpr TCHAR BladeWakePrefix[] = TEXT("VFX Klingennebel ");
constexpr TCHAR DustFolder[] = TEXT("/Game/Combat/Animations/CrystalGreataxe/Erdbeben/");

bool IsBladeWake(UMovieScene& Scene, const FMovieSceneBinding& Binding)
{
    const auto* Spawnable = Scene.FindSpawnable(Binding.GetObjectGuid());
    return Spawnable ? Spawnable->GetName().StartsWith(BladeWakePrefix) :
        BindingName(Scene, Binding.GetObjectGuid()).StartsWith(BladeWakePrefix);
}

template <class T>
T* LoadShockwaveAsset(const TCHAR* Name, const TCHAR* AssetFolder = Folder)
{
    const FString Path = FString::Printf(TEXT("%s%s.%s"), AssetFolder, Name, Name);
    return LoadObject<T>(nullptr, *Path, nullptr, LOAD_NoWarn);
}

const TCHAR* ButcherAxeBinding(int32 SkillNumber)
{
    if (SkillNumber == CelestButcher::ExecutionerSkill || SkillNumber == CelestButcher::ChargedStrikeSkill)
        return TEXT("234 Kristallaxt");
    if (CelestButcher::UsesAxeJump(SkillNumber))
        return TEXT("39 Kristallaxt");
    return CelestButcher::IsGroundSlam(SkillNumber) ? TEXT("96 Kristallaxt") : TEXT("227 Crystal greataxe");
}

UStaticMeshComponent* CreateGroundEffect(ACelestCharacter* Owner, UStaticMesh* Mesh, UMaterialInterface* Material)
{
    auto* Effect = NewObject<UStaticMeshComponent>(Owner);
    Effect->SetMobility(EComponentMobility::Movable);
    Effect->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Effect->SetGenerateOverlapEvents(false);
    Effect->SetCanEverAffectNavigation(false);
    Effect->SetCastShadow(false);
    Effect->SetStaticMesh(Mesh);
    if (Material)
        Effect->SetMaterial(0, Material);
    Effect->SetVisibility(false);
    Owner->AddInstanceComponent(Effect);
    Effect->RegisterComponent();
    return Effect;
}

void PlayDustFronts(ACelestCharacter* Character, int32 WaveCount, double OuterRadius)
{
    auto* Mesh = LoadShockwaveAsset<UStaticMesh>(TEXT("SM_Erdbeben_Staubwellen"), DustFolder);
    auto* Material = LoadShockwaveAsset<UMaterialInterface>(TEXT("M_Erdbeben_Staubwellen"), DustFolder);
    if (!Mesh || !Material)
        return;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Fronts;
    for (int32 Wave = 0; Wave < WaveCount; ++Wave)
        Fronts.Add(CreateGroundEffect(Character, Mesh, Material));

    constexpr double WaveSeconds = .39;
    constexpr double WaveGap = .13;
    const FTransform Origin = Character->GetMesh()->GetComponentTransform();
    const double Start = Character->GetWorld()->GetTimeSeconds();
    auto Timer = MakeShared<FTimerHandle>();
    auto Update = FTimerDelegate::CreateWeakLambda(Character, [Character, Origin, Start, OuterRadius, Fronts, Timer]()
    {
        const double Age = Character->GetWorld()->GetTimeSeconds() - Start;
        if (Age >= WaveSeconds + WaveGap * (Fronts.Num() - 1))
        {
            for (const auto& Front : Fronts)
                if (auto* Effect = Front.Get())
                    Effect->DestroyComponent();
            Character->GetWorldTimerManager().ClearTimer(*Timer);
            return;
        }
        for (int32 Wave = 0; Wave < Fronts.Num(); ++Wave)
        {
            auto* Effect = Fronts[Wave].Get();
            if (!Effect)
                continue;
            const double Phase = (Age - Wave * WaveGap) / WaveSeconds;
            const bool bVisible = Character->GetMesh()->IsVisible() && Phase > 0. && Phase < 1.;
            Effect->SetVisibility(bVisible);
            if (!bVisible)
                continue;
            const double Radius = FMath::Lerp(OuterRadius * .06, OuterRadius, 1. - FMath::Pow(1. - Phase, 1.45));
            const double Width = Radius / 100.;
            const double Height = FMath::Pow(FMath::Sin(PI * Phase), .65) * (1. - .16 * Wave);
            Effect->SetWorldTransform(FTransform(FRotator(0., 19. * Wave, 0.), FVector(0., 0., .4),
                                                FVector(Width, Width, Height)) * Origin);
        }
    });
    Character->GetWorldTimerManager().SetTimer(*Timer, MoveTemp(Update), 1.f / 60.f, true);
}
}

void ACelestCharacter::MulticastButcherShockwaveStart_Implementation(int32 SkillNumber, float WindupSeconds)
{
    if (GetNetMode() == NM_DedicatedServer)
        return;
    if (SkillNumber == 15)
    {
        PlayDustFronts(this, 1, 150.);
        return;
    }

    ClearButcherShockwave();
    const bool bShockwave = SkillNumber == CelestButcher::ShockwaveSkill;
    const bool bChargedStrike = SkillNumber == CelestButcher::ChargedStrikeSkill;
    const bool bExecutioner = SkillNumber == CelestButcher::ExecutionerSkill;
    const bool bSlam = CelestButcher::IsGroundSlam(SkillNumber);
    const bool bEarthquake = SkillNumber == CelestButcher::EarthquakeSkill;
    const bool bAxeJump = CelestButcher::UsesAxeJump(SkillNumber);
    const bool bReviewedGroundJump = UsesReviewedGroundJump(SkillNumber);
    const TCHAR* AxeBinding = ButcherAxeBinding(SkillNumber);
    auto* Instance = GetMesh()->GetAnimInstance();
    auto* Clip = bReviewedGroundJump
        ? LoadShockwaveAsset<UAnimSequence>(TEXT("A_Adventurer_106_Game"), AdventurerAttackFolder)
        : bAxeJump ? LoadShockwaveAsset<UAnimSequence>(TEXT("A_Erdbrecher_Draft"), EarthbreakerFolder)
        : bChargedStrike ? LoadShockwaveAsset<UAnimSequence>(TEXT("A_Butcher_011_AufgeladenerSchlag"), ExecutionerFolder)
        : bExecutioner ? LoadShockwaveAsset<UAnimSequence>(TEXT("A_ZornDesHenkers_TiefesAusholen_Draft"), ExecutionerFolder)
        : SkillNumber == CelestButcher::GroundSlamSkill ? LoadShockwaveAsset<UAnimSequence>(TEXT("A_Butcher_96_Bodentreffer"), SlamFolder)
        : bSlam ? LoadShockwaveAsset<UAnimSequence>(TEXT("A_Schmetterschlag_Draft"), SlamFolder)
        : LoadShockwaveAsset<UAnimSequence>(TEXT("A_DemonischeSchockwelle_Hochsprung"), HighJumpFolder);
    auto* Sequence = bAxeJump ? LoadShockwaveAsset<ULevelSequence>(TEXT("LS_Erdbrecher"), EarthbreakerFolder)
        : (bExecutioner || bChargedStrike) ? LoadShockwaveAsset<ULevelSequence>(TEXT("LS_ZornDesHenkers_TiefesAusholen"), ExecutionerFolder)
        : bSlam ? LoadShockwaveAsset<ULevelSequence>(TEXT("LS_Schmetterschlag"), SlamFolder)
        : LoadShockwaveAsset<ULevelSequence>(TEXT("LS_DemonischeSchockwelle_Hochsprung"), HighJumpFolder);
    if (!Instance || !Clip || !Sequence || !Sequence->GetMovieScene())
        return;
    auto& Scene = *Sequence->GetMovieScene();
    if (!AsConst(Scene).GetBindings().ContainsByPredicate([&Scene, AxeBinding](const FMovieSceneBinding& Binding)
        { return BindingName(Scene, Binding.GetObjectGuid()) == AxeBinding; }))
        return;

    const float Contact = PresentationContact(SkillNumber);
    const float PlayRate = (bReviewedGroundJump || bShockwave || bAxeJump || bExecutioner) && WindupSeconds > 0.f
        ? Contact / WindupSeconds : 1.f;
    ButcherShockwaveMontage = PlayCombatMontage(Clip, bChargedStrike ? .10f : .03f, bShockwave ? .25f : (bSlam || bReviewedGroundJump) ? .15f : .05f, bChargedStrike ? .001f : PlayRate, 1,
        bChargedStrike ? -1.f : 0.f);
    if (!ButcherShockwaveMontage)
        return;

    if (bChargedStrike)
        Instance->Montage_SetPosition(ButcherShockwaveMontage, CelestButcher::ChargedStrikePose);

    AttackMontage = ButcherShockwaveMontage;
    ButcherShockwaveSequence = Sequence;
    ButcherShockwaveOrigin = GetMesh()->GetComponentTransform();
    ButcherGroundAttackSkill = SkillNumber;

    const TCHAR* WakePreset = nullptr;
    switch (SkillNumber)
    {
    case CelestButcher::ChargedStrikeSkill:
    case CelestButcher::ExecutionerSkill:
        WakePreset = TEXT("MI_WeaponBladeWake_Henker");
        break;
    case CelestButcher::SkullsplitterSkill:
        WakePreset = TEXT("MI_WeaponBladeWake_Schaedelspalter");
        break;
    case CelestButcher::GroundSlamSkill:
    case CelestButcher::EarthbreakerSkill:
        WakePreset = TEXT("MI_WeaponBladeWake_Schmetterschlag");
        break;
    }
    bool bHasBladeWake = false;
    if (WakePreset)
    {
        auto* Wake = LoadShockwaveAsset<UMaterialInterface>(WakePreset, WeaponEnergyFolder);
        auto* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
        if (Wake && Plane)
            for (const auto& Binding : AsConst(Scene).GetBindings())
                if (IsBladeWake(Scene, Binding))
                {
                    auto* Effect = CreateGroundEffect(this, Plane, Wake);
                    if (bChargedStrike)
                        if (auto* Tint = Effect->CreateDynamicMaterialInstance(0, Wake))
                            Tint->SetVectorParameterValue(TEXT("EnergyTint"), FLinearColor(1.f, .72f, .06f));
                    ButcherShockwaveEffects.Add(Binding.GetObjectGuid(), Effect);
                    bHasBladeWake = true;
                }
    }

    if (bChargedStrike)
    {
        auto* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
        auto* Wake = LoadShockwaveAsset<UMaterialInterface>(WakePreset, WeaponEnergyFolder);
        if (Plane && Wake)
        {
            auto* Glow = CreateGroundEffect(this, Plane, Wake);
            if (auto* Tint = Glow->CreateDynamicMaterialInstance(0, Wake))
            {
                Tint->SetVectorParameterValue(TEXT("EnergyTint"), FLinearColor(1.f, .72f, .06f));
                Tint->SetScalarParameterValue(TEXT("AgeFade"), 0.f);
            }
            ButcherShockwaveEffects.Add(ChargedGlowKey, Glow);
        }
        const TWeakObjectPtr<UAnimMontage> Montage(ButcherShockwaveMontage);
        FTimerHandle HoldTimer;
        GetWorldTimerManager().SetTimer(HoldTimer, FTimerDelegate::CreateWeakLambda(this, [this, Montage]
        {
            if (Montage.IsValid() && ButcherShockwaveMontage == Montage.Get())
                if (auto* Anim = GetMesh()->GetAnimInstance())
                    Anim->Montage_SetPlayRate(Montage.Get(), 1.f);
        }), CelestButcher::ChargedStrikeHold, false);
        return;
    }

    if (bExecutioner)
    {
        auto* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
        auto* Trail = LoadShockwaveAsset<UMaterialInterface>(TEXT("M_Henker_WeicherSchleier"), ExecutionerFolder);
        auto* Flow = LoadShockwaveAsset<UMaterialInterface>(TEXT("M_Henker_Energieabfluss"), ExecutionerFolder);
        auto* Bowl = LoadShockwaveAsset<UMaterialInterface>(TEXT("M_Henker_Einschlagmulde"), ExecutionerFolder);
        auto* Stone = LoadShockwaveAsset<UMaterialInterface>(TEXT("M_Bruchkante_Bruch"), SlamFolder);
        auto* Aura = LoadShockwaveAsset<UMaterialInterface>(TEXT("MI_WeaponEnergyAura_Henker"), WeaponEnergyFolder);
        auto* Weapon = FindObjectFast<UStaticMeshComponent>(this, FName(TEXT("ButcherCrystalGreataxe")));
        int32 FragmentIndex = 0;
        for (const auto& Binding : AsConst(Scene).GetBindings())
        {
            const FString Name = BindingName(Scene, Binding.GetObjectGuid());
            UStaticMesh* EffectMesh = Plane;
            UMaterialInterface* Material = nullptr;
            const bool bAura = Name == ExecutionerAuraBinding;
            const bool bStone = Name == TEXT("234 VFX Bruchstein");
            if (bHasBladeWake && (bAura || Name == ExecutionerTrailBinding))
                continue;
            if (bAura)
            {
                EffectMesh = Weapon ? Weapon->GetStaticMesh() : nullptr;
                Material = Aura;
            }
            else if (bStone)
            {
                const FString Fragment = FString::Printf(TEXT("SM_Erdbrecher_Platte_%02d"), FragmentIndex++);
                EffectMesh = LoadShockwaveAsset<UStaticMesh>(*Fragment, StoneFolder);
                Material = Stone;
            }
            else if (Name == ExecutionerTrailBinding)
                Material = Trail;
            else if (Name == TEXT("234 VFX Flache Einschlagmulde"))
                Material = Bowl;
            else if (Name == TEXT("234 VFX Energieabfluss") || Name == TEXT("234 VFX Aufsteigender Schleier"))
                Material = Flow;
            if (!EffectMesh || !Material)
                continue;
            auto* Effect = CreateGroundEffect(this, EffectMesh, Material);
            if (bAura || bStone)
                for (int32 Slot = 1; Slot < Effect->GetNumMaterials(); ++Slot)
                    Effect->SetMaterial(Slot, Material);
            if (bAura)
            {
                Effect->SetForceDisableNanite(true);
                Effect->AttachToComponent(Weapon, FAttachmentTransformRules::SnapToTargetIncludingScale);
            }
            ButcherShockwaveEffects.Add(Binding.GetObjectGuid(), Effect);
        }
        return;
    }
    if (bAxeJump)
        return;
    if (bSlam)
    {
        if (!bEarthquake)
        {
            auto* Fissure = LoadShockwaveAsset<UStaticMesh>(TEXT("SM_Schmetterschlag_Bruchkante"), SlamFolder);
            auto* FissureTip = LoadShockwaveAsset<UStaticMesh>(TEXT("SM_Schmetterschlag_Bruchkante_Auslauf"), SlamFolder);
            if (Fissure && FissureTip)
                for (const auto& Binding : AsConst(Scene).GetBindings())
                {
                    const FString Name = BindingName(Scene, Binding.GetObjectGuid());
                    if (Name.StartsWith(TEXT("96 Erdspalte ")))
                        ButcherShockwaveEffects.Add(Binding.GetObjectGuid(),
                            CreateGroundEffect(this, Name.EndsWith(TEXT(".8")) ? FissureTip : Fissure, nullptr));
                }
        }
        return;
    }

    auto* Mist = LoadShockwaveAsset<UStaticMesh>(TEXT("SM_227_MistStream"));
    auto* MistMaterial = LoadShockwaveAsset<UMaterialInterface>(TEXT("M_227_MistStream"));
    auto* Dust = LoadShockwaveAsset<UMaterialInterface>(TEXT("M_227_DustPreview"));
    auto* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    for (const FMovieSceneBinding& Binding : AsConst(Scene).GetBindings())
    {
        const FString Name = BindingName(Scene, Binding.GetObjectGuid());
        const bool bMist = Name.StartsWith(TEXT("227 Smoke "));
        const bool bWave = Name.StartsWith(TEXT("227 Wave "));
        if (!(bMist && Mist && MistMaterial) && !(bWave && Sphere && Dust))
            continue;

        ButcherShockwaveEffects.Add(Binding.GetObjectGuid(),
            CreateGroundEffect(this, bMist ? Mist : Sphere, bMist ? MistMaterial : Dust));
    }
}

void ACelestCharacter::MulticastButcherShockwaveRelease_Implementation()
{
    if (ButcherGroundAttackSkill == CelestButcher::EarthquakeSkill)
        PlayDustFronts(this, 3, 500.);
    bButcherShockwaveReleased = ButcherShockwaveMontage != nullptr;
    if (bButcherShockwaveReleased)
    {
        ButcherShockwaveOrigin = GetMesh()->GetComponentTransform();
        const bool bShockwave = ButcherGroundAttackSkill == CelestButcher::ShockwaveSkill;
        const bool bReviewedGroundJump = UsesReviewedGroundJump(ButcherGroundAttackSkill);
        const bool bScaleWindup = bReviewedGroundJump || bShockwave || CelestButcher::UsesAxeJump(ButcherGroundAttackSkill) ||
            ButcherGroundAttackSkill == CelestButcher::ExecutionerSkill;
        if (auto* Instance = GetMesh()->GetAnimInstance();
            Instance && (bScaleWindup || CelestButcher::IsGroundSlam(ButcherGroundAttackSkill)))
        {
            const float Contact = PresentationContact(ButcherGroundAttackSkill);
            if (bScaleWindup)
            {
                Instance->Montage_SetPosition(ButcherShockwaveMontage, Contact);
                Instance->Montage_SetPlayRate(ButcherShockwaveMontage, bReviewedGroundJump ? ReviewedGroundJumpRate : 1.f);
            }
            else if (Instance->Montage_GetPosition(ButcherShockwaveMontage) < Contact)
                Instance->Montage_SetPosition(ButcherShockwaveMontage, Contact);
        }
    }
}

void ACelestCharacter::ClearButcherShockwave()
{
    for (const auto& Entry : ButcherShockwaveEffects)
        if (Entry.Value)
            Entry.Value->DestroyComponent();
    ButcherShockwaveEffects.Reset();
    ButcherGroundAttackSkill = 0;
    ButcherShockwaveSequence = nullptr;
    ButcherShockwaveMontage = nullptr;
    bButcherShockwaveReleased = false;
}

void ACelestCharacter::UpdateButcherShockwave()
{
    if (!ButcherShockwaveMontage)
        return;
    auto* Instance = GetMesh()->GetAnimInstance();
    if (!Instance || !Instance->Montage_IsPlaying(ButcherShockwaveMontage) || !ButcherShockwaveSequence)
    {
        ClearButcherShockwave();
        return;
    }

    auto& Scene = *ButcherShockwaveSequence->GetMovieScene();
    const double Seconds = Instance->Montage_GetPosition(ButcherShockwaveMontage);
    if (UStaticMeshComponent* Glow = ButcherShockwaveEffects.FindRef(ChargedGlowKey))
    {
        const double Progress = FMath::Clamp((Seconds - CelestButcher::ChargedStrikePose) /
            (.001 * CelestButcher::ChargedStrikeHold), 0., 1.);
        const bool bHolding = Seconds <= CelestButcher::ChargedStrikePose + .001 && !bButcherShockwaveReleased;
        auto* Weapon = FindObjectFast<UStaticMeshComponent>(this, FName(TEXT("ButcherCrystalGreataxe")));
        if (bHolding && Weapon)
        {
            const FTransform Local(FRotationMatrix::MakeFromXY(FVector::UpVector, FVector::ForwardVector).ToQuat(),
                                   FVector(42., 0., 69.), FVector(.32, .12, 1.));
            Glow->SetWorldTransform(Local * Weapon->GetComponentTransform());
            if (auto* Tint = Cast<UMaterialInstanceDynamic>(Glow->GetMaterial(0)))
                Tint->SetScalarParameterValue(TEXT("AgeFade"), .08 + .36 * Progress);
        }
        Glow->SetVisibility(bHolding && Weapon && GetMesh()->IsVisible());
    }
    const FFrameTime Time = Scene.GetTickResolution().AsFrameTime(Seconds);
    const FTransform MeshTransform = GetMesh()->GetComponentTransform();
    const TCHAR* AxeBinding = ButcherAxeBinding(ButcherGroundAttackSkill);
    if (!bButcherShockwaveReleased)
        ButcherShockwaveOrigin = MeshTransform;
    if (ButcherGroundAttackSkill == CelestButcher::EarthbreakerSkill)
    {
        if (auto* Axe = FindObjectFast<UStaticMeshComponent>(this, FName(TEXT("ButcherCrystalGreataxe")));
            Axe && Axe->GetAttachSocketName() == FName(TEXT("hand_r")))
        {
            // The preview uses this roll while keeping the wrist attachment and grip origin fixed.
            const float PreviewFrame = 15.f + float(Seconds) * 60.f / ReviewedGroundJumpRate;
            const float Roll = 90.f * FMath::SmoothStep(28.f, 47.f, PreviewFrame)
                * (1.f - FMath::SmoothStep(79.f, 95.f, PreviewFrame));
            Axe->SetRelativeRotation(CelestButcher::Stances[3].Rotation.Quaternion() *
                FQuat(FVector::UpVector, FMath::DegreesToRadians(Roll)));
        }
    }
    for (const FMovieSceneBinding& Binding : AsConst(Scene).GetBindings())
    {
        const FString Name = BindingName(Scene, Binding.GetObjectGuid());
        UStaticMeshComponent* Component = ButcherShockwaveEffects.FindRef(Binding.GetObjectGuid());
        const bool bAxe = Name == AxeBinding;
        if (bAxe && (UsesReviewedGroundJump(ButcherGroundAttackSkill) ||
                     ButcherGroundAttackSkill == CelestButcher::GroundSlamSkill))
            continue;
        if (bAxe)
            Component = FindObjectFast<UStaticMeshComponent>(this, FName(TEXT("ButcherCrystalGreataxe")));
        if (!Component)
            continue;
        FTransform Sample;
        if (!SampleTransform(Binding, Time, Sample, bAxe))
            continue;

        if (bAxe && ButcherGroundAttackSkill == CelestButcher::ChargedStrikeSkill &&
            Seconds < CelestButcher::ChargedStrikePose + .001f * .10f)
        {
            // Follow the blending palm until it reaches the authored axe track at frame 37.
            const auto& Fight = CelestButcher::Stances[3];
            const FTransform HoldDock(FQuat(0.11169533, -0.02364272, -0.70459855, 0.70036137), FVector(-7.05844230, 1.22890344, 2.72401995), FVector(1.00000000, 1.00000000, 1.00000000));
            FTransform Grip;
            const float Blend = FMath::Clamp(float((Seconds - CelestButcher::ChargedStrikePose) / (.001 * .10)), 0.f, 1.f);
            Grip.Blend(FTransform(Fight.Rotation, Fight.Position), HoldDock, Blend);
            Sample = Grip * GetMesh()->GetSocketTransform(TEXT("hand_r"), RTS_Component);
        }
        if (bAxe && ButcherGroundAttackSkill == CelestButcher::ShockwaveSkill)
            Sample.AddToTranslation(Sample.GetRotation().RotateVector(FVector(0., 0., CelestButcher::GripShiftCentimeters)));

        // The cosmetic axe follows the authored world-relative path during the cast.
        if (bAxe && Component->GetAttachParent())
            Component->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
        if (ButcherGroundAttackSkill == CelestButcher::ShockwaveSkill &&
            Name.StartsWith(TEXT("227 Wave ")))
        {
            FTransform Origin;
            if (SampleTransform(Binding, FFrameTime(0), Origin))
            {
                // The authored fifteen lobes are evenly spaced from -45 to +45 degrees.
                const int32 Lobe = FCString::Atoi(*Name.Right(2));
                const double ExtraYaw = (Lobe - 7) * (15. / 7.);
                FVector Offset = Sample.GetLocation() - Origin.GetLocation();
                const double Height = Offset.Z;
                Offset = Offset.RotateAngleAxis(ExtraYaw, FVector::UpVector) * (350. / 300.);
                Offset.Z = Height;
                Sample.SetLocation(Origin.GetLocation() + Offset);
                Sample.SetRotation(FQuat(FVector::UpVector, FMath::DegreesToRadians(ExtraYaw)) * Sample.GetRotation());
            }
        }
        const bool bAura = Name == ExecutionerAuraBinding;
        if (bAura)
            Component->SetRelativeTransform(Sample);
        else
            Component->SetWorldTransform(Sample * (bAxe ? MeshTransform : ButcherShockwaveOrigin));
        const bool bWake = IsBladeWake(Scene, Binding);
        const bool bVisible = GetMesh()->IsVisible() && (bWake ? Sample.GetScale3D().Z > .005 :
            bAxe || (Sample.GetScale3D().GetMax() > .005 &&
            (bAura || Name == ExecutionerTrailBinding || Name.StartsWith(TEXT("227 Smoke ")) || bButcherShockwaveReleased)));
        Component->SetVisibility(bVisible, true);
    }
}
