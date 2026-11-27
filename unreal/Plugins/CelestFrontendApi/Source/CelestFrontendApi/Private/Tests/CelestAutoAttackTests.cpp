#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestMagicFlight.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestAutoAttackTimingTest,"Celest.AutoAttack.Timing",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestAutoAttackTimingTest::RunTest(const FString&)
{
    CelestMagic::FAutoAttackTiming Timing;
    TestTrue(TEXT("An idle attacker can start immediately"),Timing.CanStart(0));
    Timing.Started(0);
    TestFalse(TEXT("Repeated input cannot increase attack rate"),Timing.CanStart(.9));
    TestTrue(TEXT("1.1 attacks per second allows next attack after 0.9091 seconds"),Timing.CanStart(1./1.1));
    Timing.bEnabled=true;
    Timing.SkillStarted(.2,.8);
    TestTrue(TEXT("Skill pauses rather than disables auto attack"),Timing.bEnabled);
    TestFalse(TEXT("Attack is blocked while skill runs"),Timing.CanStart(.99));
    TestFalse(TEXT("Attack remains blocked during half-second recovery"),Timing.CanStart(1.49));
    TestTrue(TEXT("Attack can resume half a second after skill ends"),Timing.CanStart(1.5));
    Timing.Started(2);
    Timing.SkillStarted(2.1,0);
    TestFalse(TEXT("Instant skill cannot bypass existing attack cadence"),Timing.CanStart(2.6));
    TestTrue(TEXT("Recovery and attack cadence must both expire"),Timing.CanStart(2+1./1.1));
    TestEqual(TEXT("Unarmed target acquisition range is ten metres"),CelestMagic::AttackRange,1000.);
    TestEqual(TEXT("Agreed comet flight speed is eleven metres per second"),CelestMagic::FlightSpeed,1100.);
    TestEqual(TEXT("Pursuit budget is fifteen metres"),CelestMagic::AttackRange*CelestMagic::PursuitRangeMultiplier,1500.);
    TestEqual(TEXT("Herbalist selects the green reference"),CelestMagic::CometStyleForClass(TEXT("herbalist")),uint8(0));
    TestEqual(TEXT("Ritualist selects dark with silver threads"),CelestMagic::CometStyleForClass(TEXT("ritualist")),uint8(1));
    TestEqual(TEXT("Luminet selects the light violet reference"),CelestMagic::CometStyleForClass(TEXT("luminet")),uint8(2));
    TestEqual(TEXT("Healer selects the additional blue-white style"),CelestMagic::CometStyleForClass(TEXT("healer")),uint8(3));
    TestTrue(TEXT("Healer is routed through the magical auto attack"),CelestMagic::IsMagicAutoAttackClass(TEXT("healer")));
    TestFalse(TEXT("A melee class is not silently converted to magic projectiles"),CelestMagic::IsMagicAutoAttackClass(TEXT("knight")));
    for (const TCHAR* Class : {TEXT("Druide"), TEXT("druid"), TEXT("Alchemist"), TEXT("Erzdruide")})
        TestEqual(TEXT("The Druid line uses the shared Energy Strike effect"), CelestMagic::SkillCometStyle(36,Class),
                  CelestMagic::HealerEnergyStrikeStyle);
    TestEqual(TEXT("Other Druid skills retain the green fallback"),CelestMagic::SkillCometStyle(125,TEXT("druid")),uint8(0));
    TestEqual(TEXT("Healer Energy Strike uses its warm palette"),CelestMagic::SkillCometStyle(36,TEXT("Healer")),CelestMagic::HealerEnergyStrikeStyle);
    TestEqual(TEXT("Priest Energy Strike uses the same warm palette"),CelestMagic::SkillCometStyle(36,TEXT("Priest")),CelestMagic::HealerEnergyStrikeStyle);
    TestEqual(TEXT("Other Healer skills retain the blue palette"),CelestMagic::SkillCometStyle(68,TEXT("Healer")),uint8(3));
    TestEqual(TEXT("Luminet Energy Strike remains violet"),CelestMagic::SkillCometStyle(36,TEXT("Luminet")),uint8(2));
    TestEqual(TEXT("Dark Pulse explicitly uses dark palette"),CelestMagic::SkillCometStyle(232,TEXT("Ritualist")),uint8(1));
    CelestMagic::FFlightPath Flight;
    const FVector End(600., 0., 0.);
    for (uint8 Variant : {uint8(0),uint8(1),uint8(2)})
    {
        Flight.Build(FVector::ZeroVector, End, FVector::ZeroVector, Variant);
        TestTrue(TEXT("Staff auto-attack keeps its curved departure"), Flight.Length > End.Length());
    }
    return true;
}
#endif
