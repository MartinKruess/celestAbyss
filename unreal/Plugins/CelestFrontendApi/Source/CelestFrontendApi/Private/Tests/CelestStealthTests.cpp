#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestDevMonster.h"
#include "CelestDamageTestZone.h"
#include "CelestCombatHit.h"
#include "CelestRogueExecution.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/EngineBaseTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonSerializer.h"
#include "Net/RepLayout.h"
#include "Net/DataBunch.h"
#include "UObject/UnrealType.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestStealthTest,"Celest.Skills.Stealth",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestStealthTest::RunTest(const FString&)
{
 FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;TMap<FString,FCelestAdmission> Admissions;
 if(!FParse::Value(FCommandLine::Get(),TEXT("CelestLearningFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases))return false;
 for(const auto& V:Cases){FString J;FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&J));FCelestAdmission A;if(TestTrue(TEXT("Stealth catalogue parses"),CelestPlayProtocol::ParseAdmission(J,A)))Admissions.Add(A.Character.ClassKey,A);}
 TestEqual(TEXT("All thirteen class catalogues are covered"),Admissions.Num(),13);
 // Serialize the complete catalogue of every class with Unreal's replication layout.
 auto Layout=FRepLayout::CreateFromStruct(FCelestSkillSummary::StaticStruct());
 for(auto& Pair:Admissions)
 {
  FNetBitWriter Bits(nullptr,0);bool Unmapped=false;
  for(auto& Skill:Pair.Value.Skills)Layout->SerializePropertiesForStruct(FCelestSkillSummary::StaticStruct(),Bits,nullptr,FRepObjectDataBuffer(&Skill),Unmapped);
  const int64 Bytes=Bits.GetNumBytes();
  AddInfo(FString::Printf(TEXT("[CelestCatalogueBudget] class=%s skills=%d bytes=%lld"),*Pair.Key,Pair.Value.Skills.Num(),Bytes));
  TestFalse(*FString::Printf(TEXT("%s catalogue serialization succeeds"),*Pair.Key),Bits.IsError());
  TestTrue(*FString::Printf(TEXT("%s full catalogue leaves room for PlayerState below 64 KiB"),*Pair.Key),Bytes<48000);
 }
 if(!Admissions.Contains(TEXT("villian"))||!Admissions.Contains(TEXT("knight")))return false;
 auto A=Admissions.FindChecked(TEXT("villian"));for(auto& S:A.Skills)if(S.Number==188||S.Number==90||S.Number==92){S.LearnedLevel=S.MaximumLevel;A.State.LearnedSkills.Add({S.Number,S.MaximumLevel});if(S.Number==90||S.Number==92)for(auto& Rank:S.ProjectileRanks)Rank.HitEffects.bGuaranteedHit=true;} // Timing checks use deterministic hit fixtures.
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(W);W->InitializeActorsForPlay(FURL());W->TimeSeconds=10;auto* Ground=W->SpawnActor<AActor>();auto* Floor=NewObject<UBoxComponent>(Ground);Ground->SetRootComponent(Floor);Floor->InitBoxExtent({6000,3000,10});Floor->SetCollisionProfileName(TEXT("BlockAll"));Floor->RegisterComponent();Ground->SetActorLocation({0,0,-10});
 auto* C=W->SpawnActor<ACelestCharacter>(FVector(3000,0,100),FRotator::ZeroRotator);const double Z=C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.15;C->SetActorLocation({3000,0,Z});auto* S=W->SpawnActor<ACelestPlayerState>();auto* PC=W->SpawnActor<ACelestPlayerController>();PC->SetPlayerState(S);PC->Possess(C);C->SetPlayerState(S);S->Load(A);C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 auto* Other=W->SpawnActor<ACelestPlayerState>();auto* OtherPC=W->SpawnActor<ACelestPlayerController>();OtherPC->SetPlayerState(Other);auto* OtherPawn=W->SpawnActor<ACelestCharacter>(FVector(3000,400,Z),FRotator::ZeroRotator);OtherPC->Possess(OtherPawn);OtherPawn->SetPlayerState(Other);Other->Load(Admissions.FindChecked(TEXT("knight")));
 auto Near=[&](const TCHAR* L,double X,double Y){TestTrue(L,FMath::IsNearlyEqual(X,Y,1e-4));};auto Bind=[&](int32 N){FCelestToolbarSkill B;B.Bar=1;B.Index=0;B.Number=N;S->Progress.ToolbarSkills={B};};
 auto* N=W->SpawnActor<ACelestDevMonster>(FVector(3200,0,Z),FRotator::ZeroRotator);N->Configure(true,1);N->InitializeCreature(100,1e6,0,0);auto* N2=W->SpawnActor<ACelestDevMonster>(FVector(3400,600,Z),FRotator::ZeroRotator);N2->Configure(true,2);N2->InitializeCreature(100,1e6,0,0);
 N->AddThreat(OtherPC,200);N->AddThreat(PC,500);N2->AddThreat(OtherPC,300);N2->AddThreat(PC,1000);TestTrue(TEXT("Monster initially focuses caster"),N->Enemy.Get()==PC);
 C->AutoAttack.bEnabled=true;C->bAutoAttackActive=true;Bind(188);const double Mana=S->Mana.Current;C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->CompleteSkillCast();TestFalse(TEXT("Veil disables previously enabled autoattack"),C->AutoAttack.bEnabled);Near(TEXT("Veil pays mana once"),S->Mana.Current,Mana-63);TestFalse(TEXT("Preparation is not full stealth"),S->IsStealthed());TestTrue(TEXT("Other viewers see initial disappearance"),C->ShouldHideStealthFrom(OtherPC));TestFalse(TEXT("Caster always sees own character"),C->ShouldHideStealthFrom(PC));TestTrue(TEXT("Monster retains focus during preparation"),N->Enemy.Get()==PC);Near(TEXT("Own threat not cleared early"),N->Threat.FindRef(PC).Value,500);Near(TEXT("Movement bonus waits for full stealth"),S->MovementBuffFraction,0);
 W->TimeSeconds=10.3;S->ProcessStealth();TestFalse(TEXT("Preparation flashes visible again"),S->IsStealthVisualHidden());W->TimeSeconds=10.5;S->ProcessStealth();TestTrue(TEXT("Stealth becomes effective after half second"),S->IsStealthed());Near(TEXT("Full eight seconds begin after preparation"),S->StealthActiveUntil,18.5);Near(TEXT("Movement bonus active"),S->MovementBuffFraction,.05);TestFalse(TEXT("Own threat removed from first monster"),N->Threat.Contains(PC));TestFalse(TEXT("Own threat removed from second monster"),N2->Threat.Contains(PC));Near(TEXT("Other player's threat preserved"),N->Threat.FindRef(OtherPC).Value,200);Near(TEXT("Other player's second threat preserved"),N2->Threat.FindRef(OtherPC).Value,300);TestTrue(TEXT("Monster retargets other player"),N->Enemy.Get()==OtherPC);TestFalse(TEXT("Invisible player cannot be reacquired"),N->Engage(PC));Near(TEXT("Targeted monster attack cannot hit hidden player"),N->AttackPlayer(S,{10,0}),0);
 auto* RemoteView=W->SpawnActor<ACelestPlayerState>();RemoteView->bCharacterLoaded=true;RemoteView->StealthActiveUntil=S->StealthActiveUntil;RemoteView->StealthFullAt=S->StealthFullAt;RemoteView->StealthRevealEnd=S->StealthRevealEnd;RemoteView->StealthWarmup=S->StealthWarmup;TestTrue(TEXT("Remote visibility works without owner-only buff or skill arrays"),RemoteView->ActiveBuffs.IsEmpty()&&RemoteView->Skills.IsEmpty()&&RemoteView->IsStealthVisualHidden());
 const double End=S->StealthActiveUntil,CooldownUntil=S->SkillCooldowns.FindByPredicate([](const auto& CD){return CD.Number==188;})->Until;auto Saved=S->Snapshot();FString Body;TestTrue(TEXT("Stealth state serializes"),CelestPlayProtocol::SaveBody(FString::ChrN(43,'x'),1,TEXT("stealth-save"),false,Saved,Body));auto Rejoin=A;Rejoin.State=Saved;auto* Restored=W->SpawnActor<ACelestPlayerState>();Restored->Load(Rejoin);Near(TEXT("Rejoining preserves original end"),Restored->StealthActiveUntil,End);Restored->Deactivate();
 for(auto& V:S->Stats.Values)if(V.Key==TEXT("accuracy"))V.Value=350;N->Block=N->Dodge=N->AdditionalBlockChance=0;
 Bind(92);const double HP=N->Health;C->ServerCastToolbarSkill_Implementation(1,0,N);C->CompleteSkillCast();Near(TEXT("Shadow Strike cannot hit before its visible contact"),N->Health,HP);W->TimeSeconds+=CelestRogueExecution::ContactSeconds(92,0,.1);C->ReleaseRogueTimedStrike();TestTrue(TEXT("Actual Shadow Strike deals damage"),N->Health<HP);TestFalse(TEXT("Shadow Strike reveals the caster"),S->IsStealthed());Near(TEXT("Reveal lasts one second"),S->StealthRevealEnd,W->TimeSeconds+1);Near(TEXT("Reveal does not restart or extend original duration"),S->StealthActiveUntil,End);const double RevealEnd=S->StealthRevealEnd;W->TimeSeconds=RevealEnd-.01;S->ProcessStealth();TestFalse(TEXT("Not hidden before reveal boundary"),S->IsStealthed());W->TimeSeconds=RevealEnd;S->ProcessStealth();TestTrue(TEXT("Returns only to remaining original stealth"),S->IsStealthed());
 S->OnOwnAttackCommitted(92);CelestCombat::FHitRules Always;Always.bPeriodic=true;S->ReceiveCombatHit({0,1},100,{},Always);TestFalse(TEXT("Hit during reveal removes entire stealth buff"),S->IsToggleActive(188));W->TimeSeconds+=1.1;S->ProcessStealth();TestFalse(TEXT("No return after intervening hit"),S->IsStealthed());
 // Test later cancellation cases independently of the normal cooldown admission gate.
 auto Hide=[&](){S->ActivateMovementBuff(188,2,8);W->TimeSeconds+=.5;S->ProcessStealth();};
 Hide();S->BeginTargetPassiveAction(0);TestFalse(TEXT("Own basic attack breaks stealth permanently"),S->IsToggleActive(188));S->ActivateMovementBuff(188,2,8);S->ReceiveCombatHit({0,1},100,{},Always);W->TimeSeconds+=.6;S->ProcessStealth();TestFalse(TEXT("Preparation hit cancels later concealment"),S->IsToggleActive(188));
 Hide();CelestCombat::FRatings Miss;Miss.BaseHitChance=0;S->ReceiveCombatHit({1,0},100,Miss);TestTrue(TEXT("Miss does not break stealth"),S->IsStealthed());S->ReceiveCombatHit({0,1},100,{},Always);TestFalse(TEXT("Untargeted hit damages and reveals hidden player"),S->IsStealthed());
 Hide();S->OnOwnAttackCommitted(91);TestFalse(TEXT("Shadow Trap is no longer an attack exception"),S->IsToggleActive(188));
 Hide();const auto CD=S->SkillCooldowns.FindByPredicate([](const auto& V){return V.Number==188;});TestTrue(TEXT("No veil cooldown introduced by test-only activations"),CD&&FMath::IsNearlyEqual(CD->Until,CooldownUntil,1e-5));
 auto* Zone=W->SpawnActor<ACelestDamageTestZone>(FVector(3000,0,0),FRotator::ZeroRotator);Zone->HealthDamage=1;Zone->ManaDrain=0;C->DispatchBeginPlay();Zone->DispatchBeginPlay();AddInfo(FString::Printf(TEXT("Area overlap setup: area=%s pawn=%s begun=%d/%d generate=%d/%d channels=%d/%d responses=%d/%d"),*Zone->DamageArea->GetComponentLocation().ToString(),*C->GetActorLocation().ToString(),Zone->HasActorBegunPlay(),C->HasActorBegunPlay(),Zone->DamageArea->GetGenerateOverlapEvents(),C->GetCapsuleComponent()->GetGenerateOverlapEvents(),int32(Zone->DamageArea->GetCollisionObjectType()),int32(C->GetCapsuleComponent()->GetCollisionObjectType()),int32(Zone->DamageArea->GetCollisionResponseToChannel(ECC_Pawn)),int32(C->GetCapsuleComponent()->GetCollisionResponseToChannel(ECC_WorldDynamic))));
 W->SetBegunPlay(true);W->Tick(LEVELTICK_All,.016f);W->SendAllEndOfFrameUpdates();
 Zone->DamageArea->SetGenerateOverlapEvents(true);C->GetCapsuleComponent()->SetGenerateOverlapEvents(true);Zone->DamageArea->UpdateOverlaps();C->GetCapsuleComponent()->UpdateOverlaps();AddInfo(FString::Printf(TEXT("Area physics: state=%d/%d actorCollision=%d/%d box=%s cap=%s"),Zone->DamageArea->IsPhysicsStateCreated(),C->GetCapsuleComponent()->IsPhysicsStateCreated(),Zone->GetActorEnableCollision(),C->GetActorEnableCollision(),*Zone->DamageArea->GetScaledBoxExtent().ToString(),*C->GetCapsuleComponent()->Bounds.BoxExtent.ToString()));TArray<AActor*> Overlap;Zone->DamageArea->GetOverlappingActors(Overlap);TestTrue(TEXT("Player overlaps the real damage test area"),Overlap.Contains(C));for(int32 I=0;I<100&&S->IsStealthed();++I)Zone->Pulse();TestFalse(TEXT("Real damage test area reveals invisible player"),S->IsToggleActive(188));TestFalse(TEXT("Area hit clears remote concealment too"),C->ShouldHideStealthFrom(OtherPC));Zone->SetActorEnableCollision(false);
 N->SetActorEnableCollision(false);N2->SetActorEnableCollision(false);C->CancelSkillCast();C->CancelDash();S->Load(A);S->SkillCooldowns.Empty();S->Mana.Current=S->Mana.Maximum;C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);C->SetActorLocation({3000,0,Z});for(auto& V:S->Stats.Values)if(V.Key==TEXT("accuracy"))V.Value=350;
 auto* Target=W->SpawnActor<ACelestCreature>(FVector(3350,0,Z),FRotator::ZeroRotator);Target->InitializeCreature(100,1e6,0,0);Bind(90);C->ServerCastToolbarSkill_Implementation(1,0,Target);TestEqual(TEXT("Shadow Dagger cannot start while visible"),C->CastingSkill,0);
 Hide();Bind(90);const double BeforeHP=Target->Health,BeforeMana=S->Mana.Current;C->ServerCastToolbarSkill_Implementation(1,0,Target);TestEqual(TEXT("Shadow Dagger begins its cast while hidden"),C->CastingSkill,90);TestTrue(TEXT("Cast does not reveal before movement"),S->IsStealthed());C->CompleteSkillCast();Near(TEXT("No early strike during cast"),Target->Health,BeforeHP);C->BeginShadowCharge();TestTrue(TEXT("Shadow Dagger starts root-motion charge"),C->bDashActive);TestFalse(TEXT("Visible from movement start"),S->IsToggleActive(188));Near(TEXT("No damage at movement start"),Target->Health,BeforeHP);C->CompleteSkillCast();Near(TEXT("Cannot force impact before movement completes"),Target->Health,BeforeHP);
 const double Finish=C->DashUntil;PC->UnPossess();C->SetPlayerState(S);C->GetCharacterMovement()->bRunPhysicsWithNoController=true;for(int32 I=0;I<15;++I)C->GetCharacterMovement()->TickComponent(.05f,LEVELTICK_All,nullptr);PC->Possess(C);C->SetPlayerState(S);W->TimeSeconds=Finish+.01;C->TickDash();TestTrue(TEXT("Charge deals its one hit at completion"),Target->Health<BeforeHP);Near(TEXT("Shadow Dagger pays mana once"),S->Mana.Current,BeforeMana-206);TestFalse(TEXT("Charge never resumes stealth"),S->IsToggleActive(188));const double AfterHP=Target->Health;C->TickDash();Near(TEXT("Repeated completion cannot hit twice"),Target->Health,AfterHP);
 S->SkillCooldowns.Empty();Hide();C->SetActorLocation({3000,0,Z});Target->SetActorLocation({3400,0,Z});C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);Bind(90);C->ServerCastToolbarSkill_Implementation(1,0,Target);TestEqual(TEXT("Shadow Dagger rejects targets beyond three-metre surface range"),C->CastingSkill,0);TestTrue(TEXT("Rejected charge does not break stealth"),S->IsStealthed());
 GEngine->DestroyWorldContext(W);W->DestroyWorld(false);return true;
}
#endif
