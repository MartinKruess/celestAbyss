#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestPlayTypes.h"
#include "CelestCombatDamage.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestTriggeredPassivesTest,"Celest.Skills.AttackTriggeredPassives",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestTriggeredPassivesTest::RunTest(const FString&)
{
 FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;TMap<FString,FCelestAdmission> Admissions;
 if(!FParse::Value(FCommandLine::Get(),TEXT("CelestLearningFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)
  ||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases)){AddError(TEXT("Missing class fixtures"));return false;}
 for(const auto& V:Cases){FString Json;FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&Json));FCelestAdmission A;
  if(!CelestPlayProtocol::ParseAdmission(Json,A)){AddError(TEXT("Current class admission rejected"));continue;}Admissions.Add(A.Character.ClassKey,A);}
 if(!Admissions.Contains(TEXT("druid"))||!Admissions.Contains(TEXT("knight"))||!Admissions.Contains(TEXT("adventurer"))||!Admissions.Contains(TEXT("butcher"))){AddError(TEXT("Class fixture absent"));return false;}
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);auto* S=W->SpawnActor<ACelestPlayerState>();
 auto Load=[&](const TCHAR* Class,int32 Number){auto A=Admissions.FindChecked(Class);auto* Skill=A.Skills.FindByPredicate([=](const auto& V){return V.Number==Number;});
  if(!Skill||Skill->AttackTriggerRanks.Num()!=Skill->MaximumLevel){AddError(TEXT("Trigger rank data absent"));return false;}Skill->LearnedLevel=Skill->MaximumLevel;S->Load(A);return true;};
 if(!Load(TEXT("druid"),6)){W->DestroyWorld(false);return false;}
 const double BaseStrength=S->Stats.Get(TEXT("strength")),BaseIntelligence=S->Stats.Get(TEXT("intelligence"));
 S->EvaluateOwnAttackPassives([](){return .05;});TestTrue(TEXT("Chance boundary does not proc"),S->ActiveBuffs.IsEmpty());
 S->EvaluateOwnAttackPassives([](){return .049;});TestTrue(TEXT("Own attack can proc Adrenaline even at full HP"),S->ActiveBuffs.ContainsByPredicate([](const auto& V){return V.Number==6;}));
 TestTrue(TEXT("Adrenaline adds five percent strength"),FMath::IsNearlyEqual(S->Stats.Get(TEXT("strength")),BaseStrength*1.05,1e-8));
 TestTrue(TEXT("Adrenaline adds five percent intelligence"),FMath::IsNearlyEqual(S->Stats.Get(TEXT("intelligence")),BaseIntelligence*1.05,1e-8));
 const double Until=S->ActiveBuffs[0].Until;S->EvaluateOwnAttackPassives([](){return 0.;});TestEqual(TEXT("Internal cooldown prevents refresh"),S->ActiveBuffs[0].Until,Until);
 W->TimeSeconds=Until;S->RefreshMovementBuffs();TestEqual(TEXT("Expiration removes the temporary strength"),S->Stats.Get(TEXT("strength")),BaseStrength);

 if(!Load(TEXT("knight"),42)){W->DestroyWorld(false);return false;}
 S->Health.Current=S->Health.Maximum*.3;S->EvaluateOwnAttackPassives([](){return 0.;});TestTrue(TEXT("Exactly thirty percent is outside below-threshold condition"),S->ActiveBuffs.IsEmpty());
 S->Health.Current-=1;S->EvaluateOwnAttackPassives([](){return 0.;});TestTrue(TEXT("Own attack below thirty percent triggers Awakening"),S->IncomingBuffDamageReduction()>.099);
 CelestCombat::FDefenseProfile Defense;Defense.Armor=CelestCombat::EArmorRule::Player;Defense.Physical=S->CombatStat(TEXT("physicalDefense"));Defense.Magical=S->CombatStat(TEXT("magicalDefense"));
 CelestCombat::FDamageParts BareHit;TestTrue(TEXT("Reference incoming hit resolves"),CelestCombat::ResolveHit({100,0},100,Defense,BareHit));
 CelestCombat::FHitRules Rules;Rules.bPeriodic=true;const double Taken=S->ReceiveCombatHit({100,0},100,{},Rules);
 TestTrue(TEXT("Awakening actually reduces incoming damage by ten percent"),FMath::IsNearlyEqual(Taken,BareHit.Total()*.9,1e-6));
 S->ActiveBuffs.Reset();S->SkillCooldowns.Reset();S->RefreshMovementBuffs();S->Health.Current=S->Health.Maximum*.2;
 auto* C=W->SpawnActor<ACelestCharacter>(FVector(0,0,150),FRotator::ZeroRotator);C->SetPlayerState(S);C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 FCelestToolbarSkill Binding;Binding.Bar=1;Binding.Index=0;Binding.Number=42;S->Progress.ToolbarSkills={Binding};C->ServerCastToolbarSkill_Implementation(1,0,nullptr);
 TestTrue(TEXT("A forged toolbar binding cannot manually activate a passive"),S->ActiveBuffs.IsEmpty());
 FCelestSkillSummary Attack;Attack.Number=1000;Attack.Type=TEXT("skill");Attack.bLearnedLevelKnown=true;Attack.LearnedLevel=1;
 FCelestProjectileRank R;R.BaseDamage=1;R.RangeCentimeters=200;R.bPhysicalDirect=true;R.CooldownSeconds=1;Attack.ProjectileRanks.Add(R);S->Skills.Add(Attack);S->Progress.ToolbarSkills[0].Number=1000;
 auto* Target=W->SpawnActor<ACelestCreature>(FVector(250,0,150),FRotator::ZeroRotator);Target->InitializeCreature(100,100000,0,0);
 C->ServerCastToolbarSkill_Implementation(1,0,Target);TestTrue(TEXT("Actual offensive release triggers passive automatically"),S->IncomingBuffDamageReduction()>.099);
 S->ActiveBuffs.Reset();S->SkillCooldowns.Reset();S->RefreshMovementBuffs();W->TimeSeconds+=2;
 Target->SetActorLocation(C->GetActorLocation()+FVector(100,0,0));
 TestTrue(TEXT("Melee autoattack starts"),C->TryMeleeAutoAttack(Target,true));C->ReleaseMeleeAutoAttack();TestTrue(TEXT("Actual autoattack triggers passive"),S->IncomingBuffDamageReduction()>.099);

 if(Load(TEXT("adventurer"),114))
 {
  const double Strength=S->Stats.Get(TEXT("strength")),Max=S->Health.Maximum;S->Health.Current=S->Health.Maximum*.09;
  S->EvaluateOwnAttackPassives([](){return .2;});TestEqual(TEXT("Lowest matching health threshold uses thirty-percent chance"),S->Stats.Get(TEXT("strength")),Strength+7);
  TestEqual(TEXT("Survival buff does not change maximum HP"),S->Health.Maximum,Max);
 }
 if(Load(TEXT("butcher"),176))
 {
  S->Health.Current=S->Health.Maximum*.1;const double HP=S->Health.Current,Max=S->Health.Maximum;
  S->EvaluateOwnAttackPassives([](){return .79;});TestEqual(TEXT("Vitality proc does not heal current HP"),S->Health.Current,HP);
  TestTrue(TEXT("Vitality proc really raises maximum HP"),S->Health.Maximum>Max);
 }
 W->DestroyWorld(false);return true;
}
#endif
