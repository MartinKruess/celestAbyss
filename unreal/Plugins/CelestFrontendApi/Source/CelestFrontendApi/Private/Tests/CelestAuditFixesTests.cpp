#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestDebuffs.h"
#include "Engine/World.h"
#include "CelestCooldownPersistence.h"
#include "CelestPlayerState.h"
#include "CelestProjectileCollision.h"
#include "Components/SphereComponent.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestAuditFixesTest, "Celest.Combat.AuditFixes",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCelestAuditFixesTest::RunTest(const FString &)
{
    auto *World = UWorld::CreateWorld(EWorldType::Game, false);
    auto *Source = World->SpawnActor<AActor>();
    FCelestSkillCooldown Cool;Cool.Number=32;Cool.Duration=60;Cool.StartsAt=110;Cool.Until=170;
    const auto Saved=CelestCooldowns::Save({Cool},100,1800000000);
    TestEqual(TEXT("Delayed cooldown start persists in UTC"),Saved[0].StartsAt,1800000010.);
    const auto Restored=CelestCooldowns::Restore(Saved,10,1800000020);
    TestEqual(TEXT("Twenty offline seconds consume cooldown time"),Restored[0].Until,60.);
    TestEqual(TEXT("Duration remains valid for HUD progress"),Restored[0].Duration,60.);
    TestTrue(TEXT("Elapsed cooldown is not restored"),CelestCooldowns::Restore(Saved,10,1800000080).IsEmpty());
    TestTrue(TEXT("Saved UTC values are dedicated-only"),FindFProperty<FProperty>(FCelestPlayState::StaticStruct(),TEXT("SavedSkillCooldowns"))->HasAnyPropertyFlags(CPF_RepSkip));
    TestTrue(TEXT("Buff activation bonus is dedicated-only"),FindFProperty<FProperty>(FCelestActiveBuff::StaticStruct(),TEXT("bLevelBonus"))->HasAnyPropertyFlags(CPF_RepSkip));
    auto* Shape=NewObject<USphereComponent>(Source);CelestProjectileCollision::Configure(Shape);
    TestEqual(TEXT("Projectiles ignore one another without actor lists"),Shape->GetCollisionResponseToChannel(CelestProjectileCollision::Channel),ECR_Ignore);
    TestEqual(TEXT("Projectiles still hit NPCs"),Shape->GetCollisionResponseToChannel(ECC_Pawn),ECR_Block);
    auto* State=World->SpawnActor<ACelestPlayerState>();State->bCharacterLoaded=true;
    FCelestSkillSummary Base;Base.Number=6;Base.LearnedLevel=1;Base.bLearnedLevelKnown=true;Base.MovementBuffRanks.AddDefaulted();Base.MovementBuffRanks[0].DurationSeconds=20;
    auto Bonus=Base;Bonus.bHasLevelBonus=true;Bonus.MovementBuffRanks[0].DurationSeconds=22.5;
    State->BaseSkillCatalog={Base};State->BonusSkillCatalog={Bonus};State->Skills={Bonus};
    FCelestActiveBuff Activated;Activated.Number=6;Activated.Level=1;Activated.bLevelBonus=true;
    State->Skills={Base};
    TestEqual(TEXT("Changed selection preserves active buff rank"),State->BuffDefinition(Activated)->MovementBuffRanks[0].DurationSeconds,22.5);
    FCelestCreatureDebuff Replay;
    Replay.Kind = TEXT("replay");
    Replay.Until = 11;
    FCelestCreatureDebuff Dot;
    Dot.Key = TEXT("first");
    Dot.Kind = TEXT("dot");
    Dot.DamagePerTick = 10;
    Dot.Interval = 1;
    Dot.NextTick = 10;
    Dot.Until = 12;
    Dot.SourceActor = Source;
    Dot.Source=State;State->bCharacterLoaded=false;
    TArray<FCelestCreatureDebuff> Effects{Replay, Dot};
    int32 Ticks = 0;
    CelestDebuffs::ProcessPeriodic(Effects, 12, [&](const auto &) {
        ++Ticks;
        Effects.RemoveAll([](const auto &D) { return D.Kind == TEXT("replay"); });
        return true;
    });
    TestEqual(TEXT("Removing expired replay preserves all three due DoT ticks"), Ticks, 3);
    TestEqual(TEXT("Surviving DoT advances beyond final tick"), Effects[0].NextTick, 13.);
    TestEqual(TEXT("Disconnected source does not suppress remaining ticks"),Ticks,3);

    Effects = {Dot};
    Ticks = 0;
    CelestDebuffs::ProcessPeriodic(Effects, 12, [&](const auto &) {
        ++Ticks;
        Effects.Reset();
        return true;
    });
    TestEqual(TEXT("Removed current effect cannot tick again"), Ticks, 1);
    Effects = {Dot};
    Ticks = 0;
    TestFalse(TEXT("Lethal callback ends processing"), CelestDebuffs::ProcessPeriodic(Effects, 12, [&](const auto &) {
                  ++Ticks;
                  Effects.Reset();
                  return false;
              }));
    TestEqual(TEXT("Lethal hit is applied once"), Ticks, 1);

    Effects = {Dot};
    Ticks = 0;
    CelestDebuffs::ProcessPeriodic(Effects, 12, [&](const auto &) {
        ++Ticks;
        Effects = {Dot};
        return true;
    });
    TestEqual(TEXT("Replacement with same key is a new application, not old catch-up"), Ticks, 1);
    TestEqual(TEXT("Replacement is left for next processing pass"), Effects[0].NextTick, 10.);

    auto Second = Dot;
    Second.Key = TEXT("second");
    Effects = {Dot, Second};
    Ticks = 0;
    int32 SecondTicks = 0;
    CelestDebuffs::ProcessPeriodic(Effects, 12, [&](const auto &E) {
        if (E.Key == TEXT("first"))
            ++Ticks;
        else
            ++SecondTicks;
        Effects.Swap(0, 1);
        return true;
    });
    TestEqual(TEXT("Reordering preserves first effect ticks"), Ticks, 3);
    TestEqual(TEXT("Reordering neither skips nor duplicates second effect ticks"), SecondTicks, 3);
    World->DestroyWorld(false);
    return true;
}
#endif
