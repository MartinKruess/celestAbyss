#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCharacter.h"
#include "CelestCreature.h"
#include "CelestArrowProjectile.h"
#include "CelestMagicProjectile.h"
#include "CelestCombatHit.h"
#include "CelestPlayTypes.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonSerializer.h"
#include "GameFramework/CharacterMovementComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestSpecialMechanicsTest,"Celest.Skills.SpecialMechanics",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestSpecialMechanicsTest::RunTest(const FString&)
{
 FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;TMap<FString,FCelestAdmission> Admissions;
 if(!FParse::Value(FCommandLine::Get(),TEXT("CelestLearningFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases)){AddError(TEXT("Missing class fixtures"));return false;}
 for(const auto& V:Cases){FString Json;FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&Json));FCelestAdmission A;
  if(!TestTrue(TEXT("Expanded rank contract parses"),CelestPlayProtocol::ParseAdmission(Json,A)))continue;Admissions.Add(A.Character.ClassKey,A);}
 for(const TCHAR* Key:{TEXT("herbalist"),TEXT("butcher"),TEXT("villian"),TEXT("summoner")})if(!Admissions.Contains(Key)){AddError(TEXT("Class missing"));return false;}
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);W->TimeSeconds=10;
 auto* PC=W->SpawnActor<ACelestPlayerController>();auto* S=W->SpawnActor<ACelestPlayerState>();PC->SetPlayerState(S);
 auto* C=W->SpawnActor<ACelestCharacter>(FVector(0,0,150),FRotator::ZeroRotator);PC->Possess(C);C->SetPlayerState(S);
 auto Load=[&](const TCHAR* Key,int32 Number){auto A=Admissions.FindChecked(Key);auto* Skill=A.Skills.FindByPredicate([=](const auto& V){return V.Number==Number;});
  if(!Skill){AddError(TEXT("Skill missing"));return false;}Skill->LearnedLevel=Skill->MaximumLevel;S->Load(A);return S->bCharacterLoaded;};
 auto Mob=[&](double Health=100000.){auto* T=W->SpawnActor<ACelestCreature>(FVector(200,0,150),FRotator::ZeroRotator);T->InitializeCreature(100,Health,0,0);return T;};
 if(!Load(TEXT("herbalist"),169)){W->DestroyWorld(false);return false;}
 TestTrue(TEXT("Random buff preflight succeeds"),S->ActivateMovementBuff(169,10,35,false));TestTrue(TEXT("Preflight does not create state"),S->ActiveBuffs.IsEmpty());
 TestTrue(TEXT("Random buff activates"),S->ActivateMovementBuff(169,10,35));const double Roll=S->ActiveBuffs[0].RolledDamage;
 TestTrue(TEXT("Inclusive integer activation range"),Roll>=58&&Roll<=121&&Roll==FMath::FloorToDouble(Roll));
 TestEqual(TEXT("Magic skill bonus reuses the activation roll"),S->BuffSkillDamageBonus(49,false),Roll);TestEqual(TEXT("Physical skill excludes the random bonus"),S->BuffSkillDamageBonus(17,true),0.);
 auto Saved=S->Snapshot();FString SaveJson;Saved.LearnedSkills.Add({169,10});TestTrue(TEXT("Activation snapshot serializes"),CelestPlayProtocol::SaveBody(FString::ChrN(43,TEXT('x')),1,TEXT("special-save"),false,Saved,SaveJson));TestTrue(TEXT("Saved payload retains activation roll"),SaveJson.Contains(TEXT("rolledDamage")));
 auto Reload=Admissions.FindChecked(TEXT("herbalist"));for(auto& Skill:Reload.Skills)if(Skill.Number==169)Skill.LearnedLevel=10;Reload.State=Saved;S->Load(Reload);
 TestEqual(TEXT("Reconnect does not reroll"),S->ActiveBuffs[0].RolledDamage,Roll);
 auto* DotTarget=Mob();FCelestDebuffSpec Dot;Dot.Key=TEXT("test-dot");Dot.Kind=TEXT("dot");Dot.Value=10;Dot.Seconds=2;
 DotTarget->ApplyDebuffEffect(30,S,PC,Dot);W->TimeSeconds+=1;DotTarget->ProcessDebuffs();TestTrue(TEXT("Magic tick gets retained roll exactly once"),FMath::IsNearlyEqual(DotTarget->Health,100000.-10.-Roll,1e-3));
 S->ActiveBuffs[0].Until=W->TimeSeconds;S->RefreshMovementBuffs();W->TimeSeconds+=1;const double BeforeTick=DotTarget->Health;DotTarget->ProcessDebuffs();TestEqual(TEXT("Expired random buff no longer increases later ticks"),DotTarget->Health,BeforeTick-10.);
 if(!Load(TEXT("butcher"),175)){W->DestroyWorld(false);return false;}
 const double Vitality=S->Stats.Get(TEXT("vitality")),Strength=S->Stats.Get(TEXT("strength")),Maximum=S->Health.Maximum;S->Health.Current=Maximum;
 TestTrue(TEXT("Vitality exchange activates"),S->ActivateMovementBuff(175,10,15));const double Exchange=S->ActiveBuffs[0].ExchangedVitality;
 TestTrue(TEXT("Snapshot exchanges ten percent vitality once"),FMath::IsNearlyEqual(Exchange,Vitality*.1,1e-7));
 TestTrue(TEXT("Source vitality reduced"),FMath::IsNearlyEqual(S->Stats.Get(TEXT("vitality")),Vitality-Exchange,1e-7));TestTrue(TEXT("Destination strength increased point for point"),FMath::IsNearlyEqual(S->Stats.Get(TEXT("strength")),Strength+Exchange,1e-7));
 const double During=S->Health.Current;TestTrue(TEXT("Health is clamped, not proportionally healed"),During==FMath::Min(Maximum,S->Health.Maximum));
 auto ExchangeState=S->Snapshot();auto ExchangeReload=Admissions.FindChecked(TEXT("butcher"));for(auto& Skill:ExchangeReload.Skills)if(Skill.Number==175)Skill.LearnedLevel=10;ExchangeReload.State=ExchangeState;S->Load(ExchangeReload);
 TestTrue(TEXT("Reconnect neither resamples nor doubles exchange"),FMath::IsNearlyEqual(S->Stats.Get(TEXT("vitality")),Vitality-Exchange,1e-7));
 W->TimeSeconds+=15.1;S->RefreshMovementBuffs();TestTrue(TEXT("Expiry restores vitality"),FMath::IsNearlyEqual(S->Stats.Get(TEXT("vitality")),Vitality,1e-7));TestEqual(TEXT("Expiry does not heal"),S->Health.Current,During);
 if(!Load(TEXT("villian"),70)){W->DestroyWorld(false);return false;}
 auto* Kunai=S->Skills.FindByPredicate([](const auto& V){return V.Number==70;});auto R=Kunai->ProjectileRanks.Last();R.HitEffects.bGuaranteedHit=true;
 TestEqual(TEXT("Kunai input window transported"),R.BurstWindowSeconds,1.1);const double Start=W->TimeSeconds;
 TestTrue(TEXT("First Kunai permitted"),S->CanUseKunai(R,Start));S->CommitKunai(R,.04,Start);
 TestEqual(TEXT("Toolbar offers two followups"),int32(S->SkillCooldowns.Last().FollowupsLeft),2);
 TestTrue(TEXT("Toolbar unlock matches second strike"),FMath::IsNearlyEqual(S->SkillCooldowns.Last().NextFollowupAt,Start+.4,1e-6));
 TestFalse(TEXT("Minimum interval enforced"),S->CanUseKunai(R,Start+.39));TestTrue(TEXT("Second Kunai at 400 milliseconds"),S->CanUseKunai(R,Start+.4));S->CommitKunai(R,.2,Start+.4);
 TestTrue(TEXT("Third Kunai allowed exactly at the inclusive endpoint even after target healing"),S->CanUseKunai(R,Start+1.1));S->CommitKunai(R,.04,Start+1.1);
 TestEqual(TEXT("Toolbar cue clears after third strike"),int32(S->SkillCooldowns.Last().FollowupsLeft),0);
 TestFalse(TEXT("Fourth Kunai is forbidden"),S->CanUseKunai(R,Start+1.1));TestTrue(TEXT("Cooldown deadline is window end plus sixteen"),FMath::IsNearlyEqual(S->SkillCooldowns.Last().Until,Start+17.1,1e-8));
 TestEqual(TEXT("Regular cooldown does not run before window end"),S->SkillCooldownRemaining(70,Start+.4),0.);TestEqual(TEXT("Client permits the final input at window end"),S->SkillCooldownRemaining(70,Start+1.1),0.);
 TestTrue(TEXT("Cooldown blocks immediately after the endpoint"),S->SkillCooldownRemaining(70,Start+1.101)>0);
 S->SkillCooldowns.Reset();S->KunaiUses=0;S->CommitKunai(R,.04,Start);TestTrue(TEXT("Using only one strike still schedules cooldown"),FMath::IsNearlyEqual(S->SkillCooldowns.Last().Until,Start+17.1,1e-8));
 auto* Armor=Mob();Armor->bUseMonsterArmor=true;Armor->PhysicalDefense=1e9;Armor->DamageReduction=.2;
 auto Hit=CelestCombat::HitEvent({100,0},100);Hit.bHasAttackerRatings=true;Hit.AttackerRatings.BaseHitChance=1;Hit.HitEffects.ArmorIgnoreFraction=1;
 TestEqual(TEXT("Armor ignore retains other reductions"),Armor->TakeDamage(100,Hit,PC,S),80.f);Hit.HitEffects.ArmorIgnoreFraction=0;TestEqual(TEXT("Normal healed-target hit retains armor"),Armor->TakeDamage(100,Hit,PC,S),0.f);
 S->SkillCooldowns.Reset();S->KunaiUses=0;Kunai->ProjectileRanks.Last().HitEffects.bGuaranteedHit=true;
 for(auto& V:S->Stats.Values)if(V.Key==TEXT("critChanceRating"))V.Value=0;
 FCelestToolbarSkill KunaiBinding;KunaiBinding.Bar=1;KunaiBinding.Index=0;KunaiBinding.Number=70;S->Progress.ToolbarSkills={KunaiBinding};
 C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);C->GetCharacterMovement()->Velocity=FVector::ZeroVector;
 auto* Finisher=Mob();Finisher->SetActorLocation(FVector(0,200,150));Finisher->bUseMonsterArmor=true;Finisher->PhysicalDefense=1e9;Finisher->DamageReduction=.2;Finisher->Health=4000;
 const double FinisherStart=W->TimeSeconds,ExpectedFinisher=(R.BaseDamage+S->CombatStat(TEXT("physicalAttack")))*1.5*.8;
 C->ServerCastToolbarSkill_Implementation(1,0,Finisher);TestTrue(TEXT("Actual first Kunai applies multiplier and ignores armor below threshold"),FMath::IsNearlyEqual(4000.-Finisher->Health,ExpectedFinisher,1e-3));
 W->TimeSeconds=FinisherStart+.45;Finisher->Health=20000;C->ServerCastToolbarSkill_Implementation(1,0,Finisher);TestEqual(TEXT("Actual second Kunai rechecks healing and does not ignore armor"),Finisher->Health,20000.);
 W->TimeSeconds=FinisherStart+.90;Finisher->Health=4000;C->ServerCastToolbarSkill_Implementation(1,0,Finisher);TestTrue(TEXT("Actual third Kunai with input margin regains conditional finisher bonus"),FMath::IsNearlyEqual(4000.-Finisher->Health,ExpectedFinisher,1e-3));
 TestEqual(TEXT("Actual sequence counts three uses without restarting cooldown"),S->KunaiUses,3);
 if(!Load(TEXT("summoner"),184)){W->DestroyWorld(false);return false;}
 auto* ArrowSkill=S->Skills.FindByPredicate([](const auto& V){return V.Number==184;});
 ArrowSkill->ProjectileRanks.Last().HitEffects.ReplayChance=1;ArrowSkill->ProjectileRanks.Last().HitEffects.bGuaranteedHit=true;
 FCelestToolbarSkill Binding;Binding.Bar=1;Binding.Index=0;Binding.Number=184;S->Progress.ToolbarSkills={Binding};
 auto* ShotTarget=Mob();ShotTarget->SetActorLocation(FVector(0,-700,150));C->GetCharacterMovement()->Velocity=FVector::ZeroVector;C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 TestTrue(TEXT("Projectile fixture pawn retains source state"),C->GetPlayerState<ACelestPlayerState>()==S);
 TestTrue(TEXT("Projectile fixture target is visible and in range"),C->ValidateSkillTarget(ShotTarget,1000));
 TestTrue(TEXT("Projectile fixture can pay actual skill cost"),S->CanPayAttackSkill(ArrowSkill->ProjectileRanks.Last().Mana));
 TestTrue(TEXT("Physical projectile rank parsed"),ArrowSkill->ProjectileRanks.Last().bPhysicalProjectile);
 C->ServerCastToolbarSkill_Implementation(1,0,ShotTarget);
 ACelestArrowProjectile* Shot=nullptr;for(TActorIterator<ACelestArrowProjectile> It(W);It;++It)if(It->SourceSkillNumber==184&&!It->IsActorBeingDestroyed())Shot=*It;
 TestNotNull(TEXT("Actual Soulseeker hotbar cast spawns physical projectile"),Shot);
 if(Shot){FHitResult Impact;Impact.HitObjectHandle=FActorInstanceHandle(ShotTarget);Shot->Impact(Impact);TestEqual(TEXT("Actual arrow impact carries replay into target state"),ShotTarget->ReplayMarks.Num(),1);}
 auto Replay=CelestCombat::HitEvent({100,0},100);Replay.bHasAttackerRatings=true;Replay.AttackerRatings.BaseHitChance=1;Replay.HitEffects=ArrowSkill->ProjectileRanks.Last().HitEffects;Replay.HitEffects.ReplayChance=1;Replay.SkillNumber=184;
 auto* Target=Mob();Target->DamageReduction=.5;Target->TakeDamage(100,Replay,PC,C);
 TestEqual(TEXT("Initial arrow starts one mark"),Target->ReplayMarks.Num(),1);TestEqual(TEXT("Initial arrow excluded from collection"),Target->ReplayMarks[0].Collected,0.);
 auto Follow=CelestCombat::HitEvent({200,0},100);Follow.bHasAttackerRatings=true;Follow.AttackerRatings.BaseHitChance=1;Target->TakeDamage(200,Follow,PC,C);TestEqual(TEXT("Only actual health damage collected"),Target->ReplayMarks[0].Collected,100.);
 auto* OtherPC=W->SpawnActor<ACelestPlayerController>();auto* OtherS=W->SpawnActor<ACelestPlayerState>();OtherPC->SetPlayerState(OtherS);OtherS->bCharacterLoaded=true;OtherS->Health=CelestStats::ClampVital(100,100);Target->TakeDamage(200,Follow,OtherPC,OtherS);TestEqual(TEXT("Other caster damage excluded"),Target->ReplayMarks[0].Collected,100.);
 const double BeforeReplay=Target->Health;W->TimeSeconds+=15;Target->ProcessReplayMarks();TestEqual(TEXT("Replay is seventy-five percent with no second mitigation"),Target->Health,BeforeReplay-75.);TestTrue(TEXT("Expired mark removed before replay"),Target->ReplayMarks.IsEmpty());
 Target->TakeDamage(100,Replay,PC,C);Target->TakeDamage(200,Follow,PC,C);const double BeforeCancelled=Target->Health;++S->CombatLifeId;Target->ProcessReplayMarks();W->TimeSeconds+=15;Target->ProcessReplayMarks();TestEqual(TEXT("Caster death/relogin cancels mark irreversibly"),Target->Health,BeforeCancelled);
 auto* MissTarget=Mob();auto Miss=Replay;Miss.HitEffects.bGuaranteedHit=false;Miss.AttackerRatings.BaseHitChance=0;MissTarget->TakeDamage(100,Miss,PC,C);TestTrue(TEXT("Miss never starts a mark"),MissTarget->ReplayMarks.IsEmpty());MissTarget->AdditionalBlockChance=1;MissTarget->TakeDamage(100,Replay,PC,C);TestTrue(TEXT("Full block never starts a mark"),MissTarget->ReplayMarks.IsEmpty());
 W->DestroyWorld(false);return true;
}
#endif
