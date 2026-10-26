#include "CelestCharacterStats.h"
#include "CelestPlayerState.h"
#include "Engine/World.h"
#include "CelestStatsTestData.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Net/UnrealNetwork.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestStatsContractTest, "Celest.FrontendApi.CharacterStats", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCelestStatsContractTest::RunTest(const FString&)
{
    TSharedPtr<FJsonObject> Json;
    FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(CelestStatsFixture()), Json);
    FCelestStatProfile Profile; TestTrue(TEXT("Valid profile parses"), CelestStats::Parse(Json, Profile));
    FCelestStatsSnapshot S; TMap<FName, TArray<FCelestStatBonus>> Sources;
    TestTrue(TEXT("Level one calculates"), CelestStats::Calculate(Profile, 1, Sources, S));
    TestEqual(TEXT("Starting attributes not counted twice"), S.Get(TEXT("maxHealth")), 200.0);
    TestTrue(TEXT("Growth calculates"), CelestStats::Calculate(Profile, 3, Sources, S));
    TestEqual(TEXT("Growth converted exactly once"), S.Get(TEXT("maxHealth")), 260.0);
    FCelestStatBonus Vita; Vita.Key = TEXT("vitality"); Vita.Amount = 2;
    FCelestStatBonus Flat; Flat.Key = TEXT("maxHealth"); Flat.Amount = 10;
    FCelestStatBonus Agility; Agility.Key = TEXT("agility"); Agility.Amount = 10;
    Sources.Add(TEXT("armor.chest"), { Vita, Flat, Agility });
    TestTrue(TEXT("Multiple bonus kinds calculate"), CelestStats::Calculate(Profile, 3, Sources, S));
    TestEqual(TEXT("Flat bonus never multiplied"), S.Get(TEXT("maxHealth")), 330.0);
    TestTrue(TEXT("Fractional speed retained"), FMath::IsNearlyEqual(S.Get(TEXT("attackSpeed")), 1.006, 1e-9));
    const auto* Attribute = S.Values.FindByPredicate([](const auto& V) { return V.Key == TEXT("vitality"); });
    TestTrue(TEXT("Unknown base is explicit, known gains visible"), Attribute && !Attribute->bKnown && Attribute->Value == 4);
    Sources.Add(TEXT("armor.chest"), { Vita, Flat, Agility });
    CelestStats::Calculate(Profile, 3, Sources, S); TestEqual(TEXT("Replacing same source does not stack"), S.Get(TEXT("maxHealth")), 330.0);
    Sources.Remove(TEXT("armor.chest")); CelestStats::Calculate(Profile, 3, Sources, S);
    TestEqual(TEXT("Unequip reverses bonuses"), S.Get(TEXT("maxHealth")), 260.0);
    CelestStats::Calculate(Profile, 25, Sources, S);
    TestEqual(TEXT("Level 25 naked HP uses level vitality"), S.Get(TEXT("maxHealth")), 920.0);
    Sources.Add(TEXT("armor.chest"), { Vita, Flat });
    CelestStats::Calculate(Profile, 25, Sources, S);
    TestEqual(TEXT("Equipment contributes direct HP and converted vitality"), S.Get(TEXT("maxHealth")), 990.0);
    Sources.Remove(TEXT("armor.chest")); CelestStats::Calculate(Profile, 25, Sources, S);
    TestEqual(TEXT("Level 25 unequip preserves class and level contributions"), S.Get(TEXT("maxHealth")), 920.0);
    auto WithStartingVita = Profile;
    WithStartingVita.Base.FindByPredicate([](const auto& V) { return V.Key == TEXT("vitality"); })->Value = 5;
    CelestStats::Calculate(WithStartingVita, 1, Sources, S);
    TestEqual(TEXT("Starting vitality is converted exactly once"), S.Get(TEXT("maxHealth")), 350.0);
    auto* DiscoveryWorld=UWorld::CreateWorld(EWorldType::Game,false);
    auto* DiscoveryState=DiscoveryWorld->SpawnActor<ACelestPlayerState>();
    FCelestAdmission DiscoveryAdmission; DiscoveryAdmission.StatProfile=Profile;
    DiscoveryAdmission.StatProfile.MaximumLevel=200;
    for (int32 L=46;L<=50;++L) DiscoveryAdmission.StatProfile.ExperienceToNext.Add(L,10);
    DiscoveryAdmission.State.Level=46;
    FCelestSkillSummary Existing; Existing.Number=1; Existing.LearnedLevel=2;
    FCelestSkillSummary Future; Future.Number=2; Future.DiscoveryLevel=47;
    FCelestSkillSummary Later; Later.Number=3; Later.DiscoveryLevel=49;
    FCelestSkillSummary QuestLocked; QuestLocked.Number=4; QuestLocked.DiscoveryLevel=-1;
    DiscoveryAdmission.Skills={Existing,Future,Later,QuestLocked};
    DiscoveryState->Load(DiscoveryAdmission);
    TestEqual(TEXT("Admission hides future and quest-locked skills from replication"),DiscoveryState->Skills.Num(),1);
    TestTrue(TEXT("XP reaches level 47 without relogging"),DiscoveryState->GrantExperience(10));
    TestEqual(TEXT("Level 47 reveals its new skill immediately"),DiscoveryState->Skills.Num(),2);
    TestTrue(TEXT("XP can cross several reveal levels"),DiscoveryState->GrantExperience(20));
    TestEqual(TEXT("Later skill revealed but missing quest stays hidden"),DiscoveryState->Skills.Num(),3);
    TestEqual(TEXT("Existing learned rank preserved"),DiscoveryState->Skills[0].LearnedLevel,2);
    TestTrue(TEXT("Further XP does not duplicate revealed skills"),DiscoveryState->GrantExperience(1));
    TestEqual(TEXT("Catalog count follows live reveals"),DiscoveryState->SkillCatalogCount,3);
    DiscoveryWorld->DestroyWorld(false);
    Json->SetNumberField(TEXT("version"), 1);
    FCelestStatProfile Rejected;
    TestFalse(TEXT("Old combined contract rejected"), CelestStats::Parse(Json, Rejected));
    Json->SetNumberField(TEXT("version"), 2);
    Flat.Key = TEXT("forgedStat"); Sources.Add(TEXT("bad"), { Flat });
    TestFalse(TEXT("Unknown bonus key rejected"), CelestStats::Calculate(Profile, 3, Sources, S));
    TestEqual(TEXT("Maximum increase does not heal"), CelestStats::ClampVital(50, 300).Current, 50.0);
    TestEqual(TEXT("Maximum reduction clamps current"), CelestStats::ClampVital(50, 30).Current, 30.0);
    TestEqual(TEXT("Negative health clamps to zero"), CelestStats::ClampVital(-5, 30).Current, 0.0);
    Json->GetArrayField(TEXT("conversions"))[0]->AsObject()->SetStringField(TEXT("target"), TEXT("vitality"));
    TestFalse(TEXT("Conversion cannot feed another primary attribute"), CelestStats::Parse(Json, Profile));
    FString LiveProfilePath;
    if (FParse::Value(FCommandLine::Get(), TEXT("CelestStatProfileFile="), LiveProfilePath))
    {
        FString Text; TSharedPtr<FJsonObject> LiveJson; FCelestStatProfile Live;
        const bool Loaded = FFileHelper::LoadFileToString(Text, *LiveProfilePath)
            && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), LiveJson)
            && CelestStats::Parse(LiveJson, Live);
        TestTrue(TEXT("Actual database admission profile parses"), Loaded);
        if (Loaded)
        {
            TMap<FName, TArray<FCelestStatBonus>> Equipment;
            CelestStats::Calculate(Live, 1, Equipment, S);
            TestEqual(TEXT("Actual Hunter keeps 184 direct starting HP"), S.Get(TEXT("maxHealth")), 184.0);
            CelestStats::Calculate(Live, 25, Equipment, S);
            TestEqual(TEXT("Actual Hunter level 25 has 24 vitality and 904 HP"), S.Get(TEXT("maxHealth")), 904.0);
            FCelestStatBonus ArmorVita; ArmorVita.Key = TEXT("vitality"); ArmorVita.Amount = 20;
            Equipment.Add(TEXT("armor.chest"), { ArmorVita });
            CelestStats::Calculate(Live, 25, Equipment, S);
            TestEqual(TEXT("Actual Hunter armor adds 600 HP through vitality"), S.Get(TEXT("maxHealth")), 1504.0);
            Equipment.Remove(TEXT("armor.chest")); CelestStats::Calculate(Live, 25, Equipment, S);
            TestEqual(TEXT("Actual Hunter unequip restores 904 HP"), S.Get(TEXT("maxHealth")), 904.0);
        }
    }
    ACelestPlayerState::StaticClass()->SetUpRuntimeReplicationData();
    TArray<FLifetimeProperty> Props; GetDefault<ACelestPlayerState>()->GetLifetimeReplicatedProps(Props);
    for (const TCHAR* Name : { TEXT("Stats"), TEXT("Mana"), TEXT("Progress"), TEXT("Skills"), TEXT("bSkillsLoaded"), TEXT("SkillCatalogCount") })
    {
        const auto* Property = FindFProperty<FProperty>(ACelestPlayerState::StaticClass(), Name);
        const auto* Rule = Props.FindByPredicate([&](const auto& P) { return P.RepIndex == Property->RepIndex; });
        TestTrue(*FString::Printf(TEXT("%s is owner-only"), Name), Rule && Rule->Condition == COND_OwnerOnly);
    }
    FCelestStatProfile XpProfile=Profile; XpProfile.MaximumLevel=200;
    const int64 Thresholds[]={6,12,18,34,42,50,59,90,103,116};
    for (int32 I=0;I<10;++I) XpProfile.ExperienceToNext.Add(I+1,Thresholds[I]);
    int32 XpLevel=1; int64 Xp=0;
    for (int32 I=0;I<9;++I) TestTrue(TEXT("Fifty XP award is accepted"),CelestStats::AddExperience(XpProfile,50,XpLevel,Xp));
    TestEqual(TEXT("Nine boxes reach level ten"),XpLevel,10); TestEqual(TEXT("Unused XP carries into level ten"),Xp,int64(36));
    int32 BatchLevel=1; int64 BatchXp=0; TestTrue(TEXT("Large award crosses multiple levels"),CelestStats::AddExperience(XpProfile,450,BatchLevel,BatchXp));
    TestEqual(TEXT("Batch and single awards agree"),BatchLevel,XpLevel); TestEqual(TEXT("Batch XP carry agrees"),BatchXp,Xp);
    TestFalse(TEXT("Missing later threshold rejects award"),CelestStats::AddExperience(XpProfile,1000,XpLevel,Xp));
    TestEqual(TEXT("Rejected award leaves level intact"),XpLevel,10); TestEqual(TEXT("Rejected award leaves XP intact"),Xp,int64(36));
    TestFalse(TEXT("Negative XP cannot be granted"),CelestStats::AddExperience(XpProfile,-10,XpLevel,Xp));
    int32 BoxLevel=1; int64 BoxXp=0;
    TestTrue(TEXT("500 XP test box crosses several levels"),CelestStats::AddExperience(XpProfile,500,BoxLevel,BoxXp));
    TestEqual(TEXT("500 XP reaches level ten"),BoxLevel,10);
    TestEqual(TEXT("500 XP retains the exact remainder"),BoxXp,int64(86));
    return true;
}
#endif
