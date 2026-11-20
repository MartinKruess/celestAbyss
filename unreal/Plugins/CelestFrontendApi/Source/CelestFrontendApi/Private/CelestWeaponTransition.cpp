#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestRoguePresentation.h"
#include "CelestButcherPresentation.h"
#include "CelestArrowProjectile.h"
#include "Animation/AnimSequence.h"
#include "Engine/World.h"

void ACelestCharacter::SetFieldWeaponsDrawn(bool Drawn)
{
    if (!HasAuthority() || (bFieldWeaponsInitialized && bFieldWeaponsDrawn == Drawn)) return;
    bFieldWeaponsDrawn = Drawn;
    bFieldWeaponsInitialized = true;
    if (!Drawn)
    {
        ServerCancelCombatAction_Implementation();
        bBowTargetSelected = false;
        BowReadyUntil = BowShotUntil = 0;
    }
}

void ACelestCharacter::SetWeaponMounted(bool Mounted)
{
    if (!HasAuthority() || bWeaponMounted == Mounted) return;
    bWeaponMounted = Mounted;
    if (Mounted) ServerCancelCombatAction_Implementation();
    ForceNetUpdate();
}

void ACelestCharacter::UpdateWeaponTransition(float Seconds)
{
    const auto* S = GetPlayerState<ACelestPlayerState>();
    if (!S || GetNetMode() == NM_DedicatedServer) return;
    const FString& Key = S->Character.ClassKey;
    const bool Knight = Key.Equals(TEXT("knight"), ESearchCase::IgnoreCase);
    const bool Rogue = CelestRogue::IsClass(Key);
    const bool Adventurer = Key.Equals(TEXT("adventurer"), ESearchCase::IgnoreCase);
    const bool Butcher = CelestButcher::IsClass(Key);
    const bool Ranged = CelestArrow::IsAutoAttackClass(Key);
    if (!Knight && !Rogue && !Adventurer && !Butcher && !Ranged) return;
    if (IsSkillMontagePlaying() && !S->bDead)
    {
        // A confirmed attack owns its weapon for the entire authored recovery,
        // including instant casts whose replicated resting stance stays Idle.
        bWeaponTransitionInitialized = true;
        bPreviousWeaponWanted = true;
        bLocalWeaponEquipped = true;
        bWeaponTransitionActive = false;
        WeaponTransitionWeight = 0;
        return;
    }
    // The accepted Knight field stance has the shield on the forearm while the
    // sword remains at the belt. Preserve that independent four-stage contract.
    const bool Wanted = !S->bDead && BowPresentation >= (Knight ? 2 : 1);
    if (!bWeaponTransitionInitialized)
    {
        bWeaponTransitionInitialized = true;
        bPreviousWeaponWanted = Wanted;
        bLocalWeaponEquipped = Wanted;
    }
    if (Wanted != bPreviousWeaponWanted)
    {
        const TCHAR* Name = Rogue ? TEXT("A_Draw_DualDaggers_InPlace") : Knight ? TEXT("A_Draw_Knight") :
            Ranged ? TEXT("A_Draw_BowCrossbow") : TEXT("A_Draw_Adventurer");
        const FString Path = FString::Printf(TEXT("/Game/Combat/Animations/WeaponDraw/%s.%s"), Name, Name);
        auto* Clip = LoadObject<UAnimSequence>(nullptr, *Path, nullptr, LOAD_NoWarn);
        if (Clip)
        {
            const bool Reversing = bWeaponTransitionActive && WeaponTransitionClip == Clip;
            WeaponTransitionClip = Clip;
            if (!Reversing) WeaponTransitionPosition = Wanted ? 0. : Clip->GetPlayLength();
            const auto* Grip = Clip->AuthoredSyncMarkers.FindByPredicate([](const auto& M) {
                return M.MarkerName == FName(TEXT("WeaponDrawGrip")); });
            WeaponTransitionGrip = Grip ? Grip->Time : Rogue ? 126.f / 96.f :
                Adventurer || Butcher ? 60.f / 88.f : Clip->GetPlayLength() * .5f;
            bWeaponTransitionActive = true;
            bWeaponTransitionDrawing = Wanted;
        }
        else bLocalWeaponEquipped = Wanted;
        bPreviousWeaponWanted = Wanted;
    }
    const float Delta = FMath::Max(0.f, Seconds);
    if (bWeaponTransitionActive && WeaponTransitionClip)
    {
        const double End = WeaponTransitionClip->GetPlayLength();
        WeaponTransitionPosition = FMath::Clamp(WeaponTransitionPosition + (bWeaponTransitionDrawing ? Delta : -Delta), 0., End);
        bLocalWeaponEquipped = WeaponTransitionPosition >= WeaponTransitionGrip;
        WeaponTransitionWeight = FMath::Min(1.f, WeaponTransitionWeight + Delta / .08f);
        if ((bWeaponTransitionDrawing && WeaponTransitionPosition >= End) ||
            (!bWeaponTransitionDrawing && WeaponTransitionPosition <= 0))
        {
            bWeaponTransitionActive = false;
            bLocalWeaponEquipped = Wanted;
        }
    }
    else WeaponTransitionWeight = FMath::Max(0.f, WeaponTransitionWeight - Delta / .15f);
}
