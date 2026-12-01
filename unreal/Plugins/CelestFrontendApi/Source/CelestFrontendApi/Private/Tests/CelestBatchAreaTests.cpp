#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestBatchArea.h"
#include "CelestLightSword.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestDevMap.h"
#include "CelestDruidPresentation.h"
#include "Engine/DamageEvents.h"
#include "CelestHealerIceVisual.h"
#include "CelestHealingVisual.h"
#include "Components/BoxComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonSerializer.h"
#include "TimerManager.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestBatchAreaTest,"Celest.Skills.BatchArea",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestBatchAreaTest::RunTest(const FString&)
{
 FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;
 if(!FParse::Value(FCommandLine::Get(),TEXT("CelestLearningFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases))return false;
 TMap<int32, FCelestSkillSummary> PeacefulSkills;
 FCelestAdmission A;TMap<int32,FCelestSkillSummary> Skills;
 FCelestSkillSummary Barrier, AuraBuff;
 for(const auto& V:Cases){FString J;FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&J));FCelestAdmission Candidate;if(!TestTrue(TEXT("Full admission accepts server-only area plans"),CelestPlayProtocol::ParseAdmission(J,Candidate)))return false;if(Candidate.Character.ClassKey==TEXT("druid"))A=Candidate;for(const auto& Skill : Candidate.Skills)
     if (Skill.Number==14 || Skill.Number==41 || Skill.Number==75 || Skill.Number==136 ||
         Skill.Number==137 || Skill.Number==150 || Skill.Number==250) PeacefulSkills.Add(Skill.Number,Skill);
 for(auto Skill:Candidate.Skills)
 {
     if(Skill.Number==228) Barrier=Skill;
     if(Skill.Number==165 && Candidate.Character.ClassKey==TEXT("luminet")) AuraBuff=Skill;
     if(!Skill.ProjectileRanks.IsEmpty()&&!Skill.ProjectileRanks[0].AreaExecutionJson.IsEmpty()){Skill.LearnedLevel=Skill.ProjectileRanks.Num();Skill.bLearnedLevelKnown=true;for(auto& R:Skill.ProjectileRanks)R.HitEffects.bGuaranteedHit=true;Skills.Add(Skill.Number,Skill);}
 }}
 TestEqual(TEXT("All twenty-eight defined plans cross real admission protocol"),Skills.Num(),28);
 auto Parse=[&](int32 N){TSharedPtr<FJsonObject> P;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Skills[N].ProjectileRanks.Last().AreaExecutionJson),P);return P;};
 const auto Rect=Parse(8);TestTrue(TEXT("Rectangle includes forward path"),CelestBatchArea::Contains(Rect,FVector::ZeroVector,FVector::ForwardVector,{499,149,0}));TestFalse(TEXT("Rectangle excludes behind"),CelestBatchArea::Contains(Rect,FVector::ZeroVector,FVector::ForwardVector,{-1,0,0}));TestFalse(TEXT("Rectangle excludes wide side"),CelestBatchArea::Contains(Rect,FVector::ZeroVector,FVector::ForwardVector,{250,151,0}));
 const auto Cone=Parse(227);TestTrue(TEXT("Cone includes front"),CelestBatchArea::Contains(Cone,FVector::ZeroVector,FVector::ForwardVector,{200,0,0}));TestFalse(TEXT("Cone excludes rear"),CelestBatchArea::Contains(Cone,FVector::ZeroVector,FVector::ForwardVector,{-100,0,0}));TestTrue(TEXT("Cone includes its widened side"),CelestBatchArea::Contains(Cone,FVector::ZeroVector,FVector::ForwardVector,{150,200,0}));
 TestFalse(TEXT("Cone excludes beyond sixty degrees"),CelestBatchArea::Contains(Cone,FVector::ZeroVector,FVector::ForwardVector,{100,200,0}));
 TestTrue(TEXT("Cone includes extended range"),CelestBatchArea::Contains(Cone,FVector::ZeroVector,FVector::ForwardVector,{349,0,0}));
 TestFalse(TEXT("Cone excludes beyond 3.5 meters"),CelestBatchArea::Contains(Cone,FVector::ZeroVector,FVector::ForwardVector,{351,0,0}));
 TestEqual(TEXT("High rank exports the magic channel"),Cone->GetNumberField(TEXT("magicalBaseDamage")),373.);
 const auto& LowRank=Skills[227].ProjectileRanks[3];
 TSharedPtr<FJsonObject> LowCone;
 FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(LowRank.AreaExecutionJson),LowCone);
 TestEqual(TEXT("Rank four has no magic channel"),LowCone->GetNumberField(TEXT("magicalBaseDamage")),0.);
 auto Invalid=Parse(31);Invalid->SetNumberField(TEXT("radius"),-1);TestFalse(TEXT("Negative radius rejected"),CelestBatchArea::Validate(Invalid,31));TestFalse(TEXT("Plan cannot substitute another skill"),CelestBatchArea::Validate(Rect,31));
 auto* MapPackage=CreatePackage(TEXT("/Temp/CelestBatchAreaTest/Lvl_ThirdPerson"));
 auto* W=UWorld::CreateWorld(EWorldType::Game,false,NAME_None,MapPackage);GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(W);W->InitializeActorsForPlay(FURL());W->TimeSeconds=10;
 auto* C=W->SpawnActor<ACelestCharacter>(FVector(3000,0,100),FRotator::ZeroRotator);auto* State=W->SpawnActor<ACelestPlayerState>();auto* PC=W->SpawnActor<ACelestPlayerController>();PC->SetPlayerState(State);PC->Possess(C);C->SetPlayerState(State);State->Load(A);C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 for(const auto& Pair:Skills){State->Skills.RemoveAll([&](const auto& X){return X.Number==Pair.Key;});State->Skills.Add(Pair.Value);}State->Mana.Current=State->Mana.Maximum;

 const FString TestClass=State->Character.ClassKey;
 State->Character.ClassKey=TEXT("knight");
 FCelestToolbarSkill FieldBinding;FieldBinding.Bar=1;FieldBinding.Index=0;FieldBinding.Number=40;
 State->Progress.ToolbarSkills={FieldBinding};
 const double FieldManaBefore=State->Mana.Current;
 C->SetActorLocation({800,0,100});
 TestTrue(TEXT("The central area on the development map is town"),CelestDevMap::IsTown(*W,C->GetActorLocation()));
 TestEqual(TEXT("Peaceful movement, healing, buffs and pet examples loaded"),PeacefulSkills.Num(),7);
 for (const auto& Entry : PeacefulSkills)
     TestTrue(FString::Printf(TEXT("Peaceful skill %d allowed in town"),Entry.Key), State->CanUseSkill(Entry.Value));
 auto* AcrossGate=W->SpawnActor<ACelestCreature>(FVector(2000,0,100),FRotator::ZeroRotator);
 AcrossGate->InitializeCreature(1,1000,0,0);
 C->ServerToggleAutoAttack_Implementation(AcrossGate);
 TestFalse(TEXT("Town cannot enable direct autoattack"),C->AutoAttack.bEnabled);
 TestFalse(TEXT("Hostile area skill blocked regardless of skill number"),State->CanUseSkill(Skills[8]));
 TestEqual(TEXT("A delayed player hit cannot originate inside town"),AcrossGate->TakeDamage(100,FDamageEvent(),PC,C),0.f);
 AcrossGate->Destroy();
 for (int32 Attempt=0; Attempt<3; ++Attempt)
     C->ServerCastToolbarSkill_Implementation(1,0,nullptr);
 TestEqual(TEXT("Spamming Redeeming Field in town cannot begin a cast"),C->CastingSkill,0);
 TestEqual(TEXT("Town rejection spends no mana"),State->Mana.Current,FieldManaBefore);
 TestEqual(TEXT("Town rejection starts no cooldown"),State->SkillCooldownRemaining(40,W->TimeSeconds),0.);
 C->SetActorLocation({-1100,2700,100});
 C->ServerCastToolbarSkill_Implementation(1,0,nullptr);
 TestEqual(TEXT("Training yard allows Redeeming Field without a target"),C->CastingSkill,40);
 C->SetActorLocation({800,0,100});
 C->CompleteBatchArea();
 TestEqual(TEXT("Returning to town during windup cancels the cast"),C->CastingSkill,0);
 TestEqual(TEXT("Crossing to town before release spends no mana"),State->Mana.Current,FieldManaBefore);
 TestEqual(TEXT("Crossing to town before release starts no cooldown"),State->SkillCooldownRemaining(40,W->TimeSeconds),0.);
 C->SetActorLocation({-1100,2700,100});
 C->ServerCastToolbarSkill_Implementation(1,0,nullptr);
 C->CompleteBatchArea();
 TestTrue(TEXT("Redeeming Field completes outside town with no enemy present"),State->Mana.Current<FieldManaBefore &&
     State->SkillCooldownRemaining(40,W->TimeSeconds)>0.);
 for(TActorIterator<ACelestBatchArea> Area(W);Area;++Area) Area->Destroy();
 State->ActiveBuffs.Reset();State->Mana.Current=FieldManaBefore;State->Character.ClassKey=TestClass;
 auto Spawn=[&](FVector P){auto* T=W->SpawnActor<ACelestCreature>(P,FRotator::ZeroRotator);T->InitializeCreature(1,1e7,0,0);return T;};
 C->SetActorLocation({3000,2500,100});
 auto* BurstTarget=Spawn({3130,2500,100});
 auto* OutsideBurst=Spawn({3280,2500,100});
 FCelestToolbarSkill BurstBinding;BurstBinding.Bar=1;BurstBinding.Index=0;BurstBinding.Number=219;
 State->Progress.ToolbarSkills={BurstBinding};
 State->Mana.Current=State->Mana.Maximum;
 const double BeforeMana=State->Mana.Current;
 C->ServerCastToolbarSkill_Implementation(1,0,nullptr);
 TestEqual(TEXT("Mana Explosion begins without a selected target"),C->CastingSkill,219);
 TestEqual(TEXT("The wind-up leaves mana available until release"),State->Mana.Current,BeforeMana);
 C->CompleteBatchArea();
 TestEqual(TEXT("Mana Explosion spends all actual mana once"),State->Mana.Current,0.);
 TestTrue(TEXT("Mana Explosion hits creatures inside the burst"),BurstTarget->Health<1e7);
 TestEqual(TEXT("Mana Explosion leaves creatures outside the radius untouched"),OutsideBurst->Health,1e7);
 TestTrue(TEXT("Mana Explosion records its cooldown"),State->SkillCooldownRemaining(219,W->TimeSeconds)>0.);
 BurstTarget->Destroy();OutsideBurst->Destroy();State->Mana.Current=FieldManaBefore;
 auto* SkyTarget=Spawn({3180,2500,100});
 auto* SkyBystander=Spawn({3150,2610,100});
 auto* Sky=W->SpawnActor<ACelestBatchArea>();
 const auto SkyPlan=Parse(212);
 TestTrue(TEXT("Skybreaker initializes against its selected target"),
     Sky->Initialize(C,SkyTarget,212,Skills[212].ProjectileRanks.Last(),SkyPlan,0.));
 const double AfterSkyImpact=SkyTarget->Health;
 TestTrue(TEXT("Skybreaker first impact immediately hits its target"),AfterSkyImpact<1e7);
 W->TimeSeconds+=2.49;
 Sky->Tick(.02f);
 TestEqual(TEXT("Skybreaker waits until the second impact"),SkyTarget->Health,AfterSkyImpact);
 W->TimeSeconds+=.02;
 Sky->Tick(.02f);
 TestTrue(TEXT("Skybreaker deals its second hit"),SkyTarget->Health<AfterSkyImpact);
 TestEqual(TEXT("Skybreaker's hits remain on the selected creature"),SkyBystander->Health,1e7);
 SkyTarget->Destroy();SkyBystander->Destroy();
 C->SetActorLocation({800,3000,100});
 auto* SwordTarget=Spawn({1000,3000,100});
 auto* SwordBystander=Spawn({1050,3100,100});
 auto* Sword=W->SpawnActor<ACelestBatchArea>();
 const double IntelligenceBefore=State->CombatStat(TEXT("intelligence"));
 const auto SwordPlan=Parse(101);
 TestTrue(TEXT("Light sword initializes against the selected target"),
     Sword->Initialize(C,SwordTarget,101,Skills[101].ProjectileRanks.Last(),SwordPlan,0));
 W->TimeSeconds+=.40;
 SwordTarget->SetActorLocation({1000,3500,100});
 Sword->Tick(.02f);
 TestEqual(TEXT("The sword waits before taking aim"),SwordTarget->Health,1e7);
 TestEqual(TEXT("The sword follows a target five metres sideways before launch"),Sword->LightSwordImpact.Y,3500.);
 W->TimeSeconds+=CelestLightSword::Contact-.38;
 Sword->Tick(.02f);
 TestTrue(TEXT("Light sword hits at contact"),SwordTarget->Health<1e7);
 TestEqual(TEXT("The field does not hit nearby enemies"),SwordBystander->Health,1e7);
 TestEqual(TEXT("Intelligence waits for the planted blade"),State->CombatStat(TEXT("intelligence")),IntelligenceBefore);
 TestEqual(TEXT("No field icon before planting"),State->LightSwordBuffUntil,0.);
 const double SwordHealth=SwordTarget->Health;
 W->TimeSeconds+=.20;
 Sword->Tick(.02f);
 TestEqual(TEXT("Caster inside receives the rank ten field bonus"),State->CombatStat(TEXT("intelligence")),IntelligenceBefore+17.5);
 const double FieldEnd=State->LightSwordBuffUntil;
 TestTrue(TEXT("Field icon carries remaining sword lifetime"),FieldEnd>W->GetTimeSeconds());
 C->SetActorLocation({2200,3000,100});
 Sword->Tick(.02f);
 TestEqual(TEXT("Leaving hides field icon"),State->LightSwordBuffUntil,0.);
 TestEqual(TEXT("Leaving the radius removes the bonus"),State->CombatStat(TEXT("intelligence")),IntelligenceBefore);
 C->SetActorLocation({800,3000,100});
 Sword->Tick(.02f);
 TestEqual(TEXT("Returning restores original expiry"),State->LightSwordBuffUntil,FieldEnd);
 TestEqual(TEXT("Re-entering reapplies the bonus"),State->CombatStat(TEXT("intelligence")),IntelligenceBefore+17.5);
 TestEqual(TEXT("The sword only deals one hit"),SwordTarget->Health,SwordHealth);
 W->TimeSeconds+=31.;
 Sword->Tick(.02f);
 TestEqual(TEXT("Expiry hides field icon"),State->LightSwordBuffUntil,0.);
 TestEqual(TEXT("Field expiry removes the bonus"),State->CombatStat(TEXT("intelligence")),IntelligenceBefore);
 SwordTarget->Destroy();
 SwordBystander->Destroy();
 C->SetActorLocation({800,4800,100});
 auto* Condemned=Spawn({1000,4800,100});
 auto* Nearby=Spawn({1000,4930,100});
 auto* OutsideVerdict=Spawn({1200,4800,100});
 auto* Verdict=W->SpawnActor<ACelestBatchArea>();
 TestTrue(TEXT("Judgement activates its area"),
     Verdict->Initialize(C,Condemned,117,Skills[117].ProjectileRanks.Last(),Parse(117),0.));
 TestTrue(TEXT("Cross cuts hit both creatures inside the seal"),Condemned->Health<1e7 && Nearby->Health<1e7);
 TestEqual(TEXT("Cross cuts leave the outside creature alone"),OutsideVerdict->Health,1e7);
 const double AfterCuts=Nearby->Health;
 Nearby->SetActorLocation({1000,5030,100});
 W->TimeSeconds+=1.5;
 Verdict->Tick(.05f);
 TestTrue(TEXT("The seal returns a trapped creature to the inner rim"),Nearby->GetActorLocation().Y<4975.);
 TestEqual(TEXT("The second hit still waits for two seconds"),Nearby->Health,AfterCuts);
 W->TimeSeconds+=.51;
 Verdict->Tick(.05f);
 TestTrue(TEXT("The pulse hits the trapped creature"),Nearby->Health<AfterCuts);
 Condemned->Destroy();Nearby->Destroy();OutsideVerdict->Destroy();

 auto* LightTarget=Spawn({1000,4800,100});
 auto* Punishing=W->SpawnActor<ACelestBatchArea>();
 TestTrue(TEXT("Punishing Light marks one point"),
     Punishing->Initialize(C,LightTarget,213,Skills[213].ProjectileRanks.Last(),Parse(213),0.));
 W->TimeSeconds+=1.15;Punishing->Tick(.05f);
 TestEqual(TEXT("The beam deals no damage until it falls"),LightTarget->Health,1e7);
 W->TimeSeconds+=.02;Punishing->Tick(.05f);
 TestTrue(TEXT("The beam hits once on arrival"),LightTarget->Health<1e7);
 LightTarget->Destroy();

 auto* SpearTarget=Spawn({1000,4800,100});
 auto* Spears=W->SpawnActor<ACelestBatchArea>();
 TestTrue(TEXT("Holy Destruction can prepare all three spears"),
     Spears->Initialize(C,SpearTarget,216,Skills[216].ProjectileRanks.Last(),Parse(216),0.));
 double PreviousHealth=SpearTarget->Health;
 for (const double Step : {.16, .175, .175})
 {
     W->TimeSeconds+=Step;Spears->Tick(.05f);
     TestTrue(TEXT("The next spear hits on its own phase"),SpearTarget->Health<PreviousHealth);
     PreviousHealth=SpearTarget->Health;
 }
 SpearTarget->Destroy();
 C->SetActorLocation({1000,5700,100});
 auto* AuroraAim=Spawn({1000,6100,100});
 auto* AuroraEdge=Spawn({1170,6100,100});
 auto* AuroraOutside=Spawn({1210,6100,100});
 auto* Aurora=W->SpawnActor<ACelestBatchArea>();
 TestTrue(TEXT("Aurora locks its rectangle in the target's direction from the caster"),
     Aurora->Initialize(C,AuroraAim,211,Skills[211].ProjectileRanks.Last(),Parse(211),0.));
 W->TimeSeconds+=1.49;Aurora->Tick(.05f);
 TestEqual(TEXT("Aurora prelude does not attack"),AuroraAim->Health,1e7);
 for (const double Step : {.02, .75, .75})
 {
     const double PreviousCenter=AuroraAim->Health, PreviousEdge=AuroraEdge->Health;
     W->TimeSeconds+=Step;Aurora->Tick(.05f);
     TestTrue(TEXT("Each Aurora wave hits both center and edge"),AuroraAim->Health<PreviousCenter && AuroraEdge->Health<PreviousEdge);
     TestEqual(TEXT("Aurora excludes creatures outside the rectangle"),AuroraOutside->Health,1e7);
 }
 AuroraAim->Destroy();AuroraEdge->Destroy();AuroraOutside->Destroy();
 const auto WardCount = [&]()
 {
     int32 Count = 0;
     for (TActorIterator<ACelestDruidPresentation> Visual(W); Visual; ++Visual)
         if (Visual->GetOwner() == C && !Visual->IsActorBeingDestroyed()) ++Count;
     return Count;
 };
 if (TestEqual(TEXT("Barrier rank crosses the normal admission path"),Barrier.MovementBuffRanks.Num(),1))
 {
     Barrier.LearnedLevel=1;Barrier.bLearnedLevelKnown=true;
     State->Skills.Add(Barrier);
     CelestCombat::FHitRules IncomingRules;IncomingRules.bPeriodic=true;
     const auto Incoming=[&](const CelestCombat::FDamageParts& Parts)
     {
         State->Health.Current=State->Health.Maximum;
         return State->ReceiveCombatHit(Parts,State->Progress.Level,{},IncomingRules);
     };
     const double MagicBefore=Incoming({0.,25.}), PhysicalBefore=Incoming({25.,0.});
     TestTrue(TEXT("Barrier activation succeeds without a creature target"),State->ActivateMovementBuff(228,1,9));
     TestEqual(TEXT("Confirmed barrier spawns one character-owned visual"),WardCount(),1);
     State->SyncLightmageWardVisuals();
     TestEqual(TEXT("Refreshing a barrier does not duplicate its visual"),WardCount(),1);
     TestTrue(TEXT("Barrier reduces magical damage by exactly twenty percent"),
         MagicBefore>0. && FMath::IsNearlyEqual(Incoming({0.,25.}),MagicBefore*.8,.001));
     TestEqual(TEXT("Barrier leaves physical damage alone"),Incoming({25.,0.}),PhysicalBefore);
     W->TimeSeconds+=9.01;
     TestEqual(TEXT("An expired barrier no longer protects"),Incoming({0.,25.}),MagicBefore);
     State->RefreshMovementBuffs();
     TestEqual(TEXT("Barrier expiry removes its visual"),WardCount(),0);
 }
 if (TestTrue(TEXT("Aura ranks cross the normal admission path"),!AuraBuff.MovementBuffRanks.IsEmpty()))
 {
     AuraBuff.LearnedLevel=1;AuraBuff.bLearnedLevelKnown=true;
     State->Skills.Add(AuraBuff);
     State->Character.ClassKey=TEXT("luminet");
     State->Mana.Current=State->Mana.Maximum;
     C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
     C->StartMovementBuffCast(AuraBuff);
     TestEqual(TEXT("Aura begins with one gathering visual"),WardCount(),1);
     C->CancelSkillCast();
     TestEqual(TEXT("An interrupted cast removes its gathering visual"),WardCount(),0);
     C->StartMovementBuffCast(AuraBuff);
     C->CompleteMovementBuffCast();
     TestEqual(TEXT("A confirmed cast replaces gathering with a single active aura"),WardCount(),1);
     W->TimeSeconds+=AuraBuff.MovementBuffRanks[0].DurationSeconds+.01;
     State->RefreshMovementBuffs();
     TestEqual(TEXT("Aura expiry removes its visual"),WardCount(),0);
     State->Character.ClassKey=TestClass;
     State->Mana.Current=State->Mana.Maximum;
 }
 C->SetActorLocation({3000,0,100});
 auto* First=Spawn({3200,0,100});auto* Second=Spawn({3300,0,100});auto* Behind=Spawn({2900,0,100});auto Rank=Skills[8].ProjectileRanks.Last();Rank.CastSeconds=0;const double ManaBefore=State->Mana.Current;FCelestToolbarSkill Binding;Binding.Bar=1;Binding.Index=0;Binding.Number=8;State->Progress.ToolbarSkills={Binding};State->Skills.FindByPredicate([](const auto& X){return X.Number==8;})->ProjectileRanks.Last().CastSeconds=0;
 C->ServerCastToolbarSkill_Implementation(1,0,nullptr);TestTrue(TEXT("Real toolbar cast hits all rectangle recipients"),First->Health<1e7&&Second->Health<1e7);TestEqual(TEXT("Behind enemy is outside rectangle"),Behind->Health,1e7);TestTrue(TEXT("Activation pays mana once"),FMath::IsNearlyEqual(State->Mana.Current,ManaBefore-Rank.Mana,.01));TestTrue(TEXT("One shared cooldown starts"),State->SkillCooldownRemaining(8,W->TimeSeconds)>0);const double After=First->Health;C->CompleteBatchArea();TestEqual(TEXT("Repeated completion does not hit again"),First->Health,After);
 const FString OriginalClass = State->Character.ClassKey;
 State->Character.ClassKey = TEXT("butcher");
 State->Mana.Current = State->Mana.Maximum;
 auto ShockwaveRank = Skills[227].ProjectileRanks.Last();
 ShockwaveRank.CastSeconds = .2; // An older admission must still match the approved release frame.
 const double BeforeShockwave = State->Mana.Current;
 C->StartBatchArea(Skills[227], ShockwaveRank, nullptr);
 TestEqual(TEXT("Butcher shockwave uses the authored release time"),
           W->GetTimerManager().GetTimerRate(C->CastAction.Timer), 1.5f);
 TestEqual(TEXT("Windup does not spend mana"), State->Mana.Current, BeforeShockwave);
 C->CancelSkillCast();
 TestEqual(TEXT("Cancelling the windup clears the cast"), C->CastingSkill, 0);
 TestEqual(TEXT("Cancelled shockwave does not spend mana"), State->Mana.Current, BeforeShockwave);
 C->SetActorLocation({5000,0,100});
 auto* MixedTarget=Spawn({5200,0,100});
 ShockwaveRank.HitEffects.bGuaranteedCritical=true;
 auto* MixedPulse=W->SpawnActor<ACelestBatchArea>();
 TestTrue(TEXT("Mixed shockwave initializes"),MixedPulse->Initialize(C,nullptr,227,ShockwaveRank,Cone,0));
 const double MixedHealth=MixedTarget->Health;
 MixedPulse->Destroy();
 MixedTarget->Destroy();
 auto* PhysicalTarget=Spawn({5200,0,100});
 auto PhysicalCone=Parse(227);PhysicalCone->SetNumberField(TEXT("magicalBaseDamage"),0);
 auto* PhysicalPulse=W->SpawnActor<ACelestBatchArea>();
 TestTrue(TEXT("Physical-only shockwave initializes"),PhysicalPulse->Initialize(C,nullptr,227,ShockwaveRank,PhysicalCone,0));
 TestTrue(TEXT("The same shockwave pulse deals its magical component"),MixedHealth<PhysicalTarget->Health);
 PhysicalPulse->Destroy();
 PhysicalTarget->Destroy();
 State->Character.ClassKey = OriginalClass;
 C->SetActorLocation({10000,0,100});auto* Center=Spawn({10100,0,100});auto* Other=Spawn({10200,0,100});auto* Leaving=Spawn({10000,100,100});auto* Entering=Spawn({11000,0,100});auto Electric=Parse(31);auto ElectricRank=Skills[31].ProjectileRanks.Last();auto* Field=W->SpawnActor<ACelestBatchArea>();Field->Initialize(C,Center,31,ElectricRank,Electric,0);TestTrue(TEXT("Field origin captures selected target"),Field->GetActorLocation().Equals(Center->GetActorLocation(),.01));const double OtherInitial=Other->Health,LeaveInitial=Leaving->Health;Leaving->SetActorLocation({11000,100,100});Entering->SetActorLocation({10100,100,100});Center->SetActorLocation({12000,0,100});W->TimeSeconds+=2;Field->Tick(.02f);TestTrue(TEXT("Stationary field does not follow initial target"),FMath::IsNearlyEqual(Field->GetActorLocation().X,10100.,.01));TestTrue(TEXT("New entrant receives next tick"),Entering->Health<1e7);TestEqual(TEXT("Leaver receives no further tick"),Leaving->Health,LeaveInitial);TestTrue(TEXT("Remaining target receives next tick"),Other->Health<OtherInitial);Field->Destroy();
 C->SetActorLocation({15300,0,100});
 auto* StormCenter=Spawn({15000,0,100});
 auto* StormRunner=Spawn({15760,160,100});
 auto* StormEscaper=Spawn({15750,-180,100});
 auto* StormLate=Spawn({16000,0,100});
 auto* Storm=W->SpawnActor<ACelestBatchArea>();
 TestTrue(TEXT("Storm initializes from the parsed Herbalist plan"),
          Storm->Initialize(C,StormCenter,112,Skills[112].ProjectileRanks.Last(),Parse(112),0));
 W->TimeSeconds+=.845; Storm->Tick(.02f);
 TestEqual(TEXT("Storm acquires before dealing damage"),StormRunner->Health,1e7);
 TestEqual(TEXT("Only enemies in the acquisition circle receive a bolt"),Storm->StormBolts.Num(),3);
 StormRunner->SetActorLocation({15900,160,100});
 StormLate->SetActorLocation({15700,0,100});
 for (int32 Step=1; Step<=3; ++Step)
 {
     StormEscaper->SetActorLocation({15750.+300.*Step,-180.,100.});
     W->TimeSeconds+=.04;
     Storm->Tick(.04f);
 }
 W->TimeSeconds+=.04; Storm->Tick(.04f);
 TestTrue(TEXT("A locked bolt can hit after its target leaves the initial circle"),StormRunner->Health<1e7);
 TestEqual(TEXT("Crossing the extended radius cancels damage"),StormEscaper->Health,1e7);
 TestEqual(TEXT("An enemy entering after acquisition is not substituted"),StormLate->Health,1e7);
 const double RunnerHealth=StormRunner->Health;
 W->TimeSeconds+=2.; Storm->Tick(.02f);
 TestEqual(TEXT("The next wave cannot lock the runner outside eight meters"),StormRunner->Health,RunnerHealth);
 TestTrue(TEXT("The next wave can acquire the late arrival"),StormLate->Health<1e7);
 Storm->Destroy(); StormCenter->Destroy(); StormRunner->Destroy(); StormEscaper->Destroy(); StormLate->Destroy();
 C->SetActorLocation({19600,0,100});
 auto* HealTarget=Spawn({20100,0,100});
 auto* SecondRainTarget=Spawn({20250,80,100});
 auto* Rain=W->SpawnActor<ACelestBatchArea>();
 Rain->Initialize(C,HealTarget,9,Skills[9].ProjectileRanks.Last(),Parse(9),0);
 State->Health.Current=State->Health.Maximum*.25;
 const double HP=State->Health.Current;
 TestEqual(TEXT("No initial rain hit"),HealTarget->Health,1e7);
 W->TimeSeconds+=2.;Rain->Tick(.02f);
 const double FirstRainHealth=HealTarget->Health,SecondRainHealth=SecondRainTarget->Health;
 TestTrue(TEXT("Rain hits multiple enemies even from outside the field"),FirstRainHealth<1e7 && SecondRainHealth<1e7);
 TestEqual(TEXT("Caster outside the rain receives no healing"),State->Health.Current,HP);
 C->SetActorLocation({20000,0,100});
 W->TimeSeconds+=2.;Rain->Tick(.02f);
 const double Damage=FirstRainHealth-HealTarget->Health+SecondRainHealth-SecondRainTarget->Health;
 TestTrue(TEXT("Rain heals fifteen percent of combined actual tick damage"),
     FMath::IsNearlyEqual(State->Health.Current,FMath::Min(State->Health.Maximum,HP+Damage*.15),.01));
 {TGuardValue<uint64> Frame(GFrameCounter,GFrameCounter+1);W->GetTimerManager().Tick(0.f);}
 {TGuardValue<uint64> Frame(GFrameCounter,GFrameCounter+2);W->GetTimerManager().Tick(.13f);}
 bool bReplicatedRainHeal=false;
 for (TActorIterator<ACelestHealingVisual> Visual(W); Visual; ++Visual)
     bReplicatedRainHeal |= Visual->GetIsReplicated() && Visual->GetOwner()==PC && Visual->GetLifeSpan()>0.;
 TestTrue(TEXT("Rain starts the heal effect for the caster's owning client"),bReplicatedRainHeal);
 Rain->Destroy();SecondRainTarget->Destroy();
 auto* Floor=W->SpawnActor<AActor>();
 auto* FloorBox=NewObject<UBoxComponent>(Floor);
 Floor->SetRootComponent(FloorBox);
 FloorBox->InitBoxExtent({700,700,10});
 FloorBox->SetCollisionProfileName(TEXT("BlockAllDynamic")); // Same object channel as the training ground.
 FloorBox->RegisterComponent();
 Floor->SetActorLocation({20100,0,-10});
 auto* SnowField=W->SpawnActor<ACelestBatchArea>();
 TestTrue(TEXT("Frost Shower field initializes"),SnowField->Initialize(C,HealTarget,239,Skills[239].ProjectileRanks.Last(),Parse(239),0));
 TestTrue(TEXT("Frost Shower replicates its visual presentation"),SnowField->GetIsReplicated()&&SnowField->bFrostShowerVisual);
 TActorIterator<ACelestHealerIceVisual> SnowVisual(W);
 if(TestTrue(TEXT("A local view spawns the storm visual"),bool(SnowVisual)))
 {
  auto* Visual=*SnowVisual;
  TestTrue(TEXT("Storm visual rests on the floor below the creature cube"),
      Visual->GetActorLocation().Equals(FVector(20100,0,.7),.01));
  TestTrue(TEXT("Storm keeps its gameplay center on the selected target"),
      SnowField->GetActorLocation().Equals(HealTarget->GetActorLocation(),.01));
  SnowField->Destroy();
  Visual->Tick(0);
  TestTrue(TEXT("Storm visual ends with its field"),Visual->IsActorBeingDestroyed());
 }
 else SnowField->Destroy();
 Floor->Destroy();
 auto Pillar=Parse(258);TestFalse(TEXT("Pillar excludes its platform footprint"),CelestBatchArea::Contains(Pillar,FVector::ZeroVector,FVector::ForwardVector,{50,0,0}));TestTrue(TEXT("Pillar hits one-meter ring beyond platform"),CelestBatchArea::Contains(Pillar,FVector::ZeroVector,FVector::ForwardVector,{150,0,0}));TestFalse(TEXT("Pillar excludes beyond outer four-meter diameter"),CelestBatchArea::Contains(Pillar,FVector::ZeroVector,FVector::ForwardVector,{201,0,0}));
 State->SkillCooldowns.Empty();State->Mana.Current=State->Mana.Maximum;Binding.Number=180;State->Progress.ToolbarSkills={Binding};const double ResourceBefore=State->Mana.Current;C->ServerCastToolbarSkill_Implementation(1,0,nullptr);TestEqual(TEXT("Deferred soul skill cannot execute without resource runtime"),State->Mana.Current,ResourceBefore);TestEqual(TEXT("Deferred resource skill cannot start cooldown"),State->SkillCooldownRemaining(180,W->TimeSeconds),0.);

 // Cast transitions use the real toolbar and completion path on the same pawn.
 FCelestSkillSummary Heal;Heal.Number=9001;Heal.LearnedLevel=1;Heal.bLearnedLevelKnown=true;
 FCelestHealingRank Healing;Healing.Mana=7;Healing.CastSeconds=.1;Healing.CooldownSeconds=1;
 FCelestHealPulse HealingPulse;HealingPulse.Flat=50;Healing.Pulses.Add(HealingPulse);Heal.HealingRanks.Add(Healing);
 FCelestSkillSummary Buff;Buff.Number=9002;Buff.LearnedLevel=1;Buff.bLearnedLevelKnown=true;
 FCelestMovementBuffRank BuffRank;BuffRank.Mana=11;BuffRank.CastSeconds=.1;BuffRank.CooldownSeconds=1;BuffRank.DurationSeconds=10;
 Buff.MovementBuffRanks.Add(BuffRank);State->Skills.Add(Heal);State->Skills.Add(Buff);
 FCelestSkillSummary Physical=Skills[8];Physical.Number=9003;Physical.ProjectileRanks.Last().AreaExecutionJson.Empty();Physical.ProjectileRanks.Last().AreaRadiusCentimeters=300;
 Physical.ProjectileRanks.Last().BaseDamage=20;Physical.ProjectileRanks.Last().CastSeconds=0;Physical.ProjectileRanks.Last().bPhysicalDirect=true;State->Skills.Add(Physical);
 C->SetActorLocation({3000,0,100});
 for(int32 AttackNumber:{8,9003})for(bool CancelAttack:{false,true})for(int32 NextNumber:{9001,9002})
 {
  W->TimeSeconds+=100;State->SkillCooldowns.Reset();State->ActiveBuffs.Reset();State->Mana.Current=State->Mana.Maximum;State->Health.Current=State->Health.Maximum;
  auto* Attack=State->Skills.FindByPredicate([=](const auto& V){return V.Number==AttackNumber;});Attack->ProjectileRanks.Last().CastSeconds=CancelAttack?.1:0;
  Binding.Number=AttackNumber;State->Progress.ToolbarSkills={Binding};C->ServerCastToolbarSkill_Implementation(1,0,nullptr);
  if(CancelAttack)C->CancelSkillCast();
  TestEqual(TEXT("Previous area cast ends"),C->CastingSkill,0);
  const double EnemyHealth=First->Health;const double Mana=State->Mana.Current;
  State->Health.Current=State->Health.Maximum-100;
  const double Health=State->Health.Current;
  Binding.Number=NextNumber;State->Progress.ToolbarSkills={Binding};C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->CompleteSkillCast();
  TestEqual(TEXT("Support cast ends after area cast"),C->CastingSkill,0);
  TestEqual(TEXT("Support cast never repeats old area damage"),First->Health,EnemyHealth);
  TestTrue(TEXT("Support cast pays its own mana once"),FMath::IsNearlyEqual(State->Mana.Current,Mana-(NextNumber==9001?7:11),.01));
  TestTrue(TEXT("Support cast starts its own cooldown"),State->SkillCooldownRemaining(NextNumber,W->TimeSeconds)>0);
  if(NextNumber==9001)TestEqual(TEXT("Healing after an area cast restores health"),State->Health.Current,Health+50);
  else TestTrue(TEXT("Buff after an area cast becomes active"),State->ActiveBuffs.ContainsByPredicate([](const auto& V){return V.Number==9002;}));
 }

 // A real collision wall must block both damage and aura, including newly acquired cover.
 C->SetActorLocation({30000,0,100});
 auto* AuraCenter=Spawn({30000,0,100});auto* Covered=Spawn({30200,0,100});auto* Open=Spawn({30000,200,100});
 auto AuraPlan=Parse(31);
 auto Effect=MakeShared<FJsonObject>();Effect->SetStringField(TEXT("key"),TEXT("audit-cover"));Effect->SetStringField(TEXT("kind"),TEXT("stat"));Effect->SetStringField(TEXT("stat"),TEXT("movementSpeed"));
 Effect->SetNumberField(TEXT("value"),.2);Effect->SetNumberField(TEXT("seconds"),1);Effect->SetNumberField(TEXT("stack"),0);Effect->SetNumberField(TEXT("cap"),0);Effect->SetBoolField(TEXT("aura"),true);
 AuraPlan->SetArrayField(TEXT("effects"),{MakeShared<FJsonValueObject>(Effect)});AuraPlan->SetNumberField(TEXT("duration"),10);
 auto* Wall=W->SpawnActor<AActor>();auto* Box=NewObject<UBoxComponent>(Wall);Wall->SetRootComponent(Box);Box->InitBoxExtent({10,60,200});Box->SetCollisionProfileName(TEXT("BlockAll"));Box->RegisterComponent();Wall->SetActorLocation({30100,0,100});
 auto* Aura=W->SpawnActor<ACelestBatchArea>();Aura->Initialize(C,AuraCenter,31,ElectricRank,AuraPlan,0);
 TestEqual(TEXT("Wall blocks area damage"),Covered->Health,1e7);
 TestTrue(TEXT("Wall blocks aura application"),Covered->Debuffs.IsEmpty());
 TestTrue(TEXT("Unobstructed target receives damage and aura"),Open->Health<1e7&&!Open->Debuffs.IsEmpty());
 Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);Aura->Tick(.05);
 TestTrue(TEXT("Removing cover enables aura"),!Covered->Debuffs.IsEmpty());
 FCelestDebuffSpec Independent;Independent.Key=TEXT("independent");Independent.Kind=TEXT("stat");Independent.Stat=TEXT("movementSpeed");Independent.Value=.1;Independent.Seconds=10;
 Covered->ApplyDebuffEffect(9004,State,PC,Independent);
 Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);Aura->Tick(.05);
 TestEqual(TEXT("New cover removes only this field's aura"),Covered->Debuffs.Num(),1);
 TestTrue(TEXT("Unrelated debuff survives cover"),Covered->Debuffs.ContainsByPredicate([](const auto& D){return D.Key==TEXT("independent");}));
 Aura->Destroy();Wall->Destroy();
 // Changed plan data must control execution, including geometry beyond the old 1000cm query.
 State->Skills.Reset();State->ActiveBuffs.Reset();C->SetActorLocation({50000,0,100});
 auto PlatePlan=Parse(256);auto SP=PlatePlan->GetObjectField(TEXT("splinters"));
 SP->SetNumberField(TEXT("max"),1);SP->SetNumberField(TEXT("fraction"),.4);SP->SetNumberField(TEXT("depth"),1200);
 auto* PlateMain=Spawn({50100,0,100});auto* SplinterA=Spawn({51200,300,100});auto* SplinterB=Spawn({51200,-300,100});
 auto PlateRank=Skills[256].ProjectileRanks.Last();PlateRank.HitEffects={};PlateRank.HitEffects.bGuaranteedHit=true;PlateRank.HitEffects.bGuaranteedCritical=true;
 auto* Plate=W->SpawnActor<ACelestBatchArea>();
 TestTrue(TEXT("Modified splitter plan initializes"),Plate->Initialize(C,PlateMain,256,PlateRank,PlatePlan,0));
 const int32 SplinterHits=int32(SplinterA->Health<1e7)+int32(SplinterB->Health<1e7);
 TestEqual(TEXT("Configured maximum one replaces hardcoded four"),SplinterHits,1);
 const double MainLoss=1e7-PlateMain->Health,SplitLoss=(1e7-SplinterA->Health)+(1e7-SplinterB->Health);
 TestTrue(TEXT("Configured forty percent replaces hardcoded ten percent"),MainLoss>0&&FMath::IsNearlyEqual(SplitLoss,MainLoss*.4,.01));
 Plate->Destroy();SP->SetNumberField(TEXT("max"),1.5);
 TestFalse(TEXT("Fractional target limit is rejected"),CelestBatchArea::Validate(PlatePlan,256));

 C->SetActorLocation({60000,0,100});auto* PullMain=Spawn({60000,0,100});auto PullPlan=Parse(118);
 PullPlan->SetArrayField(TEXT("pullZones"),{MakeShared<FJsonValueNumber>(.5),MakeShared<FJsonValueNumber>(1.)});
 PullPlan->SetArrayField(TEXT("pullSpeeds"),{MakeShared<FJsonValueNumber>(.2),MakeShared<FJsonValueNumber>(.6)});
 auto* Pull=W->SpawnActor<ACelestBatchArea>();TestTrue(TEXT("Variable pull zones initialize"),Pull->Initialize(C,PullMain,118,Skills[118].ProjectileRanks.Last(),PullPlan,0));
 TestEqual(TEXT("Inner speed comes from plan"),Pull->Execution.PullSpeed(.5),.2);
 TestEqual(TEXT("Outer speed comes from plan"),Pull->Execution.PullSpeed(.75),.6);Pull->Destroy();
 PullPlan->SetArrayField(TEXT("pullSpeeds"),{MakeShared<FJsonValueNumber>(.2)});
 TestFalse(TEXT("Mismatched zone and speed counts are rejected"),CelestBatchArea::Validate(PullPlan,118));
 PullPlan->SetArrayField(TEXT("pullSpeeds"),{MakeShared<FJsonValueNumber>(.2),MakeShared<FJsonValueNumber>(.6)});
 PullPlan->SetArrayField(TEXT("pullZones"),{MakeShared<FJsonValueNumber>(.8),MakeShared<FJsonValueNumber>(.5)});
 TestFalse(TEXT("Unordered or incomplete zones are rejected"),CelestBatchArea::Validate(PullPlan,118));

 const auto AddPullTerrain = [W](FVector Position, FVector Extent)
 {
     auto* Terrain = W->SpawnActor<AActor>();
     auto* Collision = NewObject<UBoxComponent>(Terrain);
     Terrain->SetRootComponent(Collision);
     Collision->InitBoxExtent(Extent);
     Collision->SetCollisionProfileName(TEXT("BlockAll"));
     Collision->RegisterComponent();
     Terrain->SetActorLocation(Position);
 };
 const auto SetPullClearance = [](ACelestCreature* Target, double GroundZ, double Height)
 {
     const auto* Body = CastChecked<UPrimitiveComponent>(Target->GetRootComponent());
     const double FootZ = Body->Bounds.Origin.Z - Body->Bounds.BoxExtent.Z;
     Target->AddActorWorldOffset(FVector(0, 0, GroundZ + Height - FootZ));
 };
 AddPullTerrain({60000, 0, -25}, {800, 800, 25});
 AddPullTerrain({60000, -200, 10}, {65, 65, 10});
 auto* Inner = Spawn({60000, 110, 100});
 auto* Middle = Spawn({60200, 0, 100});
 auto* Outer = Spawn({59650, 0, 100});
 auto* Outside = Spawn({60000, -410, 100});
 auto* Jumping = Spawn({60000, -200, 600});
 auto* Flying = Spawn({60000, 320, 600});
 for (auto* Target : {Inner, Middle, Outer, Outside})
     SetPullClearance(Target, 0., 2.);
 SetPullClearance(Jumping, 20., 400.);
 SetPullClearance(Flying, 0., 401.);
 const FVector JumpStart = Jumping->GetActorLocation();
 const FVector FlyingStart = Flying->GetActorLocation();
 Pull = W->SpawnActor<ACelestBatchArea>();
 TestTrue(TEXT("Vacuum Impulse initializes with its real three zones"),
          Pull->Initialize(C, PullMain, 118, Skills[118].ProjectileRanks.Last(), Parse(118), 0));
 C->SetActorLocation({61000, 0, 100});
 PullMain->SetActorLocation({61000, 300, 100});
 Pull->Tick(.05f);
 const double BaseTravel = 285. * .05;
 TestNearlyEqual(TEXT("Inner ring pulls at 110 percent"), 110. - Inner->GetActorLocation().Y, BaseTravel * 1.1, .01);
 TestNearlyEqual(TEXT("Middle ring pulls at 100 percent"), 60200. - Middle->GetActorLocation().X, BaseTravel, .01);
 TestNearlyEqual(TEXT("Outer ring pulls at 90 percent"), Outer->GetActorLocation().X - 59650., BaseTravel * .9, .01);
 TestEqual(TEXT("Outside four-meter radius is unaffected"), Outside->GetActorLocation().Y, -410.);
 const FVector JumpDelta = Jumping->GetActorLocation() - JumpStart;
 TestTrue(FString::Printf(TEXT("At four meters above raised ground, pull moves inward and down (%s)"),
                          *JumpDelta.ToString()), JumpDelta.Y > 0 && JumpDelta.Z < 0);
 TestEqual(TEXT("Above four meters over local ground, flying target is unaffected"),
           Flying->GetActorLocation(), FlyingStart);
 Pull->Destroy();
 GEngine->DestroyWorldContext(W);W->DestroyWorld(false);return true;
}
#endif
