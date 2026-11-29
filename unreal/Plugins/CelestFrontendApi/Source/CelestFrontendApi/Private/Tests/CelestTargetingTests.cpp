#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestTargeting.h"
#include "CelestCombatRange.h"
#include "CelestPlayerController.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestResourceNode.h"
#include "CelestItemSlotWidget.h"
#include "GameFramework/PlayerInput.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestTargetingTest,"Celest.Targeting.Approach",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestTargetingTest::RunTest(const FString&)
{
    using namespace CelestTargeting;
    TestEqual(TEXT("Initial Tab uses first ranked candidate"),NextIndex(INDEX_NONE,3),0);
    TestEqual(TEXT("Tab advances to the next enemy"),NextIndex(0,3),1);
    TestEqual(TEXT("Tab after the final enemy clears selection"),NextIndex(2,3),INDEX_NONE);
    TestEqual(TEXT("Repeated Tab clears the only candidate"),NextIndex(0,1),INDEX_NONE);
    TestEqual(TEXT("No candidates clears selection"),NextIndex(0,0),INDEX_NONE);
    TestTrue(TEXT("Screen centre takes priority"),CenterScore({500,400},1000,800)<CenterScore({100,400},1000,800));
    TestFalse(TEXT("Targets outside the viewport are excluded"),InsideViewport({1001,400},1000,800));
    auto* W=UWorld::CreateWorld(EWorldType::Game,false);
    W->TimeSeconds=10; // Controlled clock: settlement and timeout cases need no real waits.
    auto* C=W->SpawnActor<ACelestCharacter>(FVector(0,0,100),FRotator::ZeroRotator);
    auto* PC=W->SpawnActor<ACelestPlayerController>();auto* S=W->SpawnActor<ACelestPlayerState>();PC->SetPlayerState(S);PC->Possess(C);C->SetPlayerState(S);
    PC->bEnteredGame=true;PC->PlayerInput=NewObject<UPlayerInput>(PC);
    S->bCharacterLoaded=true;S->Health=CelestStats::ClampVital(100,100);S->Mana=CelestStats::ClampVital(100,100);S->Progress.Level=1;
    FCelestStatValue Accuracy;Accuracy.Key=TEXT("accuracy");Accuracy.Value=350;S->Stats.Values.Add(Accuracy);
    auto* FloorActor=W->SpawnActor<AActor>();auto* Floor=NewObject<UBoxComponent>(FloorActor);FloorActor->SetRootComponent(Floor);
    Floor->InitBoxExtent({3000,3000,10});Floor->SetCollisionProfileName(TEXT("BlockAll"));Floor->RegisterComponent();
    C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    TestFalse(TEXT("Approach fixture starts grounded"),C->GetCharacterMovement()->IsFalling());
    auto* T=W->SpawnActor<ACelestCreature>(FVector(1000,0,100),FRotator::ZeroRotator);T->InitializeCreature(1,1000,0,0);
    FCelestSkillSummary Luminos;
    Luminos.Number = 231;
    Luminos.Type = TEXT("skill");
    Luminos.bLearnedLevelKnown = true;
    Luminos.LearnedLevel = 1;
    FCelestProjectileRank LuminosRank;
    LuminosRank.RangeCentimeters = 1000.;
    LuminosRank.BaseDamage = 10.;
    LuminosRank.CastSeconds = .1;
    LuminosRank.Mana = 3.;
    Luminos.ProjectileRanks.Add(LuminosRank);
    S->Skills.Add(Luminos);
    FCelestToolbarSkill LuminosSlot;
    LuminosSlot.Number = 231;
    LuminosSlot.Bar = 1;
    LuminosSlot.Index = 1;
    S->Progress.ToolbarSkills.Add(LuminosSlot);
    C->GetCharacterMovement()->Velocity = FVector(160., 0., 0.);
    PC->RequestActivateSkill(1, 1);
    TestEqual(TEXT("The ordinary toolbar starts Luminos while walking without a selected target"), C->CastingSkill, 231);
    TestNull(TEXT("Free Luminos leaves the selection empty"), PC->TrainingTarget.Get());
    C->Tick(.05f);
    TestEqual(TEXT("Ordinary ground movement does not interrupt the Luminos cast"), C->CastingSkill, 231);
    C->CompleteSkillCast();
    TestEqual(TEXT("A walking Luminus cast reaches the usual resource payment"), S->Mana.Current, 97.);
    C->GetCharacterMovement()->Velocity = FVector::ZeroVector;
    S->Mana = CelestStats::ClampVital(100., 100.);
    S->SkillCooldowns.Reset();
    S->Skills.Reset();
    S->Progress.ToolbarSkills.Reset();
    PC->SetTrainingTarget(T);
    FCelestSkillSummary Skill;Skill.Number=11;Skill.bLearnedLevelKnown=true;Skill.LearnedLevel=1;
    FCelestProjectileRank Rank;Rank.bPhysicalDirect=true;Rank.RangeCentimeters=200;Rank.Mana=5;Rank.BaseDamage=10;Rank.CastSeconds=.5;Rank.CooldownSeconds=5;
    Skill.ProjectileRanks.Add(Rank);S->Skills.Add(Skill);FCelestToolbarSkill Binding;Binding.Number=11;Binding.Bar=1;Binding.Index=0;S->Progress.ToolbarSkills.Add(Binding);
    PC->RequestActivateSkill(1,0);
    TestEqual(TEXT("Out-of-range melee queues exactly its selected target"),PC->ApproachTarget.Get(),T);
    TestEqual(TEXT("Approaching does not spend mana"),S->Mana.Current,100.);
    TestEqual(TEXT("Approaching starts no cooldown"),S->SkillCooldowns.Num(),0);
    PC->TickAttackApproach();TestTrue(TEXT("Approach uses normal movement input"),!C->GetPendingMovementInputVector().IsNearlyZero());
    PC->PlayerInput->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,EKeys::W,IE_Pressed,FPlatformTime::Cycles64()));
    PC->PlayerInput->ProcessInputStack({},.01f,false);
    TestTrue(TEXT("Fixture processes held movement key"),PC->HasManualMovementInput());
    PC->TickAttackApproach();TestEqual(TEXT("Manual movement cancels pending attack"),PC->ApproachRange,0.);
    TestEqual(TEXT("Manual movement preserves target"),PC->TrainingTarget.Get(),T);
    PC->PlayerInput->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,EKeys::W,IE_Released,FPlatformTime::Cycles64()));
    PC->PlayerInput->ProcessInputStack({},.01f,false);
    PC->QueueAttackApproach(T,200,1,0,11);PC->ApproachProgress=W->GetTimeSeconds()-StuckSeconds-1;
    PC->TickAttackApproach();TestEqual(TEXT("Blocked/stuck movement cancels without spending"),PC->ApproachRange,0.);
    TestEqual(TEXT("Stuck movement remains free"),S->Mana.Current,100.);
    PC->QueueAttackApproach(T,200,1,0,11);PC->EscapeCombat();
    TestEqual(TEXT("First Escape cancels approach but retains target"),PC->TrainingTarget.Get(),T);
    PC->EscapeCombat();TestNull(TEXT("Second Escape clears target"),PC->TrainingTarget.Get());
    PC->SetTrainingTarget(T);PC->RequestActivateSkill(1,0);C->SetActorLocation({800,0,100});
    TestEqual(TEXT("Arrival case has a queued attack"),PC->ApproachRange,200.);
    TestTrue(TEXT("Arrival target passes authoritative range check"),C->ValidateSkillTarget(T,200));
    PC->ApproachSettled=W->GetTimeSeconds()-SettleSeconds-1;PC->TickAttackApproach();
    TestEqual(TEXT("Arrival consumes the pending command"),PC->ApproachRange,0.);
    TestEqual(TEXT("Arrival starts configured skill"),C->CastingSkill,11);
    TestEqual(TEXT("Cast windup is still free"),S->Mana.Current,100.);
    C->GetCharacterMovement()->Velocity={100,0,0};
    PC->RequestActivateSkill(1,0);
    TestEqual(TEXT("Repeated key during moving cast cannot restart approach"),PC->ApproachRange,0.);
    TestEqual(TEXT("Repeated key preserves original active cast"),C->CastingSkill,11);
    TestEqual(TEXT("Repeated key spends no additional mana"),S->Mana.Current,100.);
    C->GetCharacterMovement()->Velocity=FVector::ZeroVector;
    C->CompleteSkillCast();TestEqual(TEXT("Release spends mana exactly once"),S->Mana.Current,95.);
    TestEqual(TEXT("Release starts one cooldown"),S->SkillCooldowns.Num(),1);
    TestTrue(TEXT("Successful toolbar release arms follow-up against the skill target"),
        C->AutoAttack.bEnabled && C->AutoAttackTarget.Get()==T);
    TestTrue(TEXT("A follow-up respects the half-second recovery"),C->AutoAttack.SkillUntil>=W->GetTimeSeconds()+.5);
    C->GetCharacterMovement()->Velocity=FVector(100,0,0);
    C->Tick(.01f);
    C->GetCharacterMovement()->Velocity=FVector::ZeroVector;
    C->Tick(.01f);
    TestFalse(TEXT("Stepping away then stopping cannot resume autoattack"),C->AutoAttack.bEnabled);

    T->SetActorLocation({2350,0,100});C->SetActorLocation({800,0,100});
    TestTrue(TEXT("Target surface is selectable at exactly fifteen metres"),CelestCombatRange::VisibleWithin(C,T,AcquireRange));
    T->SetActorLocation({2351,0,100});TestFalse(TEXT("Beyond fifteen metres cannot be newly selected"),CelestCombatRange::VisibleWithin(C,T,AcquireRange));
    TestTrue(TEXT("Existing target remains within twenty-metre retention band"),CelestCombatRange::VisibleWithin(C,T,ReleaseRange));
    auto* Slot=NewObject<UCelestItemSlotWidget>();Slot->Bar=1;Slot->SkillNumber=11;
    const FPointerEvent DoubleClick(0,FVector2D::ZeroVector,FVector2D::ZeroVector,TSet<FKey>{EKeys::LeftMouseButton},EKeys::LeftMouseButton,0,FModifierKeysState());
    TestTrue(TEXT("Toolbar skill double-click is consumed before world targeting"),Slot->NativeOnMouseButtonDoubleClick(FGeometry(),DoubleClick).IsEventHandled());
    TestEqual(TEXT("Skill double-click retains current target"),PC->TrainingTarget.Get(),T);
    PC->QueueAttackApproach(T,200,1,0,11);T->bDead=true;PC->TickAttackApproach();
    TestEqual(TEXT("A dead target cancels approach"),PC->ApproachRange,0.);
    TestEqual(TEXT("Target loss spends no extra mana"),S->Mana.Current,95.);
    // Input, approach and authoritative release must agree on passive-adjusted costs.
    T->bDead=false;T->SetActorLocation({1000,0,100});C->SetActorLocation({0,0,100});
    S->SkillCooldowns.Reset();S->Skills[0].ProjectileRanks[0].Mana=159;
    S->Mana=CelestStats::ClampVital(155,1000);
    FCelestSkillSummary Passive;Passive.Number=254;Passive.Type=TEXT("passive");Passive.LearnedLevel=1;Passive.bLearnedLevelKnown=true;
    FCelestTargetedModifierRank PassiveRank;FCelestTargetedModifier Discount;Discount.Kind=TEXT("manaFraction");Discount.SkillNumber=0;Discount.Value=.03;PassiveRank.Effects.Add(Discount);Passive.TargetedModifierRanks.Add(PassiveRank);S->Skills.Add(Passive);
    PC->SetTrainingTarget(T);PC->RequestActivateSkill(1,0);
    TestEqual(TEXT("155 mana permits toolbar request for discounted 159 base cost"),PC->ApproachRange,200.);
    PC->TickAttackApproach();TestEqual(TEXT("Approach preserves affordable discounted skill"),PC->ApproachRange,200.);
    C->SetActorLocation({800,0,100});PC->ApproachSettled=W->GetTimeSeconds()-SettleSeconds-1;PC->TickAttackApproach();
    TestEqual(TEXT("Discounted request reaches authoritative cast"),C->CastingSkill,11);
    C->CompleteSkillCast();TestTrue(TEXT("Release charges 154.23 exactly once"),FMath::IsNearlyEqual(S->Mana.Current,.77,1e-6));
    S->RefreshModifiedSkillNames();S->Skills[0].TargetedModifierRanks.Reset();S->Skills.Pop();S->SetRole(ROLE_SimulatedProxy);
    S->Mana.Current=155;TestTrue(TEXT("Client display modifier alone supports affordability"),S->CanAffordSkillMana(159,11));
    S->Mana.Current=154;TestFalse(TEXT("Client still rejects insufficient effective mana"),S->CanAffordSkillMana(159,11));
    S->SetRole(ROLE_Authority);
    S->Character.ClassKey = TEXT("adventurer");
    T->SetActorLocation({1000,0,100});
    C->SetActorLocation({0,0,100});
    PC->SetTrainingTarget(T);
    C->BowPresentation = 0;
    C->PreviousDrawPresentation = 0;
    C->ConsumeMovementInputVector();
    PC->StopPlayerAttack();
    TestFalse(TEXT("Right click while idle never initiates combat"),C->AutoAttack.bEnabled || PC->ApproachRange>0);
    PC->QueueAttackApproach(T,200,-1,-1,0,true);
    PC->TickAttackApproach();
    TestTrue(TEXT("Autoattack waits in place while the Abenteurer is stowed"),
        PC->bApproachAuto && C->GetPendingMovementInputVector().IsNearlyZero());

    C->BowPresentation = 2;
    PC->TickAttackApproach();
    TestTrue(TEXT("Ready replication alone does not start moving before draw evaluation"),
        C->GetPendingMovementInputVector().IsNearlyZero());

    C->PreviousDrawPresentation = 2;
    PC->TickAttackApproach();
    TestFalse(TEXT("Approach moves after weapon draw evaluation has finished"),
        C->GetPendingMovementInputVector().IsNearlyZero());
    // Resource targeting uses the camera direction and radial arrival, from every side.
    PC->CancelAttackApproach();
    T->SetActorEnableCollision(false);
    auto* Resource=W->SpawnActor<ACelestResourceNode>(FVector(800,0,10),FRotator::ZeroRotator);
    Resource->Configure(1);
    const FVector Directions[]={FVector(1,0,0),FVector(-1,0,0),FVector(0,1,0),FVector(0,-1,0)};
    for(const FVector& Side:Directions)
    {
        C->SetActorLocation(Resource->GetActorLocation()+Side*600.+FVector(0,0,90));
        C->ConsumeMovementInputVector();C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        const FVector Toward=(Resource->InteractionPoint()-C->GetActorLocation()).GetSafeNormal();
        PC->SetControlRotation(Toward.Rotation());
        TestEqual(TEXT("Looking at a resource acquires it from every side"),PC->FindGatherResource(),Resource);
        TestNull(TEXT("Looking away never advertises F for that resource"),ACelestResourceNode::InView(C,-Toward));
        PC->QueueResourceApproach(Resource);
        TestTrue(TEXT("F queues automatic gathering instead of an out-of-range request"),PC->bResourceApproachActive);
        TestTrue(TEXT("Movement approaches from the current side instead of a fixed point"),
            FVector::DotProduct(C->GetPendingMovementInputVector().GetSafeNormal2D(),-Side)>.999);
        C->SetActorLocation(Resource->GetActorLocation()+Side*150.+FVector(0,0,90));
        TestTrue(TEXT("The entire ring around a resource is gatherable"),Resource->CanGather(C));
        PC->TickResourceApproach();
        TestTrue(TEXT("Arrival stops movement before issuing the harvest request"),C->GetPendingMovementInputVector().IsNearlyZero());
        W->TimeSeconds+=.25;PC->TickResourceApproach();
        TestFalse(TEXT("Arrival issues at most one gathering request"),PC->bResourceApproachActive);
    }
    C->SetActorLocation({0,0,100});PC->SetControlRotation(FRotator::ZeroRotator);
    auto* ResourceWall=W->SpawnActor<AActor>();auto* ResourceWallBox=NewObject<UBoxComponent>(ResourceWall);
    ResourceWall->SetRootComponent(ResourceWallBox);ResourceWallBox->InitBoxExtent(FVector(30,100,100));
    ResourceWallBox->SetCollisionProfileName(TEXT("BlockAll"));ResourceWallBox->RegisterComponent();ResourceWall->SetActorLocation({400,0,100});
    TestNull(TEXT("Occluded resources never advertise the F action"),PC->FindGatherResource());
    PC->QueueResourceApproach(Resource);
    TestFalse(TEXT("A wall cannot start an impossible gathering approach"),PC->bResourceApproachActive);
    ResourceWall->Destroy();
    PC->QueueResourceApproach(Resource);
    PC->PlayerInput->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,EKeys::W,IE_Pressed,FPlatformTime::Cycles64()));
    PC->PlayerInput->ProcessInputStack({},.01f,false);PC->TickResourceApproach();
    TestFalse(TEXT("Manual walking cancels automatic resource movement"),PC->bResourceApproachActive);
    PC->PlayerInput->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,EKeys::W,IE_Released,FPlatformTime::Cycles64()));
    PC->PlayerInput->ProcessInputStack({},.01f,false);
    PC->QueueResourceApproach(Resource);PC->EscapeCombat();
    TestFalse(TEXT("Escape cancels gathering without collecting"),PC->bResourceApproachActive);
    PC->QueueResourceApproach(Resource);PC->ResourceApproachProgress=W->GetTimeSeconds()-StuckSeconds-1.;
    PC->TickResourceApproach();TestFalse(TEXT("Blocked walking cancels instead of running forever"),PC->bResourceApproachActive);
    PC->QueueResourceApproach(Resource);Resource->Claim();PC->TickResourceApproach();
    TestFalse(TEXT("Another player's harvest cancels the pending approach"),PC->bResourceApproachActive);
    Resource->Destroy();
    W->DestroyWorld(false);return true;
}
#endif
