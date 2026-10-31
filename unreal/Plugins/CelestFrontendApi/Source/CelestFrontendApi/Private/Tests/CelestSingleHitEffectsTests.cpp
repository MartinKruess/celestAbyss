#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCreature.h"
#include "CelestTrainingTarget.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestCombatHit.h"
#include "CelestPlayTypes.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonSerializer.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestSingleHitEffectsTest,"Celest.Skills.SingleHitEffects",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestSingleHitEffectsTest::RunTest(const FString&)
{
 FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;TMap<int32,FCelestProjectileRank> Ranks;
 if(!FParse::Value(FCommandLine::Get(),TEXT("CelestLearningFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)
  ||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases)){AddError(TEXT("Missing catalog fixtures"));return false;}
 for(const auto& V:Cases){FString Json;FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&Json));FCelestAdmission A;
  if(!TestTrue(TEXT("Current catalog parses"),CelestPlayProtocol::ParseAdmission(Json,A)))continue;
  for(const auto& S:A.Skills)if(!S.ProjectileRanks.IsEmpty())Ranks.Add(S.Number,S.ProjectileRanks.Last());}
 for(int32 N:{17,72,234,213,218,37,89,111,115})if(!Ranks.Contains(N)){AddError(TEXT("Missing single-hit rank"));return false;}
 TestTrue(TEXT("Blood blade exports 6.5 percent actual-health heal"),FMath::IsNearlyEqual(Ranks[17].HitEffects.HealDamageFraction,.065,1e-10));
 TestEqual(TEXT("Executioner exports one-hit crit rating"),Ranks[234].HitEffects.CritRatingBonus,100.);
 TestEqual(TEXT("Draining arrow remains fixed healing"),Ranks[37].ArrowEffects.Heal,156.);
 CelestCombat::FRatings Base;Base.BaseHitChance=1;Base.Crit=200;
 const auto Boosted=CelestCombat::HitRatings(Base,Ranks[234].HitEffects);CelestCombat::FHitOutcome Outcome;
 TestEqual(TEXT("Critical bonus adds to current rating"),Boosted.Crit,300.);
 TestEqual(TEXT("Critical bonus leaves permanent rating unchanged"),Base.Crit,200.);
 CelestCombat::RollHit(Boosted,{}, {},0,0,.7,Outcome);TestTrue(TEXT("Existing critical curve uses the boosted rating"),Outcome.bCritical);
 CelestCombat::RollHit(Base,{}, {},0,0,.7,Outcome);TestFalse(TEXT("Other attacks use the original critical chance"),Outcome.bCritical);
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);W->TimeSeconds=10;
 auto* PC=W->SpawnActor<ACelestPlayerController>();auto* S=W->SpawnActor<ACelestPlayerState>();PC->SetPlayerState(S);
 S->bCharacterLoaded=true;S->Health=CelestStats::ClampVital(100,1000);
 auto Mob=[&](double Health){auto* M=W->SpawnActor<ACelestCreature>();M->InitializeCreature(1,Health,0,0);return M;};
 auto Event=[&](double Physical,double Magical){auto E=CelestCombat::HitEvent({Physical,Magical});E.bHasAttackerRatings=true;E.AttackerRatings.BaseHitChance=1;return E;};
 auto* T=Mob(1000);auto Heal=Event(100,0);Heal.HitEffects=Ranks[17].HitEffects;
 T->DamageReduction=.5;TestEqual(TEXT("Reduction applies before life steal"),T->TakeDamage(100,Heal,PC,S),50.f);
 TestTrue(TEXT("Heals actual reduced damage"),FMath::IsNearlyEqual(S->Health.Current,103.25,1e-8));
 auto* Low=Mob(10);Low->TakeDamage(100,Heal,PC,S);TestTrue(TEXT("Overkill heals only remaining HP"),FMath::IsNearlyEqual(S->Health.Current,103.9,1e-8));
 auto Drainer=Event(0,100);Drainer.HitEffects=Ranks[72].HitEffects;auto* DrainTarget=Mob(1000);
 const double BeforeDrain=S->Health.Current;DrainTarget->TakeDamage(100,Drainer,PC,S);
 TestTrue(TEXT("Life drainer combines fixed and percentage healing once"),FMath::IsNearlyEqual(S->Health.Current,BeforeDrain+352.,1e-8));
 DrainTarget->AdditionalBlockChance=1;const double BeforeBlock=S->Health.Current;DrainTarget->TakeDamage(100,Drainer,PC,S);
 TestEqual(TEXT("Full block prevents both life-drainer heal components"),S->Health.Current,BeforeBlock);
 const double Before=S->Health.Current;
 auto Miss=Heal;Miss.AttackerRatings.BaseHitChance=0;T->TakeDamage(100,Miss,PC,S);TestEqual(TEXT("Miss never heals"),S->Health.Current,Before);
 T->AdditionalBlockChance=1;T->TakeDamage(100,Heal,PC,S);TestEqual(TEXT("Full block never heals"),S->Health.Current,Before);T->AdditionalBlockChance=0;
 T->bDamageImmune=true;T->TakeDamage(100,Heal,PC,S);TestEqual(TEXT("Immunity never heals"),S->Health.Current,Before);T->bDamageImmune=false;
 auto* Dummy=W->SpawnActor<ACelestTrainingTarget>();Dummy->Health=0;Dummy->TakeDamage(100,Heal,PC,S);TestEqual(TEXT("Zero-health damage fixture cannot generate life steal"),S->Health.Current,Before);
 auto* Dark=Mob(10000);Dark->CreatureTypes={TEXT("dark"),TEXT("demon")};auto Light=Event(0,2000);Light.HitEffects=Ranks[213].HitEffects;
 TestTrue(TEXT("Eligible dark/demon bonus counts base only and only once"),FMath::IsNearlyEqual(double(Dark->TakeDamage(2000,Light,PC,S)),2062.75,1e-3));
 auto* Ordinary=Mob(10000);TestEqual(TEXT("Ordinary enemy gets no creature bonus"),Ordinary->TakeDamage(2000,Light,PC,S),2000.f);
 auto Prison=Ranks[218].Debuffs;CelestDebuffs::ApplyHitEffects(Ordinary,S,PC,218,Prison);
 auto Beam=Event(0,100);Beam.HitEffects.DamageSchool=TEXT("light");
 TestEqual(TEXT("Prison increases incoming light by three percent"),Ordinary->TakeDamage(100,Beam,PC,S),103.f);
 auto Fire=Event(0,100);TestEqual(TEXT("Other magical schools unchanged"),Ordinary->TakeDamage(100,Fire,PC,S),100.f);
 TestEqual(TEXT("Physical damage unchanged"),Ordinary->TakeDamage(100,Event(100,0),PC,S),100.f);
 auto* Player=W->SpawnActor<ACelestPlayerState>();Player->bCharacterLoaded=true;Player->Health=CelestStats::ClampVital(1000,1000);
 CelestDebuffs::ApplyHitEffects(Player,S,PC,218,Prison);
 TestEqual(TEXT("Player target uses same incoming light vulnerability"),Player->ReceiveCombatHit({0,100},1,Beam.AttackerRatings,{},0,{},S,PC,TEXT("light")),103.);
 W->TimeSeconds=14.1;TestEqual(TEXT("Vulnerability expires with prison"),Ordinary->TakeDamage(100,Beam,PC,S),100.f);
 W->DestroyWorld(false);return true;
}
#endif
