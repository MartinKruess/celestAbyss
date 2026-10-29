#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestStatsTestData.h"
#include "Serialization/JsonSerializer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "CelestMovementBuffVisual.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestMovementBuffTest,"Celest.MovementBuff.Execution",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestMovementBuffTest::RunTest(const FString&)
{
    // This fixture has no initialized play world; allow its multicast ProcessEvent locally.
    TGuardValue<bool> ScriptExecution(GAllowActorScriptExecutionInEditor,true);
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    auto* Pawn=World->SpawnActor<ACelestCharacter>(FVector(0,0,150),FRotator::ZeroRotator);
    auto* State=World->SpawnActor<ACelestPlayerState>();Pawn->SetPlayerState(State);
    auto Bursts=[&](){int32 Count=0;for(TObjectIterator<ACelestMovementBuffVisual> I;I;++I)if(I->GetWorld()==World&&!I->IsActorBeingDestroyed())++Count;return Count;};
    FCelestAdmission A;TSharedPtr<FJsonObject> Json;
    FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(CelestStatsFixture()),Json);CelestStats::Parse(Json,A.StatProfile);
    FCelestStatValue Speed;Speed.Key=TEXT("movementSpeed");Speed.Value=1;Speed.bKnown=true;A.StatProfile.Base.Add(Speed);
    A.State.Level=40;
    FCelestSkillSummary Skill;Skill.Number=191;Skill.Type=TEXT("buff");Skill.bLearnedLevelKnown=true;
    for(int32 I=0;I<3;++I){FCelestMovementBuffRank R;R.MovementPoints=1+4.5*I;R.Mana=47+19*I;R.CastSeconds=.2;R.CooldownSeconds=60;R.DurationSeconds=600;Skill.MovementBuffRanks.Add(R);}
    FCelestToolbarSkill Binding;Binding.Number=191;Binding.Bar=1;Binding.Index=0;A.State.ToolbarSkills.Add(Binding);
    for(int32 Level=1;Level<=3;++Level)
    {
        Skill.LearnedLevel=Level;A.Skills={Skill};FCelestLearnedSkill Learned;Learned.Number=191;Learned.Level=Level;A.State.LearnedSkills={Learned};State->Load(A);
        const double Points=1+4.5*(Level-1);
        TestTrue(TEXT("Loaded buff keeps movement visual classification"),CelestMovementVisual::Applies(State->Skills[0],State->Skills[0].MovementBuffRanks[Level-1]));
        Pawn->ServerCastToolbarSkill_Implementation(1,0,nullptr);
        TestEqual(TEXT("Buff casts without a target"),Pawn->CastingSkill,191);
        TestEqual(TEXT("Cast start spends no mana"),State->Mana.Current,100.);
        TestEqual(TEXT("No effect during pending cast"),Bursts(),Level-1);
        Pawn->CompleteSkillCast();
        TestEqual(TEXT("One effect per successful activation"),Bursts(),Level);
        TestEqual(TEXT("Rank cost paid once"),State->Mana.Current,100.-(47+19*(Level-1)));
        TestEqual(TEXT("Rank points applied"),State->MovementBuffPoints,Points);
        Pawn->Tick(.001f);TestEqual(TEXT("Walk speed adds raw points"),double(Pawn->GetCharacterMovement()->MaxWalkSpeed),240.+Points);
        Pawn->bWantsToRun=true;Pawn->Tick(.001f);Pawn->bWantsToRun=false;
        TestEqual(TEXT("Run speed adds the same raw points"),double(Pawn->GetCharacterMovement()->MaxWalkSpeed),600.+Points);
        TestTrue(TEXT("Cooldown starts after success"),State->SkillCooldownRemaining(191,World->GetTimeSeconds())>0);
        Pawn->ServerCastToolbarSkill_Implementation(1,0,nullptr);TestEqual(TEXT("Cooldown blocks another cast"),Pawn->CastingSkill,0);
        State->ActivateMovementBuff(191,Level,600);TestEqual(TEXT("Reapplication replaces instead of stacking"),State->ActiveBuffs.Num(),1);
        TestEqual(TEXT("Points do not double"),State->MovementBuffPoints,Points);
    }
    State->ActiveBuffs[0].Until=World->GetTimeSeconds()+123.5;
    auto Saved=State->Snapshot();TestEqual(TEXT("Snapshot stores remaining time"),Saved.ActiveBuffs[0].RemainingSeconds,123.5);
    FString Body;TestTrue(TEXT("Active buff serializes"),CelestPlayProtocol::SaveBody(FString::ChrN(43,'x'),1,TEXT("buff-fixture-0001"),false,Saved,Body));
    TestTrue(TEXT("Remaining duration present"),Body.Contains(TEXT("123.5")));
    FCelestAdmission Reload=A;Reload.State=Saved;auto* Rejoined=World->SpawnActor<ACelestPlayerState>();Rejoined->Load(Reload);
    TestEqual(TEXT("Restoring a buff does not replay its effect"),Bursts(),3);
    TestEqual(TEXT("Buff restored before play"),Rejoined->MovementBuffPoints,10.);
    TestEqual(TEXT("Offline time does not consume duration"),Rejoined->Snapshot().ActiveBuffs[0].RemainingSeconds,123.5);
    State->ActiveBuffs[0].Until=World->GetTimeSeconds()-.1;State->RefreshMovementBuffs();Pawn->Tick(.001f);
    TestEqual(TEXT("Expiry removes bonus"),State->MovementBuffPoints,0.);TestEqual(TEXT("Walk baseline restored"),Pawn->GetCharacterMovement()->MaxWalkSpeed,240.f);
    TestEqual(TEXT("Expired buffs are not saved"),State->Snapshot().ActiveBuffs.Num(),0);
    State->Load(A);Pawn->ServerCastToolbarSkill_Implementation(1,0,nullptr);
    Pawn->GetCharacterMovement()->Velocity=FVector(30,0,0);Pawn->Tick(.01f);Pawn->GetCharacterMovement()->Velocity=FVector::ZeroVector;
    TestEqual(TEXT("Movement cancels buff cast"),Pawn->CastingSkill,0);TestEqual(TEXT("Cancelled cast is free"),State->Mana.Current,100.);
    Pawn->ServerCastToolbarSkill_Implementation(1,0,nullptr);State->Mana.Current=0;Pawn->CompleteSkillCast();
    TestEqual(TEXT("Mana rechecked at release"),State->ActiveBuffs.Num(),0);TestEqual(TEXT("No cooldown on failed release"),State->SkillCooldowns.Num(),0);
    State->Mana.Current=100;State->Skills[0].LearnedLevel=0;Pawn->ServerCastToolbarSkill_Implementation(1,0,nullptr);TestEqual(TEXT("Unlearned buff cannot cast"),Pawn->CastingSkill,0);
    TestEqual(TEXT("Rejected and cancelled casts produce no effect"),Bursts(),3);
    World->DestroyWorld(false);return true;
}
#endif
