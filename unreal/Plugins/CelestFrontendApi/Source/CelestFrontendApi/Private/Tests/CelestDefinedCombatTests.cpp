#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCharacter.h"
#include "CelestCreature.h"
#include "CelestDebuffs.h"
#include "CelestHealerIceVisual.h"
#include "CelestCombatHit.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonSerializer.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestDefinedCombatTest,"Celest.Skills.DefinedCombat",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestDefinedCombatTest::RunTest(const FString&)
{
 FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;TMap<FString,FCelestAdmission> Admissions;
 if(!FParse::Value(FCommandLine::Get(),TEXT("CelestLearningFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases)){AddError(TEXT("Missing fixtures"));return false;}
 for(const auto& V:Cases){FString Json;FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&Json));FCelestAdmission A;if(TestTrue(TEXT("Protection and toggle contract parses"),CelestPlayProtocol::ParseAdmission(Json,A)))Admissions.Add(A.Character.ClassKey,A);}
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);W->TimeSeconds=10;
 auto* S=W->SpawnActor<ACelestPlayerState>();auto* PC=W->SpawnActor<ACelestPlayerController>();PC->SetPlayerState(S);
 auto* C=W->SpawnActor<ACelestCharacter>();PC->Possess(C);C->SetPlayerState(S);
 auto Load=[&](const TCHAR* Key,const TArray<int32>& Numbers){if(!Admissions.Contains(Key)){AddError(TEXT("Class missing"));return false;}auto A=Admissions.FindChecked(Key);for(int32 N:Numbers){auto* K=A.Skills.FindByPredicate([=](const auto& V){return V.Number==N;});if(!K){AddError(FString::Printf(TEXT("Skill missing %d"),N));return false;}K->LearnedLevel=K->MaximumLevel;}S->Load(A);return S->bCharacterLoaded;};
 auto Skill=[&](int32 N)->FCelestSkillSummary*{return S->Skills.FindByPredicate([=](const auto& V){return V.Number==N;});};
 auto Near=[&](const TCHAR* Label,double A,double B){TestTrue(Label,FMath::IsNearlyEqual(A,B,1e-7));};
 if(!Load(TEXT("herbalist"),{167})){W->DestroyWorld(false);return false;}
 auto* PoisonSource=W->SpawnActor<ACelestCreature>();PoisonSource->InitializeCreature(100,10000,0,0);
 FCelestDebuffSpec Poison;Poison.Key=TEXT("test-poison");Poison.Kind=TEXT("dot");Poison.Status=TEXT("poison");Poison.DamageSchool=TEXT("poison");Poison.Value=10;Poison.Seconds=3;Poison.Interval=1;Poison.FirstTick=1;
 TestTrue(TEXT("Poison applies before protection"),S->ApplyDebuffEffect(152,PoisonSource,nullptr,Poison));const double PoisonUntil=S->Debuffs.Last().Until;
 TestTrue(TEXT("Detoxification activates"),S->ActivateMovementBuff(167,10,55));TestTrue(TEXT("Poison resistance succeeds below threshold"),S->ShouldResistStatus(TEXT("poison"),.749));TestFalse(TEXT("Poison threshold is exclusive"),S->ShouldResistStatus(TEXT("poison"),.75));TestFalse(TEXT("Detoxification does not block curses"),S->ShouldResistStatus(TEXT("curse"),0));
 // Buff execution uses the dedicated base catalog, not the visible skill copy.
 auto* Detox=S->BaseSkillCatalog.FindByPredicate([](const auto& K){return K.Number==167;});
 if(!TestNotNull(TEXT("Dedicated detoxification definition"),Detox)){W->DestroyWorld(false);return false;}
 Detox->MovementBuffRanks.Last().PoisonResistance=1;TestFalse(TEXT("New poison rejected by resistance"),S->ApplyDebuffEffect(152,PoisonSource,nullptr,Poison));Near(TEXT("Existing poison not cleansed or refreshed"),S->Debuffs.Last().Until,PoisonUntil);Detox->MovementBuffRanks.Last().PoisonResistance=.75;
 W->TimeSeconds=66;S->RefreshMovementBuffs();TestFalse(TEXT("Expired poison resistance is gone"),S->ShouldResistStatus(TEXT("poison"),0));
 if(!Load(TEXT("luminet"),{260})){W->DestroyWorld(false);return false;}
 Near(TEXT("Poison reduction"),S->SchoolDamageReduction(TEXT("poison")),.1);Near(TEXT("Darkness reduction"),S->SchoolDamageReduction(TEXT("darkness")),.05);Near(TEXT("Fire unaffected"),S->SchoolDamageReduction(TEXT("fire")),0);TestTrue(TEXT("Curse resistance uses exact threshold"),S->ShouldResistStatus(TEXT("curse"),.049));TestFalse(TEXT("Purification does not prevent poison"),S->ShouldResistStatus(TEXT("poison"),0));
 CelestCombat::FHitRules Periodic;Periodic.bPeriodic=true;S->Health.Current=S->Health.Maximum;const double Plain=S->ReceiveCombatHit({0,10},100,{},Periodic);S->Health.Current=S->Health.Maximum;Near(TEXT("Actual poison damage reduced"),S->ReceiveCombatHit({0,10},100,{},Periodic,0,{},nullptr,nullptr,TEXT("poison")),Plain*.9);S->Health.Current=S->Health.Maximum;Near(TEXT("Actual darkness damage reduced"),S->ReceiveCombatHit({0,10},100,{},Periodic,0,{},nullptr,nullptr,TEXT("darkness")),Plain*.95);
 if(!Load(TEXT("adventurer"),{247})){W->DestroyWorld(false);return false;}
 S->Health.Current=FMath::Max(1.,S->Health.Maximum-100.);double Before=S->Health.Current;
 S->TriggerReceivedCriticalPassives(.25);TestFalse(TEXT("Critical proc threshold exclusive"),S->IsToggleActive(247));S->TriggerReceivedCriticalPassives(.249);Near(TEXT("Reactive healing exact"),S->Health.Current,Before+62);TestTrue(TEXT("Reactive defenses active"),S->IsToggleActive(247));Near(TEXT("Internal cooldown exact"),S->SkillCooldownRemaining(247,W->TimeSeconds),44);Before=S->Health.Current;S->TriggerReceivedCriticalPassives(0);Near(TEXT("No second healing during cooldown"),S->Health.Current,Before);
 S->DeactivateToggle(247);S->SkillCooldowns.Empty();Skill(247)->ReactiveCritRanks.Last().Chance=1;S->Health.Current=FMath::Max(1.,S->Health.Maximum-200.);Before=S->Health.Current;CelestCombat::FHitRules Critical;Critical.bGuaranteedHit=true;Critical.bGuaranteedCritical=true;Critical.BlockableFraction=0;const double Applied=S->ReceiveCombatHit({10,0},100,{},Critical);TestTrue(TEXT("Actual incoming critical hit triggers reactive passive"),S->IsToggleActive(247));Near(TEXT("Damage return excludes subsequent reactive healing"),S->Health.Current,Before-Applied+62);
 if(!Load(TEXT("villian"),{189,238})){W->DestroyWorld(false);return false;}
 auto B=Skill(189)->MovementBuffRanks.Last();S->ActivateMovementBuff(189,Skill(189)->MaximumLevel,B.DurationSeconds);S->Mana.Current=100;S->TriggerBasicAttackResourceGains();Near(TEXT("Missing assassin buff gives no mana"),S->Mana.Current,100);B=Skill(238)->MovementBuffRanks.Last();S->ActivateMovementBuff(238,Skill(238)->MaximumLevel,B.DurationSeconds);S->TriggerBasicAttackResourceGains();Near(TEXT("Two active buffs restore twelve mana"),S->Mana.Current,112);
 C->SetActorLocation(FVector(1000,1000,150));C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);C->AutoAttack={};auto* MeleeTarget=W->SpawnActor<ACelestCreature>(FVector(1000,1100,150),FRotator::ZeroRotator);MeleeTarget->InitializeCreature(100,10000,0,0);Before=S->Mana.Current;TestTrue(TEXT("Real dual-wield autoattack starts"),C->TryMeleeAutoAttack(MeleeTarget,true));C->ReleaseMeleeAutoAttack();Near(TEXT("First hand gives mana once per action"),S->Mana.Current,Before+12);C->ReleaseMeleeAutoAttack();Near(TEXT("Second hand does not give mana twice"),S->Mana.Current,Before+12);C->CancelMeleeAutoAttack();
 if(!Load(TEXT("healer"),{240,54,29,30,68,239})){W->DestroyWorld(false);return false;}
 C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);FCelestToolbarSkill Binding;Binding.Bar=1;Binding.Index=0;Binding.Number=240;S->Progress.ToolbarSkills={Binding};S->Mana.Current=S->Mana.Maximum;Before=S->Mana.Current;
 {
     // This fixture has no initialized play world, so explicitly allow the local multicast.
     TGuardValue<bool> ScriptExecution(GAllowActorScriptExecutionInEditor,true);
     C->ServerCastToolbarSkill_Implementation(1,0,nullptr);
     if(C->CastingSkill)C->CompleteSkillCast();
 }
 TestTrue(TEXT("Real cast enables indefinite toggle"),S->IsToggleActive(240));Near(TEXT("Activation charges mana once"),S->Mana.Current,Before-76);
 Near(TEXT("Activation starts a sixty-second cooldown"),S->SkillCooldownRemaining(240,W->TimeSeconds),60);
 TActorIterator<ACelestHealerIceVisual> FrostActivation(W);
 if(TestTrue(TEXT("Permafrost activation spawns a local visual"),bool(FrostActivation)))
     Near(TEXT("Permafrost activation visual expires independently of the buff"),FrostActivation->GetLifeSpan(),.76);
 auto Snap=S->Snapshot();const auto* Saved=Snap.ActiveBuffs.FindByPredicate([](const auto& B){return B.Number==240;});TestTrue(TEXT("Toggle persists without finite duration"),Saved&&Saved->RemainingSeconds==0);
Near(TEXT("Ice cooldown minimum one second"),S->EffectiveSkillCooldown(3,29),1);Near(TEXT("Non-ice cooldown untouched"),S->EffectiveSkillCooldown(3,240),3);Near(TEXT("Freeze chance additional one percent"),S->PermafrostFreezeChance(),.01);
 auto CheckFreeze=[&](int32 Number,double Chance,double Seconds,double DotSeconds)
 {
     auto Event=CelestCombat::HitEvent({0,100},100);Event.SkillNumber=Number;
     Event.Debuffs=Skill(Number)->ProjectileRanks.Last().Debuffs;
     S->PrepareTargetPassiveHit(S->BeginTargetPassiveAction(Number),PoisonSource,Event);
     const auto* Freeze=Event.Debuffs.FindByPredicate([](const auto& D){return D.Kind==TEXT("freeze");});
     const auto* Dot=Event.Debuffs.FindByPredicate([](const auto& D){return D.Key==TEXT("frostburn-periodic-damage");});
     TestEqual(TEXT("Exactly one freeze entry when expected"),Event.Debuffs.FilterByPredicate([](const auto& D){return D.Kind==TEXT("freeze");}).Num(),Chance>0?1:0);
     Near(TEXT("Combined chance"),Freeze?Freeze->Chance:0.,Chance);
     Near(TEXT("Freeze duration"),Freeze?Freeze->Seconds:0.,Seconds);
     Near(TEXT("Frostburn damage window"),Dot?Dot->Seconds:0.,DotSeconds);
     if(Freeze&&Dot)TestEqual(TEXT("Frostburn shares the freeze roll"),Dot->Group,Freeze->Key);
 };
 CheckFreeze(29,.11,2.5,2.);
 CheckFreeze(68,.11,2.5,2.);
 CheckFreeze(30,.12,2.5,2.);
 CheckFreeze(239,.16,2.5,2.);
 auto* ShowerTarget=W->SpawnActor<ACelestCreature>();
 ShowerTarget->InitializeCreature(100,100000,0,0);
 const uint64 ShowerAction=S->BeginTargetPassiveAction(239);
 const double ShowerStart=W->TimeSeconds;
 for(double WaveOffset:{1.5,3.0})
 {
     W->TimeSeconds=ShowerStart+WaveOffset;
     auto Event=CelestCombat::HitEvent({0,100},100);
     Event.SkillNumber=239;
     Event.Debuffs=Skill(239)->ProjectileRanks.Last().Debuffs;
     S->PrepareTargetPassiveHit(ShowerAction,ShowerTarget,Event);
     auto* Freeze=Event.Debuffs.FindByPredicate([](const auto& D){return D.Kind==TEXT("freeze");});
     if(!TestNotNull(TEXT("Each Frost Shower wave can freeze the same target"),Freeze))break;
     Near(TEXT("Each wave retains the combined chance"),Freeze->Chance,.16);
     Freeze->Chance=1.;
     CelestDebuffs::ApplyHitEffects(ShowerTarget,S,PC,239,Event.Debuffs);
     S->OnTargetPassiveHit(ShowerAction,ShowerTarget,PC,239);
     const auto Frozen=ShowerTarget->Debuffs.FilterByPredicate([](const auto& D){return D.Kind==TEXT("freeze");});
     TestEqual(TEXT("An additional success refreshes one frozen status"),Frozen.Num(),1);
     Near(TEXT("Freeze timer restarts from the current wave"),Frozen.IsEmpty()?0.:Frozen[0].Until,W->TimeSeconds+2.5);
 }
 W->TimeSeconds=ShowerStart;
 const int32 FrostRank=Skill(54)->LearnedLevel;
 Skill(54)->LearnedLevel=0;
 CheckFreeze(29,0.,0.,0.);
 CheckFreeze(30,.02,2.5,0.);
 CheckFreeze(239,.06,2.5,0.);
 const double ManaBeforeToggleOff = S->Mana.Current;
 {
     TGuardValue<bool> ScriptExecution(GAllowActorScriptExecutionInEditor,true);
     PC->RequestActivateSkill(1,0);
 }
 TestFalse(TEXT("Permafrost can be turned off during its cooldown"),S->IsToggleActive(240));
 C->ServerCastToolbarSkill_Implementation(1,0,nullptr);
 TestEqual(TEXT("The cooldown blocks a second activation"),C->CastingSkill,0);
 Near(TEXT("Stopping and blocked reactivation spend no mana"),S->Mana.Current,ManaBeforeToggleOff);
 Near(TEXT("Stopping leaves the activation cooldown running"),S->SkillCooldownRemaining(240,W->TimeSeconds),60);
 CheckFreeze(239,.05,1.,0.);
 S->ActivateMovementBuff(240,3,0);
 Skill(54)->LearnedLevel=FrostRank;
 FCelestSkillCooldown CD;CD.Number=29;CD.Duration=100;CD.Until=W->TimeSeconds+100;S->SkillCooldowns.Add(CD);Near(TEXT("Running cooldown remains unchanged"),S->SkillCooldownRemaining(29,W->TimeSeconds),100);
 S->Mana.Current=S->Mana.Maximum;Before=S->Mana.Current;S->RegenerateVitals();Near(TEXT("Drain still runs at full mana"),S->Mana.Current,Before-29);S->Mana.Current=28;S->ProcessToggleManaDrains();TestFalse(TEXT("Insufficient mana disables toggle"),S->IsToggleActive(240));Near(TEXT("No partial drain"),S->Mana.Current,28);Near(TEXT("Stopping does not modify running cooldown"),S->SkillCooldownRemaining(29,W->TimeSeconds),100);
 auto Reload=Admissions.FindChecked(TEXT("healer"));for(auto& K:Reload.Skills)if(K.Number==240)K.LearnedLevel=3;Reload.State=Snap;Before=Snap.CurrentMana;S->Load(Reload);TestTrue(TEXT("Toggle survives admission reload"),S->IsToggleActive(240));Near(TEXT("Reload does not charge activation again"),S->Mana.Current,Before);S->DeactivateToggle(240);
 S->ActivateMovementBuff(240,3,0);S->Mana.Current=0;C->ServerCastToolbarSkill_Implementation(1,0,nullptr);TestFalse(TEXT("Toggle can stop at zero mana"),S->IsToggleActive(240));
 if(!Load(TEXT("healer"),{240,54,29,30,68})){W->DestroyWorld(false);return false;}
 CheckFreeze(29,.10,1.,1.);
 for(int32 Level:{1,2})
 {
     Skill(240)->LearnedLevel=Level;
     TestTrue(TEXT("Permafrost activates at the learned rank"),S->ActivateMovementBuff(240,Level,0));
     CheckFreeze(30,.12,1.+.5*Level,FMath::Min(2.,1.+.5*Level));
     S->DeactivateToggle(240);
 }
 if(!Load(TEXT("shaman"),{257,50,202})){W->DestroyWorld(false);return false;}
 Skill(257)->SuccessfulAttackRanks.Last().Chance=1;S->Mana.Current=S->Mana.Maximum*.4;
 auto* Target=W->SpawnActor<ACelestCreature>();Target->InitializeCreature(100,100000,0,0);
 auto Hit=[&](uint64 Id,int32 Number){auto E=CelestCombat::HitEvent({100,0},100);E.SkillNumber=Number;E.PassiveSource=S;E.PassiveActionId=Id;E.bHasAttackerRatings=true;E.AttackerRatings.BaseHitChance=1;E.BlockableFraction=0;E.HitEffects.ArmorIgnoreFraction=1;return Target->TakeDamage(100,E,PC,C);};
 uint64 Id=S->BeginTargetPassiveAction(50);Before=S->Mana.Current;Near(TEXT("Triggering skill gets no retroactive bonus"),Hit(Id,50),100);TestTrue(TEXT("Successful skill triggers passion"),S->IsToggleActive(257));Near(TEXT("Skill hit restores no basic mana"),S->Mana.Current,Before);
 Id=S->BeginTargetPassiveAction(0);Before=S->Mana.Current;Near(TEXT("Basic attack receives fixed magical bonus"),Hit(Id,0),120);Near(TEXT("Successful basic restores five mana"),S->Mana.Current,Before+5);Near(TEXT("Second hit of same action gets no second bonus"),Hit(Id,0),100);Near(TEXT("Second hit gets no second mana"),S->Mana.Current,Before+5);
 S->DeactivateToggle(257);S->SkillCooldowns.Empty();Id=S->BeginTargetPassiveAction(202);S->OnTargetPassiveHit(Id,Target,PC,202);TestFalse(TEXT("Status-only application cannot trigger passion"),S->IsToggleActive(257));
 W->DestroyWorld(false);return true;
}
#endif
