#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestSpatialTargets.h"
#include "CelestCharacter.h"
#include "CelestSkillDamage.h"
#include "EngineUtils.h"
#include "HAL/PlatformTime.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Net/RepLayout.h"
#include "Net/DataBunch.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestCombatReuseTest, "Celest.Combat.Reuse",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCelestCombatReuseTest::RunTest(const FString &)
{
    auto *World = UWorld::CreateWorld(EWorldType::Game, false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    World->InitializeActorsForPlay(FURL());
    World->TimeSeconds = 10;
    auto *State = World->SpawnActor<ACelestPlayerState>();
    CelestCombat::FDamageParts Damage;
    double Applied;
    TestTrue(TEXT("Physical skill uses the shared damage builder"),
             CelestSkillDamage::Channel(State, 31, 100, 40, true, Damage, Applied));
    TestEqual(TEXT("Base and attack sum once"), Damage.Physical, 140.);
    TestEqual(TEXT("Physical skill has no magical leakage"), Damage.Magical, 0.);
    TestTrue(TEXT("Magical phases share builder and scale once"),
             CelestSkillDamage::Channel(State, 31, 100, 40, false, Damage, Applied, .5));
    TestEqual(TEXT("Phase scales full damage"), Damage.Magical, 70.);
    TestEqual(TEXT("DoT receives the same multiplier"), Applied, .5);
    State->RecordSkillCooldown(1, 5, 10);
    TestEqual(TEXT("Immediate cooldown"), State->SkillCooldownRemaining(1, 10), 5.);
    State->RecordSkillCooldown(1, 2, 11);
    TestEqual(TEXT("Refresh replaces rather than duplicates"), State->SkillCooldowns.Num(), 1);
    TestEqual(TEXT("Refreshed end"), State->SkillCooldownRemaining(1, 11), 2.);
    State->RecordSkillCooldown(70, 7, 12, 15);
    const auto *Burst = State->SkillCooldowns.FindByPredicate([](const auto &C) { return C.Number == 70; });
    TestTrue(TEXT("Burst delay and duration remain separate"),
             Burst && Burst->StartsAt == 15 && Burst->Until == 22 && Burst->Duration == 7);
    State->RecordSkillCooldown(186, .25, 14);
    TestEqual(TEXT("Expired cooldown is trimmed"), State->SkillCooldowns.Num(), 2);
    TestEqual(TEXT("Fixed cooldown is not modified twice"), State->SkillCooldownRemaining(186, 14), .25);
    State->RecordSkillCooldown(186, -1, 14);
    TestEqual(TEXT("Invalid replacement preserves valid cooldown"), State->SkillCooldownRemaining(186, 14), .25);

    auto *Near = World->SpawnActor<ACelestCreature>(FVector(100, 0, 0), FRotator::ZeroRotator);
    auto *Far = World->SpawnActor<ACelestCreature>(FVector(10000, 0, 0), FRotator::ZeroRotator);
    auto *Extra = NewObject<UBoxComponent>(Near);
    Extra->SetupAttachment(Near->GetRootComponent());
    Extra->InitBoxExtent(FVector(30));
    Extra->SetCollisionProfileName(TEXT("BlockAll"));
    Extra->RegisterComponent();
    const auto Nearby = CelestSpatialTargets::Gather(World, FVector::ZeroVector, 300);
    TestTrue(TEXT("Broad phase contains nearby creature"), Nearby.Contains(Near));
    TestFalse(TEXT("Broad phase excludes distant creature"), Nearby.Contains(Far));
    TestEqual(TEXT("Multiple collision components yield one actor"),
              Nearby.FilterByPredicate([&](const auto *C) { return C == Near; }).Num(), 1);
    Near->SetActorLocation(FVector(10000, 0, 0));
    TestFalse(TEXT("Moving out updates query without stale registry"),
              CelestSpatialTargets::Gather(World, FVector::ZeroVector, 300).Contains(Near));

    // A populated distant map must not inflate the local candidate set.
    Near->SetActorLocation(FVector(100, 0, 0));
    for (int32 I = 0; I < 1000; ++I)
        World->SpawnActor<ACelestCreature>(FVector(20000 + (I % 50) * 200, (I / 50) * 200, 0), FRotator::ZeroRotator);
    double Start = FPlatformTime::Seconds();
    int32 LocalCount = 0, ScanCount = 0;
    for (int32 I = 0; I < 100; ++I)
        LocalCount += CelestSpatialTargets::Gather(World, FVector::ZeroVector, 300).Num();
    const double LocalMs = (FPlatformTime::Seconds() - Start) * 1000;
    Start = FPlatformTime::Seconds();
    for (int32 I = 0; I < 100; ++I)
        for (TActorIterator<ACelestCreature> It(World); It; ++It)
            ++ScanCount;
    TestEqual(TEXT("Only local candidate returned in populated world"), LocalCount, 100);
    AddInfo(FString::Printf(
        TEXT("[CelestSpatialProbe] 100 queries: localCandidates=%d allActors=%d overlapMs=%.3f iteratorMs=%.3f"),
        LocalCount, ScanCount, LocalMs, (FPlatformTime::Seconds() - Start) * 1000));
    FCollisionQueryParams Query;
    CelestSpatialTargets::IgnoreCombatants(World, FVector::ZeroVector, FVector(200, 0, 0), FVector(1), Query);
    TestTrue(TEXT("Trace ignores intersecting combatant"), Query.GetIgnoredActors().Contains(Near->GetUniqueID()));
    TestFalse(TEXT("Trace does not accumulate distant actors"), Query.GetIgnoredActors().Contains(Far->GetUniqueID()));

    FCelestSkillSummary Server;
    Server.Number = 5;
    Server.CatalogName = TEXT("server-only original name");
    Server.DisplayManaMultiplier = .6;
    Server.DisplayCooldownReduction = 3;
    Server.DisplayCastReduction = .2;
    FCelestTargetedModifierRank Modifier;
    FCelestTargetedModifier Effect;
    Effect.ReplacementName = TEXT("server-only replacement rule");
    Modifier.Effects.Add(Effect);
    Server.TargetedModifierRanks.Add(Modifier);
    auto Layout = FRepLayout::CreateFromStruct(FCelestSkillSummary::StaticStruct());
    FNetBitWriter Writer(nullptr, 0);
    bool Unmapped = false;
    Layout->SerializePropertiesForStruct(FCelestSkillSummary::StaticStruct(), Writer, nullptr,
                                         FRepObjectDataBuffer(&Server), Unmapped);
    FCelestSkillSummary Client;
    FNetBitReader Reader(nullptr, Writer.GetData(), Writer.GetNumBits());
    Layout->SerializePropertiesForStruct(FCelestSkillSummary::StaticStruct(), Reader, nullptr,
                                         FRepObjectDataBuffer(&Client), Unmapped);
    TestFalse(TEXT("Catalogue round trip succeeds"), Reader.IsError() || Writer.IsError());
    TestTrue(TEXT("Execution modifier ranks stay on server"),
             Client.TargetedModifierRanks.IsEmpty() && Client.CatalogName.IsEmpty());
    TestEqual(TEXT("Tooltip mana modifier survives replication"), Client.DisplayManaMultiplier, .6);
    TestEqual(TEXT("Tooltip cooldown modifier survives replication"), Client.DisplayCooldownReduction, 3.);
    TestEqual(TEXT("Tooltip cast modifier survives replication"), Client.DisplayCastReduction, .2);

    for (const FName Name :
         {FName(TEXT("MulticastArrowFacing")), FName(TEXT("MulticastMeleeWindup")), FName(TEXT("MulticastSkillWindup")),
          FName(TEXT("MulticastMovementBuffActivated")), FName(TEXT("MulticastBodyBuffActivated")),
          FName(TEXT("MulticastMagicWindup")), FName(TEXT("MulticastSoulFacing"))})
        TestFalse(TEXT("Transient presentation does not occupy reliable queue"),
                  ACelestCharacter::StaticClass()->FindFunctionByName(Name)->HasAnyFunctionFlags(FUNC_NetReliable));
    for (const FName Name : {FName(TEXT("MulticastDash")), FName(TEXT("MulticastBoundRoll")),
                             FName(TEXT("MulticastArrowCharge")), FName(TEXT("MulticastBreakthroughPassage")),
                             FName(TEXT("MulticastShieldSkill")), FName(TEXT("MulticastCancelMagicWindup"))})
        TestTrue(TEXT("Movement and persistent-effect termination stay reliable"),
                 ACelestCharacter::StaticClass()->FindFunctionByName(Name)->HasAnyFunctionFlags(FUNC_NetReliable));
    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(false);
    return true;
}
#endif
