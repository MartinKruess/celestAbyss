#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestMovementBuffVisual.h"
#include "CelestCharacter.h"
#include "Engine/World.h"
#include "CelestMovementBuffProbes.inl"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestMovementBuffVisualTest,"Celest.MovementBuff.Visual",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestMovementBuffVisualTest::RunTest(const FString&)
{
    for(const auto& P:MovementProbes)
    {
        const auto F=CelestMovementVisual::Sample(P.Age);
        TestEqual(TEXT("Reference beam count"),F.Beams.Num(),P.Beams);
        TestEqual(TEXT("Reference glow count"),F.Glows.Num(),P.Glows);
        TestEqual(TEXT("Reference mote count"),F.Motes.Num(),P.Motes);
        double B=0,G=0,M=0;
        for(const auto& V:F.Beams)B+=V.A.X+V.A.Y+V.A.Z+V.B.X+V.B.Y+V.B.Z+V.Width;
        for(const auto& V:F.Glows)G+=V.Position.X+V.Position.Y+V.Position.Z+V.Size;
        for(const auto& V:F.Motes)M+=V.Position.X+V.Position.Y+V.Position.Z+V.Size;
        TestTrue(FString::Printf(TEXT("Runtime rings match approved Python preview at %g (difference %.9g)"),P.Age,B-P.BeamSum),FMath::Abs(B-P.BeamSum)<.0001);
        TestTrue(TEXT("Runtime glows match approved Python preview"),FMath::Abs(G-P.GlowSum)<.0001);
        TestTrue(TEXT("Runtime particles match approved Python preview"),FMath::Abs(M-P.MoteSum)<.0001);
        TestTrue(TEXT("Bounded instance pools"),F.Beams.Num()<=512&&F.Motes.Num()<=192&&F.Glows.Num()<=192);
    }
    FCelestSkillSummary Skill;Skill.Type=TEXT("buff");FCelestMovementBuffRank Rank;
    Rank.MovementPoints=10;
    for(int32 Number:{80,189,191,223}){Skill.Number=Number;TestTrue(TEXT("Movement buff gets gold"),CelestMovementVisual::Applies(Skill,Rank));}
    Skill.Number=188;TestFalse(TEXT("Stealth retains its separate visual"),CelestMovementVisual::Applies(Skill,Rank));
    Skill.Number=80;Rank.MovementPoints=0;Rank.MovementFraction=.1;Skill.Type=TEXT("selfBuff");
    TestTrue(TEXT("Percent movement bonus gets gold"),CelestMovementVisual::Applies(Skill,Rank));
    Rank.MovementFraction=0;FCelestStatBonus Attack;Attack.Key=TEXT("attackSpeed");Attack.Amount=.1;Rank.Bonuses.Add(Attack);
    TestFalse(TEXT("Attack speed alone never gets gold"),CelestMovementVisual::Applies(Skill,Rank));
    Skill.Type=TEXT("movement");Rank.MovementPoints=10;TestFalse(TEXT("Movement action is not a buff"),CelestMovementVisual::Applies(Skill,Rank));
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    auto* Pawn=World->SpawnActor<ACelestCharacter>();
    auto* Visual=World->SpawnActor<ACelestMovementBuffVisual>();Visual->Start(Pawn);
    TestFalse(TEXT("Cosmetic actor is not replicated"),Visual->GetIsReplicated());
    Visual->Tick(.58f);TestFalse(TEXT("Burst still active"),Visual->IsActorBeingDestroyed());
    Visual->Tick(.8f);TestTrue(TEXT("Burst cleans up after 1.35 seconds"),Visual->IsActorBeingDestroyed());
    auto* Orphan=World->SpawnActor<ACelestMovementBuffVisual>();Orphan->Start(Pawn);Pawn->Destroy();Orphan->Tick(.01f);
    TestTrue(TEXT("Owner disappearance cleans up"),Orphan->IsActorBeingDestroyed());
    World->DestroyWorld(false);return true;
}
#endif
