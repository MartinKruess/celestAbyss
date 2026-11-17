#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayTypes.h"
#include "CelestPlayerController.h"
#include "CelestHealingVisual.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestHealingTest,"Celest.Healing.Execution",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestHealingTest::RunTest(const FString&)
{
    FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;
    if(!FParse::Value(FCommandLine::Get(),TEXT("CelestHealingFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases))
    {AddError(TEXT("Missing healing admissions"));return false;}
    TestEqual(TEXT("Seven supported skills"),Cases.Num(),7);
    auto* W=UWorld::CreateWorld(EWorldType::Game,false);
    auto* C=W->SpawnActor<ACelestCharacter>();auto* S=W->SpawnActor<ACelestPlayerState>();C->SetPlayerState(S);
    auto* Viewer=W->SpawnActor<ACelestPlayerController>();Viewer->SetPlayerState(S);Viewer->Possess(C);C->SetPlayerState(S);
    // Possession starts falling in this synthetic world without a floor.
    C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    S->bCharacterLoaded=true;
    for(const auto& V:Cases)
    {
        FString Json;FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&Json));FCelestAdmission A;
        if(!TestTrue(TEXT("Real healing admission parses"),CelestPlayProtocol::ParseAdmission(Json,A)))continue;
        W->TimeSeconds+=100;S->Skills=A.Skills;S->Progress.ToolbarSkills=A.State.ToolbarSkills;S->SkillCooldowns.Reset();C->PendingHeals.Reset();
        S->Health=CelestStats::ClampVital(100,10000);S->Mana=CelestStats::ClampVital(10000,10000);S->bDead=false;
        const auto& Skill=S->Skills[0];const auto& R=Skill.HealingRanks.Last();const double Start=W->TimeSeconds;
        C->ServerCastToolbarSkill_Implementation(1,0,nullptr);
        if(R.CastSeconds>0)
        {
            TestEqual(TEXT("Cast delay charges nothing"),S->Mana.Current,10000.);
            TestEqual(TEXT("No early heal"),S->Health.Current,100.);
            C->GetCharacterMovement()->Velocity=FVector(100,0,0);C->CompleteSkillCast();
            TestEqual(TEXT("Movement cancels without mana payment"),S->Mana.Current,10000.);
            TestTrue(TEXT("Cancelled cast has no cooldown"),S->SkillCooldowns.IsEmpty());
            C->GetCharacterMovement()->Velocity=FVector::ZeroVector;
            C->ServerCastToolbarSkill_Implementation(1,0,nullptr);S->Mana.Current=0;C->CompleteSkillCast();
            TestTrue(TEXT("Insufficient mana at release consumes no cooldown"),S->SkillCooldowns.IsEmpty());
            TestEqual(TEXT("Insufficient mana at release heals nothing"),S->Health.Current,100.);S->Mana.Current=10000;
            C->ServerCastToolbarSkill_Implementation(1,0,nullptr);C->CompleteSkillCast();
        }
        TestEqual(TEXT("Mana paid exactly once"),S->Mana.Current,10000-R.Mana);
        TestEqual(TEXT("Cooldown recorded once"),S->SkillCooldowns.Num(),1);
        double Expected=100;
        for(const auto& P:R.Pulses)if(P.Delay==0)Expected+=P.Flat+10000*P.Fraction;
        TestEqual(TEXT("Only immediate pulses on release"),S->Health.Current,Expected);
        if(CelestHealingVisual::StyleForSkill(Skill.Number)!=INDEX_NONE)
        {
            bool Found=false;for(TActorIterator<ACelestHealingVisual> It(W);It;++It)if(It->GetOwner()==Viewer)Found=true;
            TestTrue(TEXT("Successful short heal delivers an owner-only recipient effect"),Found);
        }
        C->ServerCastToolbarSkill_Implementation(1,0,nullptr);TestEqual(TEXT("Cooldown blocks repeated payment"),S->Mana.Current,10000-R.Mana);
        W->TimeSeconds=Start+.99;C->ProcessHealing();TestEqual(TEXT("Delayed heals do not occur early"),S->Health.Current,Expected);
        for(const auto& P:R.Pulses)if(P.Delay>0)Expected+=P.Flat+10000*P.Fraction;
        W->TimeSeconds=Start+60;C->ProcessHealing();TestEqual(TEXT("All boundary pulses applied, independent of crit/attack"),S->Health.Current,Expected);
        TestTrue(TEXT("Completed effects removed"),C->PendingHeals.IsEmpty());
        S->SkillCooldowns.Reset();S->Health.Current=10000;S->Mana.Current=10000;
        C->ServerCastToolbarSkill_Implementation(1,0,nullptr);if(R.CastSeconds>0)C->CompleteSkillCast();
        TestEqual(TEXT("Full health permits healing and pays normal mana"),S->Mana.Current,10000-R.Mana);
        TestEqual(TEXT("Full health healing never exceeds maximum"),S->Health.Current,10000.);
        TestEqual(TEXT("Full health healing starts normal cooldown"),S->SkillCooldowns.Num(),1);
        if(R.Pulses[0].Delay>0)
        {
            TestTrue(TEXT("Pre-cast recovery remains active at full health"),!C->PendingHeals.IsEmpty());
            S->Health.Current=9900;W->TimeSeconds+=R.Pulses[0].Delay;C->ProcessHealing();
            TestTrue(TEXT("Pre-cast recovery heals subsequently missing HP"),S->Health.Current>9900);
        }
        C->PendingHeals.Reset();
        auto Obj=V->AsObject()->GetArrayField(TEXT("skillCatalog"))[0]->AsObject()->GetArrayField(TEXT("healingRanks"))[0]->AsObject();
        Obj->GetArrayField(TEXT("pulses"))[0]->AsObject()->SetNumberField(TEXT("fraction"),2);
        FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&Json));TestFalse(TEXT("Malformed healing rejected"),CelestPlayProtocol::ParseAdmission(Json,A));
    }
    ACelestCharacter::FPendingHeal H;H.Number=108;H.bAura=true;H.At=W->TimeSeconds+1;H.Amount=100;C->PendingHeals.Add(H);
    H.Number=124;H.bAura=false;C->PendingHeals.Add(H);C->CancelHealingAura();
    TestEqual(TEXT("Aura cancellation retains independent recovery"),C->PendingHeals.Num(),1);
    S->Health.Current=9999;W->TimeSeconds+=1;C->ProcessHealing();TestEqual(TEXT("Overheal clamps to maximum"),S->Health.Current,10000.);
    H.At=W->TimeSeconds;C->PendingHeals.Add(H);S->bDead=true;S->Health.Current=0;C->ProcessHealing();
    TestEqual(TEXT("Healing never resurrects"),S->Health.Current,0.);TestTrue(TEXT("Death removes pending healing"),C->PendingHeals.IsEmpty());
    S->bDead=false;S->Health.Current=100;C->PendingHeals.Add(H);S->bCharacterLoaded=false;C->ProcessHealing();TestTrue(TEXT("Logout removes pending healing"),C->PendingHeals.IsEmpty());
    W->DestroyWorld(false);return true;
}
#endif
