#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestTrainingTarget.h"
#include "CelestRogueExecution.h"
#include "CelestSkillDamage.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonSerializer.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestRogueTimingTest, "Celest.Skills.RogueTiming",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCelestRogueTimingTest::RunTest(const FString&)
{
    FString Path, Text;
    TArray<TSharedPtr<FJsonValue>> Cases;
    FCelestAdmission Admission;
    bool bFound = false;
    if (!FParse::Value(FCommandLine::Get(), TEXT("CelestLearningFixtures="), Path) ||
        !FFileHelper::LoadFileToString(Text, *Path) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Cases)) return false;
    for (const auto& Value : Cases)
    {
        FString Json;
        FJsonSerializer::Serialize(Value->AsObject().ToSharedRef(), TJsonWriterFactory<>::Create(&Json));
        FCelestAdmission Candidate;
        if (!CelestPlayProtocol::ParseAdmission(Json, Candidate)) return false;
        if (Candidate.Character.ClassKey == TEXT("villian")) { Admission = Candidate; bFound = true; }
    }
    if (!bFound) return false;
    for (auto& Skill : Admission.Skills) if (Skill.Number == 20)
    {
        Skill.LearnedLevel = 10;
        Admission.State.LearnedSkills.Add({20, 10});
        TestEqual(TEXT("Real backend supplies all ten Breaker ranks"), Skill.ProjectileRanks.Num(), 10);
        for (auto& Rank : Skill.ProjectileRanks) Rank.HitEffects.bGuaranteedHit = true;
    }
    auto* World = UWorld::CreateWorld(EWorldType::Game, false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    World->InitializeActorsForPlay(FURL());
    World->TimeSeconds = 10;
    auto* Character = World->SpawnActor<ACelestCharacter>(FVector(3000, 0, 100), FRotator::ZeroRotator);
    auto* State = World->SpawnActor<ACelestPlayerState>();
    auto* Controller = World->SpawnActor<ACelestPlayerController>();
    Controller->SetPlayerState(State); Controller->Possess(Character); Character->SetPlayerState(State);
    State->Load(Admission);
    Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    auto* Target = World->SpawnActor<ACelestCreature>(FVector(3100, 0, 100), FRotator::ZeroRotator);
    Target->InitializeCreature(100, 1.e6, 0, 0);
    auto* Definition = State->Skills.FindByPredicate([](const auto& Skill) { return Skill.Number == 20; });
    if (!Definition || Definition->ProjectileRanks.Num() != 10) { World->DestroyWorld(false); return false; }
    for (auto& Value : State->Stats.Values)
    {
        if (Value.Key == TEXT("critChanceRating")) Value.Value = 0;
        if (Value.Key == TEXT("criticalDamageBonus")) Value.Value = 1;
    }
    FCelestToolbarSkill Binding; Binding.Bar = 1; Binding.Index = 0; Binding.Number = 20;
    State->Progress.ToolbarSkills = {Binding};
    auto Near = [&](const TCHAR* Label, double Actual, double Expected) {
        TestTrue(Label, FMath::IsNearlyEqual(Actual, Expected, .03));
    };
    Near(TEXT("Zero-cast Breaker skips its entry, not the attack"),CelestRogueExecution::ContactSeconds(20),53./60.);
    Near(TEXT("Shadow Strike contact follows preparation and then its attack"),CelestRogueExecution::ContactSeconds(92,0,.1),.1+19./60.);
    Near(TEXT("Changing cast leaves the two-contact attack spacing unchanged"),
        CelestRogueExecution::ContactSeconds(20,1,2.)-CelestRogueExecution::ContactSeconds(20,0,2.),33./60.);
    auto Reset = [&]() {
        Character->CancelSkillCast(); State->SkillCooldowns.Empty(); State->Mana.Current = State->Mana.Maximum;
        Target->Health = Target->MaxHealth; Target->AdditionalBlockChance = 0;
        Target->SetActorLocation({3100, 0, 100}); World->TimeSeconds += 10;
        Definition->ProjectileRanks.Last().HitEffects.bGuaranteedCritical = false;
    };
    CelestCombat::FDamageParts Raw;
    TestTrue(TEXT("Shared damage calculation succeeds"), CelestSkillDamage::Physical(State, Definition->ProjectileRanks.Last(), 20, Raw));
    Reset();
    const double Mana = State->Mana.Current;
    Character->ServerCastToolbarSkill_Implementation(1, 0, Target);
    const double Start = World->TimeSeconds;
    TestEqual(TEXT("Normal toolbar dispatch begins Breaker"), Character->CastingSkill, 20);
    Character->CompleteSkillCast(); Character->ReleaseRogueTimedStrike();
    Near(TEXT("No early contact"), Target->Health, 1.e6);
    Near(TEXT("No early payment"), State->Mana.Current, Mana);
    TestTrue(TEXT("No early cooldown"), State->SkillCooldowns.IsEmpty());
    World->TimeSeconds = Start + CelestRogueExecution::ContactSeconds(20);
    Character->ReleaseRogueTimedStrike();
    Near(TEXT("First contact deals one full hit"), 1.e6 - Target->Health, Raw.Total());
    Near(TEXT("Mana paid once"), State->Mana.Current, Mana - 398);
    Near(TEXT("Cooldown begins at actual first contact"), State->SkillCooldownRemaining(20, World->TimeSeconds), 43);
    TestTrue(TEXT("Landed noncritical first hit grants second critical"), Character->CastAction.TimedStrike.bForceSecondCritical);
    const double AfterFirst = Target->Health;
    Character->ReleaseRogueTimedStrike(); Character->CompleteSkillCast();
    Near(TEXT("Duplicate completion cannot create an early second hit"), Target->Health, AfterFirst);
    World->TimeSeconds = Start + CelestRogueExecution::ContactSeconds(20, 1);
    Character->ReleaseRogueTimedStrike();
    Near(TEXT("Second contact is critical after noncritical first"), 1.e6 - Target->Health, Raw.Total() * 3);
    Near(TEXT("Second contact does not pay again"), State->Mana.Current, Mana - 398);
    TestEqual(TEXT("Only one cooldown"), State->SkillCooldowns.Num(), 1);
    Character->ReleaseRogueTimedStrike(); Near(TEXT("No third contact"), 1.e6 - Target->Health, Raw.Total() * 3);

    Reset(); Definition->ProjectileRanks.Last().HitEffects.bGuaranteedCritical = true;
    Character->ServerCastToolbarSkill_Implementation(1, 0, Target);
    const double CriticalStart = World->TimeSeconds;
    World->TimeSeconds = CriticalStart + CelestRogueExecution::ContactSeconds(20);
    Character->ReleaseRogueTimedStrike();
    TestFalse(TEXT("Critical first hit does not force another critical"), Character->CastAction.TimedStrike.bForceSecondCritical);
    Character->CastAction.AttackRank.HitEffects.bGuaranteedCritical = false;
    World->TimeSeconds = CriticalStart + CelestRogueExecution::ContactSeconds(20, 1);
    Character->ReleaseRogueTimedStrike(); Near(TEXT("Second contact uses normal critical roll"), 1.e6 - Target->Health, Raw.Total() * 3);

    Reset();
    const double OldPenetration = State->Stats.Get(TEXT("penetration"));
    for (auto& Value : State->Stats.Values) if (Value.Key == TEXT("penetration")) Value.Value = 0;
    Target->AdditionalBlockChance = 1;
    Character->ServerCastToolbarSkill_Implementation(1, 0, Target);
    const double BlockStart = World->TimeSeconds;
    World->TimeSeconds = BlockStart + CelestRogueExecution::ContactSeconds(20);
    Character->ReleaseRogueTimedStrike();
    Near(TEXT("First contact can be blocked independently"), Target->Health, 1.e6);
    TestTrue(TEXT("Blocked noncritical contact still grants the second critical"), Character->CastAction.TimedStrike.bForceSecondCritical);
    Target->AdditionalBlockChance = 0;
    World->TimeSeconds = BlockStart + CelestRogueExecution::ContactSeconds(20, 1);
    Character->ReleaseRogueTimedStrike(); Near(TEXT("Second hit retains its own block and critical resolution"), 1.e6 - Target->Health, Raw.Total() * 2);
    for (auto& Value : State->Stats.Values) if (Value.Key == TEXT("penetration")) Value.Value = OldPenetration;

    Reset(); Character->ServerCastToolbarSkill_Implementation(1, 0, Target);
    World->TimeSeconds += CelestRogueExecution::ContactSeconds(20); Character->ReleaseRogueTimedStrike();
    const double Paid = State->Mana.Current, CancelHealth = Target->Health;
    Character->CancelSkillCast(); World->TimeSeconds += 3; Character->ReleaseRogueTimedStrike();
    Near(TEXT("Cancellation prevents the second strike"), Target->Health, CancelHealth);
    Near(TEXT("Cancellation does not refund the committed first strike"), State->Mana.Current, Paid);
    Reset(); Character->ServerCastToolbarSkill_Implementation(1, 0, Target);
    World->TimeSeconds += CelestRogueExecution::ContactSeconds(20); Character->ReleaseRogueTimedStrike();
    const double BeforeLeave = Target->Health; Target->SetActorLocation({4000, 0, 100});
    World->TimeSeconds += 1; Character->ReleaseRogueTimedStrike();
    Near(TEXT("Out-of-range target receives no follow-up"), Target->Health, BeforeLeave);
    TestEqual(TEXT("Failed follow-up clears cast"), Character->CastingSkill, 0);
    Reset(); Character->ServerCastToolbarSkill_Implementation(1, 0, Target);
    ++State->CombatLifeId; World->TimeSeconds += 3; Character->ReleaseRogueTimedStrike();
    Near(TEXT("Life change prevents stale damage"), Target->Health, 1.e6);
    auto* Training = World->SpawnActor<ACelestTrainingTarget>(FVector(3300, 0, 100), FRotator::ZeroRotator);
    auto Event = CelestCombat::HitEvent({100, 0}, 65); Event.HitEffects.bGuaranteedHit = true;
    Event.HitEffects.bGuaranteedCritical = true; Event.ResolvedOutcome = MakeShared<CelestCombat::FHitOutcome>();
    Training->TakeDamage(100, Event, Controller, Character);
    TestTrue(TEXT("Training target returns the actual critical outcome too"), Event.ResolvedOutcome->bCritical);
    GEngine->DestroyWorldContext(World); World->DestroyWorld(false);
    return true;
}
#endif
