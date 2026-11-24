#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestSkillDamage.h"
#include "CelestCombatHit.h"
#include "CelestRoguePresentation.h"
#include "CelestRogueExecution.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/EngineBaseTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonSerializer.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestRogueAreaTest,"Celest.Skills.RogueArea",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestRogueAreaTest::RunTest(const FString&)
{
 FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;FCelestAdmission A;bool Found=false;
 if(!FParse::Value(FCommandLine::Get(),TEXT("CelestLearningFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases))return false;
 for(const auto& V:Cases){FString J;FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&J));FCelestAdmission Candidate;if(!CelestPlayProtocol::ParseAdmission(J,Candidate))return false;if(Candidate.Character.ClassKey==TEXT("villian")){A=Candidate;Found=true;}}
 if(!Found)return false;for(auto& Skill:A.Skills)if(Skill.Number==65||Skill.Number==126){Skill.LearnedLevel=10;A.State.LearnedSkills.Add({Skill.Number,10});for(auto& R:Skill.ProjectileRanks){R.HitEffects.bGuaranteedHit=true;R.HitEffects.bGuaranteedCritical=true;}}
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(W);W->InitializeActorsForPlay(FURL());W->TimeSeconds=10;
 auto* C=W->SpawnActor<ACelestCharacter>(FVector(3000,0,100),FRotator::ZeroRotator);auto* S=W->SpawnActor<ACelestPlayerState>();auto* PC=W->SpawnActor<ACelestPlayerController>();PC->SetPlayerState(S);PC->Possess(C);C->SetPlayerState(S);S->Load(A);C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 auto Spawn=[&](FVector P){auto* T=W->SpawnActor<ACelestCreature>(P,FRotator::ZeroRotator);T->InitializeCreature(100,1e6,0,0);return T;};auto Bind=[&](int32 N){S->SkillCooldowns.Empty();S->Mana.Current=S->Mana.Maximum;FCelestToolbarSkill B;B.Bar=1;B.Index=0;B.Number=N;S->Progress.ToolbarSkills={B};};auto Close=[&](const TCHAR* L,double X,double Y){TestTrue(L,FMath::IsNearlyEqual(X,Y,.02));};auto SetSpeed=[&](double Speed){auto* V=S->Stats.Values.FindByPredicate([](const auto& V){return V.Key==TEXT("attackSpeed");});if(V)V->Value=Speed;};
 auto UnitDamage=[&](int32 N){const auto* Skill=S->Skills.FindByPredicate([=](const auto& V){return V.Number==N;});const auto R=Skill->ProjectileRanks[9];CelestCombat::FDamageParts Raw;if(!CelestSkillDamage::Physical(S,R,N,Raw))return 0.;auto* Ref=Spawn({24000,24000,100});auto E=CelestCombat::HitEvent(Raw,S->Progress.Level);E.HitEffects=R.HitEffects;return double(Ref->TakeDamage(float(Raw.Total()),E,PC,C));};
 SetSpeed(1);const double Unit=UnitDamage(65);TestTrue(TEXT("One full single hit has positive damage"),Unit>0);
 for(int32 Count=0;Count<=7;++Count)
 {
  const FVector Center(3000+Count*1800,0,100);C->SetActorLocation(Center);Bind(65);TArray<ACelestCreature*> Targets;
  for(int32 I=0;I<Count;++I){const double Angle=2*PI*I/Count;Targets.Add(Spawn(Center+FVector(FMath::Cos(Angle)*300,FMath::Sin(Angle)*300,0)));}
  if(Count==1)Targets[0]->bBoss=true;
  const double Mana=S->Mana.Current;C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->CompleteSkillCast();Close(TEXT("Sequence pays mana once at start"),S->Mana.Current,Mana-482);Close(TEXT("Speed one distributes slots over four seconds"),C->AreaSequence.Interval,.8);
  int32 Guard=0;while(C->CastingSkill==65&&Guard++<10){W->TimeSeconds+=C->AreaSequence.Interval;C->TickAreaHitSequence();}TestTrue(TEXT("Six-slot sequence terminates"),Guard<10);Close(TEXT("No payment for later slots"),S->Mana.Current,Mana-482);TestEqual(TEXT("One cooldown for whole sequence"),S->SkillCooldowns.Num(),1);
  TArray<int32> Hits;int32 Total=0;for(auto* T:Targets){const double Loss=1e6-T->Health;const int32 H=FMath::RoundToInt(Loss/Unit);Close(TEXT("Each attempt delivers one full single-hit amount"),Loss,H*Unit);TestTrue(TEXT("No target receives more than three"),H<=3);Hits.Add(H);Total+=H;}Hits.Sort();TestEqual(TEXT("Six TOTAL hits, or three when only one target exists"),Total,Count==0?0:Count==1?3:6);
  if(Count==6)for(int32 H:Hits)TestEqual(TEXT("Six enemies receive one hit each"),H,1);
  if(Count==3)for(int32 H:Hits)TestEqual(TEXT("Three enemies receive two hits each"),H,2);
  if(Count==2)for(int32 H:Hits)TestEqual(TEXT("Two enemies receive three hits each"),H,3);
  if(Count==4){TestEqual(TEXT("Four enemies lowest count one"),Hits[0],1);TestEqual(TEXT("Four enemies highest count two"),Hits.Last(),2);}
  if(Count==5){TestEqual(TEXT("Five enemies lowest count one"),Hits[0],1);TestEqual(TEXT("Five enemies highest count two"),Hits.Last(),2);}
  if(Count==7)TestEqual(TEXT("Seventh enemy excluded from six total slots"),Hits[0],0);
 }
 C->SetActorLocation({5000,5000,100});Bind(126);auto* Front=Spawn({5300,5000,100});auto* Rear=Spawn({4700,5000,100});auto* Out=Spawn({5500,5000,100});const double Unit126=UnitDamage(126),BeforeMana=S->Mana.Current;const FVector Before=C->GetActorLocation();C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->CompleteSkillCast();Close(TEXT("Bladestorm hits front once"),1e6-Front->Health,Unit126);Close(TEXT("Bladestorm hits rear once"),1e6-Rear->Health,Unit126);Close(TEXT("Bladestorm radius four excludes outside"),Out->Health,1e6);Close(TEXT("Bladestorm preserves one Mana cost"),S->Mana.Current,BeforeMana-742);TestTrue(TEXT("Bladestorm B has no forward movement"),C->GetActorLocation().Equals(Before));C->CompleteSkillCast();Close(TEXT("No old five-hit followup"),1e6-Front->Health,Unit126);
 C->SetActorLocation({8000,5000,100});auto* TempoTarget=Spawn({8300,5000,100});for(double Speed:{2.,10.,.5}){Bind(65);SetSpeed(Speed);C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->CompleteSkillCast();Close(TEXT("Confirmed attack-speed formula with one/four-second clamp"),C->AreaSequence.Interval,FMath::Clamp(4/Speed,1.,4.)/5);C->CancelSkillCast();}SetSpeed(1);
 Bind(65);C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->CompleteSkillCast();const double AfterFirst=TempoTarget->Health;const double Paid=S->Mana.Current;C->CancelSkillCast();C->TickAreaHitSequence();Close(TEXT("Cancel prevents remaining hits"),TempoTarget->Health,AfterFirst);Close(TEXT("Cancel does not refund paid cost"),S->Mana.Current,Paid);
 Bind(65);C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->CompleteSkillCast();const double BeforeLife=TempoTarget->Health;S->CombatLifeId++;C->TickAreaHitSequence();Close(TEXT("Life change prevents late slots"),TempoTarget->Health,BeforeLife);TestEqual(TEXT("Life change clears sequence"),C->CastingSkill,0);
 C->SetActorLocation({10000,5000,100});Bind(65);SetSpeed(1);auto* InitiallyAlone=Spawn({10300,5000,100});auto* Entering=Spawn({11000,5000,100});C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->CompleteSkillCast();C->TickAreaHitSequence();C->TickAreaHitSequence();Entering->SetActorLocation({10300,5300,100});while(C->CastingSkill==65)C->TickAreaHitSequence();Close(TEXT("Initial enemy stays capped at three"),1e6-InitiallyAlone->Health,3*Unit);Close(TEXT("Newly entered enemy receives remaining slots"),1e6-Entering->Health,3*Unit);
 // Run the montage integration in the same real Rogue execution fixture.
 C->CancelSkillCast();
 auto* Mesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
 // Exercise montage scheduling without depending on a game-only locomotion BP.
 if(TestNotNull(TEXT("Gameplay mesh"),Mesh))
 {
  C->GetMesh()->SetSkeletalMeshAsset(Mesh);C->GetMesh()->SetAnimInstanceClass(UAnimInstance::StaticClass());
  auto* Instance=C->GetMesh()->GetAnimInstance();
  if(TestNotNull(TEXT("Gameplay animation instance"),Instance))
  {
   C->CastingSkill=20;C->MulticastAdventurerAttackAnimation_Implementation(20,0.f);
   TestTrue(TEXT("Instant skill equips daggers even before the Fight property arrives"),C->IsWeaponEquipped());
   auto* Selected=C->AttackMontage.Get();TestNotNull(TEXT("Brecher des Lichts starts a montage"),Selected);
   if(Selected)
   {
    const auto& Segments=Selected->SlotAnimTracks[0].AnimTrack.AnimSegments;
    TestEqual(TEXT("Zero cast skips only preparation"),Segments.Num(),1);
    Close(TEXT("Execution starts at the authored preparation boundary"),Segments[0].AnimStartTime,.3);
    Close(TEXT("Execution retains source speed"),Segments[0].GetValidPlayRate(),1.);
   }
   C->CastingSkill=0; // Client may receive the montage RPC before the skill-number property.
   C->MulticastSkillWindup_Implementation(FVector(100,0,0),.1f,false);
   TestTrue(TEXT("Generic magic windup preserves selected Rogue action"),C->AttackMontage==Selected);
   TestTrue(TEXT("Selected action protects recovery"),C->IsSkillMontagePlaying());
   TestNull(TEXT("Autoattack cannot overwrite skill recovery"),C->PlayCombatMontage(
       LoadObject<UAnimSequence>(nullptr,CelestRogue::SkillClip(27)),.04f,.1f,1.f,1,-1.f,true));
   C->MulticastAdventurerAttackAnimation_Implementation(65,2.f);
   auto* Tornado=LoadObject<UAnimSequence>(nullptr,CelestRogue::SkillClip(65));
   if(Tornado&&C->AttackMontage)TestTrue(TEXT("Tornado follows confirmed duration"),FMath::IsNearlyEqual(
       Instance->Montage_GetPlayRate(C->AttackMontage.Get()),Tornado->GetPlayLength()/2.f));
   C->MulticastAdventurerAttackAnimation_Implementation(92,.1f);
   if(auto* Strike=C->AttackMontage.Get())
   {
    const auto& Segments=Strike->SlotAnimTracks[0].AnimTrack.AnimSegments;
    TestEqual(TEXT("Shadow Strike has independent preparation and execution"),Segments.Num(),2);
    if(Segments.Num()==2)
    {
     Close(TEXT("Preparation fits exactly into cast time"),Segments[0].GetLength(),.1);
     Close(TEXT("Attack begins after preparation"),Segments[1].StartPos,.1);
     Close(TEXT("Attack is not stretched to cast time"),Segments[1].GetValidPlayRate(),1.);
     float SourceTime=0;
     Segments[1].GetAnimationData(float(CelestRogueExecution::ContactSeconds(92,0,.1)),SourceTime);
     Close(TEXT("Dedicated contact maps to the visible dagger pose"),SourceTime,CelestRogueExecution::SourceContactSeconds(92));
    }
   }
   C->MulticastCancelMagicWindup_Implementation();TestNull(TEXT("Cancel clears active animation"),C->AttackMontage.Get());
   C->BowPresentation=0;C->UpdateWeaponTransition(0.f);
   TestTrue(TEXT("Returning to city stows through the authored gesture"),C->bWeaponTransitionActive);
   C->UpdateWeaponTransition(5.f);TestFalse(TEXT("City recovery ends with stowed daggers"),C->IsWeaponEquipped());
  }
 }
 GEngine->DestroyWorldContext(W);W->DestroyWorld(false);return true;
}
#endif
