#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestPhysicalArea.h"
#include "Components/BoxComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/EngineBaseTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonSerializer.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestPhysicalAreaTest,"Celest.Skills.PhysicalArea",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestPhysicalAreaTest::RunTest(const FString&)
{
 FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;FCelestAdmission A;bool Found=false;
 if(!FParse::Value(FCommandLine::Get(),TEXT("CelestLearningFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases))return false;
 for(const auto& V:Cases){FString J;FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&J));FCelestAdmission Candidate;if(!CelestPlayProtocol::ParseAdmission(J,Candidate))return false;if(Candidate.Character.ClassKey==TEXT("butcher")){A=Candidate;Found=true;}}
 if(!Found)return false;for(auto& Skill:A.Skills)if(Skill.Number==3||Skill.Number==35||Skill.Number==87){Skill.LearnedLevel=10;A.State.LearnedSkills.Add({Skill.Number,10});for(auto& R:Skill.ProjectileRanks)R.HitEffects.bGuaranteedHit=true;}
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(W);W->InitializeActorsForPlay(FURL());W->TimeSeconds=10;
 auto* C=W->SpawnActor<ACelestCharacter>(FVector(3000,0,100),FRotator::ZeroRotator);auto* S=W->SpawnActor<ACelestPlayerState>();auto* PC=W->SpawnActor<ACelestPlayerController>();PC->SetPlayerState(S);PC->Possess(C);C->SetPlayerState(S);S->Load(A);C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 FCelestToolbarSkill B;B.Bar=1;B.Index=0;B.Number=35;S->Progress.ToolbarSkills={B};S->Health.Current=S->Health.Maximum;S->Mana.Current=S->Mana.Maximum;
 auto Spawn=[&](FVector P){auto* N=W->SpawnActor<ACelestCreature>(P,FRotator::ZeroRotator);N->InitializeCreature(100,1e6,0,0);return N;};
 auto* Near=Spawn({3200,0,100});auto* Behind=Spawn({3350,0,100});auto* Enter=Spawn({3800,200,100});auto* Leave=Spawn({3100,-200,100});auto* Outside=Spawn({3700,0,100});auto* WallTarget=Spawn({3000,350,100});
 auto* Obstacle=W->SpawnActor<AActor>();auto* Box=NewObject<UBoxComponent>(Obstacle);Obstacle->SetRootComponent(Box);Box->InitBoxExtent({80,10,200});Box->SetCollisionProfileName(TEXT("BlockAll"));Box->RegisterComponent();Obstacle->SetActorLocation({3000,150,100});
 const double HP=S->Health.Current,MP=S->Mana.Current;auto Close=[&](const TCHAR* Label,double X,double Y){TestTrue(Label,FMath::IsNearlyEqual(X,Y,.01));};
 C->ServerCastToolbarSkill_Implementation(1,0,nullptr);TestEqual(TEXT("Self-centered area starts without a selected enemy"),C->CastingSkill,35);Close(TEXT("No health cost at cast start"),S->Health.Current,HP);
 Enter->SetActorLocation({3100,-200,100});Leave->SetActorLocation({3800,-200,100});C->CompleteSkillCast();
 TestTrue(TEXT("Nearby enemy receives area damage"),Near->Health<1e6);TestTrue(TEXT("Other enemies do not shield recipients"),Behind->Health<1e6);TestTrue(TEXT("Enemy entering before impact is included"),Enter->Health<1e6);Close(TEXT("Enemy leaving before impact excluded"),Leave->Health,1e6);Close(TEXT("Outside range excluded"),Outside->Health,1e6);Close(TEXT("World wall blocks pulse"),WallTarget->Health,1e6);Close(TEXT("Health cost paid once for whole pulse"),S->Health.Current,HP-S->Health.Maximum*.21);Close(TEXT("No mana charged"),S->Mana.Current,MP);TestEqual(TEXT("One cooldown"),S->SkillCooldowns.Num(),1);Close(TEXT("Stored cooldown"),S->SkillCooldownRemaining(35,W->TimeSeconds),180);const double DamageAfter=Near->Health;C->CompleteSkillCast();Close(TEXT("Repeated completion cannot hit twice"),Near->Health,DamageAfter);
 S->SkillCooldowns.Empty();S->Health.Current=S->Health.Maximum*.21;C->ServerCastToolbarSkill_Implementation(1,0,nullptr);TestEqual(TEXT("Cannot activate when cost would kill"),C->CastingSkill,0);TestTrue(TEXT("Rejected activation has no cooldown"),S->SkillCooldowns.IsEmpty());
 S->Health.Current=HP;C->ServerCastToolbarSkill_Implementation(1,0,nullptr);S->Health.Current=S->Health.Maximum*.21;C->CompleteSkillCast();Close(TEXT("Insufficient health revalidated before damaging anyone"),Near->Health,DamageAfter);TestTrue(TEXT("Failed release has no cooldown"),S->SkillCooldowns.IsEmpty());
 S->Health.Current=HP;C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->CancelSkillCast();Close(TEXT("Cancellation before impact costs no health"),S->Health.Current,HP);TestTrue(TEXT("Cancellation has no cooldown"),S->SkillCooldowns.IsEmpty());
 // The same executor must pass compiled target effects and actual-damage healing.
 for(auto& Skill:S->Skills)if(Skill.Number==35){auto& R=Skill.ProjectileRanks[9];R.HitEffects.HealDamageFraction=.02;FCelestDebuffSpec E;E.Key=TEXT("area-test-root");E.Kind=TEXT("root");E.Seconds=2;R.Debuffs={E};}
 S->Health.Current=HP*.8;const double HealBefore=S->Health.Current,DamageBefore=Near->Health+Behind->Health+Enter->Health;C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->CompleteSkillCast();const double ActualDamage=DamageBefore-Near->Health-Behind->Health-Enter->Health;Close(TEXT("Shared lifesteal heals from total actual recipient damage"),S->Health.Current,FMath::Min(HP,HealBefore-HP*.21+ActualDamage*.02));TestEqual(TEXT("Compiled root reaches first recipient"),Near->Debuffs.Num(),1);TestEqual(TEXT("Compiled root reaches second recipient"),Behind->Debuffs.Num(),1);TestTrue(TEXT("Outside target receives no root"),Outside->Debuffs.IsEmpty());
 S->SkillCooldowns.Empty();S->Health.Current=HP;C->SetActorLocation({5000,2000,100});C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->CompleteSkillCast();Close(TEXT("Empty area still pays one activation cost"),S->Health.Current,HP-HP*.21);TestTrue(TEXT("Empty area still starts cooldown"),S->SkillCooldownRemaining(35,W->TimeSeconds)>0);
 S->SkillCooldowns.Empty();S->Health.Current=HP;S->Mana.Current=S->Mana.Maximum;B.Number=87;S->Progress.ToolbarSkills={B};auto* Front=Spawn({5150,2000,100});auto* Back=Spawn({4850,2000,100});auto* Far=Spawn({5350,2000,100});const double SpinMP=S->Mana.Current;C->ServerCastToolbarSkill_Implementation(1,0,nullptr);TestTrue(TEXT("Rotating Strike hits in front"),Front->Health<1e6);TestTrue(TEXT("Rotating Strike hits behind"),Back->Health<1e6);Close(TEXT("Rotating Strike respects two-meter radius"),Far->Health,1e6);Close(TEXT("Rotating Strike pays mana once"),S->Mana.Current,SpinMP-153);Close(TEXT("Rotating Strike has no health cost"),S->Health.Current,HP);
 TestFalse(TEXT("Retired Regeneration Shockwave is absent from Butcher admission"),A.Skills.ContainsByPredicate([](const auto& Skill){return Skill.Number==98;}));
 S->SkillCooldowns.Empty();S->Health.Current=HP*.5;S->Mana.Current=S->Mana.Maximum;B.Number=98;S->Progress.ToolbarSkills={B};
 const double WaveBefore=Front->Health+Back->Health;
 C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->CompleteSkillCast();
 Close(TEXT("Old Regeneration Shockwave toolbar slot cannot deal damage"),Front->Health+Back->Health,WaveBefore);
 Close(TEXT("Old Regeneration Shockwave toolbar slot cannot heal"),S->Health.Current,HP*.5);
 TestTrue(TEXT("Old Regeneration Shockwave toolbar slot starts no cooldown"),S->SkillCooldowns.IsEmpty());
 S->SkillCooldowns.Empty();S->Mana.Current=S->Mana.Maximum;C->SetActorLocation({5000,-2000,100});C->SetActorRotation(FRotator::ZeroRotator);B.Number=3;S->Progress.ToolbarSkills={B};auto* F1=Spawn({5100,-2000,100});auto* F2=Spawn({5150,-2000,100});auto* F3=Spawn({5200,-2000,100});auto* F4=Spawn({5240,-2000,100});auto* Side=Spawn({5150,-1800,100});auto* Rear=Spawn({4850,-2000,100});C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->CompleteSkillCast();TestTrue(TEXT("Cleave hits nearest three"),F1->Health<1e6&&F2->Health<1e6&&F3->Health<1e6);Close(TEXT("Cleave excludes fourth eligible enemy"),F4->Health,1e6);Close(TEXT("Cleave excludes side outside narrow trapezoid"),Side->Health,1e6);Close(TEXT("Cleave excludes rear target"),Rear->Health,1e6);
 TestTrue(TEXT("Trapezoid follows rotated caster forward"),CelestPhysicalArea::TrapezoidOverlapsBounds(FVector::ZeroVector,FVector::RightVector,FBox(FVector(-10,190,-10),FVector(10,210,10)),250,100,150));TestFalse(TEXT("Rotated trapezoid excludes old forward direction"),CelestPhysicalArea::TrapezoidOverlapsBounds(FVector::ZeroVector,FVector::RightVector,FBox(FVector(190,-10,-10),FVector(210,10,10)),250,100,150));
 FCelestSkillSummary Sacrifice;Sacrifice.Number=83;Sacrifice.LearnedLevel=1;Sacrifice.bLearnedLevelKnown=true;Sacrifice.SacrificeHealthFractions={.1};Sacrifice.SacrificeDamageFractions={.2};S->Skills.RemoveAll([](const auto& V){return V.Number==83;});S->Skills.Add(Sacrifice);S->Health.Current=HP*.3;TestFalse(TEXT("Combined own health cost and sacrifice cannot kill"),S->CanPayAttackSkill(0,HP*.21));const double CombinedBefore=S->Health.Current;TestFalse(TEXT("Combined failed payment is atomic"),S->PayAttackSkill(0,HP*.21));Close(TEXT("Failed combined payment leaves health unchanged"),S->Health.Current,CombinedBefore);
 GEngine->DestroyWorldContext(W);W->DestroyWorld(false);return true;
}
#endif
