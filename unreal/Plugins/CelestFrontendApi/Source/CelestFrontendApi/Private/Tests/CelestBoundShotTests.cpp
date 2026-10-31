#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestArrowProjectile.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/EngineBaseTypes.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonSerializer.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestBoundShotTest,"Celest.Skills.BoundShot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestBoundShotTest::RunTest(const FString&)
{
 FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;FCelestAdmission A;bool Found=false;
 if(!FParse::Value(FCommandLine::Get(),TEXT("CelestLearningFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases))return false;
 for(const auto& V:Cases){FString J;FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&J));FCelestAdmission Candidate;if(!CelestPlayProtocol::ParseAdmission(J,Candidate))return false;if(Candidate.Character.ClassKey==TEXT("hunter")){A=Candidate;Found=true;}}
 if(!Found)return false;for(auto& D:A.Skills)if(D.Number==53){D.LearnedLevel=10;A.State.LearnedSkills.Add({53,10});}
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(W);W->InitializeActorsForPlay(FURL());W->TimeSeconds=10;
 auto* Ground=W->SpawnActor<AActor>();auto* Floor=NewObject<UBoxComponent>(Ground);Ground->SetRootComponent(Floor);Floor->InitBoxExtent({6000,3000,10});Floor->SetCollisionProfileName(TEXT("BlockAll"));Floor->RegisterComponent();Ground->SetActorLocation({0,0,-10});
 auto* C=W->SpawnActor<ACelestCharacter>(FVector(3000,0,100),FRotator::ZeroRotator);const double Z=C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.15;C->SetActorLocation({3000,0,Z});auto* S=W->SpawnActor<ACelestPlayerState>();auto* PC=W->SpawnActor<ACelestPlayerController>();PC->SetPlayerState(S);PC->Possess(C);C->SetPlayerState(S);S->Load(A);C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 auto* T=W->SpawnActor<ACelestCreature>(FVector(3600,0,Z),FRotator::ZeroRotator);T->InitializeCreature(100,1e6,0,0);
 FCelestToolbarSkill B;B.Bar=1;B.Index=0;B.Number=53;S->Progress.ToolbarSkills={B};S->Mana.Current=S->Mana.Maximum;
 auto Near=[&](const TCHAR* L,double X,double Y){TestTrue(L,FMath::IsNearlyEqual(X,Y,.01));};const double Mana=S->Mana.Current;
 C->ServerCastToolbarSkill_Implementation(1,0,T);TestEqual(TEXT("Toolbar starts confirmed skill"),C->CastingSkill,53);Near(TEXT("Right from character perspective is positive Y"),C->BoundRollGoal.Y,200);Near(TEXT("No mana before first shot"),S->Mana.Current,Mana);
 C->CompleteSkillCast();TestFalse(TEXT("Generic completion cannot bypass sequence"),C->bBoundFirstReleased);C->ReleaseBoundShot();TestTrue(TEXT("First shot starts roll"),C->bBoundFirstReleased&&C->bDashActive);Near(TEXT("Mana paid once"),S->Mana.Current,Mana-54);const double ShotDamage=C->BoundShotDamage;TestTrue(TEXT("Damage snapshot is valid"),ShotDamage>0);TestEqual(TEXT("One cooldown"),S->SkillCooldowns.FilterByPredicate([](const auto& CD){return CD.Number==53;}).Num(),1);
 TSharedPtr<FCelestBoundShotPair> Pair=C->BoundPair;int32 First=0;for(TActorIterator<ACelestArrowProjectile> It(W);It;++It)if(It->SourceSkillNumber==53){First++;TestTrue(TEXT("First projectile shares activation"),It->BoundPair==Pair);}
 TestEqual(TEXT("Only first arrow before roll end"),First,1);const double Finish=C->DashUntil;PC->UnPossess();C->SetPlayerState(S);C->GetCharacterMovement()->bRunPhysicsWithNoController=true;for(int32 I=0;I<50;++I)C->GetCharacterMovement()->TickComponent(.05f,LEVELTICK_All,nullptr);PC->Possess(C);C->SetPlayerState(S);Near(TEXT("Actual capsule travels two metres right"),C->GetActorLocation().Y,200);W->TimeSeconds=Finish+.01;C->TickDash();TestEqual(TEXT("Sequence finishes"),C->CastingSkill,0);Near(TEXT("Second shot costs no additional mana"),S->Mana.Current,Mana-54);
 int32 Second=0;for(TActorIterator<ACelestArrowProjectile> It(W);It;++It)if(It->SourceSkillNumber==53){Second++;TestTrue(TEXT("Both projectiles share same pair"),It->BoundPair==Pair);}TestEqual(TEXT("Exactly two arrows"),Second,2);C->TickDash();
 Pair->Record(T,0,ShotDamage,PC);TestTrue(TEXT("Single hit does not root"),T->Debuffs.IsEmpty());Pair->Record(T,0,ShotDamage,PC);TestTrue(TEXT("Duplicate first hit is not both hits"),T->Debuffs.IsEmpty());Pair->Record(T,1,0,PC);TestTrue(TEXT("Miss or full block cannot complete pair"),T->Debuffs.IsEmpty());Pair->Record(T,1,ShotDamage,PC);TestEqual(TEXT("Both hits root exactly once"),T->Debuffs.Num(),1);Near(TEXT("Max-rank root lasts three seconds"),T->Debuffs[0].Until,W->TimeSeconds+3);Pair->Record(T,1,ShotDamage,PC);TestEqual(TEXT("Repeated callback cannot duplicate root"),T->Debuffs.Num(),1);
 T->Debuffs.Reset();Pair->HitMask=0;Pair->bRootApplied=false;const double BeforeImpact=T->Health;
 for(TActorIterator<ACelestArrowProjectile> It(W);It;++It)if(It->SourceSkillNumber==53){It->HitEffects.bGuaranteedHit=true;It->Tick(1.f);}
 TestTrue(TEXT("Real projectiles deliver their damage through collision"),T->Health<BeforeImpact);TestTrue(TEXT("Real pair impacts apply root"),Pair->bRootApplied);TestEqual(TEXT("Root applied after both real projectiles"),T->Debuffs.Num(),1);
 auto Other=MakeShared<FCelestBoundShotPair>();Other->Source=S;Other->LifeId=S->CombatLifeId;Other->Target=T;Other->RootEffects=Pair->RootEffects;Other->Record(T,1,10,PC);TestFalse(TEXT("Second hit alone cannot root"),Other->bRootApplied);S->CombatLifeId++;Other->Record(T,0,10,PC);TestFalse(TEXT("Old life cannot complete a pair"),Other->bRootApplied);
 S->SkillCooldowns.Empty();C->SetActorLocation({3000,0,Z});C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);C->ServerCastToolbarSkill_Implementation(1,0,T);C->ReleaseBoundShot();const double Paid=S->Mana.Current;C->CancelSkillCast();TestFalse(TEXT("Cancellation stops movement"),C->bDashActive);TestEqual(TEXT("Cancellation clears sequence"),C->CastingSkill,0);Near(TEXT("Cancellation after first shot does not refund"),S->Mana.Current,Paid);TestTrue(TEXT("Cooldown remains after cancellation"),S->SkillCooldownRemaining(53,W->TimeSeconds)>0);
 GEngine->DestroyWorldContext(W);W->DestroyWorld(false);return true;
}
#endif
