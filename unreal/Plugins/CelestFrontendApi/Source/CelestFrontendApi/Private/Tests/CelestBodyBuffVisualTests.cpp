#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestBodyBuffVisual.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "Engine/World.h"
#include "CelestBodyBuffProbes.inl"
#include "CelestStatsTestData.h"
#include "Serialization/JsonSerializer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestBodyBuffVisualTest,"Celest.BodyBuff.Visual",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestBodyBuffVisualTest::RunTest(const FString&)
{
    for(const auto& P:BodyProbes)
    {
        const auto F=CelestBodyVisual::Sample(P.Age);
        TestEqual(TEXT("Reference beam count"),F.Beams.Num(),P.Beams);
        TestEqual(TEXT("Reference glow count"),F.Glows.Num(),P.Glows);
        TestEqual(TEXT("Reference spark count"),F.Stars.Num(),P.Stars);
        TestEqual(TEXT("Reference flame count"),F.Wisps.Num(),P.Wisps);
        double B=0,G=0,S=0,W=0;
        for(const auto& V:F.Beams)B+=V.A.X+V.A.Y+V.A.Z+V.B.X+V.B.Y+V.B.Z+V.Width;
        for(const auto& V:F.Glows)G+=V.Position.X+V.Position.Y+V.Position.Z+V.Size;
        for(const auto& V:F.Stars)S+=V.Position.X+V.Position.Y+V.Position.Z+V.Size;
        for(const auto& V:F.Wisps)W+=V.Position.X+V.Position.Y+V.Position.Z+V.Width+V.Height+V.Strength;
        TestTrue(TEXT("Runtime spirals match authored preview"),FMath::Abs(B-P.BeamSum)<.0001);
        TestTrue(TEXT("Runtime glow matches authored preview"),FMath::Abs(G-P.GlowSum)<.0001);
        TestTrue(TEXT("Runtime sparks match authored preview"),FMath::Abs(S-P.StarSum)<.0001);
        TestTrue(TEXT("Runtime flames match authored preview"),FMath::Abs(W-P.WispSum)<.0001);
        TestTrue(TEXT("Bounded pools"),F.Beams.Num()<=512&&F.Wisps.Num()<=192&&F.Stars.Num()<=192);
    }
    FCelestSkillSummary Skill;Skill.Type=TEXT("selfBuff");Skill.Number=174;
    auto Select=[&](FName Key,double Amount=1.){FCelestMovementBuffRank R;FCelestStatBonus B;B.Key=Key;B.Amount=Amount;R.Bonuses.Add(B);return CelestBodyVisual::Select(Skill,R);};
    TestEqual(TEXT("Physical attack is red"),Select(TEXT("physicalAttack")),ECelestBodyBuffStyle::Attack);
    TestEqual(TEXT("Attack speed alone is red"),Select(TEXT("attackSpeed")),ECelestBodyBuffStyle::Attack);
    TestEqual(TEXT("Physical defense is orange"),Select(TEXT("physicalDefense")),ECelestBodyBuffStyle::Guard);
    TestEqual(TEXT("Block is orange"),Select(TEXT("block")),ECelestBodyBuffStyle::Guard);
    TestEqual(TEXT("Magical attack awaits separate effect"),Select(TEXT("magicalAttack")),ECelestBodyBuffStyle::None);
    TestEqual(TEXT("Magical defense awaits separate effect"),Select(TEXT("magicalDefense")),ECelestBodyBuffStyle::None);
    TestEqual(TEXT("Negative attack is not an attack buff"),Select(TEXT("physicalAttack"),-1),ECelestBodyBuffStyle::None);
    FCelestMovementBuffRank R;FCelestStatBonus B;B.Key=TEXT("physicalDefense");B.Amount=10;R.Bonuses.Add(B);
    B.Key=TEXT("physicalAttack");R.Bonuses.Add(B);
    TestEqual(TEXT("Attack takes priority on physical hybrids"),CelestBodyVisual::Select(Skill,R),ECelestBodyBuffStyle::Attack);
    R.MovementPoints=5;TestEqual(TEXT("Movement retains gold only"),CelestBodyVisual::Select(Skill,R),ECelestBodyBuffStyle::None);
    R.MovementPoints=0;Skill.Type=TEXT("attack");TestEqual(TEXT("No burst on attack skills"),CelestBodyVisual::Select(Skill,R),ECelestBodyBuffStyle::None);
    Skill.Type=TEXT("selfBuff");Skill.Number=188;TestEqual(TEXT("No burst on stealth"),CelestBodyVisual::Select(Skill,R),ECelestBodyBuffStyle::None);
    TestTrue(TEXT("Orange differs from red"),CelestBodyVisual::Tint(ECelestBodyBuffStyle::Guard).G>CelestBodyVisual::Tint(ECelestBodyBuffStyle::Attack).G);
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    auto* Pawn=World->SpawnActor<ACelestCharacter>(FVector(1250,-940,150),FRotator(0,73,0));
    for(const auto Style:{ECelestBodyBuffStyle::Attack,ECelestBodyBuffStyle::Guard})
    {
        auto* Visual=World->SpawnActor<ACelestBodyBuffVisual>();Visual->Start(Pawn,Style);
        TestFalse(TEXT("Only activation event is replicated"),Visual->GetIsReplicated());
        Visual->Tick(.58f);TestFalse(TEXT("Burst is active"),Visual->IsActorBeingDestroyed());
        TestTrue(TEXT("Visual follows actual source location"),FMath::Abs(Visual->GetActorLocation().X-1250)<.01);
        Visual->Tick(.7f);TestTrue(TEXT("One-shot cleans up"),Visual->IsActorBeingDestroyed());
    }
    auto* Orphan=World->SpawnActor<ACelestBodyBuffVisual>();Orphan->Start(Pawn,ECelestBodyBuffStyle::Guard);Pawn->Destroy();Orphan->Tick(.01f);
    TestTrue(TEXT("Owner disappearance cleans up"),Orphan->IsActorBeingDestroyed());
    World->DestroyWorld(false);return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestBodyBuffActivationTest,"Celest.BodyBuff.Activation",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestBodyBuffActivationTest::RunTest(const FString&)
{
    TGuardValue<bool> Execution(GAllowActorScriptExecutionInEditor,true);
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    auto* Pawn=World->SpawnActor<ACelestCharacter>();auto* State=World->SpawnActor<ACelestPlayerState>();Pawn->SetPlayerState(State);
    auto Count=[&](){int32 N=0;for(TObjectIterator<ACelestBodyBuffVisual> I;I;++I)if(I->GetWorld()==World&&!I->IsActorBeingDestroyed())++N;return N;};
    FCelestAdmission A;TSharedPtr<FJsonObject> Json;
    FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(CelestStatsFixture()),Json);CelestStats::Parse(Json,A.StatProfile);A.State.Level=40;
    FCelestSkillSummary Skill;Skill.Number=174;Skill.Type=TEXT("selfBuff");Skill.bLearnedLevelKnown=true;Skill.LearnedLevel=1;
    FCelestMovementBuffRank Rank;Rank.Mana=10;Rank.CastSeconds=.1;Rank.CooldownSeconds=20;Rank.DurationSeconds=60;
    FCelestStatBonus B;B.Key=TEXT("attackSpeed");B.Amount=.1;Rank.Bonuses.Add(B);Skill.MovementBuffRanks.Add(Rank);A.Skills.Add(Skill);
    FCelestLearnedSkill Learned;Learned.Number=174;Learned.Level=1;A.State.LearnedSkills.Add(Learned);
    FCelestToolbarSkill Slot;Slot.Bar=1;Slot.Index=0;Slot.Number=174;A.State.ToolbarSkills.Add(Slot);
    State->Load(A);State->Health.Current=1;State->Mana.Current=100;Pawn->ServerCastToolbarSkill_Implementation(1,0,nullptr);
    TestEqual(TEXT("Learned buff starts from hotbar"),Pawn->CastingSkill,174);
    TestEqual(TEXT("Pending cast has no body burst"),Count(),0);Pawn->CompleteSkillCast();
    TestEqual(TEXT("Exactly one burst after success"),Count(),1);TestEqual(TEXT("One mana payment"),State->Mana.Current,90.);
    const auto Saved=State->Snapshot();auto Reload=A;Reload.State=Saved;State->Load(Reload);
    TestEqual(TEXT("Restoring active buff does not replay burst"),Count(),1);
    State->Load(A);State->Health.Current=1;State->Mana.Current=100;Pawn->ServerCastToolbarSkill_Implementation(1,0,nullptr);
    Pawn->GetCharacterMovement()->Velocity=FVector(30,0,0);Pawn->Tick(.01f);Pawn->GetCharacterMovement()->Velocity=FVector::ZeroVector;
    TestEqual(TEXT("Cancelled cast has no burst"),Count(),1);
    Pawn->ServerCastToolbarSkill_Implementation(1,0,nullptr);State->Mana.Current=0;Pawn->CompleteSkillCast();
    TestEqual(TEXT("Failed mana recheck has no burst"),Count(),1);
    TestEqual(TEXT("Failed mana recheck has no cooldown"),State->SkillCooldowns.Num(),0);
    World->DestroyWorld(false);return true;
}
#endif
