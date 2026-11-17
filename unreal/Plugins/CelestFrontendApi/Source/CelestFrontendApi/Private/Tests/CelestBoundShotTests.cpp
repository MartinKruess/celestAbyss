#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestOriginalRoll.h"
#include "Animation/AnimSequence.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestArrowProjectile.h"
#include "CelestBoundTether.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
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
 auto* C=W->SpawnActor<ACelestCharacter>(FVector(3000,0,100),FRotator::ZeroRotator);const double Z=C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.15;C->SetActorLocation({3000,0,Z});auto* S=W->SpawnActor<ACelestPlayerState>();auto* PC=W->SpawnActor<ACelestPlayerController>();PC->SetAsLocalPlayerController();PC->SetPlayerState(S);PC->Possess(C);C->SetPlayerState(S);S->Load(A);C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 auto* T=W->SpawnActor<ACelestCreature>(FVector(3600,0,Z),FRotator::ZeroRotator);T->InitializeCreature(100,1e6,0,0);
 FCelestToolbarSkill B;B.Bar=1;B.Index=0;B.Number=53;S->Progress.ToolbarSkills={B};S->Mana.Current=S->Mana.Maximum;
 auto Near=[&](const TCHAR* L,double X,double Y){TestTrue(L,FMath::IsNearlyEqual(X,Y,.01));};const double Mana=S->Mana.Current;

 C->ServerCastToolbarSkill_Implementation(1,0,T);TestEqual(TEXT("Toolbar starts bound shot"),C->CastingSkill,53);Near(TEXT("No mana before release"),S->Mana.Current,Mana);
 C->ReleaseBoundShot();TestEqual(TEXT("Release leaves player free"),C->CastingSkill,0);TestFalse(TEXT("No roll or dash"),C->bDashActive);Near(TEXT("Mana paid once"),S->Mana.Current,Mana-54);
 TArray<ACelestArrowProjectile*> Arrows;ACelestBoundTether* Link=nullptr;
 for(TActorIterator<ACelestArrowProjectile> It(W);It;++It)if(It->SourceSkillNumber==53)Arrows.Add(*It);
 for(TActorIterator<ACelestBoundTether> It(W);It;++It)Link=*It;
 TestEqual(TEXT("Both arrows released together"),Arrows.Num(),2);if(!Link)return false;Link->DispatchBeginPlay();
 Near(TEXT("Anchor one metre toward caster"),Link->Anchor.X,3500);
 for(auto* Arrow:Arrows){Arrow->HitEffects.bGuaranteedHit=true;Arrow->Tick(1.f);}
 Link->Tick(.01f);TestTrue(TEXT("Both real impacts activate tether"),Link->bActive);TestTrue(TEXT("Body arrow damages target"),T->Health<1e6);
 Near(TEXT("Small slows by sixty percent"),T->GetMovementMultiplier(),.4);T->TetherSize=ECelestTetherSize::Medium;Near(TEXT("Medium slows by thirty percent"),T->GetMovementMultiplier(),.7);
 T->bBoss=true;Near(TEXT("Boss never slowed"),T->GetMovementMultiplier(),1);T->bBoss=false;
 T->TetherSize=ECelestTetherSize::Large;Near(TEXT("Large never slowed"),T->GetMovementMultiplier(),1);T->TetherSize=ECelestTetherSize::Small;
 T->SetActorLocation(Link->Anchor+FVector(299,0,100));Near(TEXT("Target remains slowed just inside three metres"),T->GetMovementMultiplier(),.4);
 T->SetActorLocation(Link->Anchor+FVector(301,0,100));Near(TEXT("Outside radius immediately unblocked"),T->GetMovementMultiplier(),1);Link->Tick(.01f);TestTrue(TEXT("Leaving radius breaks tether permanently"),Link->IsActorBeingDestroyed());
 TestTrue(TEXT("Body arrow removed with rope"),Arrows[0]->IsActorBeingDestroyed());TestTrue(TEXT("Ground arrow removed with rope"),Arrows[1]->IsActorBeingDestroyed());
 auto* Timeout=W->SpawnActor<ACelestBoundTether>();Timeout->Target=T;Timeout->Source=S;Timeout->SourceLife=S->CombatLifeId;Timeout->Anchor=T->GetActorLocation();Timeout->bActive=true;Timeout->Until=W->TimeSeconds+3;T->BoundTethers.Add(Timeout);
 Near(TEXT("Stationary target initially slowed"),T->GetMovementMultiplier(),.6);W->TimeSeconds+=3;Near(TEXT("Stationary target released at three seconds"),T->GetMovementMultiplier(),1);
 Timeout->Until=W->TimeSeconds+3;S->CombatLifeId++;Near(TEXT("Previous life cannot retain tether"),T->GetMovementMultiplier(),1);

 S->SkillCooldowns.Reset();S->Stamina.Current=S->Stamina.Maximum;S->Stamina.bReady=true;
 if(auto* Dodge=S->Skills.FindByPredicate([](const auto& V){return V.Number==14;})){Dodge->LearnedLevel=1;Dodge->bLearnedLevelKnown=true;}
 S->Progress.ToolbarSkills[0].Number=14;C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 auto* Arm=NewObject<USpringArmComponent>(C);C->AddInstanceComponent(Arm);Arm->SetupAttachment(C->GetMesh());Arm->SetRelativeLocation(FVector(0,0,80));Arm->RegisterComponent();
 Arm->bEnableCameraLag=false;Arm->CameraLagSpeed=7.f;Arm->CameraLagMaxDistance=25.f;const FTransform CameraRelative=Arm->GetRelativeTransform();
 const double Stamina=S->Stamina.Current;C->ServerCastMovementSkill_Implementation(1,0,FVector(0,1,0));
 TestTrue(TEXT("Dodge starts without an enemy target"),C->bDashActive);Near(TEXT("Dodge turns right immediately"),C->GetActorRotation().Yaw,90);
 TestTrue(TEXT("Roll camera follows stable capsule anchor"),Arm->GetAttachParent()==C->GetRootComponent());
 TestTrue(TEXT("Roll camera position is damped"),Arm->bEnableCameraLag);Near(TEXT("Roll camera damping speed"),Arm->CameraLagSpeed,12);
 auto* Original=CelestOriginalRoll::Clip();TestNotNull(TEXT("Original accepted candidate exists"),Original);
 if(Original){Near(TEXT("Dodge uses selected weapon roll timing"),C->DashUntil-W->TimeSeconds,CelestOriginalRoll::Duration(CelestOriginalRoll::VariantForClass(S->Character.ClassKey)));TestTrue(TEXT("Original travel is not clamped to two metres"),CelestOriginalRoll::Offset(Original->GetPlayLength()).Size()>400);
 TestTrue(TEXT("Trimmed root motion starts without a position jump"),CelestOriginalRoll::Travel(0).IsNearlyZero());
 FRootMotionSource_CelestOriginalRoll Motion;Motion.Start=C->GetActorLocation();Motion.Heading=FQuat::Identity;Motion.Duration=CelestOriginalRoll::Duration();
 const float Step=Original->GetPlayLength()*.25f/2.f;Motion.PrepareRootMotion(Step,Step,*C,*C->GetCharacterMovement());
 const FVector Travel=Motion.RootMotionParams.GetRootMotionTransform().GetTranslation()*Step;
 TestTrue(TEXT("Capsule follows original quarter-phase path, not linear endpoint scaling"),Travel.Equals((CelestOriginalRoll::Offset(2.f/60.f+Step*2.f)-CelestOriginalRoll::Offset(2.f/60.f)),.01));}
 Near(TEXT("Dodge pays its existing stamina cost"),S->Stamina.Current,Stamina-S->Stamina.Maximum*.15);C->CancelDash();
 C->RestoreRollCamera();TestTrue(TEXT("Camera attachment restored"),Arm->GetAttachParent()==C->GetMesh());TestTrue(TEXT("Camera offset restored"),Arm->GetRelativeTransform().Equals(CameraRelative));
 TestFalse(TEXT("Camera lag setting restored"),Arm->bEnableCameraLag);Near(TEXT("Camera lag speed restored"),Arm->CameraLagSpeed,7);Near(TEXT("Camera lag limit restored"),Arm->CameraLagMaxDistance,25);
 const double AfterDodge=S->Stamina.Current;S->SkillCooldowns.Reset();C->ServerCastMovementSkill_Implementation(1,0,FVector(100,0,0));
 TestFalse(TEXT("Oversized client direction rejected"),C->bDashActive);Near(TEXT("Rejected direction costs nothing"),S->Stamina.Current,AfterDodge);
 GEngine->DestroyWorldContext(W);W->DestroyWorld(false);return true;
}
#endif
