#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCharacter.h"
#include "CelestCreature.h"
#include "CelestMagicProjectile.h"
#include "CelestCombatHit.h"
#include "CelestPlayTypes.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonSerializer.h"
#include "GameFramework/CharacterMovementComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestCatalogModifierTest,"Celest.Skills.CatalogModifiers",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestCatalogModifierTest::RunTest(const FString&)
{
 FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;TMap<FString,FCelestAdmission> Admissions;
 if(!FParse::Value(FCommandLine::Get(),TEXT("CelestLearningFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases)){AddError(TEXT("Missing class fixtures"));return false;}
 for(const auto& V:Cases){FString Json;FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&Json));FCelestAdmission A;
  if(TestTrue(TEXT("Catalog passive modifier contract parses"),CelestPlayProtocol::ParseAdmission(Json,A)))Admissions.Add(A.Character.ClassKey,A);}
 for(const TCHAR* Key:{TEXT("shaman"),TEXT("druid"),TEXT("butcher"),TEXT("villian")})if(!Admissions.Contains(Key)){AddError(TEXT("Required class missing"));return false;}
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);W->TimeSeconds=10;
 auto* PC=W->SpawnActor<ACelestPlayerController>();auto* S=W->SpawnActor<ACelestPlayerState>();PC->SetPlayerState(S);
 auto* C=W->SpawnActor<ACelestCharacter>(FVector(0,0,150),FRotator::ZeroRotator);PC->Possess(C);C->SetPlayerState(S);C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 auto Load=[&](const TCHAR* Key,const TArray<int32>& Numbers){auto A=Admissions.FindChecked(Key);for(auto& Skill:A.Skills)if(Numbers.Contains(Skill.Number))Skill.LearnedLevel=Skill.MaximumLevel;S->Load(A);return S->bCharacterLoaded;};
 auto Mob=[&](FVector Position){auto* T=W->SpawnActor<ACelestCreature>(Position,FRotator::ZeroRotator);T->InitializeCreature(100,100000,0,0);return T;};
 auto Bind=[&](int32 Number){FCelestToolbarSkill B;B.Bar=1;B.Index=0;B.Number=Number;S->Progress.ToolbarSkills={B};};
 auto Skill=[&](int32 N)->FCelestSkillSummary*{return S->Skills.FindByPredicate([=](const auto& V){return V.Number==N;});};
 if(!Load(TEXT("shaman"),{202,254})){W->DestroyWorld(false);return false;}
 const auto Burn=Skill(202)->ProjectileRanks.Last();TestTrue(TEXT("Burn is status only, never an initial direct hit"),Burn.bStatusOnly&&Burn.BaseDamage==0);
 TestTrue(TEXT("Salamander mana discount reaches all skills"),FMath::IsNearlyEqual(S->EffectiveSkillMana(100,202),97.,1e-9)&&FMath::IsNearlyEqual(S->EffectiveSkillMana(100,193),97.,1e-9));
 TestTrue(TEXT("Salamander fire multiplier comes from learned rank"),FMath::IsNearlyEqual(S->SkillModifiers(202).MagicalMultiplier,1.03,1e-10));
 auto* Target=Mob(FVector(0,700,150));auto* Neighbor=Mob(FVector(0,820,150));
 FCelestStatValue Accuracy;Accuracy.Key=TEXT("accuracy");Accuracy.Value=350;S->Stats.Values.Add(Accuracy);
 for(auto& V:S->Stats.Values)if(V.Key==TEXT("accuracy"))V.Value=350;
 const double Mana=S->Mana.Current,Start=W->TimeSeconds;Bind(202);C->ServerCastToolbarSkill_Implementation(1,0,Target);C->CompleteSkillCast();
 TestEqual(TEXT("Applying Burn causes no initial damage"),Target->Health,100000.);TestEqual(TEXT("Exactly one target receives exactly one dot"),Target->Debuffs.Num(),1);TestTrue(TEXT("Nearby enemy receives no area effect"),Neighbor->Debuffs.IsEmpty());
 TestTrue(TEXT("Discounted mana paid once"),FMath::IsNearlyEqual(S->Mana.Current,Mana-Burn.Mana*.97,1e-8));
 W->TimeSeconds=Start+.99;Target->ProcessDebuffs();TestEqual(TEXT("No tick before one second"),Target->Health,100000.);
 W->TimeSeconds=Start+1.;Target->ProcessDebuffs();TestTrue(TEXT("First tick uses fixed value plus Salamander, no character attack"),FMath::IsNearlyEqual(Target->Health,100000.-106.*1.03,1e-3));
 W->TimeSeconds=Start+10.;Target->ProcessDebuffs();TestTrue(TEXT("Exactly ten ticks including boundary"),FMath::IsNearlyEqual(Target->Health,100000.-1060.*1.03,1e-3));TestTrue(TEXT("Dot expires after final tick"),Target->Debuffs.IsEmpty());TestEqual(TEXT("Neighbor remains undamaged"),Neighbor->Health,100000.);
 auto Miss=CelestCombat::HitEvent({0,0},100);Miss.SkillNumber=202;Miss.Debuffs=Burn.Debuffs;Miss.bHasAttackerRatings=true;Miss.AttackerRatings.BaseHitChance=0;
 TestFalse(TEXT("Missed application cannot apply dot"),Neighbor->ApplyStatusHit(Miss,PC,C));Neighbor->AdditionalBlockChance=1;Miss.AttackerRatings.BaseHitChance=1;TestFalse(TEXT("Fully blocked application cannot apply dot"),Neighbor->ApplyStatusHit(Miss,PC,C));Neighbor->AdditionalBlockChance=0;
 if(!Load(TEXT("druid"),{253,261,30,125,221})){W->DestroyWorld(false);return false;}
 const auto Wind=Skill(125)->ProjectileRanks.Last();const double BeforeWind=S->Mana.Current;
 TestTrue(TEXT("Sylph uses exact five-second cooldown reduction"),FMath::IsNearlyEqual(S->EffectiveSkillCooldown(Wind.CooldownSeconds,125),FMath::Max(0.,Wind.CooldownSeconds-5.),1e-9));
 TestEqual(TEXT("Sylph cast reduction is only active at learned maximum"),S->SkillModifiers(125).CastSeconds,.1);
 TestEqual(TEXT("Unrelated skill receives no Sylph damage bonus"),S->SkillModifiers(49).MagicalMultiplier,1.);
 auto* WindTarget=Mob(FVector(0,-700,150));Bind(125);C->ServerCastToolbarSkill_Implementation(1,0,WindTarget);if(C->CastingSkill)C->CompleteSkillCast();
 ACelestMagicProjectile* WindShot=nullptr;for(TActorIterator<ACelestMagicProjectile> It(W);It;++It)if(It->SourceSkillNumber==125&&!It->IsActorBeingDestroyed())WindShot=*It;
 if(TestNotNull(TEXT("Actual wind cast produces projectile"),WindShot)){TestTrue(TEXT("Sylph multiplies whole magical attack, not just base"),FMath::IsNearlyEqual(WindShot->DamageSnapshot,(Wind.BaseDamage+S->CombatStat(TEXT("magicalAttack")))*1.05,1e-6));WindShot->Destroy();}
 TestTrue(TEXT("Sylph reduces actual mana exactly once"),FMath::IsNearlyEqual(S->Mana.Current,BeforeWind-Wind.Mana*.95,1e-8));
 TestEqual(TEXT("Learned rose changes the actual skill name"),Skill(30)->Name,FString(TEXT("Dornige Eisranken")));
 const auto Rose=Skill(30)->ProjectileRanks.Last();TestEqual(TEXT("Rose only adds to matching magical initial damage"),S->SkillModifiers(30).FlatMagical,185.);TestEqual(TEXT("No physical component invented"),S->SkillModifiers(30).FlatPhysical,0.);
 Bind(30);C->ServerCastToolbarSkill_Implementation(1,0,WindTarget);if(C->CastingSkill)C->CompleteSkillCast();
 ACelestMagicProjectile* RoseShot=nullptr;for(TActorIterator<ACelestMagicProjectile> It(W);It;++It)if(It->SourceSkillNumber==30&&!It->IsActorBeingDestroyed())RoseShot=*It;
 if(TestNotNull(TEXT("Actual thorned ice cast produces projectile"),RoseShot))
 {
  TestTrue(TEXT("Rose adds 185 once to actual initial hit"),FMath::IsNearlyEqual(RoseShot->DamageSnapshot,Rose.BaseDamage+S->CombatStat(TEXT("magicalAttack"))+185.,1e-6));
  const auto* Dot=RoseShot->DebuffEffects.FindByPredicate([](const auto& E){return E.Kind==TEXT("dot");});
  const auto* Root=RoseShot->DebuffEffects.FindByPredicate([](const auto& E){return E.Kind==TEXT("root");});
  TestTrue(TEXT("Rose does not increase lingering damage"),Dot&&Dot->Value==44);
  TestTrue(TEXT("The cast with learned Rose carries thorn geometry on its root"),Root&&Root->bThornedIceVines);
  RoseShot->Destroy();
 }
 if(!Load(TEXT("druid"),{30})){W->DestroyWorld(false);return false;}
 S->SkillCooldowns.Reset();
 Bind(30);C->ServerCastToolbarSkill_Implementation(1,0,WindTarget);if(C->CastingSkill)C->CompleteSkillCast();
 ACelestMagicProjectile* PlainShot=nullptr;for(TActorIterator<ACelestMagicProjectile> It(W);It;++It)if(It->SourceSkillNumber==30&&!It->IsActorBeingDestroyed())PlainShot=*It;
 if(TestNotNull(TEXT("The druid can cast Ice Vines before learning Rose"),PlainShot))
 {
  const auto* Root=PlainShot->DebuffEffects.FindByPredicate([](const auto& E){return E.Kind==TEXT("root");});
  TestTrue(TEXT("The root without learned Rose has the plain shape"),Root&&!Root->bThornedIceVines);
 }
 if(!Load(TEXT("butcher"),{177})){W->DestroyWorld(false);return false;}
 TestEqual(TEXT("Permanent Unbroken skill-only component now reaches physical skills"),S->SkillModifiers(11).FlatPhysical,30.);TestEqual(TEXT("Permanent skill-only bonus excludes autoattacks"),S->SkillModifiers(0).FlatPhysical,0.);
 if(!Load(TEXT("villian"),{67})){W->DestroyWorld(false);return false;}
 TestTrue(TEXT("Body Control uses the same permanent mana discount path"),FMath::IsNearlyEqual(S->EffectiveSkillMana(100,11),97.,1e-9));
 W->DestroyWorld(false);return true;
}
#endif
