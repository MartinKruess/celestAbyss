#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestMagicProjectile.h"
#include "CelestItemSlotWidget.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/Image.h"
#include "WidgetBlueprint.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Engine/World.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestProjectileSkillTest,"Celest.ProjectileSkills.Execution",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestProjectileSkillTest::RunTest(const FString&)
{
 auto* World=UWorld::CreateWorld(EWorldType::Game,false);
 auto* Pawn=World->SpawnActor<ACelestCharacter>(FVector(0,0,150),FRotator::ZeroRotator);
 auto* State=World->SpawnActor<ACelestPlayerState>();Pawn->SetPlayerState(State);
 State->bCharacterLoaded=true;State->Character.ClassKey=TEXT("luminet");State->Health=CelestStats::ClampVital(100,100);State->Mana=CelestStats::ClampVital(100,100);
 FCelestStatValue Attack;Attack.Key=TEXT("magicalAttack");Attack.Value=13;State->Stats.Values.Add(Attack);
 FCelestSkillSummary Skill;Skill.Number=36;Skill.LearnedLevel=1;Skill.bLearnedLevelKnown=true;
 FCelestProjectileRank Rank;Rank.BaseDamage=63;Rank.Mana=16;Rank.CastSeconds=.1;Rank.CooldownSeconds=12;Skill.ProjectileRanks.Add(Rank);State->Skills.Add(Skill);
 FCelestToolbarSkill Binding;Binding.Bar=1;Binding.Index=0;Binding.Number=36;State->Progress.ToolbarSkills.Add(Binding);
 auto* Target=World->SpawnActor<ACelestCreature>(FVector(500,0,150),FRotator::ZeroRotator);Target->InitializeCreature(1,1000,0,0);
 Pawn->ServerCastToolbarSkill_Implementation(1,1,Target);TestEqual(TEXT("Empty slot cannot cast"),Pawn->CastingSkill,0);
 State->Skills[0].LearnedLevel=0;Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);TestEqual(TEXT("Unlearned skill cannot cast"),Pawn->CastingSkill,0);State->Skills[0].LearnedLevel=1;
 Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);TestEqual(TEXT("Bound learned skill starts a cast"),Pawn->CastingSkill,36);
 TestEqual(TEXT("Cast start is free"),State->Mana.Current,100.);TestEqual(TEXT("No cooldown before release"),State->SkillCooldowns.Num(),0);
 Pawn->GetCharacterMovement()->Velocity=FVector(50,0,0);Pawn->Tick(.01f);Pawn->GetCharacterMovement()->Velocity=FVector::ZeroVector;
 TestEqual(TEXT("Movement cancels pending cast"),Pawn->CastingSkill,0);TestEqual(TEXT("Cancel consumes no mana"),State->Mana.Current,100.);
 Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);Target->SetActorLocation(FVector(1500,0,150));Pawn->CompleteSkillCast();
 TestEqual(TEXT("Out-of-range release is free"),State->Mana.Current,100.);TestEqual(TEXT("Invalid target starts no cooldown"),State->SkillCooldowns.Num(),0);
 Target->SetActorLocation(FVector(500,0,150));Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);State->Mana.Current=0;Pawn->CompleteSkillCast();
 TestEqual(TEXT("Mana is rechecked at release"),State->SkillCooldowns.Num(),0);State->Mana.Current=100;
 Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);Pawn->CompleteSkillCast();
 TestEqual(TEXT("Successful release spends configured mana once"),State->Mana.Current,84.);TestTrue(TEXT("Cooldown starts on release"),State->SkillCooldownRemaining(36,World->GetTimeSeconds())>0);
 ACelestSkillProjectile* Shot=nullptr;for(TActorIterator<ACelestSkillProjectile> It(World);It;++It)Shot=*It;
 TestNotNull(TEXT("Skill spawns its own large projectile"),Shot);
 if(Shot)
 {
   TestEqual(TEXT("Damage includes base plus current magical attack"),Shot->DamageSnapshot,76.);
   TestTrue(TEXT("Actual mesh has twelve-centimetre core"),FMath::IsNearlyEqual(Shot->Orb->GetStaticMesh()->GetBounds().BoxExtent.X*2*Shot->Orb->GetComponentScale().X,12.,.01));
   TestEqual(TEXT("Skill projectile travels eight metres per second"),static_cast<ACelestMagicProjectile*>(Shot)->FlightSpeed(),800.);
   TestEqual(TEXT("Luminet uses light palette"),Shot->Flight.VisualStyle,uint8(2));
   TestEqual(TEXT("Launch itself does not damage target"),Target->Health,1000.);
   FHitResult Hit;Hit.HitObjectHandle=FActorInstanceHandle(Target);Shot->Impact(Hit);Shot->Impact(Hit);
   TestEqual(TEXT("Impact applies damage exactly once"),Target->Health,924.);
 }
 Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);TestEqual(TEXT("Cooldown prevents repeat casting"),Pawn->CastingSkill,0);TestEqual(TEXT("Rejected retry spends no mana"),State->Mana.Current,84.);
 const double Deadline=State->SkillCooldowns[0].Until;
 TestEqual(TEXT("Owner cooldown reports the exact remaining seconds"),State->SkillCooldownRemaining(36,Deadline-3),3.);
 TestEqual(TEXT("Cooldown display reaches ready exactly at its deadline"),State->SkillCooldownRemaining(36,Deadline),0.);
 State->Progress.ToolbarSkills[0].Index=8;Pawn->ServerCastToolbarSkill_Implementation(1,8,Target);
 TestEqual(TEXT("Moving a skill to another hotkey cannot reset its cooldown"),Pawn->CastingSkill,0);
 TestEqual(TEXT("Moving a skill never spends additional mana"),State->Mana.Current,84.);
 State->Progress.ToolbarSkills[0].Index=0;

 // Same path for Ritualist, selected by the authoritative binding and catalog.
 State->Character.ClassKey=TEXT("ritualist");State->Skills[0].Number=232;State->Skills[0].ProjectileRanks[0].BaseDamage=42;State->Skills[0].ProjectileRanks[0].Mana=11;State->Progress.ToolbarSkills[0].Number=232;
 Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);Pawn->CompleteSkillCast();
 for(TActorIterator<ACelestSkillProjectile> It(World);It;++It)if(!It->IsActorBeingDestroyed()){TestEqual(TEXT("Dark pulse uses dark palette"),It->Flight.VisualStyle,uint8(1));TestEqual(TEXT("Dark pulse uses its own base damage"),It->DamageSnapshot,55.);}
 TestEqual(TEXT("Dark pulse has its own cooldown"),State->SkillCooldowns.Num(),2);
 // Inspect the real slot widgets, including restoration after cooldown expiry.
 auto* BP=Cast<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(UCelestItemSlotWidget::StaticClass(),GetTransientPackage(),MakeUniqueObjectName(GetTransientPackage(),UWidgetBlueprint::StaticClass(),TEXT("CooldownSlotFixture")),BPTYPE_Normal,UWidgetBlueprint::StaticClass(),UWidgetBlueprintGeneratedClass::StaticClass()));
 BP->bCanCallInitializedWithoutPlayerContext=true;FKismetEditorUtilities::CompileBlueprint(BP);
 auto* Slot=NewObject<UCelestItemSlotWidget>(GetTransientPackage(),BP->GeneratedClass);Slot->Initialize();Slot->TakeWidget();Slot->State=State;Slot->SkillNumber=232;
 State->SkillCooldowns.Last().Until=5;Slot->RefreshSkillCooldown();
 TestEqual(TEXT("Cooldown shade permits hit testing through to the draggable slot"),Slot->CooldownShade->GetVisibility(),ESlateVisibility::HitTestInvisible);
 TestEqual(TEXT("Slot displays remaining seconds"),Slot->CooldownLabel->GetText().ToString(),FString(TEXT("5")));
 TestTrue(TEXT("Cooldown progress uses the skill duration"),FMath::IsNearlyEqual(Slot->CooldownProgress->GetPercent(),float(5./12.),.001f));
 TestTrue(TEXT("Cooling skill icon is dimmed"),Slot->SkillIcon->GetRenderOpacity()<1.f);
 State->SkillCooldowns.Last().Until=-1;Slot->RefreshSkillCooldown();
 TestEqual(TEXT("Expiry removes cooldown shade"),Slot->CooldownShade->GetVisibility(),ESlateVisibility::Collapsed);
 TestEqual(TEXT("Ready skill returns to full opacity"),Slot->SkillIcon->GetRenderOpacity(),1.f);
 State->Mana.Current=0;Slot->RefreshSkillCooldown();TestTrue(TEXT("Insufficient mana dims skill independently of cooldown"),Slot->SkillIcon->GetRenderOpacity()<1.f);
 World->DestroyWorld(false);return true;
}
#endif
