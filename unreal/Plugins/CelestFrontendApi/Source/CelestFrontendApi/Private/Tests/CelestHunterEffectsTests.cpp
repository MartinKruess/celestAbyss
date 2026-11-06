#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestArrowProjectile.h"
#include "CelestItemSlotWidget.h"
#include "CelestCombatHit.h"
#include "CelestPlayTypes.h"
#include "CelestAncestorVisual.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestHunterEffectsTest,"Celest.Hunter.Effects",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestHunterEffectsTest::RunTest(const FString&)
{
    auto* W=UWorld::CreateWorld(EWorldType::Game,false);W->TimeSeconds=10;
    auto* C=W->SpawnActor<ACelestCharacter>(FVector(0,0,150),FRotator::ZeroRotator);
    auto* PC=W->SpawnActor<ACelestPlayerController>();auto* S=W->SpawnActor<ACelestPlayerState>();PC->SetPlayerState(S);PC->Possess(C);C->SetPlayerState(S);
    S->bCharacterLoaded=true;S->Character.CharacterName=TEXT("HunterOne");S->Character.ClassKey=TEXT("hunter");S->Progress.Level=1;
    S->Health=CelestStats::ClampVital(500,1000);S->Mana=CelestStats::ClampVital(1000,1000);
    for(const auto& Pair:TArray<TPair<FName,double>>{{TEXT("accuracy"),350},{TEXT("penetration"),350},{TEXT("physicalAttack"),900},{TEXT("criticalDamageBonus"),.8}})
    {FCelestStatValue V;V.Key=Pair.Key;V.Value=Pair.Value;S->Stats.Values.Add(V);}
    auto* A=W->SpawnActor<ACelestCreature>(FVector(600,0,150),FRotator::ZeroRotator);A->InitializeCreature(1,10000,0,0);
    auto* B=W->SpawnActor<ACelestCreature>(FVector(600,200,150),FRotator::ZeroRotator);B->InitializeCreature(1,10000,0,0);
    auto* D=W->SpawnActor<ACelestCreature>(FVector(600,-200,150),FRotator::ZeroRotator);D->InitializeCreature(1,10000,0,0);
    auto* Far=W->SpawnActor<ACelestCreature>(FVector(600,450,150),FRotator::ZeroRotator);Far->InitializeCreature(1,10000,0,0);
    FCelestArrowEffects Area;Area.AreaRadiusCentimeters=400;TMap<AActor*,int32> Counts;
    for(int32 Count:{5,4,3})for(auto* Arrow:C->SpawnArrowWave(A,Count,100,88,Area)){Counts.FindOrAdd(Arrow->TargetActor.Get())++;Arrow->Destroy();}
    TestEqual(TEXT("Twelve Salve arrows distribute 4/4/4 across three targets"),Counts.FindRef(A),4);TestEqual(TEXT("Second target receives four arrows"),Counts.FindRef(B),4);TestEqual(TEXT("Third target receives four arrows"),Counts.FindRef(D),4);
    TestEqual(TEXT("Outside four metres excluded"),Counts.FindRef(Far),0);
    B->Destroy();D->Destroy();Far->Destroy();Counts.Reset();C->ArrowDistributionCursor=0;
    for(int32 Count:{5,4,3})for(auto* Arrow:C->SpawnArrowWave(A,Count,100,88,Area)){Counts.FindOrAdd(Arrow->TargetActor.Get())++;Arrow->Destroy();}
    TestEqual(TEXT("Solo target receives all twelve"),Counts.FindRef(A),12);
    auto* Crit=C->SpawnArrow(A,100);Crit->Effects.bGuaranteedCritical=true;
    FHitResult Hit;Hit.HitObjectHandle=FActorInstanceHandle(A);Crit->Impact(Hit);
    TestTrue(TEXT("Guaranteed critical hit uses ordinary 80 percent strength"),FMath::IsNearlyEqual(A->Health,9820.,.001));
    FCelestArrowEffects Drain;Drain.Heal=156;C->OnSuccessfulArrow(A,Drain,37,false,false);
    TestEqual(TEXT("Entzug heals a flat amount, never critical"),S->Health.Current,656.);
    FCelestArrowEffects Shock;Shock.StunChance=1;Shock.StunSeconds=3;C->OnSuccessfulArrow(A,Shock,97,false,false);
    TestTrue(TEXT("Landed stun prevents creature attacks and movement"),A->IsStunned());TestEqual(TEXT("Stun stops movement"),A->GetMovementMultiplier(),0.);
    W->TimeSeconds=13.1;A->ProcessDebuffs();TestFalse(TEXT("Stun expires"),A->IsStunned());
    FCelestArrowEffects Slow;Slow.AttackSlowFraction=.075;Slow.MovementSlowFraction=.05;Slow.SlowSeconds=29;C->OnSuccessfulArrow(A,Slow,86,false,false);
    TestTrue(TEXT("Precision slows movement by five percent"),FMath::IsNearlyEqual(A->GetMovementMultiplier(),.95));TestTrue(TEXT("Precision slows attack speed by 7.5 percent"),FMath::IsNearlyEqual(A->GetAttackSpeedMultiplier(),.925));
    FCelestSkillSummary Poison;Poison.Number=152;FCelestMovementBuffRank PR;PR.ArrowEffects.PoisonChance=1;PR.ArrowEffects.PoisonSeconds=3;PR.ArrowEffects.PoisonDamage=60;Poison.MovementBuffRanks.Add(PR);S->Skills.Add(Poison);
    FCelestActiveBuff PB;PB.Number=152;PB.Level=1;PB.Until=100;S->ActiveBuffs.Add(PB);
    C->OnSuccessfulArrow(A,{},51,false,false);
    auto FindPoison=[&](){return A->Debuffs.FindByPredicate([](const auto& V){return V.Number==152;});};
    TestNotNull(TEXT("Skill arrow can poison, not just auto attacks"),FindPoison());
    const double Next=FindPoison()->NextTick;W->TimeSeconds=13.6;C->OnSuccessfulArrow(A,{},0,true,false);
    TestEqual(TEXT("Refresh retains the already scheduled tick"),FindPoison()->NextTick,Next);TestTrue(TEXT("Refresh extends duration to three seconds from hit"),FMath::IsNearlyEqual(FindPoison()->Until,16.6));
    const double Before=A->Health;A->AdditionalBlockChance=1;A->Dodge=350;
    W->TimeSeconds=14.1;A->ProcessDebuffs();W->TimeSeconds=15.1;A->ProcessDebuffs();W->TimeSeconds=16.1;A->ProcessDebuffs();
    TestEqual(TEXT("Three poison ticks deal 180 flat damage despite dodge and block, with no crit or caster attack"),A->Health,Before-180.);
    W->TimeSeconds=16.7;A->ProcessDebuffs();TestNull(TEXT("Poison card expires"),FindPoison());A->AdditionalBlockChance=0;A->Dodge=0;
    FCelestSkillSummary Ancestor;Ancestor.Number=157;FCelestMovementBuffRank AR;AR.ArrowEffects.AncestorCount=2;AR.ArrowEffects.AncestorDamage=120;Ancestor.MovementBuffRanks.Add(AR);S->Skills.Add(Ancestor);
    FCelestActiveBuff AB;AB.Number=157;AB.Level=1;AB.Until=100;S->ActiveBuffs.Add(AB);C->AncestorTarget=A;
    C->OnSuccessfulArrow(A,{},0,true,false);TArray<ACelestArrowProjectile*> Extras;
    for(TActorIterator<ACelestArrowProjectile> It(W);It;++It)if(It->bTriggeredArrow&&!It->IsActorBeingDestroyed())Extras.Add(*It);
    TestEqual(TEXT("Autoattack triggers exactly two ancestral arrows"),Extras.Num(),2);
    const double Until=FindPoison()?FindPoison()->Until:0;
    for(auto* Arrow:Extras){TestEqual(TEXT("Extra damage does not add 900 caster attack"),Arrow->DamageSnapshot,120.);Arrow->Impact(Hit);TestTrue(TEXT("Ancestral arrows vanish on impact"),Arrow->IsActorBeingDestroyed());}
    int32 AliveExtras=0;for(TActorIterator<ACelestArrowProjectile> It(W);It;++It)if(It->bTriggeredArrow&&!It->IsActorBeingDestroyed())++AliveExtras;
    TestEqual(TEXT("Triggered arrows never recursively create ancestors"),AliveExtras,0);TestEqual(TEXT("Triggered arrows never refresh poison"),FindPoison()?FindPoison()->Until:0,Until);
    auto* Switched=W->SpawnActor<ACelestCreature>(FVector(650,300,150),FRotator::ZeroRotator);Switched->InitializeCreature(1,10000,0,0);
    C->OnSuccessfulArrow(Switched,{},51,false,false);
    auto TriggeredCount=[&](){int32 Count=0;for(TActorIterator<ACelestArrowProjectile> It(W);It;++It)if(It->bTriggeredArrow&&!It->IsActorBeingDestroyed())++Count;return Count;};
    TestEqual(TEXT("Skill attacks do not trigger ancestral arrows after a target switch"),TriggeredCount(),0);
    C->OnSuccessfulArrow(Switched,{},0,true,false);
    TestEqual(TEXT("Switching from a living original target creates two arrows at the new target"),TriggeredCount(),2);
    for(TActorIterator<ACelestArrowProjectile> It(W);It;++It)if(It->bTriggeredArrow&&!It->IsActorBeingDestroyed())TestEqual(TEXT("New ancestral arrows bind to the currently struck enemy"),It->TargetActor.Get(),static_cast<AActor*>(Switched));
    A->bDead=true;
    auto* AfterKill=W->SpawnActor<ACelestCreature>(FVector(650,-300,150),FRotator::ZeroRotator);AfterKill->InitializeCreature(1,10000,0,0);
    C->OnSuccessfulArrow(AfterKill,{},0,true,false);
    TestEqual(TEXT("Original target death does not prevent ancestors following the next autoattack"),TriggeredCount(),4);
    int32 ToSwitched=0,ToAfterKill=0;
    for(TActorIterator<ACelestArrowProjectile> It(W);It;++It)if(It->bTriggeredArrow&&!It->IsActorBeingDestroyed())
    {if(It->TargetActor.Get()==Switched)++ToSwitched;if(It->TargetActor.Get()==AfterKill)++ToAfterKill;}
    TestEqual(TEXT("Already launched arrows retain their previous target"),ToSwitched,2);TestEqual(TEXT("New arrows follow the new attack target"),ToAfterKill,2);
    auto* AncestorBuff=S->ActiveBuffs.FindByPredicate([](const auto& Buff){return Buff.Number==157;});
    TestEqual(TEXT("Target changes never refresh the buff duration"),AncestorBuff->Until,100.);AncestorBuff->Until=W->GetTimeSeconds();
    C->OnSuccessfulArrow(AfterKill,{},0,true,false);TestEqual(TEXT("Expired ancestors never shoot at another target"),TriggeredCount(),4);
    A->bDead=false;
    auto* Preview=NewObject<UCelestItemSlotWidget>();Preview->bDragPreview=true;Preview->State=S;Preview->SkillNumber=86;
    Preview->Label=NewObject<UTextBlock>(Preview);Preview->Label->SetText(FText::GetEmpty());Preview->Refresh();Preview->RefreshSkillCooldown();
    TestTrue(TEXT("Drag preview remains a snapshot and never reads inventory slot zero"),Preview->Label->GetText().IsEmpty());TestEqual(TEXT("Drag preview never resets skill binding"),Preview->SkillNumber,86);
    FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;
    if(!FParse::Value(FCommandLine::Get(),TEXT("CelestHunterEffectsFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases))
    {AddError(TEXT("Real hunter buff admissions are required"));W->DestroyWorld(false);return false;}
    TestEqual(TEXT("Two real buff admissions supplied"),Cases.Num(),2);
    for(const auto& Case:Cases)
    {
        FString Json;FJsonSerializer::Serialize(Case->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&Json));FCelestAdmission Admission;
        if(!TestTrue(TEXT("Real buff admission parses numeric arrow effects"),CelestPlayProtocol::ParseAdmission(Json,Admission)))continue;
        S->Load(Admission);C->CastingSkill=0;C->CastAction.BuffLevel=0;C->GetCharacterMovement()->Velocity=FVector::ZeroVector;C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        const auto Skill=S->Skills[0];const double Mana=S->Mana.Current;
        C->ServerCastToolbarSkill_Implementation(1,0,Skill.Number==157?nullptr:A);C->CompleteSkillCast();
        TestTrue(TEXT("Real poison/ancestor buff activates through learned toolbar binding"),S->ActiveBuffs.ContainsByPredicate([&](const auto& V){return V.Number==Skill.Number;}));
        TestTrue(TEXT("Buff pays catalog mana once"),FMath::IsNearlyEqual(S->Mana.Current,Mana-Skill.MovementBuffRanks.Last().Mana,.001));
        TestTrue(TEXT("Buff starts its catalog cooldown"),S->SkillCooldownRemaining(Skill.Number,W->GetTimeSeconds())>0);
        if(Skill.Number==157){TestFalse(TEXT("Ancestor self buff activates without binding an enemy"),C->AncestorTarget.IsValid());TestTrue(TEXT("Ancestor visual actor is created"),IsValid(C->AncestorVisual));}
        auto RankObject=Case->AsObject()->GetArrayField(TEXT("skillCatalog"))[0]->AsObject()->GetArrayField(TEXT("movementBuffRanks"))[0]->AsObject();
        const auto Effects=RankObject->GetObjectField(TEXT("arrowEffects"));const double OldChance=Effects->GetNumberField(TEXT("poisonChance"));Effects->SetNumberField(TEXT("poisonChance"),2);
        FJsonSerializer::Serialize(Case->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&Json));FCelestAdmission Invalid;
        TestFalse(TEXT("Protocol rejects out-of-range effect chances"),CelestPlayProtocol::ParseAdmission(Json,Invalid));Effects->SetNumberField(TEXT("poisonChance"),OldChance);
    }
    W->DestroyWorld(false);return true;
}
#endif
