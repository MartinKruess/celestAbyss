#include "CelestCharacter.h"
#include "CelestDevMonster.h"
#include "CelestGameMode.h"
#include "CelestHealerSkillVisual.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestTamingChance.h"
#include "CelestCompanionState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"

namespace
{
    constexpr int32 Tamen = 133;
    constexpr double TestRangeCentimeters = 500.;
    const FCelestInventoryEntry* BindingStone(const ACelestPlayerState& State, const TCHAR* Key)
    {
        return State.Progress.Inventory.Entries.FindByPredicate([Key](const auto& Entry)
        {
            return Entry.DefinitionId == Key;
        });
    }

    bool CanTame(const ACelestDevMonster* Wolf)
    {
        return IsValid(Wolf) && Wolf->IsAlive() && Wolf->IsTamable()
            && Wolf->Behavior != ECelestDevMonsterState::Returning;
    }
}

void ACelestCharacter::StartTamingCast(const FCelestSkillSummary& Skill, ACelestCreature* Target)
{
    auto* State = GetPlayerState<ACelestPlayerState>();
    auto* Player = Cast<ACelestPlayerController>(GetController());
    if (!HasAuthority() || !State || !Player || Skill.LearnedLevel < 1 || Skill.LearnedLevel > 3) return;
    auto* Wolf = Cast<ACelestDevMonster>(Target);
    const auto* Definition = CanTame(Wolf) ? CelestCompanions::Definition(Wolf->TamingVariant()) : nullptr;
    if (!Definition || !ValidateSkillTarget(Target, TestRangeCentimeters))
    {
        Player->ClientInventoryNotice(TEXT("Wähle eine lebende, zähmbare Kreatur in Reichweite."));
        return;
    }
    if (!BindingStone(*State, Definition->Stone))
    {
        Player->ClientInventoryNotice(TEXT("Dir fehlt der passende Bindungsstein."));
        return;
    }
    if (!CelestCompanions::CanCatch(State->Progress, Definition->Variant))
    {
        Player->ClientInventoryNotice(TEXT("Formation und Inventar sind voll."));
        return;
    }
    if (GetVelocity().SizeSquared2D() > 25 || GetCharacterMovement()->IsFalling()
        || State->SkillCooldownRemaining(Tamen, GetWorld()->GetTimeSeconds()) > 0) return;
    const int32 RankIndex = Skill.LearnedLevel - 1;
    if (!State->CanAffordSkillMana(100. + 25. * RankIndex, Tamen))
    {
        Player->ClientInventoryNotice(TEXT("Nicht genug Mana."));
        return;
    }

    const double Duration = State->EffectiveSkillCast(3. - .5 * RankIndex, Tamen);
    CancelHealingAura();
    CastAction = FCelestCastContext{};
    CastAction.Target = Target;
    CastAction.TamingChance = CelestTaming::Chance(Definition->MaximumChance, Wolf->Health / Wolf->MaxHealth, Skill.LearnedLevel);
    CastAction.TamingTargetLife = Wolf->GetTamingLife();
    CastingSkill = Tamen;
    bWantsToRun = false;
    BeginSkillAction(Duration);
    State->BreakStealth();
    Wolf->AddThreat(Player, 1., false);
    MulticastTamingVisual(Wolf, FVector::ZeroVector, float(Duration), uint8(ECelestTamingVisualPhase::Channel));
    if (Duration <= 0) CompleteTamingCast();
    else GetWorldTimerManager().SetTimer(CastAction.Timer, this, &ACelestCharacter::CompleteSkillCast, Duration, false);
}

void ACelestCharacter::CompleteTamingCast()
{
    auto* State = GetPlayerState<ACelestPlayerState>();
    auto* Player = Cast<ACelestPlayerController>(GetController());
    auto* Mode = GetWorld()->GetAuthGameMode<ACelestGameMode>();
    auto* Wolf = Cast<ACelestDevMonster>(CastAction.Target.Get());
    const auto* Skill = State ? State->Skills.FindByPredicate([](const auto& Entry) { return Entry.Number == Tamen; }) : nullptr;
    const double Now = GetWorld()->GetTimeSeconds();
    if (!CanTame(Wolf) || Wolf->GetTamingLife() != CastAction.TamingTargetLife)
    {
        if (Player) Player->ClientInventoryNotice(TEXT("Zähmung abgebrochen: Das Ziel ist nicht mehr verfügbar."));
        CancelSkillCast();
        return;
    }
    if (!HasAuthority() || !State || !Player || !Mode || !State->bCharacterLoaded || State->bDead || State->Health.Current <= 0
        || !Skill || !State->CanUseSkill(*Skill) || Skill->LearnedLevel < 1 || Skill->LearnedLevel > 3
        || !ValidateSkillTarget(Wolf, TestRangeCentimeters) || State->SkillCooldownRemaining(Tamen, Now) > 0
        || GetVelocity().SizeSquared2D() > 25 || GetCharacterMovement()->IsFalling())
    {
        CancelSkillCast();
        return;
    }

    const int32 RankIndex = Skill->LearnedLevel - 1;
    const bool bResolved = Mode->ResolveCreatureTaming(Player, Wolf, State->EffectiveSkillMana(100. + 25. * RankIndex, Tamen),
        State->EffectiveSkillCooldown(60. - 10. * RankIndex, Tamen), CastAction.TamingChance);
    if (!bResolved)
    {
        CancelSkillCast();
        return;
    }
    FinishSkillAction();
}

bool ACelestGameMode::ResolveCreatureTaming(ACelestPlayerController* Player, ACelestDevMonster* Wolf,
    double Mana, double Cooldown, double Chance)
{
    auto* State = InteractionPlayer(Player);
    const auto* Definition = CanTame(Wolf) ? CelestCompanions::Definition(Wolf->TamingVariant()) : nullptr;
    if (!State || !Definition || !FMath::IsFinite(Mana) || Mana<0 || State->Mana.Current<Mana) return false;
    const auto* Stone = BindingStone(*State, Definition->Stone);
    if (!Stone || !CelestCompanions::CanCatch(State->Progress, Definition->Variant)) return false;
    FCelestPlayState Proposed = State->Progress;
    if (!Proposed.Inventory.ConsumeOne(Stone->InstanceId)) return false;
    const bool bSuccess = FMath::FRand() < Chance;
    if (bSuccess)
    {
        if (!CelestCompanions::Catch(Proposed,Definition->Variant)) return false;
        auto& Pet=Proposed.Companions.Last();
        Pet.ExperienceToNext=State->GetStatProfile().ExperienceToNext.FindRef(Pet.Level);
    }
    if (!State->SpendMana(Mana)) return false;
    State->Progress.Inventory = MoveTemp(Proposed.Inventory);
    State->Progress.Companions = MoveTemp(Proposed.Companions);
    State->RecordSkillCooldown(Tamen, Cooldown, GetWorld()->GetTimeSeconds());
    if (auto* Caster = Cast<ACelestCharacter>(Player->GetPawn()))
    {
        const FVector Ground = Wolf->GetActorLocation() - FVector(0, 0, Wolf->GetSimpleCollisionHalfHeight() - 2.);
        Caster->MulticastTamingVisual(Wolf, Ground, 0.f,
            uint8(bSuccess ? ECelestTamingVisualPhase::Success : ECelestTamingVisualPhase::Failure));
    }
    if (bSuccess) Wolf->CompleteTaming();
    CompleteInventoryMutation(Player);
    if (bSuccess) Player->OfferCaughtCompanionName(State->Progress.Companions.Last().Id);
    Player->ClientInventoryNotice(bSuccess ? FString::Printf(TEXT("%s gezähmt."), Definition->Name) : TEXT("Zähmung fehlgeschlagen."));
    return true;
}

void ACelestCharacter::MulticastTamingVisual_Implementation(AActor* Target, FVector_NetQuantize Ground, float Duration, uint8 Phase)
{
    if (GetNetMode() == NM_DedicatedServer || Phase > uint8(ECelestTamingVisualPhase::Cancel))
        return;
    const auto Outcome = ECelestTamingVisualPhase(Phase);
    if (Outcome == ECelestTamingVisualPhase::Channel)
    {
        if (IsValid(TamingVisual))
            TamingVisual->Destroy();
        TamingVisual = nullptr;
        if (IsValid(Target))
            if (auto* Visual = GetWorld()->SpawnActor<ACelestHealerSkillVisual>())
            {
                TamingVisual = Visual;
                Visual->StartTaming(this, Target, Duration);
            }
    }
    else if (IsValid(TamingVisual))
    {
        TamingVisual->EndTaming(Outcome, Ground);
        TamingVisual = nullptr;
    }
}
