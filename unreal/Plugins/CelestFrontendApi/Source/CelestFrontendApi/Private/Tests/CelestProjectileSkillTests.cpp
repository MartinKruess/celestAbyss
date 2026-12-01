#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestDruidSkillVisual.h"
#include "CelestEnergyLoopVisual.h"
#include "CelestEnergyStrikeImpactVisual.h"
#include "CelestHerbalistVisual.h"
#include "CelestIceLanceV2Visual.h"
#include "CelestMagicProjectile.h"
#include "CelestWaterSphereVisual.h"
#include "CelestItemSlotWidget.h"
#include "CelestSkillTooltipWidget.h"
#include "CelestSkillIcons.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/Overlay.h"
#include "WidgetBlueprint.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Components/SplineComponent.h"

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

 FCelestSkillSummary Cross=Skill;
 Cross.Number=215;
 Cross.ProjectileRanks[0].HitEffects.bGuaranteedHit=true;
 const auto PreviousCooldowns=State->SkillCooldowns;
 const double PreviousTargetHealth=Target->Health;
 State->Skills.Add(Cross);
 State->Progress.ToolbarSkills[0].Number=215;
 Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);
 TestEqual(TEXT("Holy Cross begins through the learned toolbar slot"),Pawn->CastingSkill,215);
 Pawn->CompleteSkillCast();
 ACelestSkillProjectile* CrossShot=nullptr;
 for(TActorIterator<ACelestSkillProjectile> It(World);It;++It)
     if(It->SourceSkillNumber==215 && !It->IsActorBeingDestroyed())CrossShot=*It;
 if(TestNotNull(TEXT("Holy Cross releases a projectile"),CrossShot))
 {
     TestEqual(TEXT("The cross flies straight"),CrossShot->Flight.Variant,CelestMagic::StraightFlightVariant);
     TestNull(TEXT("The cross stays on its release path"),CrossShot->Flight.HomingTarget.Get());
     const double BeforeContact=Target->Health;
     FHitResult Hit;Hit.HitObjectHandle=FActorInstanceHandle(Target);
     CrossShot->Impact(Hit);CrossShot->Impact(Hit);
     TestEqual(TEXT("Holy Cross damage is applied once"),Target->Health,BeforeContact-76.);
 }
 State->Skills.Pop();
 State->Progress.ToolbarSkills[0].Number=36;
 State->Mana.Current=84.;
 State->SkillCooldowns=PreviousCooldowns;
 Target->Health=PreviousTargetHealth;

 // Exercise the actual magical release used by all four classes. Only the
 // launch style changes, and just one presentation component follows each shot.
 Pawn->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 for (const TCHAR* Class : {TEXT("luminet"), TEXT("healer"), TEXT("herbalist"), TEXT("ritualist")})
 {
     State->Character.ClassKey = Class;
     TestTrue(TEXT("Class uses the shared magical auto-attack"), CelestMagic::IsMagicAutoAttackClass(Class));
     Pawn->CastTarget = Target;
     Pawn->ReleaseMagicProjectile();
     ACelestMagicProjectile* Basic = nullptr;
     for (TActorIterator<ACelestMagicProjectile> It(World); It; ++It)
         if (It->SourceSkillNumber == 0 && !It->IsActorBeingDestroyed())
             Basic = *It;
     if (!TestNotNull(FString::Printf(TEXT("%s releases an auto-attack"), Class), Basic))
         continue;
     TestEqual(TEXT("The auto-attack launch selects Energy Loop"), Basic->Flight.VisualStyle, CelestEnergyLoop::ProjectileStyle);
     TestEqual(TEXT("Auto-attack damage remains the magical attack stat"), Basic->DamageSnapshot, 13.);
     TestEqual(TEXT("Auto-attack speed is unchanged"), Basic->FlightSpeed(), CelestMagic::FlightSpeed);
     auto* Energy = Basic->FindComponentByClass<UNiagaraComponent>();
     if (TestNotNull(TEXT("The original Energy Loop is attached"), Energy))
     {
         TestTrue(TEXT("The effect uses the original asset path"), Energy->GetAsset() &&
             Energy->GetAsset()->GetPathName() == CelestEnergyLoop::SystemPath);
         TestNotNull(TEXT("The Niagara system has a moving spline source"), Cast<USplineComponent>(Energy->GetAttachParent()));
         TestFalse(TEXT("The old head is hidden while Energy Loop is present"), Basic->Orb->IsVisible());
         TestTrue(TEXT("The continuous flight streak is visible"), Basic->CometTail->IsVisible());
         Basic->ApplyLaunch();
         TArray<UNiagaraComponent*> Components;
         Basic->GetComponents(Components);
         TestEqual(TEXT("Reapplying the launch does not duplicate the effect"), Components.Num(), 1);
         const FVector Moved = Basic->GetActorLocation() + FVector(72, 80, 12);
         Basic->SetActorLocation(Moved);
         TestTrue(TEXT("The Energy Loop head follows the authoritative position"), Energy->GetComponentLocation().Equals(Moved));
     }
     Basic->Destroy();
 }

 // A deterministic combat result selects the Healer's impact size exactly once.
 auto CheckEnergyStrike = [&](bool bCritical, bool bImmune, const TCHAR* Class = TEXT("Healer"))
 {
     auto* Victim = World->SpawnActor<ACelestCreature>(FVector(600,100,150), FRotator::ZeroRotator);
     Victim->InitializeCreature(1,1000,0,0);
     Victim->bDamageImmune = bImmune;
     auto* Projectile = World->SpawnActor<ACelestSkillProjectile>(FVector(50,100,150), FRotator::ZeroRotator);
     Projectile->SourceSkillNumber = CelestMagic::EnergyStrikeSkill;
     Projectile->HitEffects.bGuaranteedHit = true;
     Projectile->HitEffects.bGuaranteedCritical = bCritical;
     Projectile->LaunchHoming(Victim->GetActorLocation(), Victim, 50.0, CelestMagic::AttackRange, 0,
                             FVector::ZeroVector, CelestMagic::SkillCometStyle(CelestMagic::EnergyStrikeSkill,Class));
     Projectile->CombatSource.bHasRatings = true;
     TestEqual(TEXT("The shared launch replicates the warm comet style"), Projectile->Flight.VisualStyle,
               CelestMagic::HealerEnergyStrikeStyle);
     TestEqual(TEXT("Energy Strike uses the direct flight"), Projectile->Flight.Variant, CelestMagic::StraightFlightVariant);
     FHitResult Hit;
     Hit.HitObjectHandle = FActorInstanceHandle(Victim);
     Hit.ImpactPoint = FVector(560,100,150);
     Projectile->Impact(Hit);
     Projectile->Impact(Hit);
     int32 Waves = 0;
     double WaveSize = 0.0;
     for (TActorIterator<ACelestEnergyStrikeImpactVisual> It(World); It; ++It)
     {
         ++Waves;
         TestEqual(TEXT("The impact visual receives the resolved crit bit"), It->bCriticalHit, bCritical);
         TestEqual(TEXT("The wave originates at the contact"), It->GetActorLocation(), Hit.ImpactPoint);
         TestEqual(TEXT("The wave is cosmetic"), It->Wave->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
         It->UpdateVisual(.05);
         WaveSize = It->Wave->GetRelativeScale3D().Y;
         It->Destroy();
     }
     TestEqual(TEXT("Only a landed hit produces one wave"), Waves, bImmune ? 0 : 1);
     return WaveSize;
 };
 const double NormalWave = CheckEnergyStrike(false, false);
 const double CriticalWave = CheckEnergyStrike(true, false);
 TestTrue(TEXT("A crit expands the same wave by sixty percent"),
          NormalWave > 0.0 && FMath::IsNearlyEqual(CriticalWave, NormalWave * 1.6));
 CheckEnergyStrike(true, true);
 TestEqual(TEXT("The Druid uses the same Energy Strike contact wave"), CheckEnergyStrike(false, false, TEXT("druid")), NormalWave);

 TestTrue(TEXT("Approved Wind Slasher material is installed"), ACelestDruidSkillVisual::HasWindMaterial());
 Pawn->MulticastWindSlasherWindup_Implementation(Target->GetActorLocation(), .2f);
 TestTrue(TEXT("Wind Slasher creates a cast effect"), Pawn->WindSlasherGathering.IsValid());
 Pawn->MulticastCancelMagicWindup_Implementation();
 TestFalse(TEXT("Cancel removes the Wind Slasher cast effect"), Pawn->WindSlasherGathering.IsValid());
 for (const int32 LightningSkill : {57, 69})
 {
     const FVector Origin(50, -450, 150);
     auto* Victim=World->SpawnActor<ACelestCreature>(FVector(600,-450,150), FRotator::ZeroRotator);
     Victim->InitializeCreature(1,1000,0,0);
     auto* Projectile=World->SpawnActor<ACelestSkillProjectile>(Origin, FRotator::ZeroRotator);
     Projectile->SourceSkillNumber=LightningSkill;
     Projectile->HitEffects.bGuaranteedHit=true;
     Projectile->LaunchHoming(Victim->GetActorLocation(),Victim,50.,CelestMagic::AttackRange);
     TestEqual(TEXT("Herbalist launches its assigned visual"),
               Projectile->Flight.VisualStyle, LightningSkill==69 ? CelestHerbalist::BallStyle : CelestHerbalist::TargetedStyle);
     TestTrue(TEXT("Herbalist projectile hides the generic comet"),
              Projectile->HerbalistFlight.IsValid() && !Projectile->Orb->IsVisible());
     TestEqual(TEXT("No damage before the projectile confirms contact"),Victim->Health,1000.);
     FHitResult Hit;
     Hit.HitObjectHandle=FActorInstanceHandle(Victim);
     Hit.ImpactPoint=Victim->GetActorLocation();
     Projectile->Impact(Hit);
     Projectile->Impact(Hit);
     TestEqual(TEXT("Only one confirmed hit damages the enemy"),Victim->Health,950.);
     Victim->Destroy();
 }
 TestTrue(TEXT("Ball Lightning has three distinct cast sizes"),
          FMath::IsNearlyEqual(CelestHerbalist::ChargeSize(.2),.28) &&
          FMath::IsNearlyEqual(CelestHerbalist::ChargeSize(.55),.60) &&
          FMath::IsNearlyEqual(CelestHerbalist::ChargeSize(1.),1.));
 {
     auto* Victim = World->SpawnActor<ACelestCreature>(FVector(600, 140, 150), FRotator::ZeroRotator);
     Victim->InitializeCreature(1, 1000, 0, 0);
     auto* Projectile = World->SpawnActor<ACelestSkillProjectile>(FVector(50, 140, 150), FRotator::ZeroRotator);
     Projectile->SourceSkillNumber = CelestDruidVisual::WindSlasher;
     Projectile->HitEffects.bGuaranteedHit = true;
     Projectile->LaunchHoming(Victim->GetActorLocation(), Victim, 50., CelestMagic::AttackRange);
     TestEqual(TEXT("Wind Slasher selects its cosmetic projectile style"),
               Projectile->Flight.VisualStyle, CelestDruidVisual::WindProjectileStyle);
     TestTrue(TEXT("Wind crescent is shown in place of the comet"), Projectile->WindSlasherFlight.IsValid() &&
              !Projectile->Orb->IsVisible());
     TestEqual(TEXT("Wind Slasher uses the direct flight"), Projectile->Flight.Variant, CelestMagic::StraightFlightVariant);
     Projectile->AdvanceHoming(.05);
     TestTrue(TEXT("Wind Slasher advances without a sideways bend"), Projectile->GetActorLocation().Equals(FVector(90,140,150), .01));
     Victim->SetActorLocation(FVector(600,240,150));
     Projectile->AdvanceHoming(.10);
     TestTrue(TEXT("Wind Slasher follows a target that moves"), Projectile->GetActorLocation().Y > 140.);
     FHitResult Hit;
     Hit.HitObjectHandle = FActorInstanceHandle(Victim);
     Hit.ImpactPoint = FVector(560, 140, 150);
     Projectile->Impact(Hit);
     Projectile->Impact(Hit);
     int32 Impacts = 0;
     for (TActorIterator<ACelestDruidSkillVisual> It(World); It; ++It)
         if (It->GetIsReplicated() && It->GetActorLocation().Equals(Hit.ImpactPoint))
             ++Impacts;
     TestEqual(TEXT("Wind Slasher creates one effect at the confirmed hit"), Impacts, 1);
     TestEqual(TEXT("Only the projectile contact damages the creature"), Victim->Health, 950.);
 }

 // The approved crystal uses the ordinary toolbar, cancel, and contact paths.
 State->Character.ClassKey = TEXT("healer");
 State->Skills[0].Number = CelestHealerIce::WaterSphereSkill;
 State->Progress.ToolbarSkills[0].Number = CelestHealerIce::WaterSphereSkill;
 State->Skills[0].ProjectileRanks[0].CastSeconds = .5;
 Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);
 TestEqual(TEXT("The toolbar starts the Water Sphere cast"), Pawn->CastingSkill, CelestHealerIce::WaterSphereSkill);
 // This transient world has no network context. Exercise the client RPC receivers explicitly.
 Pawn->MulticastSkillWindup_Implementation(Target->GetActorLocation(), .5f, true);
 if (auto* Gathering = Pawn->WaterSphereGathering.Get())
 {
     Gathering->UpdateCast(.2);
     TestTrue(TEXT("Gathering uses water and individual droplets"), Gathering->Liquid->IsVisible() &&
         Gathering->Droplets.Num() == 6 && Gathering->Droplets[0]->IsVisible());
     Gathering->UpdateCast(.45);
     TestTrue(TEXT("Cast freezes before release"), Gathering->Crystal->IsVisible() && !Gathering->Liquid->IsVisible());
 }
 else
     AddError(TEXT("Water Sphere did not start its gathering visual"));
 Pawn->CancelSkillCast();
 Pawn->MulticastCancelMagicWindup_Implementation();
 TestFalse(TEXT("Cancellation clears the gathering visual"), Pawn->WaterSphereGathering.IsValid());
 TestEqual(TEXT("Cancelling the sphere preserves mana"), State->Mana.Current, 84.);
 Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);
 Pawn->CompleteSkillCast();
 ACelestSkillProjectile* CrystalShot = nullptr;
 for (TActorIterator<ACelestSkillProjectile> It(World); It; ++It)
     if (It->Flight.VisualStyle == CelestMagic::WaterSphereStyle)
         CrystalShot = *It;
 if (TestNotNull(TEXT("Released Water Sphere uses its crystal projectile"), CrystalShot))
 {
     TestTrue(TEXT("Crystal mesh is visible without the comet"), CrystalShot->WaterCrystal->IsVisible() && !CrystalShot->Orb->IsVisible());
     const double Before = Target->Health;
     FHitResult Hit;
     Hit.HitObjectHandle = FActorInstanceHandle(Target);
     Hit.ImpactPoint = FVector(455,0,150);
     CrystalShot->Impact(Hit);
     CrystalShot->Impact(Hit);
     TestEqual(TEXT("Water Sphere damages the intended target once"), Target->Health, Before - 76.);
     int32 Impacts = 0;
     for (TActorIterator<ACelestWaterSphereVisual> It(World); It; ++It)
     {
         if (It->CastDuration > 0.)
             continue;
         ++Impacts;
         if (!It->HasActorBegunPlay())
             It->DispatchBeginPlay();
         int32 Count = 0;
         for (const UInstancedStaticMeshComponent* Group : It->Fragments)
             Count += Group->GetInstanceCount();
         TestEqual(TEXT("The thirty-two fragments are emitted at the forward contact"), Count, 32);
         TestEqual(TEXT("The shatter is positioned on the contact"), It->GetActorLocation(), Hit.ImpactPoint);
     }
     TestEqual(TEXT("One collision produces one cosmetic shatter"), Impacts, 1);
 }
 if (auto* Gathering = Pawn->WaterSphereGathering.Get())
     Gathering->Destroy();
 State->Mana.Current = 84.;
 State->SkillCooldowns.Pop();
 State->Skills[0].ProjectileRanks[0].CastSeconds = .1;

 // Same path for Ritualist, selected by the authoritative binding and catalog.
 State->Character.ClassKey=TEXT("ritualist");State->Skills[0].Number=232;State->Skills[0].ProjectileRanks[0].BaseDamage=42;State->Skills[0].ProjectileRanks[0].Mana=11;State->Progress.ToolbarSkills[0].Number=232;
 Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);Pawn->CompleteSkillCast();
 for(TActorIterator<ACelestSkillProjectile> It(World);It;++It)if(!It->IsActorBeingDestroyed()){TestEqual(TEXT("Dark pulse uses dark palette"),It->Flight.VisualStyle,uint8(1));TestEqual(TEXT("Dark pulse uses its own base damage"),It->DamageSnapshot,55.);}
 TestEqual(TEXT("Dark pulse has its own cooldown"),State->SkillCooldowns.Num(),2);
 // Inspect the real slot widgets, including restoration after cooldown expiry.
 auto* BP=Cast<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(UCelestItemSlotWidget::StaticClass(),GetTransientPackage(),MakeUniqueObjectName(GetTransientPackage(),UWidgetBlueprint::StaticClass(),TEXT("CooldownSlotFixture")),BPTYPE_Normal,UWidgetBlueprint::StaticClass(),UWidgetBlueprintGeneratedClass::StaticClass()));
 BP->bCanCallInitializedWithoutPlayerContext=true;FKismetEditorUtilities::CompileBlueprint(BP);
 auto* Slot=NewObject<UCelestItemSlotWidget>(GetTransientPackage(),BP->GeneratedClass);Slot->Initialize();const auto SlotSlate=Slot->TakeWidget();Slot->State=State;Slot->SkillNumber=232;
 State->SkillCooldowns.Last().Until=5;Slot->RefreshSkillCooldown();
 TestEqual(TEXT("Cooldown shade permits hit testing through to the draggable slot"),Slot->CooldownShade->GetVisibility(),ESlateVisibility::HitTestInvisible);
 TestEqual(TEXT("Slot displays remaining seconds"),Slot->CooldownLabel->GetText().ToString(),FString(TEXT("5")));
 TestTrue(TEXT("Cooldown progress uses the skill duration"),FMath::IsNearlyEqual(Slot->CooldownProgress->GetPercent(),float(5./12.),.001f));
 TestTrue(TEXT("Cooling skill icon is dimmed"),Slot->SkillIcon->GetRenderOpacity()<1.f);
 State->SkillCooldowns.Last().Until=-1;Slot->RefreshSkillCooldown();
 TestEqual(TEXT("Expiry removes cooldown shade"),Slot->CooldownShade->GetVisibility(),ESlateVisibility::Collapsed);
 TestEqual(TEXT("Ready skill returns to full opacity"),Slot->SkillIcon->GetRenderOpacity(),1.f);
 State->Mana.Current=0;Slot->RefreshSkillCooldown();TestTrue(TEXT("Insufficient mana dims skill independently of cooldown"),Slot->SkillIcon->GetRenderOpacity()<1.f);
 // Regeneration refreshes must retain the Slate tooltip, not just its UWidget.
 // Supply the tooltip directly because this fixture has no local player.
 Slot->SkillTooltip=NewObject<UCelestSkillTooltipWidget>();Slot->SkillTooltip->Initialize();
 Slot->Configure(1,0);
 const auto HoverTooltip=SlotSlate->GetToolTip();
 TestTrue(TEXT("Bound skill installs a Slate tooltip"),HoverTooltip.IsValid());
 for(int32 Update=0;Update<20;++Update)
 {
   State->Mana.Current=Update;Slot->Refresh();
   TestTrue(TEXT("Vital refresh preserves the open skill tooltip"),SlotSlate->GetToolTip()==HoverTooltip);
 }
 Slot->Configure(1,9);
 TestFalse(TEXT("Clearing a binding removes the previous tooltip"),SlotSlate->GetToolTip().IsValid());
 // A newly supplied executable rank needs no native skill-number registration.
 State->Character.ClassKey=TEXT("herbalist");State->Skills[0].Number=16;State->Progress.ToolbarSkills[0].Number=16;
 auto& WaterRank=State->Skills[0].ProjectileRanks[0];WaterRank.BaseDamage=89;WaterRank.Mana=22;WaterRank.CastSeconds=.2;WaterRank.CooldownSeconds=35.8889;
 State->Mana.Current=100;Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);
 TestEqual(TEXT("New single-target skill enters generic cast path"),Pawn->CastingSkill,16);
 Pawn->CompleteSkillCast();TestEqual(TEXT("New skill pays its configured mana exactly once"),State->Mana.Current,78.);
 TestTrue(TEXT("New skill retains unrounded gameplay cooldown"),State->SkillCooldownRemaining(16,World->GetTimeSeconds())>35.88);
 bool FoundWater=false;
 for(TActorIterator<ACelestSkillProjectile> It(World);It;++It)
  if(!It->IsActorBeingDestroyed()&&FMath::IsNearlyEqual(It->DamageSnapshot,89+State->Stats.Get(TEXT("magicalAttack")),1e-8))FoundWater=true;
 TestTrue(TEXT("New skill uses generic base-plus-attack construction"),FoundWater);

 // A cast locks the ground position. Only a target present on release can be hit.
 State->Skills[0].Number=CelestIceLanceV2::Skill;
 State->Progress.ToolbarSkills[0].Number=CelestIceLanceV2::Skill;
 auto& IceRank=State->Skills[0].ProjectileRanks[0];
 IceRank.CastSeconds=.6;
 State->Mana.Current=100;
 const FVector TargetStart=Target->GetActorLocation();
 const double BeforeIce=Target->Health;
 auto ActiveLance=[&]()
 {
     for(TActorIterator<ACelestIceLanceV2Visual> It(World);It;++It)
         if(!It->IsActorBeingDestroyed())
             return *It;
     return static_cast<ACelestIceLanceV2Visual*>(nullptr);
 };
 auto MainSpike=[](ACelestIceLanceV2Visual& Lance)
 {
     TArray<UStaticMeshComponent*> Components;
     Lance.GetComponents(Components);
     UStaticMeshComponent* Main=nullptr;
     for(auto* Part : Components)
         if(Part->GetFName()==TEXT("Shard0"))
             Main=Part;
     return Main;
 };

 Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);
 auto* Frost=ActiveLance();
 if(TestNotNull(TEXT("Ice Lance places a frost formation before release"),Frost))
 {
     auto* Spike=MainSpike(*Frost);
     TestTrue(TEXT("The cast starts with no spike above the frost"),Spike && !Spike->IsVisible());
     Frost->PreviewCast(.9);
     TArray<UStaticMeshComponent*> Parts;
     Frost->GetComponents(Parts);
     const auto* Side = Parts.FindByPredicate([](const auto* Part){return Part->GetFName()==TEXT("Shard1");});
     TestTrue(TEXT("Near release the spike and side crystal have both started growing"),
              Spike && Spike->IsVisible() && Spike->GetRelativeScale3D().Z < .3 &&
              Side && (*Side)->IsVisible() && (*Side)->GetRelativeScale3D().Z < .4);
     if (Spike)
     {
         Frost->PreviewCast(1.);
         const FVector BeforeRelease = Spike->GetRelativeScale3D();
         Frost->PreviewEruption(0.);
         TestEqual(TEXT("The eruption begins at the final cast scale"),Spike->GetRelativeScale3D(),BeforeRelease);
         Frost->PreviewEruption(.34);
         TestEqual(TEXT("The main tip reaches its full size after the eruption"),Spike->GetRelativeScale3D(),FVector::OneVector);
     }
 }
 TestEqual(TEXT("Frost deals no damage during the cast"),Target->Health,BeforeIce);
 Pawn->CancelSkillCast();
 TestNull(TEXT("Cancellation removes the frost"),ActiveLance());
 TestEqual(TEXT("A cancelled cast consumes no mana"),State->Mana.Current,100.);

 Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);
 Frost=ActiveLance();
 const FVector LockedGround=Frost ? Frost->GetActorLocation() : FVector::ZeroVector;
 Target->SetActorLocation(TargetStart+FVector(0,350,0));
 Pawn->CompleteSkillCast();
 TestEqual(TEXT("Moving off the frost avoids all Ice Lance damage"),Target->Health,BeforeIce);
 TestEqual(TEXT("A completed miss still spends mana"),State->Mana.Current,100.-IceRank.Mana);
 TestTrue(TEXT("A completed miss starts cooldown"),State->SkillCooldownRemaining(CelestIceLanceV2::Skill,World->GetTimeSeconds())>0.);
 if(TestNotNull(TEXT("A miss retains the formation"),Frost))
 {
     TestEqual(TEXT("The formation stays at the locked ground"),Frost->GetActorLocation(),LockedGround);
     auto* Spike=MainSpike(*Frost);
     TestTrue(TEXT("The spike erupts on release even on a miss"),Spike && Spike->IsVisible());
     Frost->Destroy();
 }

 State->SkillCooldowns.RemoveAll([](const auto& Entry){return Entry.Number==CelestIceLanceV2::Skill;});
 Target->SetActorLocation(TargetStart);
 Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);
 Pawn->CompleteSkillCast();
 const double ExpectedDamage=IceRank.BaseDamage+State->Stats.Get(TEXT("magicalAttack"));
 TestEqual(TEXT("Ice Lance hits immediately on release"),Target->Health,BeforeIce-ExpectedDamage);
 Pawn->CompleteSkillCast();
 TestEqual(TEXT("Ice Lance resolves damage once"),Target->Health,BeforeIce-ExpectedDamage);
 bool bIceProjectile=false;
 for(TActorIterator<ACelestSkillProjectile> It(World);It;++It)
     bIceProjectile |= It->SourceSkillNumber==CelestIceLanceV2::Skill;
 TestFalse(TEXT("Ice Lance does not spawn any projectile"),bIceProjectile);

 // Physical prototype: genuine short-range hit, no ranged substitute or dash.
 State->Character.ClassKey=TEXT("villian");State->Skills[0].Number=27;State->Progress.ToolbarSkills[0].Number=27;
 FCelestStatValue PhysicalAttack;PhysicalAttack.Key=TEXT("physicalAttack");PhysicalAttack.Value=80;State->Stats.Values.Add(PhysicalAttack);
 auto& MeleeRank=State->Skills[0].ProjectileRanks[0];MeleeRank.BaseDamage=100;MeleeRank.Mana=10;MeleeRank.CastSeconds=.1;MeleeRank.CooldownSeconds=8;MeleeRank.bPhysicalDirect=true;MeleeRank.RangeCentimeters=200;
 State->Mana.Current=100;Target->SetActorLocation(FVector(500,0,150));
 Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);
 TestEqual(TEXT("Physical skill refuses a ranged target without cost"),State->Mana.Current,100.);TestEqual(TEXT("No distant melee cast"),Pawn->CastingSkill,0);
 Target->SetActorLocation(FVector(250,0,150));Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);
 TestEqual(TEXT("Melee can start at exactly two metres from surface"),Pawn->CastingSkill,27);
 Target->SetActorLocation(FVector(300,0,150));Pawn->CompleteSkillCast();
 TestEqual(TEXT("Leaving melee range during cast is free"),State->Mana.Current,100.);
 Target->SetActorLocation(FVector(250,0,150));Target->bUseMonsterArmor=true;Target->MagicalDefense=1e6;
 const double BeforeMelee=Target->Health;
 Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);Pawn->CompleteSkillCast();
 TestEqual(TEXT("Physical hit pays once"),State->Mana.Current,90.);
 TestTrue(TEXT("Physical base plus physical attack uses physical armor, not magical armor"),FMath::IsNearlyEqual(Target->Health,BeforeMelee-162.,1e-4));
 TestEqual(TEXT("Melee prototype does not teleport or dash the caster"),Pawn->GetActorLocation(),FVector(0,0,150));
 // Real drag creation must retain the source slot, never inventory slot zero.
 FCelestItemDefinition ManaDef;ManaDef.Key=TEXT("drag-mana");ManaDef.Name=TEXT("Mana");ManaDef.Thumbnail=TEXT("ItemImages/Originals/mana0.png");ManaDef.Mana=100;ManaDef.StackLimit=500;
 FCelestItemDefinition HealDef=ManaDef;HealDef.Key=TEXT("drag-heal");HealDef.Name=TEXT("Heal");HealDef.Thumbnail=TEXT("ItemImages/Originals/heal0.png");HealDef.Mana=0;HealDef.Health=100;
 auto& Bag=State->Progress.Inventory;Bag.Definitions={ManaDef,HealDef};Bag.Entries.Reset();Bag.StorageEntries.Reset();
 FCelestInventoryEntry First;First.InstanceId=TEXT("first-360");First.DefinitionId=ManaDef.Key;First.Slot=0;First.Amount=360;Bag.Entries.Add(First);
 FCelestInventoryEntry Second=First;Second.InstanceId=TEXT("second-20");Second.DefinitionId=HealDef.Key;Second.Slot=9;Second.Amount=20;Bag.Entries.Add(Second);
 FCelestInventoryEntry Stored=Second;Stored.InstanceId=TEXT("stored-140");Stored.Slot=14;Stored.Amount=140;Bag.StorageEntries.Add(Stored);Bag.Toolbar[4]=Second.InstanceId;
 auto CheckDrag=[&](int32 Bar,int32 Index,const FString& ExpectedCount,bool bSkill)
 {
     // No owning local player exists in this headless fixture, so configure the
     // skill appearance directly rather than constructing its unrelated tooltip.
     if(bSkill){Slot->Bar=Bar;Slot->Index=Index;Slot->SkillNumber=27;Slot->InstanceId.Empty();Slot->Label->SetText(FText::GetEmpty());Slot->SkillIcon->SetBrushFromTexture(CelestSkillIcon(27));Slot->SkillIcon->SetVisibility(ESlateVisibility::HitTestInvisible);}
     else Slot->Configure(Bar,Index);
     UDragDropOperation* Operation=nullptr;
     Slot->NativeOnDragDetected(FGeometry(),FPointerEvent(),Operation);
     if(!TestNotNull(TEXT("Nonempty source creates drag"),Operation))return;
     auto* Visual=Cast<USizeBox>(Operation->DefaultDragVisual);if(!TestNotNull(TEXT("Drag is a stateless size box, never another inventory widget"),Visual))return;
     Visual->TakeWidget();auto* Frame=Cast<UBorder>(Visual->GetChildAt(0));auto* Overlay=Frame?Cast<UOverlay>(Frame->GetChildAt(0)):nullptr;
     if(!TestNotNull(TEXT("Preview contains icon and amount overlay"),Overlay))return;
     auto* Image=Cast<UImage>(Overlay->GetChildAt(0));auto* Count=Cast<UTextBlock>(Overlay->GetChildAt(1));
     TestEqual(TEXT("Preview copies source icon resource"),Image->GetBrush().GetResourceObject(),Slot->SkillIcon->GetBrush().GetResourceObject());
     TestEqual(TEXT("Preview copies the actual source count, never 360 from slot zero"),Count->GetText().ToString(),ExpectedCount);
     TestEqual(TEXT("Preview retains skill or item payload"),Cast<UCelestItemDragOperation>(Operation)->SkillNumber,bSkill?27:0);
     Bag.Entries[0].Amount=499;State->StatsChanged.Broadcast();Visual->TakeWidget();
     TestEqual(TEXT("Inventory updates cannot overwrite an existing drag preview"),Count->GetText().ToString(),ExpectedCount);
 };
 CheckDrag(-1,9,TEXT("20"),false);CheckDrag(-2,14,TEXT("140"),false);CheckDrag(0,4,TEXT("20"),false);CheckDrag(1,0,TEXT(""),true);
 Slot->Configure(-1,9);auto* ItemInfo=Slot->GetToolTip();
 TestNotNull(TEXT("Inventory item has an actual hover information card"),ItemInfo);
 TestTrue(TEXT("Item information includes its real name"),Slot->GetToolTipText().ToString().Contains(HealDef.Name));
 Slot->Refresh();Slot->Refresh();
 TestEqual(TEXT("Repeated inventory refresh never clears an unchanged item tooltip"),Slot->GetToolTip(),ItemInfo);
 FCelestItemDefinition QuestItem=HealDef;QuestItem.Key=TEXT("quest-tail");QuestItem.Name=TEXT("Wolfschwanz");QuestItem.Health=0;QuestItem.bQuestItem=true;QuestItem.bSellable=false;QuestItem.SellPrice=0;Bag.Definitions.Add(QuestItem);
 FCelestInventoryEntry QuestEntry=Second;QuestEntry.InstanceId=TEXT("quest-info");QuestEntry.DefinitionId=QuestItem.Key;QuestEntry.Slot=12;QuestEntry.Amount=3;Bag.Entries.Add(QuestEntry);
 Slot->Configure(-1,12);const FString QuestInfo=Slot->GetToolTipText().ToString();
 TestTrue(TEXT("Quest card names the actual quest item"),QuestInfo.Contains(TEXT("Wolfschwanz")));
 TestTrue(TEXT("Quest card identifies its type and sale restriction"),QuestInfo.Contains(TEXT("Questgegenstand"))&&QuestInfo.Contains(TEXT("Nicht verkaufbar")));
 TestFalse(TEXT("Nonconsumable quest item does not show fake zero healing or mana"),QuestInfo.Contains(TEXT("Stellt 0")));
 Slot->Configure(-1,63);TestNull(TEXT("Empty inventory slot removes the previous item's card"),Slot->GetToolTip());
 World->DestroyWorld(false);return true;
}
#endif
