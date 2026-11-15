#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCombatHit.h"
#include "CelestCreature.h"
#include "CelestTrainingTarget.h"
#include "CelestPlayerState.h"
#include "Engine/World.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestCombatCoreTest,"Celest.Combat.Core",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestCombatCoreTest::RunTest(const FString&)
{
    using namespace CelestCombat;
    FRatings Attacker,Defender;FHitOutcome Outcome;FHitRules Rules;
    Defender.Dodge=350;
    RollHit(Attacker,Defender,Rules,.24,.99,.99,Outcome);
    TestTrue(TEXT("Zero accuracy versus maximum dodge misses above 23.33 percent"),Outcome.bMissed);
    TestTrue(TEXT("A roll that would otherwise hit is dodged"),Outcome.bDodged);
    RollHit(Attacker,Defender,Rules,.9,.99,.99,Outcome);
    TestTrue(TEXT("A roll above the undodged chance is a miss"),Outcome.bMissed&&!Outcome.bDodged);
    RollHit(Attacker,Defender,Rules,.23,.99,.99,Outcome);
    TestFalse(TEXT("Zero accuracy still hits below 23.33 percent"),Outcome.bMissed);
    Attacker.Accuracy=350;
    RollHit(Attacker,Defender,Rules,.733,.99,.99,Outcome);TestFalse(TEXT("Maximum accuracy versus dodge hits below 73.33 percent"),Outcome.bMissed);
    RollHit(Attacker,Defender,Rules,.734,.99,.99,Outcome);TestTrue(TEXT("Maximum accuracy versus dodge misses above 73.33 percent"),Outcome.bMissed);
    Defender.Dodge=0;Defender.Block=350;Defender.AdditionalBlock=.1;Attacker.Penetration=350;
    RollHit(Attacker,Defender,Rules,0,.09,.99,Outcome);TestTrue(TEXT("Equal penetration leaves ten additional block points"),Outcome.bBlocked);
    Defender.Block=0;Defender.AdditionalBlock=.6;
    RollHit(Attacker,Defender,Rules,0,0,.99,Outcome);TestFalse(TEXT("Penetration also removes additional block"),Outcome.bBlocked);
    Defender.Block=350;Defender.AdditionalBlock=0;Attacker.Penetration=0;Rules.BlockableFraction=.2;
    RollHit(Attacker,Defender,Rules,0,0,.99,Outcome);TestTrue(TEXT("Partial block retains eighty percent"),FMath::IsNearlyEqual(Outcome.DamageMultiplier,.8));
    Rules.BlockableFraction=0;RollHit(Attacker,Defender,Rules,0,0,.99,Outcome);TestFalse(TEXT("Unblockable attacks ignore even successful block roll"),Outcome.bBlocked);
    Attacker.Crit=350;Attacker.CriticalDamageBonus=1.5;
    RollHit(Attacker,Defender,Rules,0,0,0,Outcome);TestEqual(TEXT("150 percent critical bonus multiplies direct damage by 2.5"),Outcome.DamageMultiplier,2.5);
    Rules.bPeriodic=true;RollHit(Attacker,Defender,Rules,.999,0,0,Outcome);
    TestTrue(TEXT("Periodic damage neither misses, blocks nor crits"),!Outcome.bMissed&&!Outcome.bBlocked&&!Outcome.bCritical&&Outcome.DamageMultiplier==1);
    Rules={};Attacker={};Defender={};
    Attacker.BaseHitChance=.90;Defender.Dodge=350;
    RollHit(Attacker,Defender,Rules,.299,.99,.99,Outcome);TestFalse(TEXT("Normal monster retains thirty percent hit chance"),Outcome.bMissed);
    Attacker.BaseHitChance=.95;RollHit(Attacker,Defender,Rules,.349,.99,.99,Outcome);TestFalse(TEXT("Boss retains thirty-five percent hit chance"),Outcome.bMissed);
    FDamageParts Raw,Result;
    TestTrue(TEXT("Data-driven physical and magical scaling"),BuildAttack({40,60},{100,200},{.5,.25},{10,20},Raw));
    TestEqual(TEXT("Physical portion"),Raw.Physical,100.);TestEqual(TEXT("Magical portion"),Raw.Magical,130.);
    TestFalse(TEXT("Invalid scaling cannot create a hit"),BuildAttack({40,0},{100,0},{-1,0},{0,0},Result));
    TestFalse(TEXT("Overflow cannot create a hit"),BuildAttack({1e12,0},{1e12,0},{1e12,0},{0,0},Result));
    FDefenseProfile Profile;
    TestTrue(TEXT("Unarmored fixture preserves existing damage"),ResolveHit(Raw,10,Profile,Result));
    TestEqual(TEXT("Unarmored mixed hit"),Result.Total(),230.);
    Profile.Armor=EArmorRule::Monster;Profile.Physical=10*(25./6.);Profile.Magical=5*(25./6.);
    TestTrue(TEXT("Mixed damage uses each corresponding defense"),ResolveHit({100,200},10,Profile,Result));
    TestTrue(TEXT("Physical monster curve 30 percent"),FMath::IsNearlyEqual(Result.Physical,70.,1e-8));
    TestTrue(TEXT("Magical monster curve 20 percent"),FMath::IsNearlyEqual(Result.Magical,160.,1e-8));
    Profile.Reduction=.25;ResolveHit({100,200},10,Profile,Result);
    TestTrue(TEXT("Boss reduction uses same formula after armor"),FMath::IsNearlyEqual(Result.Total(),172.5,1e-8));
    Profile.bImmune=true;ResolveHit({100,200},10,Profile,Result);TestEqual(TEXT("Boss immunity blocks both portions"),Result.Total(),0.);
    Profile.Reduction=1.1;TestFalse(TEXT("Invalid reduction rejects hit"),ResolveHit({100,0},10,Profile,Result));
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    auto* Target=World->SpawnActor<ACelestCreature>();Target->InitializeCreature(1,1000,0,0);
    TestEqual(TEXT("Creatures start with eighty percent critical bonus"),Target->GetCombatRatings().CriticalDamageBonus,.8);
    TestEqual(TEXT("Normal creature base hit chance"),Target->GetCombatRatings().BaseHitChance,.90);
    Target->bBoss=true;TestEqual(TEXT("Boss base hit chance"),Target->GetCombatRatings().BaseHitChance,.95);
    auto Hit=HitEvent({100,200},10);
    Target->bUseMonsterArmor=true;Target->PhysicalDefense=10*(25./6.);Target->MagicalDefense=5*(25./6.);
    TestTrue(TEXT("Target resolves typed mixed hit"),FMath::IsNearlyEqual(double(Target->TakeDamage(300,Hit,nullptr,nullptr)),230.,1e-4));
    Target->DamageReduction=.25;
    TestTrue(TEXT("A phase change is read on the next hit, not cached in projectile"),FMath::IsNearlyEqual(double(Target->TakeDamage(300,Hit,nullptr,nullptr)),172.5,1e-4));
    Target->bDamageImmune=true;const double Before=Target->Health;
    TestEqual(TEXT("Immune hit causes no life loss"),Target->TakeDamage(300,Hit,nullptr,nullptr),0.f);
    TestEqual(TEXT("Immunity preserves life"),Target->Health,Before);
    Target->bDamageImmune=false;
    TestEqual(TEXT("Mismatched amount and damage components rejected"),Target->TakeDamage(400,Hit,nullptr,nullptr),0.f);
    auto* Dummy=World->SpawnActor<ACelestTrainingTarget>();
    Dummy->bUseMonsterArmor=true;Dummy->PhysicalDefense=Target->PhysicalDefense;Dummy->MagicalDefense=Target->MagicalDefense;
    for(int32 I=0;I<9;++I)Dummy->TakeDamage(300,Hit,nullptr,nullptr);
    TestEqual(TEXT("Nine projectiles remain nine independently counted hits"),Dummy->Hits.Count,9);
    TestTrue(TEXT("Training target uses the same defense calculation"),FMath::IsNearlyEqual(Dummy->Hits.TotalDamage,9*230.,1e-6));
    TestTrue(TEXT("Training still receives damage after nominal life is exhausted"),Dummy->Health==0&&!Dummy->bDead);
    auto Dot=HitEvent({0,10},10,true);TestTrue(TEXT("Periodic marker survives typed hit construction"),Dot.bPeriodic);
    auto* RollTarget=World->SpawnActor<ACelestCreature>();RollTarget->InitializeCreature(1,1000,0,0);
    RollTarget->AdditionalBlockChance=1;
    auto Blocked=HitEvent({100,0});Blocked.bHasAttackerRatings=true;Blocked.AttackerRatings.BaseHitChance=1;
    TestEqual(TEXT("Server actor blocks full direct damage"),RollTarget->TakeDamage(100,Blocked,nullptr,nullptr),0.f);
    TestEqual(TEXT("Blocked hit preserves health"),RollTarget->Health,1000.);
    Blocked.BlockableFraction=.2;
    TestEqual(TEXT("Server actor preserves nonblockable physical portion"),RollTarget->TakeDamage(100,Blocked,nullptr,nullptr),80.f);
    Blocked.Parts={0,100};
    TestEqual(TEXT("Magical damage uses the same partial block"),RollTarget->TakeDamage(100,Blocked,nullptr,nullptr),80.f);
    Blocked.bPeriodic=true;Blocked.AttackerRatings.Crit=350;Blocked.AttackerRatings.CriticalDamageBonus=1.5;
    RollTarget->Dodge=350;
    TestEqual(TEXT("Applied DoT ignores block, dodge and critical multiplier"),RollTarget->TakeDamage(100,Blocked,nullptr,nullptr),100.f);
    auto* Player=World->SpawnActor<ACelestPlayerState>();Player->bCharacterLoaded=true;Player->Health=CelestStats::ClampVital(1000,1000);
    FRatings Guaranteed;Guaranteed.BaseHitChance=1;
    TestEqual(TEXT("Player receives the same central mixed damage"),Player->ReceiveCombatHit({100,200},1,Guaranteed),300.);
    Player->ChangeHealth(100);TestEqual(TEXT("Healing remains an exact support amount"),Player->Health.Current,800.);
    auto* Preview=World->SpawnActor<ACelestCreature>();Preview->InitializeCreature(1,1000,0,0);Preview->Accuracy=350;
    TestEqual(TEXT("Creature attack entry point uses the player resolver"),Preview->AttackPlayer(Player,{50,50}),100.);
    World->DestroyWorld(false);return true;
}
#endif
