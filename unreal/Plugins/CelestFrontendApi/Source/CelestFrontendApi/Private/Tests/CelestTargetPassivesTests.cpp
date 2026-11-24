#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestMagicProjectile.h"
#include "CelestCombatHit.h"
#include "CelestPlayTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestTargetPassivesTest,"Celest.Skills.TargetPassives",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestTargetPassivesTest::RunTest(const FString&)
{
 FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;TMap<FString,FCelestAdmission> Admissions;
 if(!FParse::Value(FCommandLine::Get(),TEXT("CelestLearningFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)
  ||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases)){AddError(TEXT("Missing current class fixtures"));return false;}
 for(const auto& V:Cases){FString Json;FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&Json));FCelestAdmission A;
  if(!CelestPlayProtocol::ParseAdmission(Json,A)){AddError(TEXT("Class admission rejected"));continue;}Admissions.Add(A.Character.ClassKey,A);}
 if(!Admissions.Contains(TEXT("herbalist"))||!Admissions.Contains(TEXT("healer"))){AddError(TEXT("Required classes absent"));return false;}
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);auto* S=W->SpawnActor<ACelestPlayerState>();
 auto Load=[&](const TCHAR* Key,int32 Number){auto A=Admissions.FindChecked(Key);auto* P=A.Skills.FindByPredicate([=](const auto& V){return V.Number==Number;});
  if(!P||P->TargetProcRanks.Num()!=P->MaximumLevel){AddError(TEXT("Passive rank data absent"));return false;}P->LearnedLevel=P->MaximumLevel;S->Load(A);return true;};
 auto Mob=[&](){auto* T=W->SpawnActor<ACelestCreature>(FVector(500,0,150),FRotator::ZeroRotator);T->InitializeCreature(100,100000,0,0);return T;};
 auto Event=[&](int32 Number,uint64 Id,double Damage=300.){auto E=CelestCombat::HitEvent({0,Damage},100);E.SkillNumber=Number;E.PassiveSource=S;E.PassiveActionId=Id;return E;};
 if(!Load(TEXT("herbalist"),32)){W->DestroyWorld(false);return false;}
 auto* Energy=S->Skills.FindByPredicate([](const auto& V){return V.Number==32;});TestTrue(TEXT("Actual energy chance at rank ten is twenty percent"),FMath::IsNearlyEqual(Energy->TargetProcRanks.Last().Chance,.2,1e-10));
 Energy->TargetProcRanks.Last().Chance=1; // Deterministic execution test; exported chances are checked above.
 auto* T=Mob();T->bUseMonsterArmor=true;T->MagicalDefense=100;const double Intelligence=S->Stats.Get(TEXT("intelligence"));
 CelestCombat::FDefenseProfile Defense;Defense.Armor=CelestCombat::EArmorRule::Monster;Defense.Magical=100;CelestCombat::FDamageParts Expected;CelestCombat::ResolveHit({0,300},100,Defense,Expected);
 uint64 Third=0;
 for(int32 I=1;I<=3;++I){Third=S->BeginTargetPassiveAction(57);auto E=Event(57,Third);const float Applied=T->TakeDamage(300,E,nullptr,S);
  TestTrue(TEXT("Triggering attack uses pre-debuff armor"),FMath::IsNearlyEqual(double(Applied),Expected.Total(),1e-3));
  if(I<3)TestEqual(TEXT("First two actions grant no intelligence"),S->Stats.Get(TEXT("intelligence")),Intelligence);}
 TestEqual(TEXT("Third action grants caster eleven intelligence"),S->Stats.Get(TEXT("intelligence")),Intelligence+11);
 TestTrue(TEXT("Enemy receives ten-percent magic-defense reduction"),FMath::IsNearlyEqual(CelestDebuffs::Reduction(T->Debuffs,TEXT("magicalDefense"),W->GetTimeSeconds()),.1,1e-10));
 const double Cooldown=S->SkillCooldowns.FindByPredicate([](const auto& C){return C.Number==32;})->Until;
 auto* Other=Mob();auto Same=Event(57,Third);W->TimeSeconds+=.5;Other->TakeDamage(300,Same,nullptr,S);
 TestEqual(TEXT("Area/multi-hit action grants the caster bonus only once"),S->Stats.Get(TEXT("intelligence")),Intelligence+11);
 TestEqual(TEXT("Additional target does not restart internal cooldown"),S->SkillCooldowns.FindByPredicate([](const auto& C){return C.Number==32;})->Until,Cooldown);
 TestTrue(TEXT("Another actually hit target can receive the same action debuff"),!Other->Debuffs.IsEmpty());
 S->ActiveBuffs.Reset();S->SkillCooldowns.Reset();S->RefreshMovementBuffs();S->ElementalAttackCount=2;
 auto Miss=Event(57,S->BeginTargetPassiveAction(57));Miss.bHasAttackerRatings=true;Miss.AttackerRatings.BaseHitChance=0;Other->TakeDamage(300,Miss,nullptr,S);
 TestTrue(TEXT("Miss cannot grant a proc"),S->ActiveBuffs.IsEmpty());
 S->ElementalAttackCount=2;auto Block=Event(57,S->BeginTargetPassiveAction(57));Block.bHasAttackerRatings=true;Block.AttackerRatings.BaseHitChance=1;Other->AdditionalBlockChance=1;Other->TakeDamage(300,Block,nullptr,S);
 TestTrue(TEXT("Full block cannot grant a proc"),S->ActiveBuffs.IsEmpty());Other->AdditionalBlockChance=0;

 if(!Load(TEXT("herbalist"),84)){W->DestroyWorld(false);return false;}
 auto* Paralysis=S->Skills.FindByPredicate([](const auto& V){return V.Number==84;});TestTrue(TEXT("Actual paralysis chance is ten percent"),FMath::IsNearlyEqual(Paralysis->TargetProcRanks.Last().Chance,.1,1e-10));Paralysis->TargetProcRanks.Last().Chance=1;
 T=Mob();Other=Mob();auto* Unhit=Mob();const uint64 Area=S->BeginTargetPassiveAction(31);auto Electric=Event(31,Area,100);
 T->TakeDamage(100,Electric,nullptr,S);Other->TakeDamage(100,Electric,nullptr,S);
 TestTrue(TEXT("Electric area action can paralyse both affected targets"),T->IsStunned()&&Other->IsStunned());TestTrue(TEXT("No jumping to an unhit target"),Unhit->Debuffs.IsEmpty());
 const double End=T->Debuffs[0].Until;W->TimeSeconds+=.5;T->TakeDamage(100,Electric,nullptr,S);TestEqual(TEXT("Repeated hit/tick does not reroll or extend same action proc"),T->Debuffs[0].Until,End);
 auto Next=Event(57,S->BeginTargetPassiveAction(57),100);Unhit->TakeDamage(100,Next,nullptr,S);TestTrue(TEXT("Internal cooldown blocks a different action"),Unhit->Debuffs.IsEmpty());
 S->SkillCooldowns.Reset();auto* Boss=Mob();Boss->bBoss=true;auto BossElectric=Event(57,S->BeginTargetPassiveAction(57),100);Boss->TakeDamage(100,BossElectric,nullptr,S);
 TestTrue(TEXT("Boss immune to paralysis"),Boss->Debuffs.IsEmpty());TestTrue(TEXT("Immune target does not consume paralysis cooldown"),S->SkillCooldowns.IsEmpty());

 if(!Load(TEXT("healer"),54)){W->DestroyWorld(false);return false;}
 auto* Frost=S->Skills.FindByPredicate([](const auto& V){return V.Number==54;});TestTrue(TEXT("Actual frost chance at rank ten is ten percent"),FMath::IsNearlyEqual(Frost->TargetProcRanks.Last().Chance,.1,1e-10));
 T=Mob();auto Additive=Event(29,S->BeginTargetPassiveAction(29),100);FCelestDebuffSpec Base;Base.Key=TEXT("base-freeze");Base.Kind=TEXT("freeze");Base.Value=1;Base.Seconds=2.5;Base.Chance=.5;Additive.Debuffs.Add(Base);
 S->PrepareTargetPassiveHit(Additive.PassiveActionId,T,Additive);TestTrue(TEXT("Existing fifty-percent freeze becomes sixty, not independent rolls"),FMath::IsNearlyEqual(Additive.Debuffs[0].Chance,.6,1e-10));
 TestTrue(TEXT("Ice damage bonus is two percent"),FMath::IsNearlyEqual(S->TargetPassiveSkillMultiplier(29),1.02,1e-10));
 TestEqual(TEXT("Unrelated skill gets no ice damage bonus"),S->TargetPassiveSkillMultiplier(36),1.);
 Frost->TargetProcRanks.Last().Chance=1;
 auto Ice=Event(29,S->BeginTargetPassiveAction(29),100);const double Before=T->Health;T->TakeDamage(100,Ice,nullptr,S);
 TestTrue(TEXT("Zero-base-chance ice spell gains freeze"),T->IsStunned());TestTrue(TEXT("Frostburn is visibly attributed to passive fifty-four"),T->Debuffs.ContainsByPredicate([](const auto& D){return D.Number==54&&D.Kind==TEXT("dot");}));
 W->TimeSeconds+=1;T->ProcessDebuffs();TestEqual(TEXT("First frost tick has no caster attack added"),T->Health,Before-100-131);
 W->TimeSeconds+=1;T->ProcessDebuffs();TestEqual(TEXT("Frostburn cannot tick again after a one-second freeze"),T->Health,Before-100-131);TestTrue(TEXT("Freeze and linked dot expire together"),T->Debuffs.IsEmpty());
 auto Reapply=Event(29,S->BeginTargetPassiveAction(29),100);T->TakeDamage(100,Reapply,nullptr,S);T->Debuffs.RemoveAll([](const auto& D){return D.Kind==TEXT("freeze");});const double DispelHP=T->Health;
 W->TimeSeconds+=1;T->ProcessDebuffs();TestEqual(TEXT("Removing freeze immediately prevents linked dot ticks"),T->Health,DispelHP);TestTrue(TEXT("Orphaned frostburn removed"),T->Debuffs.IsEmpty());
 Boss=Mob();Boss->bBoss=true;auto BossIce=Event(29,S->BeginTargetPassiveAction(29),100);BossIce.Debuffs.Add(Base);Boss->TakeDamage(100,BossIce,nullptr,S);
 TestTrue(TEXT("Boss receives neither base freeze nor linked frostburn"),Boss->Debuffs.IsEmpty());TestEqual(TEXT("Boss can still take ordinary ice damage"),Boss->Health,99900.);

 for(TActorIterator<ACelestCreature> It(W);It;++It)It->SetActorEnableCollision(false);
 auto* C=W->SpawnActor<ACelestCharacter>(FVector(0,0,150),FRotator::ZeroRotator);C->SetPlayerState(S);C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 auto* Lance=S->Skills.FindByPredicate([](const auto& V){return V.Number==29;});Lance->LearnedLevel=Lance->MaximumLevel;
 const double ExpectedShot=(Lance->ProjectileRanks.Last().BaseDamage+S->CombatStat(TEXT("magicalAttack")))*1.02;
 FCelestToolbarSkill Binding;Binding.Bar=1;Binding.Index=0;Binding.Number=29;S->Progress.ToolbarSkills={Binding};Other=Mob();C->ServerCastToolbarSkill_Implementation(1,0,Other);C->CompleteSkillCast();
 ACelestSkillProjectile* Shot=nullptr;for(TActorIterator<ACelestSkillProjectile> It(W);It;++It)if(!It->IsActorBeingDestroyed())Shot=*It;
 TestNotNull(TEXT("Actual ice spell creates projectile"),Shot);if(Shot){TestTrue(TEXT("Actual cast includes permanent ice bonus"),FMath::IsNearlyEqual(Shot->DamageSnapshot,ExpectedShot,1e-6));FHitResult Hit;Hit.HitObjectHandle=FActorInstanceHandle(Other);Shot->Impact(Hit);TestTrue(TEXT("Actual projectile impact carries passive context"),Other->IsStunned());}
 S->Deactivate();auto Late=Event(29,Ice.PassiveActionId,100);auto* LateTarget=Mob();LateTarget->TakeDamage(100,Late,nullptr,S);TestTrue(TEXT("Late hit after logout cannot grant passive effects"),LateTarget->Debuffs.IsEmpty());
 W->DestroyWorld(false);return true;
}
#endif
