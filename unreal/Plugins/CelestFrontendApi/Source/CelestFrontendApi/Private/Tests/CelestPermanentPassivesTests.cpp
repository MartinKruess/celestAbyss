#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestPassiveMechanics.h"
#include "CelestPlayTypes.h"
#include "CelestSkillTooltipWidget.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestPermanentPassivesTest,"Celest.Skills.PermanentPassives",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestPermanentPassivesTest::RunTest(const FString&)
{
 FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;
 if(!FParse::Value(FCommandLine::Get(),TEXT("CelestLearningFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)
  ||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases)){AddError(TEXT("Missing full class fixtures"));return false;}
 FCelestAdmission Ritualist,Herbalist;
 for(const auto& V:Cases){FString Json;FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&Json));FCelestAdmission A;
  if(!CelestPlayProtocol::ParseAdmission(Json,A)){AddError(TEXT("Class admission rejected"));continue;}
  if(A.Character.ClassKey==TEXT("ritualist"))Ritualist=A;if(A.Character.ClassKey==TEXT("herbalist"))Herbalist=A;
 }
 auto* Burn=Ritualist.Skills.FindByPredicate([](const auto& S){return S.Number==214;});
 auto* Recharge=Herbalist.Skills.FindByPredicate([](const auto& S){return S.Number==123;});
 if(!Burn||!Recharge){AddError(TEXT("Required passive definitions absent"));return false;}
 TestEqual(TEXT("All burnout ranks reach native runtime"),Burn->PassiveHealthDrainRanks.Num(),10);
 TestEqual(TEXT("Recharge rank count"),Recharge->PassiveCooldownReductions.Num(),3);
 if(Burn->PassiveHealthDrainRanks.Num()!=10||Recharge->PassiveCooldownReductions.Num()!=3)return false;
 for(int32 Rank=1;Rank<=3;++Rank){Recharge->LearnedLevel=Rank;TestEqual(TEXT("Correct effective cooldown per passive rank"),CelestPassiveMechanics::Cooldown(30,Herbalist.Skills),30.-Recharge->PassiveCooldownReductions[Rank-1]);}
 Recharge->LearnedLevel=3;TestEqual(TEXT("Short skill cooldown never becomes negative"),CelestPassiveMechanics::Cooldown(5,Herbalist.Skills),0.);
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);auto* S=W->SpawnActor<ACelestPlayerState>();
 Burn->LearnedLevel=10;Ritualist.State.Level=60;S->Load(Ritualist);
 FCelestStatsSnapshot Bare;TestTrue(TEXT("Reference stats calculate"),CelestStats::Calculate(Ritualist.StatProfile,60,{},Bare));
 TestEqual(TEXT("Burnout adds exactly forty magical attack"),S->Stats.Get(TEXT("magicalAttack")),Bare.Get(TEXT("magicalAttack"))+40);
 TestEqual(TEXT("Real periodic timer is one and a half seconds"),W->GetTimerManager().GetTimerRate(S->PassiveDrainTimer),1.5f);
 const double Start=W->GetTimeSeconds(),InitialHP=S->Health.Current;
 W->TimeSeconds=Start+1.49;S->ProcessPassiveHealthDrain();TestEqual(TEXT("No early drain"),S->Health.Current,InitialHP);
 W->TimeSeconds=Start+1.5;S->ProcessPassiveHealthDrain();TestEqual(TEXT("One tick consumes seventy-two HP"),S->Health.Current,InitialHP-72);
 S->ProcessPassiveHealthDrain();TestEqual(TEXT("Duplicate callback does not charge again"),S->Health.Current,InitialHP-72);
 TestFalse(TEXT("Drain does not pause regeneration"),S->bHealthRegenerationPaused);
 W->TimeSeconds=Start+3;S->ProcessPassiveHealthDrain();S->RegenerateVitals();
 TestTrue(TEXT("Level sixty regeneration remains active"),FMath::IsNearlyEqual(S->Health.Current,InitialHP-144+65.1,1e-6));
 S->Health.Current=50;W->TimeSeconds=Start+4.5;S->ProcessPassiveHealthDrain();
 TestTrue(TEXT("Lethal drain enters regular death"),S->bDead);TestEqual(TEXT("Lethal drain clamps HP to zero"),S->Health.Current,0.);
 TestFalse(TEXT("Death clears drain timer"),W->GetTimerManager().IsTimerActive(S->PassiveDrainTimer));
 TestTrue(TEXT("Death persists in snapshot"),S->Snapshot().bDead);
 W->TimeSeconds+=60;TestTrue(TEXT("Regular checkpoint revival succeeds"),S->ReviveAtCheckpoint());const double RevivedHP=S->Health.Current;
 S->ProcessPassiveHealthDrain();TestEqual(TEXT("No dead-time catchup on revival"),S->Health.Current,RevivedHP);
 W->TimeSeconds+=1.5;S->ProcessPassiveHealthDrain();TestEqual(TEXT("Drain resumes after fresh interval"),S->Health.Current,RevivedHP-72);
 const double BeforeLogout=S->Health.Current;S->Deactivate();W->TimeSeconds+=100;S->ProcessPassiveHealthDrain();TestEqual(TEXT("No offline drain"),S->Health.Current,BeforeLogout);
 TestFalse(TEXT("Logout clears timer"),W->GetTimerManager().IsTimerActive(S->PassiveDrainTimer));
 S->Load(Ritualist);const double ReloadHP=S->Health.Current;S->ProcessPassiveHealthDrain();TestEqual(TEXT("Admission starts a fresh interval"),S->Health.Current,ReloadHP);
 S->Skills.FindByPredicate([](const auto& V){return V.Number==214;})->LearnedLevel=0;S->RefreshLearnedStats();
 TestEqual(TEXT("Removing passive removes its bonus"),S->Stats.Get(TEXT("magicalAttack")),Bare.Get(TEXT("magicalAttack")));
 TestFalse(TEXT("Removing passive removes timer"),W->GetTimerManager().IsTimerActive(S->PassiveDrainTimer));

 auto* C=W->SpawnActor<ACelestCharacter>(FVector(0,0,150),FRotator::ZeroRotator);C->SetPlayerState(S);C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 S->Load(Herbalist);S->Mana.Current=S->Mana.Maximum;auto* T=W->SpawnActor<ACelestCreature>(FVector(500,0,150),FRotator::ZeroRotator);T->InitializeCreature(1,100000,0,0);
 for(const auto& Pair:TArray<TPair<int32,int32>>{{16,10},{71,5},{164,10}})
 {
  auto* Skill=S->Skills.FindByPredicate([&](const auto& V){return V.Number==Pair.Key;});if(!Skill){AddError(TEXT("Active test skill absent"));continue;}Skill->LearnedLevel=Pair.Value;
  const double Base=Skill->ProjectileRanks.Num()?Skill->ProjectileRanks.Last().CooldownSeconds:Skill->HealingRanks.Num()?Skill->HealingRanks.Last().CooldownSeconds:Skill->MovementBuffRanks.Last().CooldownSeconds;
  FCelestToolbarSkill Binding;Binding.Bar=1;Binding.Index=0;Binding.Number=Pair.Key;S->Progress.ToolbarSkills={Binding};
  C->ServerCastToolbarSkill_Implementation(1,0,T);C->CompleteSkillCast();
  const auto* CD=S->SkillCooldowns.FindByPredicate([&](const auto& V){return V.Number==Pair.Key;});TestNotNull(TEXT("Real active skill starts cooldown"),CD);
  if(CD)TestEqual(TEXT("Attack/heal/buff all use twelve-second reduction"),CD->Duration,FMath::Max(0.,Base-12));
  if(Pair.Key==16){auto* Tooltip=NewObject<UCelestSkillTooltipWidget>();Tooltip->Initialize();Tooltip->TakeWidget();Tooltip->Configure(*Skill,100,1000,S->Skills);TestTrue(TEXT("Tooltip displays effective passive cooldown"),Tooltip->PlainText().Contains(TEXT("Abklingzeit mit Passiven")));}
 }
 W->DestroyWorld(false);return true;
}
#endif
