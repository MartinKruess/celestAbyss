#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestBodyBuffVisual.h"
#include "CelestDruidSkillVisual.h"
#include "CelestPlayerState.h"
#include "CelestAttackSpeed.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestBuffCatalogTest,"Celest.BuffCatalog.Execution",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestBuffCatalogTest::RunTest(const FString&)
{
    FString Path,Text;
    if(!FParse::Value(FCommandLine::Get(),TEXT("CelestBuffFixtures="),Path))
    {AddWarning(TEXT("Catalog integration requires scripts/buildBuffRuntimeFixtures.js and -CelestBuffFixtures=<path>."));return true;}
    if(!TestTrue(TEXT("Generated backend fixture is readable"),FFileHelper::LoadFileToString(Text,*Path)))return false;
    TSharedPtr<FJsonObject> Root;const TArray<TSharedPtr<FJsonValue>> *Cases=nullptr,*SpeedCases=nullptr;
    if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root)||!Root.IsValid()||!Root->TryGetArrayField(TEXT("cases"),Cases)||!Root->TryGetArrayField(TEXT("speedCases"),SpeedCases))return false;
    for(const auto& Item:*SpeedCases)
    {
        const auto J=Item->AsObject();TestTrue(TEXT("Native speed curve equals the backend formula"),FMath::IsNearlyEqual(CelestAttackSpeed::Interval(J->GetNumberField(TEXT("raw")),1.1),J->GetNumberField(TEXT("interval")),1e-10));
    }
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    auto* Pawn=World->SpawnActor<ACelestCharacter>(FVector(0,0,150),FRotator::ZeroRotator);
    auto* State=World->SpawnActor<ACelestPlayerState>();Pawn->SetPlayerState(State);
    int32 Executed=0;
    for(const auto& Item:*Cases)
    {
        auto J=Item->AsObject();const FString Label=J->GetStringField(TEXT("label"));FString AdmissionJson;
        FJsonSerializer::Serialize(J->GetObjectField(TEXT("admission")).ToSharedRef(),TJsonWriterFactory<>::Create(&AdmissionJson));
        FCelestAdmission A;if(!TestTrue(Label+TEXT(" real backend admission parses"),CelestPlayProtocol::ParseAdmission(AdmissionJson,A)))continue;
        State->Load(A);if(!TestTrue(Label+TEXT(" loads stats"),State->bCharacterLoaded))continue;
        const auto Before=State->Stats;const double HP=State->Health.Maximum*.5;State->Health.Current=HP;const double MP=State->Mana.Current;
        const auto& Skill=State->Skills[0];const auto Rank=Skill.MovementBuffRanks[Skill.LearnedLevel-1];
        Pawn->ServerCastToolbarSkill_Implementation(1,0,nullptr);
        TestEqual(Label+TEXT(" starts from its learned hotbar slot"),Pawn->CastingSkill,Rank.CastSeconds>0?Skill.Number:0);
        Pawn->CompleteSkillCast();
        if(!TestEqual(Label+TEXT(" produces exactly one active buff"),State->ActiveBuffs.Num(),1))continue;
        if (Skill.Number == CelestDruidVisual::WaterPower)
        {
            TestEqual(TEXT("Water Power is applied to the caster"), State->ActiveBuffs[0].Number, Skill.Number);
            // This fixture has no network context. Exercise the replica-side receiver explicitly.
            Pawn->MulticastBodyBuffActivated_Implementation(uint8(ECelestBodyBuffStyle::WaterPower));
            int32 Visuals = 0;
            for (TActorIterator<ACelestDruidSkillVisual> It(World); It; ++It)
            {
                ++Visuals;
                TestFalse(TEXT("The recipient visual is local to the client"), It->GetIsReplicated());
                It->Destroy();
            }
            TestEqual(TEXT("The Water Power presentation creates one effect on its recipient"), Visuals, 1);
        }
        ++Executed;
        TestTrue(Label+TEXT(" does not heal when maximum HP increases"),FMath::IsNearlyEqual(State->Health.Current,FMath::Min(HP,State->Health.Maximum),1e-7));
        TestTrue(Label+TEXT(" pays cost once and does not refill mana"),FMath::IsNearlyEqual(State->Mana.Current,FMath::Min(MP-Rank.Mana,State->Mana.Maximum),1e-7));
        const auto After=State->Stats;
        State->ActivateMovementBuff(Skill.Number,Skill.LearnedLevel,Rank.DurationSeconds);
        TestEqual(Label+TEXT(" does not stack with itself"),State->ActiveBuffs.Num(),1);
        for(const auto& V:After.Values)TestTrue(Label+TEXT(" retains stat on refresh: ")+V.Key.ToString(),FMath::IsNearlyEqual(State->Stats.Get(V.Key),V.Value,1e-7));
        const auto Saved=State->Snapshot();FString Body;
        TestTrue(Label+TEXT(" saves the actual learned rank and remaining duration"),CelestPlayProtocol::SaveBody(FString::ChrN(43,'x'),1,TEXT("buff-catalog-save-0001"),false,Saved,Body));
        State->ActiveBuffs[0].Until=World->GetTimeSeconds()-1;State->RefreshMovementBuffs();
        for(const auto& V:Before.Values)TestTrue(Label+TEXT(" expiry restores stat: ")+V.Key.ToString(),FMath::IsNearlyEqual(State->Stats.Get(V.Key),V.Value,1e-7));
        TestEqual(Label+TEXT(" expiry removes icon source"),State->ActiveBuffs.Num(),0);
    }
    TestEqual(TEXT("All generated class/buff cases execute successfully"),Executed,Cases->Num());
    FCelestAdmission Charge,Bloodlust;
    auto FindCase=[&](const FString& Label,FCelestAdmission& Out)
    {
        for(const auto& Item:*Cases)if(Item->AsObject()->GetStringField(TEXT("label"))==Label)
        {FString Json;FJsonSerializer::Serialize(Item->AsObject()->GetObjectField(TEXT("admission")).ToSharedRef(),TJsonWriterFactory<>::Create(&Json));return CelestPlayProtocol::ParseAdmission(Json,Out);}
        return false;
    };
    if(TestTrue(TEXT("Two real same-class buffs available for stacking"),FindCase(TEXT("butcher/12"),Charge)&&FindCase(TEXT("butcher/174"),Bloodlust)))
    {
        Charge.Skills.Append(Bloodlust.Skills);Charge.State.LearnedSkills.Append(Bloodlust.State.LearnedSkills);
        State->Load(Charge);const auto Baseline=State->Stats;State->Health.Current=State->Health.Maximum*.5;const double HPBefore=State->Health.Current;
        const auto First=State->Skills[0],Second=State->Skills[1];
        TestTrue(TEXT("First buff activates"),State->ActivateMovementBuff(First.Number,First.LearnedLevel,15));
        TestTrue(TEXT("Second different buff activates"),State->ActivateMovementBuff(Second.Number,Second.LearnedLevel,60));
        TestEqual(TEXT("Different buffs coexist"),State->ActiveBuffs.Num(),2);
        TestTrue(TEXT("Both attack bonuses are applied together"),FMath::IsNearlyEqual(State->Stats.Get(TEXT("physicalAttack")),Baseline.Get(TEXT("physicalAttack"))+100.,1e-7));
        TestEqual(TEXT("Maximum health buff is not a heal"),State->Health.Current,HPBefore);
        const auto Together=State->Stats;auto Reload=Charge;Reload.State=State->Snapshot();auto* Rejoined=World->SpawnActor<ACelestPlayerState>();Rejoined->Load(Reload);
        TestEqual(TEXT("Both buffs survive rejoining"),Rejoined->ActiveBuffs.Num(),2);
        for(const auto& V:Together.Values)TestTrue(TEXT("Rejoining restores combined stat: ")+V.Key.ToString(),FMath::IsNearlyEqual(Rejoined->Stats.Get(V.Key),V.Value,1e-7));
        State->ActiveBuffs[0].Until=World->GetTimeSeconds()-1;State->RefreshMovementBuffs();
        TestEqual(TEXT("Only the expired buff disappears"),State->ActiveBuffs.Num(),1);
        TestTrue(TEXT("Other buff keeps its attack bonus"),FMath::IsNearlyEqual(State->Stats.Get(TEXT("physicalAttack")),Baseline.Get(TEXT("physicalAttack"))+20.,1e-7));
        TestEqual(TEXT("Expiry restores original health maximum"),State->Health.Maximum,Baseline.Get(TEXT("maxHealth")));
    }
    const TArray<TSharedPtr<FJsonValue>>* BonusCases=nullptr;
    if(TestTrue(TEXT("Real backend bonus fixtures present"),Root->TryGetArrayField(TEXT("bonusCases"),BonusCases)))
    for(const auto& Case:*BonusCases)
    {
        FString Json;FJsonSerializer::Serialize(Case->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&Json));
        FCelestAdmission A;if(!TestTrue(TEXT("Boosted buff admission parses after target switch"),CelestPlayProtocol::ParseAdmission(Json,A)))continue;
        State->Load(A);
        if(!TestEqual(TEXT("Bonus buff survives full load"),State->ActiveBuffs.Num(),1))continue;
        const auto& Buff=State->ActiveBuffs[0];TestTrue(TEXT("Activation bonus retained"),Buff.bLevelBonus);
        const double Duration=State->BuffDefinition(Buff)->MovementBuffRanks[Buff.Level-1].DurationSeconds;
        TestTrue(TEXT("Bonus duration survives rejoin"),FMath::IsNearlyEqual(Buff.Until-World->GetTimeSeconds(),Duration));
        FString SavedJson;TestTrue(TEXT("Bonus buff serializes"),CelestPlayProtocol::SaveBody(FString::ChrN(43,'x'),1,TEXT("bonus-roundtrip-001"),false,State->Snapshot(),SavedJson));
        TestTrue(TEXT("Activation basis is saved"),SavedJson.Contains(TEXT("bonusLevels")));
        TestEqual(TEXT("Other skill remains selected"),State->Progress.ForgottenSpellTarget,29);
    }
    World->DestroyWorld(false);return true;
}
#endif
