#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestCombatHit.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonSerializer.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestBreakthroughTest,"Celest.Skills.Breakthrough",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestBreakthroughTest::RunTest(const FString&)
{
 FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;FCelestAdmission A;bool Found=false;
 if(!FParse::Value(FCommandLine::Get(),TEXT("CelestLearningFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases))return false;
 for(const auto& V:Cases){FString J;FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&J));FCelestAdmission Parsed;if(!CelestPlayProtocol::ParseAdmission(J,Parsed))return false;if(Parsed.Character.ClassKey==TEXT("gladiator")){A=Parsed;Found=true;}}
 if(!Found)return false;for(auto& Skill:A.Skills)if(Skill.Number==230){Skill.LearnedLevel=10;A.State.LearnedSkills.Add({230,10});for(auto& R:Skill.ProjectileRanks){R.HitEffects.bGuaranteedHit=true;R.HitEffects.bGuaranteedCritical=true;}}
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(W);W->InitializeActorsForPlay(FURL());W->TimeSeconds=10;
 auto* FloorActor=W->SpawnActor<AActor>();auto* Floor=NewObject<UBoxComponent>(FloorActor);FloorActor->SetRootComponent(Floor);Floor->InitBoxExtent({10000,10000,10});Floor->SetCollisionProfileName(TEXT("BlockAll"));Floor->RegisterComponent();FloorActor->SetActorLocation({0,0,-10});
 auto* C=W->SpawnActor<ACelestCharacter>(FVector(3000,0,100),FRotator::ZeroRotator);const double Z=C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.15;C->SetActorLocation({3000,0,Z});auto* S=W->SpawnActor<ACelestPlayerState>();auto* PC=W->SpawnActor<ACelestPlayerController>();PC->SetPlayerState(S);PC->Possess(C);C->SetPlayerState(S);S->Load(A);C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 auto Spawn=[&](FVector P){auto* T=W->SpawnActor<ACelestCreature>(P,FRotator::ZeroRotator);T->InitializeCreature(100,1e6,0,0);return T;};auto Near=[&](const TCHAR* L,double X,double Y){TestTrue(*FString::Printf(TEXT("%s actual=%.3f expected=%.3f"),L,X,Y),FMath::IsNearlyEqual(X,Y,.1));};
 auto* First=Spawn({3110,0,52});auto* Second=Spawn({3300,0,52});auto* Third=Spawn({3320,80,52});auto* Fourth=Spawn({3320,-80,52});auto* Overflow=Spawn({3400,100,52});auto* Rear=Spawn({3170,160,52});auto* Outside=Spawn({3550,0,52});auto* Reference=Spawn({5000,0,52});
 FCelestToolbarSkill B;B.Bar=1;B.Index=0;B.Number=230;S->Progress.ToolbarSkills={B};S->Mana.Current=10000;S->Mana.Maximum=10000;const double Mana=S->Mana.Current;
 const auto* Def=S->Skills.FindByPredicate([](const auto& V){return V.Number==230;});if(!Def||!TestEqual(TEXT("Breakthrough has ten executable ranks"),Def->ProjectileRanks.Num(),10)){GEngine->DestroyWorldContext(W);W->DestroyWorld(false);return false;}
 const auto Rank=Def->ProjectileRanks[9];auto Expected=[&](double Base){auto E=CelestCombat::HitEvent({Base+S->CombatStat(TEXT("physicalAttack")),0},S->Progress.Level);E.HitEffects=Rank.HitEffects;const double Before=Reference->Health;Reference->TakeDamage(float(E.Parts.Total()),E,PC,C);return Before-Reference->Health;};const double FirstDamage=Expected(1800),SecondDamage=Expected(3600);
 C->ServerCastToolbarSkill_Implementation(1,0,nullptr);TestEqual(TEXT("Breakthrough begins ordinary cast"),C->CastingSkill,230);C->CompleteSkillCast();Near(TEXT("Generic completion cannot bypass cast"),First->Health,1e6);C->ReleaseBreakthrough();
 Near(TEXT("First phase is one third plus full P attack"),1e6-First->Health,FirstDamage);Near(TEXT("No early secondary hit"),Second->Health,1e6);Near(TEXT("Mana paid once"),S->Mana.Current,Mana-2160);TestEqual(TEXT("One cooldown"),S->SkillCooldowns.Num(),1);TestTrue(TEXT("Forward move begins"),C->bDashActive);
 C->ReleaseBreakthrough();Near(TEXT("First hit cannot repeat"),1e6-First->Health,FirstDamage);
 PC->UnPossess();C->SetPlayerState(S);C->GetCharacterMovement()->bRunPhysicsWithNoController=true;for(int I=0;I<24;++I)C->GetCharacterMovement()->TickComponent(.05f,LEVELTICK_All,nullptr);PC->Possess(C);C->SetPlayerState(S);AddInfo(FString::Printf(TEXT("Breakthrough motion: pos=%s goal=%s velocity=%s falling=%d ignored=%d"),*C->GetActorLocation().ToString(),*C->Breakthrough.Goal.ToString(),*C->GetVelocity().ToString(),C->GetCharacterMovement()->IsFalling(),C->Breakthrough.Ignored.Num()));W->TimeSeconds=C->DashUntil+.01;C->TickDash();
 Near(TEXT("Root motion advances two meters through initial creature"),C->GetActorLocation().X,3200);Near(TEXT("Facing preserved"),C->GetActorForwardVector().X,1);for(auto* T:{Second,Third,Fourth})Near(TEXT("Followup is two thirds plus full P attack"),1e6-T->Health,SecondDamage);Near(TEXT("Initial target excluded from followup"),1e6-First->Health,FirstDamage);Near(TEXT("Nearest-three cap excludes overflow"),Overflow->Health,1e6);Near(TEXT("Rear half excluded"),Rear->Health,1e6);Near(TEXT("Outside range excluded"),Outside->Health,1e6);Near(TEXT("No second payment"),S->Mana.Current,Mana-2160);TestTrue(TEXT("Passage ignores restored"),C->Breakthrough.Ignored.IsEmpty());
 const double After=Second->Health;C->FinishBreakthrough();Near(TEXT("Second completion cannot hit again"),Second->Health,After);
 // No valid first target: no resources spent. Blocked world geometry also forbids the cast.
 S->SkillCooldowns.Empty();C->SetActorLocation({7000,0,Z});C->SetActorRotation(FRotator::ZeroRotator);const double BeforeEmpty=S->Mana.Current;C->ServerCastToolbarSkill_Implementation(1,0,nullptr);Near(TEXT("Empty initial area costs nothing"),S->Mana.Current,BeforeEmpty);TestEqual(TEXT("Empty initial area does not start cast"),C->CastingSkill,0);
 auto* Initial=Spawn({7110,0,52});auto* WallActor=W->SpawnActor<AActor>();auto* Wall=NewObject<UBoxComponent>(WallActor);WallActor->SetRootComponent(Wall);Wall->InitBoxExtent({15,200,200});Wall->SetCollisionProfileName(TEXT("BlockAll"));Wall->RegisterComponent();WallActor->SetActorLocation({7170,0,100});C->ServerCastToolbarSkill_Implementation(1,0,nullptr);TestEqual(TEXT("World wall blocks advance before payment"),C->CastingSkill,0);Near(TEXT("Blocked path pays nothing"),S->Mana.Current,BeforeEmpty);WallActor->Destroy();
 C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->ReleaseBreakthrough();const double Paid=S->Mana.Current;C->CancelSkillCast();TestFalse(TEXT("Cancellation removes root motion"),C->bDashActive);TestTrue(TEXT("Cancellation restores collision ignores"),C->Breakthrough.Ignored.IsEmpty());C->FinishBreakthrough();Near(TEXT("Cancellation keeps payment once"),S->Mana.Current,Paid);
 S->SkillCooldowns.Empty();C->SetActorLocation({7000,0,Z});C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->ReleaseBreakthrough();++S->CombatLifeId;C->TickDash();TestFalse(TEXT("Life change cancels advance"),C->bDashActive);TestTrue(TEXT("Life change restores collision ignores"),C->Breakthrough.Ignored.IsEmpty());TestEqual(TEXT("Life change clears casting"),C->CastingSkill,0);
 GEngine->DestroyWorldContext(W);W->DestroyWorld(false);return true;
}
#endif
