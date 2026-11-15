#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestEarthbreakerGround.h"
#include "Components/StaticMeshComponent.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestCombatDamage.h"
#include "CelestCombatHit.h"
#include "CelestSkillDamage.h"
#include "Components/BoxComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/EngineBaseTypes.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonSerializer.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestExtendedPhysicalAreaTest,"Celest.Skills.ExtendedPhysicalArea",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestExtendedPhysicalAreaTest::RunTest(const FString&)
{
 FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;TMap<FString,FCelestAdmission> Admissions;
 if(!FParse::Value(FCommandLine::Get(),TEXT("CelestLearningFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases))return false;
 for(const auto& V:Cases){FString J;FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&J));FCelestAdmission A;if(!CelestPlayProtocol::ParseAdmission(J,A))return false;for(auto& Skill:A.Skills)if(Skill.Number==15||Skill.Number==38||Skill.Number==39||Skill.Number==96){Skill.LearnedLevel=Skill.MaximumLevel;A.State.LearnedSkills.Add({Skill.Number,Skill.MaximumLevel});for(auto& R:Skill.ProjectileRanks){R.HitEffects.bGuaranteedHit=true;R.HitEffects.bGuaranteedCritical=true;}}Admissions.Add(A.Character.ClassKey,A);}
 if(!Admissions.Contains(TEXT("butcher"))||!Admissions.Contains(TEXT("shaman")))return false;
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(W);W->InitializeActorsForPlay(FURL());W->TimeSeconds=10;
 auto* Ground=W->SpawnActor<AActor>();auto* Floor=NewObject<UBoxComponent>(Ground);Ground->SetRootComponent(Floor);Floor->InitBoxExtent({25000,25000,10});Floor->SetCollisionProfileName(TEXT("BlockAll"));Floor->RegisterComponent();Ground->SetActorLocation({0,0,-10});
 auto* C=W->SpawnActor<ACelestCharacter>(FVector(6000,0,100),FRotator::ZeroRotator);auto* S=W->SpawnActor<ACelestPlayerState>();auto* PC=W->SpawnActor<ACelestPlayerController>();PC->SetPlayerState(S);PC->Possess(C);C->SetPlayerState(S);S->Load(Admissions.FindChecked(TEXT("butcher")));C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 auto Bind=[&](int32 N){FCelestToolbarSkill B;B.Bar=1;B.Index=0;B.Number=N;S->Progress.ToolbarSkills={B};S->SkillCooldowns.Empty();S->Mana.Current=S->Mana.Maximum;};auto Close=[&](const TCHAR* L,double X,double Y){TestTrue(L,FMath::IsNearlyEqual(X,Y,.02));};auto Spawn=[&](FVector P){auto* N=W->SpawnActor<ACelestCreature>(P,FRotator::ZeroRotator);N->InitializeCreature(100,1e6,0,0);return N;};
 // A nearby raised surface must not pull a ground fracture onto itself.
 const FVector Impact = C->GetMesh()->GetComponentTransform().TransformPosition(FVector(-28.85,107.215,0));
 auto* RaisedGround = W->SpawnActor<AActor>();
 auto* RaisedBox = NewObject<UBoxComponent>(RaisedGround);
 RaisedGround->SetRootComponent(RaisedBox);
 RaisedBox->InitBoxExtent(FVector(12,12,4));
 RaisedBox->SetCollisionProfileName(TEXT("BlockAll"));
 RaisedBox->RegisterComponent();
 RaisedGround->SetActorLocation(FVector(Impact.X,Impact.Y,40));
 auto* Normal=Spawn({6130,0,52});auto* Boss=Spawn({6000,150,52});Boss->bBoss=true;auto* N2=Spawn({6000,-150,52});auto* N3=Spawn({5830,0,52});auto* N4=Spawn({6135,135,52});auto* Sixth=Spawn({5823,177,52});Bind(39);C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->CompleteSkillCast();TestTrue(TEXT("Earthbreaker hits five eligible targets"),Normal->Health<1e6&&Boss->Health<1e6&&N2->Health<1e6&&N3->Health<1e6&&N4->Health<1e6);Close(TEXT("Earthbreaker excludes sixth target"),Sixth->Health,1e6);TestTrue(TEXT("Damage starts normal enemy knockback"),Normal->IsBeingKnockedBack());TestFalse(TEXT("Boss receives damage but no knockback"),Boss->IsBeingKnockedBack());const double StartX=Normal->GetActorLocation().X;const double StartTime=W->TimeSeconds;for(int32 I=1;I<=11;++I){W->TimeSeconds=StartTime+I*.02;Normal->ProcessKnockback();}Close(TEXT("Actual enemy displaced one meter"),Normal->GetActorLocation().X-StartX,100);TestFalse(TEXT("Knockback ends"),Normal->IsBeingKnockedBack());TestFalse(TEXT("Shared boss guard rejects future sources too"),Boss->ApplyKnockback(C->GetActorLocation(),100));
 TActorIterator<ACelestEarthbreakerGround> BrokenGround(W);
 if (TestTrue(TEXT("Confirmed Butcher Earthbreaker creates replicated ground"), bool(BrokenGround)))
 {
  auto* Patch = *BrokenGround;
  TestTrue(TEXT("Moving floor has stable replicated ownership"), Patch->GetIsReplicated());
  auto* CenterPlate = FindObjectFast<UStaticMeshComponent>(Patch, FName(TEXT("Plate00")));
  if (TestNotNull(TEXT("Earthbreaker center plate"), CenterPlate))
  {
   TestTrue(TEXT("Earthbreaker center mesh loaded"), CenterPlate->GetStaticMesh() != nullptr);
   TestTrue(TEXT("No plate collision at initial contact"),
            CenterPlate->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
   const double InitialHeight = CenterPlate->GetComponentLocation().Z;
   const double FloorTop = Floor->GetComponentLocation().Z + Floor->GetScaledBoxExtent().Z;
   const double RaisedTop = RaisedBox->GetComponentLocation().Z + RaisedBox->GetScaledBoxExtent().Z;
   TestTrue(FString::Printf(TEXT("Earthbreaker stays on floor (plate %.2f, floor %.2f, raised %.2f)"),
            InitialHeight, FloorTop, RaisedTop),
            FMath::IsNearlyEqual(InitialHeight, FloorTop, 2.) && InitialHeight < RaisedTop - 20.);
   Patch->Tick(.22f);
   TestTrue(TEXT("Plate provides query collision while settling"),
            CenterPlate->GetCollisionEnabled() == ECollisionEnabled::QueryOnly &&
            CenterPlate->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block);
   TestTrue(TEXT("Plate collider follows its depression animation"),
            CenterPlate->GetComponentLocation().Z < InitialHeight - 6.);
   TestFalse(TEXT("Ground plate uses no rigid-body simulation"), CenterPlate->IsSimulatingPhysics());
  }
 }
 for(TActorIterator<ACelestCreature> It(W);It;++It)It->CancelKnockback();
 Normal->SetActorLocation({6130,0,52});auto* Obstacle=W->SpawnActor<AActor>();auto* Box=NewObject<UBoxComponent>(Obstacle);Obstacle->SetRootComponent(Box);Box->InitBoxExtent({10,70,100});Box->SetCollisionProfileName(TEXT("BlockAll"));Box->RegisterComponent();Obstacle->SetActorLocation({6220,0,100});TestTrue(TEXT("Wall test starts knockback"),Normal->ApplyKnockback(C->GetActorLocation(),100));const double WallStart=W->TimeSeconds;for(int32 I=1;I<=11;++I){W->TimeSeconds=WallStart+I*.02;Normal->ProcessKnockback();}TestTrue(TEXT("Wall stops displacement before penetration"),Normal->GetActorLocation().X<=6161);Obstacle->SetActorEnableCollision(false);const FVector BeforeLedge=Normal->GetActorLocation();const auto FloorCollision=Floor->GetCollisionEnabled();Floor->SetCollisionEnabled(ECollisionEnabled::NoCollision);Normal->ApplyKnockback(C->GetActorLocation(),100);W->TimeSeconds+=.03;Normal->ProcessKnockback();TestFalse(TEXT("Missing ground stops knockback"),Normal->IsBeingKnockedBack());Close(TEXT("No displacement into unsupported ground"),Normal->GetActorLocation().X,BeforeLedge.X);Floor->SetCollisionEnabled(FloorCollision);
 C->SetActorLocation({10000,5000,100});S->Load(Admissions.FindChecked(TEXT("shaman")));Bind(15);auto* Slow1=Spawn({10130,5000,52});auto* Slow2=Spawn({9870,5000,52});auto* SlowOut=Spawn({10210,5000,52});C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->CompleteSkillCast();TestTrue(TEXT("Tremor damages both sides"),Slow1->Health<1e6&&Slow2->Health<1e6);Close(TEXT("Tremor respects 1.5m radius"),SlowOut->Health,1e6);TestEqual(TEXT("Tremor applies existing slow"),Slow1->Debuffs.Num(),1);Close(TEXT("Tremor max rank slow amount"),Slow1->Debuffs[0].Value,.09);Close(TEXT("Tremor max rank slow duration"),Slow1->Debuffs[0].Until-W->TimeSeconds,3);
 C->SetActorLocation({12000,0,100});C->SetActorRotation(FRotator::ZeroRotator);S->Load(Admissions.FindChecked(TEXT("butcher")));Bind(96);auto* Overlap=Spawn({12080,0,52});auto* Mid=Spawn({12250,0,52});auto* Right=Spawn({12272,127,52});auto* Left=Spawn({12272,-127,52});auto* Third=Spawn({12325,0,52});auto* Fourth=Spawn({12375,0,52});auto* Gap=Spawn({12200,350,52});const double Mana=S->Mana.Current;C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->CompleteSkillCast();const double SingleLoss=1e6-Mid->Health;TestTrue(TEXT("Each ray delivers a hit"),SingleLoss>0&&Right->Health<1e6&&Left->Health<1e6);Close(TEXT("Overlap receives three full ray hits"),1e6-Overlap->Health,SingleLoss*3);TestTrue(TEXT("Third center-ray enemy hit"),Third->Health<1e6);Close(TEXT("Fourth center-ray enemy excluded"),Fourth->Health,1e6);Close(TEXT("Fan does not fill gaps outside rays"),Gap->Health,1e6);Close(TEXT("Smash pays mana once across all rays"),S->Mana.Current,Mana-343);TestEqual(TEXT("One Smash cooldown"),S->SkillCooldowns.Num(),1);
 for(const FString Key:{FString(TEXT("shaman")),FString(TEXT("butcher"))})
 {
  const FVector Center(Key==TEXT("shaman")?16000:20000,0,100);C->SetActorLocation(Center);S->Load(Admissions.FindChecked(Key));Bind(38);
  const auto* Earthquake=S->Skills.FindByPredicate([](const auto& V){return V.Number==38;});if(!TestTrue(TEXT("Both Earthquake classes have ten executable ranks"),Earthquake&&Earthquake->ProjectileRanks.Num()==10))continue;
  const auto& Rank=Earthquake->ProjectileRanks[9];CelestCombat::FDamageParts Raw;
  TestTrue(TEXT("Earthquake builds both damage channels"),CelestSkillDamage::Physical(S,Rank,38,Raw));
  Close(TEXT("Earthquake physical component includes live P attack once"),Raw.Physical,644+S->CombatStat(TEXT("physicalAttack")));
  Close(TEXT("Earthquake magical component includes live M attack once"),Raw.Magical,260+S->CombatStat(TEXT("magicalAttack")));
  auto* Front=Spawn(Center+FVector(400,0,-48));auto* Rear=Spawn(Center+FVector(-400,0,-48));auto* Outside=Spawn(Center+FVector(650,0,-48));auto* Reference=Spawn(Center+FVector(1500,0,-48));
  Front->PhysicalDefense=Rear->PhysicalDefense=Reference->PhysicalDefense=250;Front->MagicalDefense=Rear->MagicalDefense=Reference->MagicalDefense=100;
  auto Expected=CelestCombat::HitEvent({644+S->CombatStat(TEXT("physicalAttack")),260+S->CombatStat(TEXT("magicalAttack"))},S->Progress.Level);Expected.HitEffects=Rank.HitEffects;
  const double ExpectedLoss=Reference->TakeDamage(float(Raw.Total()),Expected,PC,C);
  const double BeforeMana=S->Mana.Current;C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->CompleteSkillCast();
  Close(TEXT("Earthquake front target uses mixed armor pipeline"),1e6-Front->Health,ExpectedLoss);Close(TEXT("Earthquake also hits behind caster once"),1e6-Rear->Health,ExpectedLoss);Close(TEXT("Earthquake excludes outside radius"),Outside->Health,1e6);
  Close(TEXT("Earthquake pays mana once for all recipients"),S->Mana.Current,BeforeMana-231);TestEqual(TEXT("Earthquake starts one cooldown"),S->SkillCooldowns.Num(),1);
  if(TestEqual(TEXT("Earthquake applies one slow"),Front->Debuffs.Num(),1)){Close(TEXT("Earthquake max slow is sixteen percent"),Front->Debuffs[0].Value,.16);Close(TEXT("Earthquake slow lasts three seconds"),Front->Debuffs[0].Until-W->TimeSeconds,3);}
  const double After=Front->Health;C->CompleteSkillCast();Close(TEXT("Earthquake cannot complete twice"),Front->Health,After);
 }
 GEngine->DestroyWorldContext(W);W->DestroyWorld(false);return true;
}
#endif
