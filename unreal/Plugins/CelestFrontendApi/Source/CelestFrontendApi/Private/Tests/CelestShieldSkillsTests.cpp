#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestShieldAnimation.h"
#include "CelestBreakerVisual.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestPlayTypes.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Engine/SkeletalMesh.h"
#include "Components/StaticMeshComponent.h"
#include "CelestKnightWeapons.h"
#include "CelestKnightPose.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestShieldSkillsTest,"Celest.ShieldSkills.Execution",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestShieldSkillsTest::RunTest(const FString&)
{
    auto* W=UWorld::CreateWorld(EWorldType::Game,false);W->TimeSeconds=10;
    auto* Ground=W->SpawnActor<AActor>();auto* Floor=NewObject<UBoxComponent>(Ground);Ground->SetRootComponent(Floor);
    Floor->InitBoxExtent({3000,3000,10});Floor->SetCollisionProfileName(TEXT("BlockAll"));Floor->RegisterComponent();Ground->SetActorLocation({0,0,-10});
    auto* C=W->SpawnActor<ACelestCharacter>(FVector(0,0,96),FRotator::ZeroRotator);
    const double GroundedZ=C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.15;
    C->SetActorLocation({0,0,GroundedZ});
    auto* PC=W->SpawnActor<ACelestPlayerController>();auto* S=W->SpawnActor<ACelestPlayerState>();PC->SetPlayerState(S);PC->Possess(C);C->SetPlayerState(S);
    S->bCharacterLoaded=true;S->Character.ClassKey=TEXT("knight");S->Health=CelestStats::ClampVital(1000,1000);S->Mana=CelestStats::ClampVital(10000,10000);
    for(const auto& P:TArray<TPair<FName,double>>{{TEXT("accuracy"),350},{TEXT("penetration"),350},{TEXT("physicalAttack"),80}})
    {FCelestStatValue V;V.Key=P.Key;V.Value=P.Value;S->Stats.Values.Add(V);}
    auto* Target=W->SpawnActor<ACelestCreature>(FVector(250,0,GroundedZ),FRotator::ZeroRotator);Target->InitializeCreature(1,100000,0,0);
    FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;
    if(!FParse::Value(FCommandLine::Get(),TEXT("CelestShieldFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases))
    {AddError(TEXT("Missing real shield backend fixtures"));W->DestroyWorld(false);return false;}
    TestEqual(TEXT("Five real knight skills supplied"),Cases.Num(),5);
    for(const auto& Case:Cases)
    {
        FString Json;auto Writer=TJsonWriterFactory<>::Create(&Json);FJsonSerializer::Serialize(Case->AsObject().ToSharedRef(),Writer);
        FCelestAdmission Admission;
        if(!TestTrue(TEXT("Real shield admission parses"),CelestPlayProtocol::ParseAdmission(Json,Admission)))continue;
        const auto& Skill=Admission.Skills[0];S->Skills={Skill};S->Progress.ToolbarSkills=Admission.State.ToolbarSkills;S->SkillCooldowns.Reset();S->Mana.Current=10000;
        const auto& Rank=Skill.ProjectileRanks[Skill.LearnedLevel-1];
        TestTrue(TEXT("Shield ranks use physical damage"),Rank.bPhysicalDirect);
        C->SetActorLocation({0,0,GroundedZ});C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);C->GetCharacterMovement()->StopMovementImmediately();Target->SetActorLocation({250,0,GroundedZ});
        const double HP=Target->Health;
        C->ServerCastToolbarSkill_Implementation(1,0,Target);
        if(Rank.CastSeconds>0)
        {
            TestEqual(TEXT("Cast time is a separate delay before animation"),C->Shield.Phase,uint8(4));
            TestTrue(TEXT("Delay uses the configured cast time"),FMath::IsNearlyEqual(W->GetTimerManager().GetTimerRemaining(C->CastAction.Timer),Rank.CastSeconds,.001));
            TestEqual(TEXT("No damage during delay"),Target->Health,HP);
            C->BeginShieldAnimation();
        }
        TestTrue(TEXT("Authored animation starts its own timer"),FMath::IsNearlyEqual(W->GetTimerManager().GetTimerRemaining(C->CastAction.Timer),Rank.bCharge?.4:CelestShieldAnimation::ContactSeconds(Skill.Number),.001));
        if(!Rank.bCharge)
        {
            if(Skill.Number==19){C->CastAction.AttackRank.HitEffects.bGuaranteedHit=true;C->CastAction.AttackRank.HitEffects.bGuaranteedCritical=true;}
            TestEqual(TEXT("Ordinary shield hit is pending during windup"),C->Shield.Phase,uint8(3));
            TestEqual(TEXT("No damage before contact"),Target->Health,HP);TestEqual(TEXT("No cost before contact"),S->Mana.Current,10000.);
            C->CompleteShieldImpact();TestTrue(TEXT("Stationary shield attack damages at contact"),Target->Health<HP);
            TestEqual(TEXT("Stationary attack pays once"),S->Mana.Current,10000.-Rank.Mana);
            const double After=Target->Health;C->CompleteShieldImpact();TestEqual(TEXT("Duplicate contact cannot damage again"),Target->Health,After);
            if(Skill.Number==19)
            {
                const double First=HP-After;
                TestTrue(TEXT("First contact schedules second contact"),C->Shield.ComboNext==2);
                C->CompleteSkillCast();TestEqual(TEXT("Generic completion cannot pay or hit again"),Target->Health,After);
                C->ReleaseShieldComboHit();const double Second=After-Target->Health;
                const double BeforeFinal=Target->Health;C->ReleaseShieldComboHit();const double Third=BeforeFinal-Target->Health;
                TestTrue(TEXT("Breaker damage is medium, small, large"),Second<First&&First<Third);
                TestTrue(TEXT("Second contact has 20/30 of first damage"),FMath::IsNearlyEqual(Second,First*2./3.,.01));
                TestTrue(TEXT("Finisher has 50/30 of first damage"),FMath::IsNearlyEqual(Third,First*5./3.,.01));
                TestEqual(TEXT("All three contacts pay only once"),S->Mana.Current,10000.-Rank.Mana);
                TestEqual(TEXT("Finisher clears casting state"),C->CastingSkill,0);
                const double Finished=Target->Health;C->ReleaseShieldComboHit();TestEqual(TEXT("No fourth contact"),Target->Health,Finished);
                S->SkillCooldowns.Reset();S->Mana.Current=10000.;
                C->ServerCastToolbarSkill_Implementation(1,0,Target);C->BeginShieldAnimation();C->CompleteShieldImpact();
                const double Partial=Target->Health, PaidMana=S->Mana.Current;
                Target->SetActorLocation({1500,0,GroundedZ});C->ReleaseShieldComboHit();
                TestEqual(TEXT("Out of range cancels remaining contacts"),Target->Health,Partial);
                TestEqual(TEXT("Interrupted combo does not repay"),S->Mana.Current,PaidMana);
                TestFalse(TEXT("Interrupted combo clears shield action"),C->Shield.bActive);
            }
            TestEqual(TEXT("Stationary attack does not move player"),C->GetActorLocation(),FVector(0,0,GroundedZ));
        }
        else
        {
            C->CancelSkillCast();
            uint64 TimerFrame=GFrameCounter+100;
            for(double Delay:{0.,.1,.6})
            {
                auto TimedRank=Rank;TimedRank.CastSeconds=Delay;
                C->StartShieldSkillCast(Skill,TimedRank,Target);
                TestEqual(TEXT("Zero delay starts immediately; positive delay waits"),C->Shield.Phase,uint8(Delay>0?4:1));
                if(Delay>0)
                {
                    {TGuardValue<uint64> Frame(GFrameCounter,TimerFrame++);W->GetTimerManager().Tick(0.f);}
                    {TGuardValue<uint64> Frame(GFrameCounter,TimerFrame++);W->GetTimerManager().Tick(float(Delay+.001));}
                }
                TestEqual(TEXT("Delay timer starts preparation, not a hit or charge"),C->Shield.Phase,uint8(1));
                TestTrue(TEXT("Preparation duration is independent of cast delay"),FMath::IsNearlyEqual(W->GetTimerManager().GetTimerRemaining(C->CastAction.Timer),.4,.001));
                TestEqual(TEXT("No damage before authored contact"),Target->Health,HP);
                C->CancelSkillCast();
            }
            C->CancelSkillCast();S->SkillCooldowns.Reset();Target->SetActorLocation({550,0,GroundedZ});
            C->ServerCastToolbarSkill_Implementation(1,0,Target);TestTrue(TEXT("Charge starts within five metre surface range"),C->Shield.bActive);
            C->BeginShieldAnimation();C->BeginShieldCharge();TestEqual(TEXT("Charge enters movement phase"),C->Shield.Phase,uint8(2));
            TestTrue(TEXT("Movement uses CharacterMovement root motion source"),C->Shield.RootMotionId!=0&&C->GetCharacterMovement()->GetRootMotionSourceByID(C->Shield.RootMotionId).IsValid());
            TestEqual(TEXT("Still no damage or remote melee hit during movement"),Target->Health,HP);
            const uint16 MotionId=C->Shield.RootMotionId;C->CancelSkillCast();
            TestFalse(TEXT("Cancel clears pending charge"),C->Shield.bActive);TestEqual(TEXT("Cancel before contact is free"),S->Mana.Current,10000.);
            const auto Cancelled=C->GetCharacterMovement()->GetRootMotionSourceByID(MotionId);
            TestTrue(TEXT("Cancel removes or marks root motion for removal"),!Cancelled.IsValid()||Cancelled->Status.HasFlag(ERootMotionSourceStatusFlags::MarkedForRemoval));
            C->ServerCastToolbarSkill_Implementation(1,0,Target);
            const FVector OldGoal=C->Shield.Goal;
            Target->SetActorLocation({420,0,GroundedZ});C->BeginShieldAnimation();C->BeginShieldCharge();
            TestEqual(TEXT("Enemy approaching during preparation does not block charge into stale goal"),C->Shield.Phase,uint8(2));
            TestTrue(TEXT("Charge destination refreshes before movement"),C->Shield.Goal.X<OldGoal.X-100);
            C->CancelSkillCast();Target->SetActorLocation({550,0,GroundedZ});
            C->ServerCastToolbarSkill_Implementation(1,0,Target);C->BeginShieldAnimation();C->BeginShieldCharge();
            // Exercise the actual movement source through CharacterMovement ticks.
            PC->UnPossess();C->SetPlayerState(S);C->GetCharacterMovement()->bRunPhysicsWithNoController=true;
            for(int32 I=0;I<80&&C->Shield.Phase==2;++I)
            {W->TimeSeconds+=.016;C->GetCharacterMovement()->TickComponent(.016f,LEVELTICK_All,nullptr);C->TickShieldCharge();}
            PC->Possess(C);C->SetPlayerState(S);
            AddInfo(FString::Printf(TEXT("Charge physics result: skill=%d phase=%d position=%s mode=%d"),Skill.Number,int32(C->Shield.Phase),*C->GetActorLocation().ToString(),int32(C->GetCharacterMovement()->MovementMode)));
            TestTrue(TEXT("Charge really advances toward target"),C->GetActorLocation().X>100);
            TestEqual(TEXT("Arrival switches to finish, not distant damage"),C->Shield.Phase,uint8(3));
            TestEqual(TEXT("No damage before finish contact"),Target->Health,HP);
            C->CompleteShieldImpact();TestTrue(TEXT("Charge damages once at destination"),Target->Health<HP);
            TestEqual(TEXT("Charge pays configured mana once"),S->Mana.Current,10000.-Rank.Mana);
            const double After=Target->Health;C->CompleteShieldImpact();TestEqual(TEXT("Repeated finish cannot hit twice"),Target->Health,After);
            C->CancelSkillCast();S->SkillCooldowns.Reset();S->Mana.Current=10000;C->SetActorLocation({0,0,GroundedZ});C->GetCharacterMovement()->StopMovementImmediately();
            Target->SetActorLocation({700,0,GroundedZ});C->ServerCastToolbarSkill_Implementation(1,0,Target);TestFalse(TEXT("Charge cannot start beyond acquisition range"),C->Shield.bActive);
            Target->SetActorLocation({550,0,GroundedZ});C->ServerCastToolbarSkill_Implementation(1,0,Target);C->BeginShieldAnimation();C->BeginShieldCharge();Target->bDead=true;C->TickShieldCharge();
            TestFalse(TEXT("Target death cancels movement"),C->Shield.bActive);Target->bDead=false;
            // A pit and an occluding wall must not be bypassed by charge movement.
            Floor->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->ServerCastToolbarSkill_Implementation(1,0,Target);TestFalse(TEXT("Missing ground rejects charge"),C->Shield.bActive);Floor->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            auto* WallActor=W->SpawnActor<AActor>();auto* Wall=NewObject<UBoxComponent>(WallActor);WallActor->SetRootComponent(Wall);Wall->InitBoxExtent({15,150,150});Wall->SetCollisionProfileName(TEXT("BlockAll"));Wall->RegisterComponent();WallActor->SetActorLocation({220,0,100});
            C->ServerCastToolbarSkill_Implementation(1,0,Target);TestFalse(TEXT("Wall prevents charge and damage"),C->Shield.bActive);WallActor->Destroy();
        }
        C->CancelSkillCast();
    }
    auto* Mesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
    for(const TCHAR* Name:{TEXT("A_Knight_094_Schildstoss_Quinn"),TEXT("A_ShieldStorm_Start_Quinn"),TEXT("A_ShieldStorm_Run_Quinn"),TEXT("A_ShieldStorm_Finish_Quinn")})
    {
        const FString Asset=FString::Printf(TEXT("/Game/Combat/Animations/Shield/%s.%s"),Name,Name);auto* Clip=LoadObject<UAnimSequence>(nullptr,*Asset);
        if(TestNotNull(TEXT("Bound shield clip loads"),Clip)&&Mesh)TestEqual(TEXT("Clip is retargeted to player skeleton"),Clip->GetSkeleton(),Mesh->GetSkeleton());
    }
    for(const TCHAR* Name:{TEXT("A_Knight_019_Ruestungsbrecher_Quinn"),TEXT("A_Knight_055_BrecherDesGeistes_Quinn")})
    {
        const FString Asset=FString::Printf(TEXT("/Game/Combat/Animations/Shield/%s.%s"),Name,Name);
        auto* Clip=LoadObject<UAnimSequence>(nullptr,*Asset);
        if(TestNotNull(TEXT("Breaker source clip installed"),Clip)&&Mesh)TestEqual(TEXT("Breaker uses player skeleton"),Clip->GetSkeleton(),Mesh->GetSkeleton());
    }
    TestEqual(TEXT("Armor breaker plays at requested 1.3 speed"),CelestShieldAnimation::Rate(19),1.3);
    TestEqual(TEXT("Mind breaker uses requested 1.3 speed"),CelestShieldAnimation::Rate(55),1.3);
    TestEqual(TEXT("Shield strike retains original contact"),CelestShieldAnimation::ContactSeconds(94),.2);
    // Exercise the real target-selection RPC and authoritative state transition.
    TestTrue(TEXT("User Idle sword quaternion survives Python/native conversion"),CelestKnightPose::Dock(0,false).GetRotation().AngularDistance(FQuat(.5771791338920593,-.4571183919906616,-.2679220139980316,.6213893890380859))<.001);
    C->GetCharacterMovement()->StopMovementImmediately();C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    C->ServerSetBowReady_Implementation(true);C->Tick(1.f/60.f);
    TestEqual(TEXT("Selected stationary knight uses reviewed Ready"),C->BowPresentation,uint8(2));
    C->GetCharacterMovement()->Velocity=FVector(450,0,0);C->Tick(1.f/60.f);
    TestEqual(TEXT("Starting to move keeps the selected knight's weapon drawn"),C->BowPresentation,uint8(2));
    C->GetCharacterMovement()->StopMovementImmediately();C->CastingSkill=19;C->Tick(1.f/60.f);
    TestEqual(TEXT("Skill action uses reviewed Fight"),C->BowPresentation,uint8(3));
    C->CastingSkill=0;C->ServerSetBowReady_Implementation(false);C->Tick(1.f/60.f);
    TestEqual(TEXT("Deselect outdoors retains accepted shield-only field stance"),C->BowPresentation,uint8(1));
    C->SetFieldWeaponsDrawn(false);C->Tick(1.f/60.f);
    TestEqual(TEXT("Safe-area request returns knight to Idle"),C->BowPresentation,uint8(0));
    // Desired Idle is immediate; equipment changes dock at the authored grip,
    // after the stow gesture has had time to finish.
    C->UpdateWeaponTransition(5.f);
    if(Mesh)
    {
        C->GetMesh()->SetSkeletalMeshAsset(Mesh);UpdateKnightWeapons(C,S);
        for(auto* Component:C->GetComponents())if(auto* Part=Cast<UStaticMeshComponent>(Component))
        {
            if(Part->GetFName()==TEXT("KnightPrototypeSword"))TestEqual(TEXT("Idle sword is stowed on pelvis"),Part->GetAttachSocketName(),FName(TEXT("pelvis")));
            if(Part->GetFName()==TEXT("KnightPrototypeShield"))TestEqual(TEXT("Idle shield is stowed on back"),Part->GetAttachSocketName(),FName(TEXT("spine_03")));
        }
        C->BowPresentation=2;C->UpdateWeaponTransition(5.f);UpdateKnightWeapons(C,S);
        for(auto* Component:C->GetComponents())if(auto* Part=Cast<UStaticMeshComponent>(Component))
        {
            if(Part->GetFName()==TEXT("KnightPrototypeSword"))TestEqual(TEXT("Ready sword uses user's hand attachment"),Part->GetAttachSocketName(),FName(TEXT("hand_r")));
            if(Part->GetFName()==TEXT("KnightPrototypeShield"))TestEqual(TEXT("Ready shield is braced on forearm"),Part->GetAttachSocketName(),FName(TEXT("lowerarm_l")));
        }
    }
    // The existing multicast drives local-only glass; contact cues advance it,
    // without waiting on independently estimated client hit timers.
    auto FindGlass=[&]()->AActor* {for(TActorIterator<AActor> It(W);It;++It)if(It->ActorHasTag(TEXT("CelestBreakerVisual"))&&!It->IsActorBeingDestroyed())return *It;return nullptr;};
    C->MulticastShieldSkill_Implementation(Target->GetActorLocation(),5,1.3f);
    auto* Red=FindGlass();TestNotNull(TEXT("Armor breaker spawns red glass"),Red);
    if(Red)
    {
        TestFalse(TEXT("Glass does not replicate actors"),Red->GetIsReplicated());
        TestTrue(TEXT("Glass sits on attacker-facing side of target"),FVector::DotProduct(Red->GetActorLocation()-Target->GetActorLocation(),C->GetActorLocation()-Target->GetActorLocation())>0);
        C->MulticastShieldSkill_Implementation(Target->GetActorLocation(),21,0);
        auto* Part=Red->FindComponentByClass<UStaticMeshComponent>();TestNotNull(TEXT("Glass has fragment meshes"),Part);
        if(Part)if(auto* M=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0)))TestEqual(TEXT("Server second-contact cue selects phase two"),M->K2_GetScalarParameterValue(TEXT("DamageStage")),2.f);
    }
    C->MulticastShieldSkill_Implementation(FVector::ZeroVector,24,0);TestNull(TEXT("Cancelled skill removes its glass"),FindGlass());
    C->MulticastShieldSkill_Implementation(Target->GetActorLocation(),6,1.3f);
    auto* Blue=FindGlass();TestNotNull(TEXT("Mind breaker spawns blue glass"),Blue);
    C->MulticastShieldSkill_Implementation(Target->GetActorLocation(),23,0);
    if(Blue)if(auto* Part=Blue->FindComponentByClass<UStaticMeshComponent>())if(auto* M=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0)))
    {TestEqual(TEXT("Blue uses magic rune set"),M->K2_GetScalarParameterValue(TEXT("RuneSet")),1.f);TestEqual(TEXT("Blue single-contact cue begins diagonal crack"),M->K2_GetScalarParameterValue(TEXT("DamageStage")),1.f);}
    CelestBreakerVisual::Cancel(C);
    W->DestroyWorld(false);return true;
}
#endif

