#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonSerializer.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestDashTest,"Celest.Skills.GoodReflexesDash",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestDashTest::RunTest(const FString&)
{
 FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;FCelestAdmission A;
 if(!FParse::Value(FCommandLine::Get(),TEXT("CelestLearningFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases))return false;
 bool Found=false;for(const auto& V:Cases)if(V->AsObject()->GetObjectField(TEXT("character"))->GetStringField(TEXT("class"))==TEXT("summoner")){FString J;FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&J));Found=CelestPlayProtocol::ParseAdmission(J,A);break;}if(!TestTrue(TEXT("Real Dash and buff catalogue parses"),Found))return false;
 // This subsystem fixture deliberately combines the actual Adventurer Dash with the Summoner rebate.
 // It does not grant Dash to Summoner in the gameplay catalogue.
 for(const auto& V:Cases)if(V->AsObject()->GetObjectField(TEXT("character"))->GetStringField(TEXT("class"))==TEXT("adventurer"))
 {FString J;FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&J));FCelestAdmission Other;if(!CelestPlayProtocol::ParseAdmission(J,Other))return false;for(const auto& Skill:Other.Skills)if(Skill.Number==21)A.Skills.Add(Skill);}
 for(auto& S:A.Skills)if(S.Number==21||S.Number==183){S.LearnedLevel=S.MaximumLevel;A.State.LearnedSkills.Add({S.Number,S.MaximumLevel});}
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);W->TimeSeconds=10;auto* Ground=W->SpawnActor<AActor>();auto* Floor=NewObject<UBoxComponent>(Ground);Ground->SetRootComponent(Floor);Floor->InitBoxExtent({3000,3000,10});Floor->SetCollisionProfileName(TEXT("BlockAll"));Floor->RegisterComponent();Ground->SetActorLocation({0,0,-10});
 auto* C=W->SpawnActor<ACelestCharacter>(FVector(0,0,100),FRotator::ZeroRotator);const double Z=C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.15;C->SetActorLocation({0,0,Z});auto* S=W->SpawnActor<ACelestPlayerState>();auto* PC=W->SpawnActor<ACelestPlayerController>();PC->SetPlayerState(S);PC->Possess(C);C->SetPlayerState(S);S->Load(A);C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 auto Near=[&](const TCHAR* L,double X,double Y){TestTrue(L,FMath::IsNearlyEqual(X,Y,1e-6));};auto Bind=[&](int32 N){FCelestToolbarSkill B;B.Bar=1;B.Index=0;B.Number=N;S->Progress.ToolbarSkills={B};};
 Near(TEXT("Without buff Dash pays normal stamina"),S->EffectiveDashStaminaCost(.2),.2*S->Stamina.Maximum);const double Agility=S->Stats.Get(TEXT("agility")),Mana=S->Mana.Current;Bind(183);C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->CompleteSkillCast();TestTrue(TEXT("Actual buff cast activates"),S->IsToggleActive(183));Near(TEXT("Agility gains ten at rank ten"),S->Stats.Get(TEXT("agility")),Agility+10);Near(TEXT("Buff activation mana paid once"),S->Mana.Current,Mana-167);Near(TEXT("Rank ten Dash becomes free"),S->EffectiveDashStaminaCost(.2),0);Near(TEXT("Rank one Dash still costs thirty percent"),S->EffectiveDashStaminaCost(.5),.3*S->Stamina.Maximum);Near(TEXT("Discount cannot make negative cost"),S->EffectiveDashStaminaCost(.1),0);
 S->Stamina.Current=1;TestTrue(TEXT("Ordinary jumping still works"),S->SpendJumpStamina());Near(TEXT("Jump receives no Dash rebate"),S->Stamina.Current,.95);
 auto Snapshot=S->Snapshot();auto Rejoin=A;Rejoin.State=Snapshot;S->Load(Rejoin);Near(TEXT("Buff and rebate survive rejoining"),S->EffectiveDashStaminaCost(.2),0);Near(TEXT("Rejoin does not stack agility"),S->Stats.Get(TEXT("agility")),Agility+10);
 C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);S->Stamina.Current=0;const double DashMana=S->Mana.Current;Bind(21);C->ServerCastToolbarSkill_Implementation(1,0,nullptr);TestTrue(TEXT("Free Dash starts at zero stamina"),C->bDashActive);TestTrue(TEXT("Dash uses an actual root motion source"),C->DashRootMotionId!=0&&C->GetCharacterMovement()->GetRootMotionSourceByID(C->DashRootMotionId).IsValid());Near(TEXT("Dash uses no mana"),S->Mana.Current,DashMana);Near(TEXT("Dash records rank ten cooldown"),S->SkillCooldownRemaining(21,W->TimeSeconds),3);Near(TEXT("Dash does not teleport on activation"),C->GetActorLocation().X,0);
 const uint16 MotionId=C->DashRootMotionId;C->ServerCastToolbarSkill_Implementation(1,0,nullptr);TestEqual(TEXT("Repeated request cannot start second Dash"),C->DashRootMotionId,MotionId);
 // The headless fixture has no LocalPlayer and receives no remote movement packets.
 // Let the existing movement component simulate its root motion without a controller.
 PC->UnPossess();C->SetPlayerState(S);C->GetCharacterMovement()->bRunPhysicsWithNoController=true;
 for(int32 I=0;I<10;++I)C->GetCharacterMovement()->TickComponent(.05f,LEVELTICK_All,nullptr);
 AddInfo(FString::Printf(TEXT("Dash movement fixture reached X=%g"),C->GetActorLocation().X));
 TestTrue(TEXT("Root motion moves the character along the slide"),C->GetActorLocation().X>190&&C->GetActorLocation().X<210);PC->Possess(C);C->SetPlayerState(S);
 W->TimeSeconds+=.6;C->TickDash();TestFalse(TEXT("Dash ends after its defined duration"),C->bDashActive);const auto EndedMotion=C->GetCharacterMovement()->GetRootMotionSourceByID(MotionId);TestTrue(TEXT("Completed Dash removes or queues removal of movement source"),!EndedMotion.IsValid()||EndedMotion->Status.HasFlag(ERootMotionSourceStatusFlags::MarkedForRemoval));
 for(auto& B:S->ActiveBuffs)if(B.Number==183)B.Until=W->TimeSeconds-1;S->RefreshMovementBuffs();Near(TEXT("Expiry restores agility"),S->Stats.Get(TEXT("agility")),Agility);Near(TEXT("Expiry removes rebate"),S->EffectiveDashStaminaCost(.2),.2*S->Stamina.Maximum);
 S->SkillCooldowns.Empty();S->Stamina.Current=.19;C->ServerCastToolbarSkill_Implementation(1,0,nullptr);TestFalse(TEXT("Insufficient stamina blocks unbuffed Dash"),C->bDashActive);Near(TEXT("Failed Dash does not consume stamina"),S->Stamina.Current,.19);
 S->Stamina.Current=1;C->SetActorLocation({0,0,Z});auto* Wall=W->SpawnActor<AActor>();auto* Box=NewObject<UBoxComponent>(Wall);Wall->SetRootComponent(Box);Box->InitBoxExtent({10,200,150});Box->SetCollisionProfileName(TEXT("BlockAll"));Box->RegisterComponent();Wall->SetActorLocation({150,0,100});C->ServerCastToolbarSkill_Implementation(1,0,nullptr);TestFalse(TEXT("Blocking wall prevents Dash"),C->bDashActive);Near(TEXT("Blocked path charges nothing"),S->Stamina.Current,1);Near(TEXT("Blocked path starts no cooldown"),S->SkillCooldownRemaining(21,W->TimeSeconds),0);
 Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);S->Stamina.Current=.2;C->ServerCastToolbarSkill_Implementation(1,0,nullptr);TestTrue(TEXT("Unbuffed Dash starts when exact cost is available"),C->bDashActive);Near(TEXT("Unbuffed Dash debits stamina once"),S->Stamina.Current,0);
 FCelestDebuffSpec Root;Root.Key=TEXT("dash-root-test");Root.Kind=TEXT("root");Root.Seconds=2;S->ApplyDebuffEffect(21,S,PC,Root);TestFalse(TEXT("Root interrupts active Dash immediately"),C->bDashActive);Near(TEXT("Interruption does not refund spent stamina"),S->Stamina.Current,0);S->ClearDebuffs();S->SkillCooldowns.Empty();S->Stamina.Current=1;
 C->GetCharacterMovement()->SetMovementMode(MOVE_Falling);C->ServerCastToolbarSkill_Implementation(1,0,nullptr);TestFalse(TEXT("Dash does not start in air"),C->bDashActive);
 W->DestroyWorld(false);return true;
}
#endif
