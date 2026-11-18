#include "CelestPlayTypes.h"
#include "CelestSkillTreeLayout.h"
#include "CelestSkillTreeLinks.h"
#include "CelestFrontendProtocol.h"
#include "CelestStatsTestData.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestPlayContractTest, "Celest.FrontendApi.PlayContract", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCelestPlayContractTest::RunTest(const FString&)
{
    FCelestSkillCelebration Celebration;
    Celebration.Confirm(57,10.0); Celebration.Confirm(57,10.2);
    TestTrue(TEXT("Rapid confirmations wait for the last click"),Celebration.Advance(10.4));
    TestEqual(TEXT("No celebration starts during the debounce"),Celebration.ActiveTarget,0);
    Celebration.Advance(10.6);
    TestEqual(TEXT("Confirmed target starts after the debounce"),Celebration.ActiveTarget,57);
    Celebration.Confirm(81,10.7); Celebration.Confirm(112,10.8); Celebration.Advance(11.2);
    TestEqual(TEXT("New learning never interrupts the active target"),Celebration.ActiveTarget,57);
    TestEqual(TEXT("New learning never resets the running clock"),Celebration.Started,10.6);
    Celebration.Advance(13.4);
    TestEqual(TEXT("Only the latest queued confirmation follows"),Celebration.ActiveTarget,112);
    TestFalse(TEXT("Celebrations stop after the full final effect"),Celebration.Advance(16.2));
    const FString Lease = FString::ChrN(43, 'x');
    const FString Json = FString::Printf(TEXT(R"({"playSessionId":"%s","sequence":0,"character":{"_id":"0123456789abcdef01234567","charName":"FixtureHero","class":"Hunter","race":"Human","server":"Asgard","level":1,"experience":25,"skillpoints":3,"moral":-2,"position":"12,34,56"}})"), *Lease);
    const FString WithStats = Json.LeftChop(1) + TEXT(",\"skillCatalog\":[],\"statProfile\":") + CelestStatsFixture() + TEXT("}");
    const FString WithPassive=WithStats.Replace(TEXT("\"skillCatalog\":[]"),TEXT(R"("skillCatalog":[{"number":201,"maximumLevel":2,"minimumCharacterLevel":1,"firstPointCost":1,"learnedLevel":1,"name":"Fixture passive","type":"passive","description":"Permanent","learnedLevelKnown":true,"passiveStats":[{"key":"vitality","sourceAttribute":"","fraction":false,"values":[0.5,1]}]}])"));
    FCelestAdmission PassiveAdmission;
    TestTrue(TEXT("Numeric passive ranks parse independently of tooltip strings"),CelestPlayProtocol::ParseAdmission(WithPassive,PassiveAdmission));
    if(PassiveAdmission.Skills.Num())TestEqual(TEXT("Fractional passive rank retained"),PassiveAdmission.Skills[0].PassiveStats[0].Values[0],0.5);
    TestFalse(TEXT("String-valued passive amounts rejected"),CelestPlayProtocol::ParseAdmission(WithPassive.Replace(TEXT("[0.5,1]"),TEXT("[\"0.5\",1]")),PassiveAdmission));
    TestFalse(TEXT("Incomplete passive rank columns rejected"),CelestPlayProtocol::ParseAdmission(WithPassive.Replace(TEXT("[0.5,1]"),TEXT("[0.5]")),PassiveAdmission));
    TestFalse(TEXT("Unknown source attributes rejected"),CelestPlayProtocol::ParseAdmission(WithPassive.Replace(TEXT("\"sourceAttribute\":\"\""),TEXT("\"sourceAttribute\":\"unknown\"")),PassiveAdmission));
    FCelestAdmission Admission;
    const FString BuffSkill=TEXT(R"("skillCatalog":[{"number":191,"name":"Flinke Füße","type":"buff","description":"Speed","maximumLevel":1,"minimumCharacterLevel":25,"firstPointCost":80,"learnedLevel":1,"learnedLevelKnown":true,"movementBuffRanks":[{"movementPoints":1,"mana":47,"castSeconds":0.2,"cooldownSeconds":60,"durationSeconds":600}]}])");
    const FString WithBuff=WithStats.Replace(TEXT("\"skillCatalog\":[]"),*BuffSkill).Replace(TEXT("\"position\":\"12,34,56\""),TEXT("\"activeBuffs\":[{\"number\":191,\"level\":1,\"remainingSeconds\":123.5}],\"position\":\"12,34,56\""));
    FCelestAdmission BuffAdmission;
    TestTrue(TEXT("Numeric movement ranks and remaining buff duration parse"),CelestPlayProtocol::ParseAdmission(WithBuff,BuffAdmission));
    if(BuffAdmission.State.ActiveBuffs.Num())TestEqual(TEXT("Saved duration is retained"),BuffAdmission.State.ActiveBuffs[0].RemainingSeconds,123.5);
    TestFalse(TEXT("Invalid saved buff duration rejected"),CelestPlayProtocol::ParseAdmission(WithBuff.Replace(TEXT("123.5"),TEXT("601")),BuffAdmission));
    TestFalse(TEXT("Incomplete numeric movement rank rejected"),CelestPlayProtocol::ParseAdmission(WithBuff.Replace(TEXT("\"movementPoints\":1,"),TEXT("")),BuffAdmission));
    TestFalse(TEXT("Missing stat profile rejected"), CelestPlayProtocol::ParseAdmission(Json, Admission));
    TestTrue(TEXT("Dedicated character load parses existing DB fields"), CelestPlayProtocol::ParseAdmission(WithStats, Admission));
    FCelestAdmission QuestAdmission;
    const FString WithQuests=WithStats.Replace(TEXT("\"position\":\"12,34,56\""),TEXT("\"completedSkillQuests\":[\"foundation\",\"specialization\"],\"position\":\"12,34,56\""));
    TestTrue(TEXT("Stored quest completions reload on admission"),CelestPlayProtocol::ParseAdmission(WithQuests,QuestAdmission));
    TestEqual(TEXT("Both completed quest keys arrive"),QuestAdmission.State.CompletedSkillQuests.Num(),2);
    TestFalse(TEXT("Unknown quest marker rejected"),CelestPlayProtocol::ParseAdmission(WithQuests.Replace(TEXT("specialization"),TEXT("unknown")),QuestAdmission));
    TestFalse(TEXT("Duplicate quest marker rejected"),CelestPlayProtocol::ParseAdmission(WithQuests.Replace(TEXT("specialization"),TEXT("foundation")),QuestAdmission));
    const FString TooltipSkill=TEXT(R"([{"number":1,"name":"Erleuchtung","type":"passive","description":"Stärkt deine Attribute.","maximumLevel":3,"minimumCharacterLevel":1,"firstPointCost":1,"learnedLevel":0,"learnedLevelKnown":true,"tooltipCategory":"Passiv","tooltipRows":[{"key":"stat.int","label":"Intelligenz","values":["+0,5","+1","+1,5"]}]}])");
    const FString WithTooltip=WithStats.Replace(TEXT("\"skillCatalog\":[]"),*(TEXT("\"skillCatalog\":")+TooltipSkill));
    TestTrue(TEXT("Rank value columns parse on admission"),CelestPlayProtocol::ParseAdmission(WithTooltip,Admission));
    TestEqual(TEXT("All three tooltip rank values arrive"),Admission.Skills[0].TooltipRows[0].Values.Num(),3);
    TestFalse(TEXT("Incomplete tooltip columns rejected"),CelestPlayProtocol::ParseAdmission(WithTooltip.Replace(TEXT("\"+0,5\",\"+1\",\"+1,5\""),TEXT("\"+0,5\",\"+1\"")),Admission));
    TestFalse(TEXT("Non-text tooltip values rejected"),CelestPlayProtocol::ParseAdmission(WithTooltip.Replace(TEXT("\"+1,5\""),TEXT("1.5")),Admission));
    const FString WithProjectile=WithStats.Replace(TEXT("\"skillCatalog\":[]"),TEXT(R"("skillCatalog":[{"number":36,"maximumLevel":1,"minimumCharacterLevel":6,"firstPointCost":12,"learnedLevel":1,"name":"Energy","type":"skill","description":"Spell","learnedLevelKnown":true,"projectileRanks":[{"baseDamage":63,"mana":16,"castSeconds":0.1,"cooldownSeconds":12}]}])"));
    TestTrue(TEXT("Numeric projectile rank parses independently of tooltip strings"),CelestPlayProtocol::ParseAdmission(WithProjectile,Admission));
    if(Admission.Skills.Num() && Admission.Skills[0].ProjectileRanks.Num())TestEqual(TEXT("Fractional cast time survives transport"),Admission.Skills[0].ProjectileRanks[0].CastSeconds,.1);
    TestFalse(TEXT("Negative spell mana rejected"),CelestPlayProtocol::ParseAdmission(WithProjectile.Replace(TEXT("\"mana\":16"),TEXT("\"mana\":-1")),Admission));
    TestFalse(TEXT("Incomplete projectile rank table rejected"),CelestPlayProtocol::ParseAdmission(WithProjectile.Replace(TEXT("\"maximumLevel\":1"),TEXT("\"maximumLevel\":2")),Admission));
    TestTrue(TEXT("Authenticated executable ranks do not require a duplicate client skill-number allowlist"),CelestPlayProtocol::ParseAdmission(WithProjectile.Replace(TEXT("\"number\":36"),TEXT("\"number\":99")),Admission));
    TestTrue(TEXT("Original contract state restored"),CelestPlayProtocol::ParseAdmission(WithStats,Admission));
    TestEqual(TEXT("Saved position restored"), Admission.State.Position, FVector(12,34,56));
    TestEqual(TEXT("Experience loaded"), Admission.State.Experience, static_cast<int64>(25));
    TestTrue(TEXT("Nonzero legacy position recognized"), Admission.bHasSavedPosition);
    TestEqual(TEXT("Legacy character uses base toolbar mode"), Admission.State.ToolbarSettings.Mode, 0);
    TestFalse(TEXT("Missing HUD profile starts unlocked"), Admission.State.ToolbarSettings.bIsLocked);
    const FString WithHud = WithStats.Replace(TEXT("\"position\":\"12,34,56\""), TEXT("\"position\":\"12,34,56\",\"hudProfile\":{\"fastSettings\":{\"toolbar\":{\"mode\":3,\"isLocked\":false}},\"settings\":{}}"));
    TestTrue(TEXT("Saved HUD profile loads on admission"), CelestPlayProtocol::ParseAdmission(WithHud, Admission));
    TestEqual(TEXT("Right-only mode restored"), Admission.State.ToolbarSettings.Mode, 3);
    TestFalse(TEXT("Unlocked state restored"), Admission.State.ToolbarSettings.bIsLocked);
    TestFalse(TEXT("Invalid saved toolbar mode rejected"), CelestPlayProtocol::ParseAdmission(WithHud.Replace(TEXT("\"mode\":3"), TEXT("\"mode\":4")), Admission));
    TestFalse(TEXT("Non-integer progression rejected"), CelestPlayProtocol::ParseAdmission(WithStats.Replace(TEXT("\"experience\":25"), TEXT("\"experience\":1.5")), Admission));
    TestFalse(TEXT("Bad coordinate string rejected"), CelestPlayProtocol::ParseAdmission(WithStats.Replace(TEXT("12,34,56"), TEXT("12,broken,56")), Admission));
    FString Body;
    TestTrue(TEXT("Server snapshot serializes"), CelestPlayProtocol::SaveBody(Lease, 1, TEXT("fixture-save-0001"), true, Admission.State, Body));
    TestTrue(TEXT("Snapshot includes toolbar mode"), Body.Contains(TEXT("\"mode\": 3")) || Body.Contains(TEXT("\"mode\":3")));
    TestTrue(TEXT("Snapshot includes lock state"), Body.Contains(TEXT("\"isLocked\": false")) || Body.Contains(TEXT("\"isLocked\":false")));
    TestTrue(TEXT("Final save releases character"), Body.Contains(TEXT("\"release\": true")) || Body.Contains(TEXT("\"release\":true")));
    TestFalse(TEXT("No arbitrary legacy inventory persistence"), Body.Contains(TEXT("\"inventory\"")) || Body.Contains(TEXT("\"skills\"")) || Body.Contains(TEXT("accountID")));
    FCelestInventoryState Bag;
    const FString ItemId=FString::ChrN(32,'a');
    TestTrue(TEXT("Item X occupies first free inventory slot"),Bag.AddItemX(ItemId));
    TestFalse(TEXT("Same item cannot be acquired twice"),Bag.AddItemX(ItemId));
    TestFalse(TEXT("Lock rejects bag to F1 assignment"),Bag.AssignItem(ItemId,0,0,true));
    TestTrue(TEXT("Unlocked bag to F1 assignment"),Bag.AssignItem(ItemId,0,0,false));
    TestFalse(TEXT("Lock rejects moving F1 to F2"),Bag.AssignItem(ItemId,0,1,true));
    TestEqual(TEXT("Rejected move preserves F1"),Bag.Toolbar[0],ItemId);
    TestFalse(TEXT("Unlocked number row still rejects items"),Bag.AssignItem(ItemId,1,0,false));
    TestEqual(TEXT("Rejected number-row move preserves F1"),Bag.Toolbar[0],ItemId);
    TestTrue(TEXT("Unlocked F1 to F2 move"),Bag.AssignItem(ItemId,0,1,false));
    TestTrue(TEXT("Moving clears F1 and fills F2"),Bag.Toolbar[0].IsEmpty() && Bag.Toolbar[1]==ItemId);
    TestEqual(TEXT("Toolbar reference does not remove bag item"),Bag.Entries.Num(),1);
    for(int32 Index=1;Index<FCelestInventoryState::Capacity;++Index) TestTrue(TEXT("Nonstackable items fill individual slots"),Bag.AddItemX(FString::Printf(TEXT("%032x"),Index)));
    TestFalse(TEXT("Sixty-fifth item is rejected"),Bag.AddItemX(FString::ChrN(32,'b')));
    TestEqual(TEXT("Full inventory stays at sixty-four"),Bag.Entries.Num(),FCelestInventoryState::Capacity);
    FCelestInventoryState Sparse;
    const FString FirstId=FString::ChrN(32,'c'),SecondId=FString::ChrN(32,'d');
    Sparse.AddItemX(FirstId); Sparse.AddItemX(SecondId);
    Sparse.Entries[0].Slot=31; Sparse.Entries[1].Slot=7;
    Sparse.AssignItem(FirstId,0,2,false);
    // Synthetic catalog metadata verifies filtering without accepting new runtime item definitions.
    Sparse.Entries[0].Category=ECelestItemCategory::Equipment;
    Sparse.Entries[1].Category=ECelestItemCategory::Material;
    TestEqual(TEXT("Equipment view retains real source slot"),Sparse.VisibleSlots(ECelestItemCategory::Equipment,true)[0],31);
    TestEqual(TEXT("Material view retains real source slot"),Sparse.VisibleSlots(ECelestItemCategory::Material,true)[0],7);
    TestEqual(TEXT("All view retains full inventory grid"),Sparse.VisibleSlots(ECelestItemCategory::Other,false).Num(),64);
    TestEqual(TEXT("Filtering never moves the underlying inventory"),Sparse.Entries[0].Slot,31);
    TestTrue(TEXT("Sparse inventory compacts"),Sparse.Compact());
    TestEqual(TEXT("Packing follows original slot order rather than array order"),Sparse.Entries[0].InstanceId,SecondId);
    TestEqual(TEXT("First packed item occupies zero"),Sparse.Entries[0].Slot,0);
    TestEqual(TEXT("Second packed item occupies one"),Sparse.Entries[1].Slot,1);
    TestEqual(TEXT("Packing preserves toolbar identity"),Sparse.Toolbar[2],FirstId);
    TestTrue(TEXT("Packed inventory remains valid"),Sparse.IsValid());
    TestFalse(TEXT("Already packed inventory needs no repeated save"),Sparse.Compact());
    Sparse.Entries[1].Slot=0;
    TestFalse(TEXT("Packing rejects corrupt inventory instead of repairing duplicates"),Sparse.Compact());
    TestEqual(TEXT("Rejected packing does not mutate invalid source"),Sparse.Entries[1].Slot,0);
    FCelestInventoryState EmptyBag;
    TestFalse(TEXT("Empty bag is already packed"),EmptyBag.Compact());
    TestEqual(TEXT("Test item is not falsely classed as equipment"),Bag.VisibleSlots(ECelestItemCategory::Equipment,true).Num(),0);
    Admission.State.Inventory=Bag;
    TestTrue(TEXT("Full inventory and toolbar serialize for database save"),CelestPlayProtocol::SaveBody(Lease,2,TEXT("fixture-save-0002"),true,Admission.State,Body));
    TestTrue(TEXT("Inventory snapshot includes stable instance IDs"),Body.Contains(ItemId) && Body.Contains(TEXT("inventoryState")));
    TestTrue(TEXT("Save acknowledgement accepted"), CelestPlayProtocol::ParseSave(TEXT("{\"saved\":true,\"sequence\":1,\"released\":true}"), 1, true));
    TestFalse(TEXT("Wrong revision cannot acknowledge a save"), CelestPlayProtocol::ParseSave(TEXT("{\"saved\":true,\"sequence\":2,\"released\":true}"), 1, true));
    FCelestFrontendResult Ticket;
    TestFalse(TEXT("A travel URL cannot inject game options"), CelestFrontendProtocol::ParseCharacters(ECelestFrontendOperation::RequestPlayTicket, FString::Printf(TEXT("{\"ticket\":\"%s\",\"characterID\":\"0123456789abcdef01234567\",\"serverAddress\":\"127.0.0.1:7777?game=forged\"}"), *Lease), Ticket));
    FCelestSkillSummary Skill; Skill.bLearnedLevelKnown=true; Skill.MinimumCharacterLevel=8;
    Skill.MaximumLevel=2; Skill.RankCosts={10,20};
    TestFalse(TEXT("Learning rejects insufficient character level"),Skill.CanLearn(7,500));
    TestFalse(TEXT("Learning rejects insufficient points"),Skill.CanLearn(8,9));
    TestTrue(TEXT("Learning accepts exact price"),Skill.CanLearn(8,10));
    Skill.LearnedLevel=1;
    TestFalse(TEXT("Unconfirmed later rank levels cannot be invented"),Skill.CanLearn(80,500));
    Skill.bFurtherLevelsDefined=true; TestTrue(TEXT("Confirmed later rank can be learned"),Skill.CanLearn(8,20));
    Skill.LearnedLevel=2; TestFalse(TEXT("Maximum rank cannot be exceeded"),Skill.CanLearn(80,500));
    FCelestLearnedSkill Rank; Rank.Number=5; Rank.Level=1; Admission.State.LearnedSkills={Rank};
    TestTrue(TEXT("Learned ranks serialize with scalar skill points"),CelestPlayProtocol::SaveBody(Lease,3,TEXT("fixture-save-0003"),false,Admission.State,Body));
    TestTrue(TEXT("Learned skill uses separate character state"),Body.Contains(TEXT("learnedSkills")));
    {
        TArray<FCelestSkillSummary> Catalog;
        const TArray<TPair<int32,int32>> Levels={{5,1},{10,33},{14,8},{18,15},{25,8},{37,22},{43,9},{51,6},{53,17},{63,12},{86,55},{88,65},{97,21},{121,37},{122,27},{133,5},{134,3},{135,3},{136,5},{137,5},{138,3},{139,2},{142,10},{144,4},{150,37},{152,23},{153,20},{154,30},{156,60},{157,60},{201,2},{226,42}};
        for (const auto& L:Levels) { FCelestSkillSummary S; S.Number=L.Key; S.MinimumCharacterLevel=L.Value; S.bRaceCore=S.Number==5; S.Type=TEXT("skill"); Catalog.Add(S); }
        const auto Layout=CelestSkillTree::Arrange(Catalog);
        TestEqual(TEXT("hunter layout contains every class skill"),Layout.Nodes.Num(),Catalog.Num());
        const auto* BindingPosition=Layout.Nodes.FindByPredicate([](const auto& N){return N.Number==134;});
        const auto* CompanionPosition=Layout.Nodes.FindByPredicate([](const auto& N){return N.Number==226;});
        TestTrue(TEXT("Special companion sits immediately left of binding despite its later unlock level"),BindingPosition && CompanionPosition && CompanionPosition->Position.X<BindingPosition->Position.X && CompanionPosition->Position.Y==BindingPosition->Position.Y);
        auto HunterX=[&Layout](int32 Number){return Layout.Nodes.FindByPredicate([Number](const auto& N){return N.Number==Number;})->Position.X;};
        TestTrue(TEXT("Bow training has its own lane left of fire arrow"),HunterX(18)<HunterX(51));
        for (int32 Number:{63,53,97,37,121}) TestEqual(TEXT("Hunter attack path continues below fire arrow"),HunterX(Number),HunterX(51));
        for (int32 Number:{122,153,152,154,10,150}) TestTrue(TEXT("Hunter side branches spread to the right"),HunterX(Number)>HunterX(51));
        for (int32 Number:{154,10,150}) TestEqual(TEXT("Full draw, falcon eye, hunt and companion power share one lane"),HunterX(Number),HunterX(122));

        for (int32 A=0;A<Layout.Nodes.Num();++A) for (int32 B=A+1;B<Layout.Nodes.Num();++B)
        {
            const auto& P=Layout.Nodes[A]; const auto& Q=Layout.Nodes[B];
            if (P.Number!=144 && P.Number!=226 && P.Number!=237 && P.Number!=244 && Q.Number!=144 && Q.Number!=226 && Q.Number!=237 && Q.Number!=244 && P.Level==Q.Level) TestEqual(TEXT("Same learning levels share a row"),P.Position.Y,Q.Position.Y);
            if (P.Number!=144 && P.Number!=226 && P.Number!=237 && P.Number!=244 && Q.Number!=144 && Q.Number!=226 && Q.Number!=237 && Q.Number!=244 && P.Level<Q.Level) TestTrue(TEXT("Later levels are below earlier levels"),P.Position.Y<Q.Position.Y);
            TestTrue(TEXT("Class skill nodes do not overlap"),FMath::Abs(P.Position.X-Q.Position.X)>=184 || FMath::Abs(P.Position.Y-Q.Position.Y)>=120);
        }
    }
    {
        TArray<FCelestSkillSummary> Catalog;
        const TArray<TPair<int32,int32>> Levels={{2,1},{44,9},{48,23},{49,6},{72,12},{83,27},{99,37},{100,12},{103,42},{104,60},{105,60},{110,21},{120,15},{133,5},{134,3},{135,3},{136,5},{137,5},{138,3},{139,2},{144,4},{178,20},{180,65},{181,30},{201,2},{209,60},{214,22},{232,17},{235,47},{236,33},{237,42},{241,55}};
        for (const auto& L:Levels) { FCelestSkillSummary S; S.Number=L.Key; S.MinimumCharacterLevel=L.Value; S.bRaceCore=S.Number==2; S.Type=TEXT("skill"); Catalog.Add(S); }
        const auto Layout=CelestSkillTree::Arrange(Catalog);
        TestEqual(TEXT("ritualist layout contains every class skill"),Layout.Nodes.Num(),Catalog.Num());
        for (int32 A=0;A<Layout.Nodes.Num();++A) for (int32 B=A+1;B<Layout.Nodes.Num();++B)
        {
            const auto& P=Layout.Nodes[A]; const auto& Q=Layout.Nodes[B];
            if (P.Number!=144 && P.Number!=226 && P.Number!=237 && P.Number!=244 && Q.Number!=144 && Q.Number!=226 && Q.Number!=237 && Q.Number!=244 && P.Level==Q.Level) TestEqual(TEXT("Same learning levels share a row"),P.Position.Y,Q.Position.Y);
            if (P.Number!=144 && P.Number!=226 && P.Number!=237 && P.Number!=244 && Q.Number!=144 && Q.Number!=226 && Q.Number!=237 && Q.Number!=244 && P.Level<Q.Level) TestTrue(TEXT("Later levels are below earlier levels"),P.Position.Y<Q.Position.Y);
            TestTrue(TEXT("Class skill nodes do not overlap"),FMath::Abs(P.Position.X-Q.Position.X)>=184 || FMath::Abs(P.Position.Y-Q.Position.Y)>=120);
        }
    }
    {
        TArray<FCelestSkillSummary> Catalog;
        const TArray<TPair<int32,int32>> Levels={{1,1},{6,25},{9,30},{29,12},{30,10},{36,6},{44,9},{118,65},{125,17},{132,15},{133,5},{134,3},{135,3},{136,5},{137,5},{138,3},{139,2},{144,4},{193,20},{194,35},{201,2},{203,37},{204,47},{212,60},{219,23},{220,27},{221,22},{222,60},{225,20},{244,42},{253,55},{261,33}};
        for (const auto& L:Levels) { FCelestSkillSummary S; S.Number=L.Key; S.MinimumCharacterLevel=L.Value; S.bRaceCore=S.Number==1; S.Type=TEXT("skill"); Catalog.Add(S); }
        const auto Layout=CelestSkillTree::Arrange(Catalog);
        TestEqual(TEXT("druid layout contains every class skill"),Layout.Nodes.Num(),Catalog.Num());
        for (int32 A=0;A<Layout.Nodes.Num();++A) for (int32 B=A+1;B<Layout.Nodes.Num();++B)
        {
            const auto& P=Layout.Nodes[A]; const auto& Q=Layout.Nodes[B];
            if (P.Number!=144 && P.Number!=226 && P.Number!=237 && P.Number!=244 && Q.Number!=144 && Q.Number!=226 && Q.Number!=237 && Q.Number!=244 && P.Level==Q.Level) TestEqual(TEXT("Same learning levels share a row"),P.Position.Y,Q.Position.Y);
            if (P.Number!=144 && P.Number!=226 && P.Number!=237 && P.Number!=244 && Q.Number!=144 && Q.Number!=226 && Q.Number!=237 && Q.Number!=244 && P.Level<Q.Level) TestTrue(TEXT("Later levels are below earlier levels"),P.Position.Y<Q.Position.Y);
            TestTrue(TEXT("Class skill nodes do not overlap"),FMath::Abs(P.Position.X-Q.Position.X)>=184 || FMath::Abs(P.Position.Y-Q.Position.Y)>=120);
        }
    }
    {
        FCelestSkillSummary Wood; Wood.Number=61; Wood.bLearnedLevelKnown=true; Wood.LearnedLevel=1;
        FCelestSkillSummary Mighty; Mighty.Number=77; Mighty.bLearnedLevelKnown=true;
        FCelestLearnedSkill Need; Need.Number=61; Need.Level=1; Mighty.Requirements={Need}; Mighty.FurtherPrerequisiteLevel=3;
        TestTrue(TEXT("Mighty blow first rank requires wood splitter one"),Mighty.PrerequisitesMet({Wood}));
        Mighty.LearnedLevel=1;
        TestFalse(TEXT("Mighty blow upgrades use predecessor three"),Mighty.PrerequisitesMet({Wood}));
        Wood.LearnedLevel=3; TestTrue(TEXT("Predecessor three opens mighty blow upgrades"),Mighty.PrerequisitesMet({Wood}));
        for (int32 SecondAttack:{30,77})
        {
            const int32 FirstAttack=SecondAttack==30?36:61;
            TArray<FCelestSkillSummary> Catalog;
            for (const auto& Pair:TArray<TPair<int32,int32>>{{5,1},{201,2},{139,2},{144,4},{45,9},{FirstAttack,6},{SecondAttack,10}})
            { FCelestSkillSummary V; V.Number=Pair.Key; V.MinimumCharacterLevel=Pair.Value; V.bRaceCore=V.Number==5; V.Type=V.Number==FirstAttack?TEXT("skill"):TEXT("passive"); Catalog.Add(V); }
            auto* Child=Catalog.FindByPredicate([SecondAttack](const auto& V){return V.Number==SecondAttack;}); Need.Number=FirstAttack; Need.Level=1; Child->Requirements={Need};
            const auto Layout=CelestSkillTree::Arrange(Catalog);
            auto Pos=[&Layout](int32 Number){return Layout.Nodes.FindByPredicate([Number](const auto& N){return N.Number==Number;})->Position;};
            TestEqual(TEXT("Armor is beside stamina in shared layout"),Pos(144).Y,Pos(139).Y);
            TestEqual(TEXT("Second starter attack follows the first attack lane"),Pos(SecondAttack).X,Pos(FirstAttack).X);
            const auto Edges=CelestSkillTree::Connect(Layout,Catalog);
            TestTrue(TEXT("Second starter attack has a connection"),Edges.Num()==1 && Edges[0].Target==SecondAttack);
        }
    }
    // Reviewed catalog snapshots exercise complete class geometry, including still-unassigned skills.
    {
        auto Intersects=[](FVector2D A,FVector2D B,FVector2D Min,FVector2D Max)
        {
            double Low=0,High=1;
            for (int32 Axis=0;Axis<2;++Axis) { const double D=B[Axis]-A[Axis];
                if (FMath::Abs(D)<.0001) { if (A[Axis]<Min[Axis] || A[Axis]>Max[Axis]) return false; }
                else { double T0=(Min[Axis]-A[Axis])/D,T1=(Max[Axis]-A[Axis])/D; if(T0>T1)Swap(T0,T1); Low=FMath::Max(Low,T0); High=FMath::Min(High,T1); if(Low>High)return false; }
            } return true;
        };
        {
            // Herbalist reviewed catalog.
            TArray<FCelestSkillSummary> Catalog;
            { FCelestSkillSummary S; S.Number=4; S.MinimumCharacterLevel=30; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=5; S.MinimumCharacterLevel=1; S.bRaceCore=true; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=16; S.MinimumCharacterLevel=6; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=201; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=29; S.MinimumCharacterLevel=12; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("water"); { FCelestLearnedSkill R; R.Number=31; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=31; S.MinimumCharacterLevel=10; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=16; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=32; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=205; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=44; S.MinimumCharacterLevel=9; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=144; R.Level=3; S.Requirements.Add(R); } { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=46; S.MinimumCharacterLevel=20; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=29; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=56; S.MinimumCharacterLevel=37; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=69; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=57; S.MinimumCharacterLevel=55; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=84; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=69; S.MinimumCharacterLevel=27; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=31; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=71; S.MinimumCharacterLevel=25; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=165; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=81; S.MinimumCharacterLevel=42; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=71; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=84; S.MinimumCharacterLevel=42; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=56; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=112; S.MinimumCharacterLevel=65; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=57; R.Level=10; S.Requirements.Add(R); } { FCelestLearnedSkill R; R.Number=81; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=123; S.MinimumCharacterLevel=42; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=81; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=133; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=134; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=134; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=135; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=5; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=136; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=137; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=136; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=138; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=139; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=5; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=144; S.MinimumCharacterLevel=4; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=164; S.MinimumCharacterLevel=17; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=167; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=165; S.MinimumCharacterLevel=22; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=44; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=166; S.MinimumCharacterLevel=33; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=4; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=167; S.MinimumCharacterLevel=15; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=169; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=32; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=201; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=5; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=205; S.MinimumCharacterLevel=47; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=123; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=221; S.MinimumCharacterLevel=22; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("wind"); { FCelestLearnedSkill R; R.Number=29; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            const auto Layout=CelestSkillTree::Arrange(Catalog); const auto Edges=CelestSkillTree::Connect(Layout,Catalog);
            const auto* Nature=Layout.Nodes.FindByPredicate([](const auto& N){return N.Number==81;});
            const auto* Storm=Layout.Nodes.FindByPredicate([](const auto& N){return N.Number==112;});
            const auto* NatureLink=Edges.FindByPredicate([Nature](const auto& E){return E.Target==112 && FMath::IsNearlyEqual(E.Start.X,Nature->Position.X+92);});
            TestNotNull(TEXT("Storm has a nature-force connection"),NatureLink);
            if (NatureLink) {
                TestEqual(TEXT("Nature-force connection uses one elbow"),NatureLink->Route.Num(),3);
                TestEqual(TEXT("Storm connection enters from its right"),NatureLink->End,Storm->Position+FVector2D(128,52));
                TestEqual(TEXT("Nature-force connection descends straight"),NatureLink->Route[1].X,NatureLink->Start.X);
            }
            for(int32 A=0;A<Layout.Nodes.Num();++A)for(int32 B=A+1;B<Layout.Nodes.Num();++B)
            {const auto& P=Layout.Nodes[A];const auto& Q=Layout.Nodes[B];TestTrue(TEXT("Reviewed class nodes do not overlap"),FMath::Abs(P.Position.X-Q.Position.X)>=184||FMath::Abs(P.Position.Y-Q.Position.Y)>=120);}
            for(const auto& Edge:Edges)
            {
                const auto* Target=Catalog.FindByPredicate([&Edge](const auto& V){return V.Number==Edge.Target;});
                const TArray<FVector2D> Route=Edge.Route.IsEmpty()?TArray<FVector2D>{Edge.Start,Edge.End}:Edge.Route;
                for(int32 I=1;I<Route.Num();++I)
                {
                    TestTrue(TEXT("Reviewed class lines are orthogonal"),FMath::IsNearlyEqual(Route[I].X,Route[I-1].X)||FMath::IsNearlyEqual(Route[I].Y,Route[I-1].Y));
                    for(const auto& Other:Layout.Nodes)
                    { if(Other.Number==Edge.Target||Target->Requirements.ContainsByPredicate([&Other](const auto& R){return R.Number==Other.Number;}))continue;
                      TestFalse(*FString::Printf(TEXT("Reviewed line to %d avoids unrelated node %d"),Edge.Target,Other.Number),Intersects(Route[I-1],Route[I],Other.Position+FVector2D(1,1),Other.Position+FVector2D(183,116)));
                    }
                }
            }
        }
        {
            // Knight reviewed catalog.
            TArray<FCelestSkillSummary> Catalog;
            { FCelestSkillSummary S; S.Number=5; S.MinimumCharacterLevel=1; S.bRaceCore=true; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=19; S.MinimumCharacterLevel=21; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=158; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=23; S.MinimumCharacterLevel=27; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=77; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=28; S.MinimumCharacterLevel=55; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=95; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=40; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=158; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=42; S.MinimumCharacterLevel=30; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=55; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=45; S.MinimumCharacterLevel=9; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=144; R.Level=3; S.Requirements.Add(R); } { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=55; S.MinimumCharacterLevel=23; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=19; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=59; S.MinimumCharacterLevel=65; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=28; R.Level=3; S.Requirements.Add(R); } { FCelestLearnedSkill R; R.Number=141; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=75; S.MinimumCharacterLevel=22; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=140; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=77; S.MinimumCharacterLevel=10; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=82; S.MinimumCharacterLevel=47; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=107; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=93; S.MinimumCharacterLevel=15; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=94; S.MinimumCharacterLevel=17; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=93; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=95; S.MinimumCharacterLevel=37; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=93; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=102; S.MinimumCharacterLevel=15; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=107; S.MinimumCharacterLevel=35; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=171; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=114; S.MinimumCharacterLevel=42; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=75; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=133; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=134; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=134; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=135; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=5; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=136; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=137; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=136; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=138; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=139; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=5; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=140; S.MinimumCharacterLevel=20; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=45; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=141; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=28; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=144; S.MinimumCharacterLevel=4; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=158; S.MinimumCharacterLevel=12; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=160; S.MinimumCharacterLevel=25; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=102; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=171; S.MinimumCharacterLevel=33; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=144; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=201; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=5; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            const auto Layout=CelestSkillTree::Arrange(Catalog); const auto Edges=CelestSkillTree::Connect(Layout,Catalog);
            const auto* Armor=Layout.Nodes.FindByPredicate([](const auto& N){return N.Number==144;});
            const auto* Active=Layout.Nodes.FindByPredicate([](const auto& N){return N.Number==171;});
            const auto* ShieldStorm=Layout.Nodes.FindByPredicate([](const auto& N){return N.Number==95;});
            for (int32 Number:{171,107,82}) {
                const auto* Defense=Layout.Nodes.FindByPredicate([Number](const auto& N){return N.Number==Number;});
                TestTrue(TEXT("Knight defense branch stays left of armor training"),Defense->Position.X<Armor->Position.X);
                TestTrue(TEXT("Knight defense branch uses the far left free column"),Defense->Position.X<ShieldStorm->Position.X);
                TestEqual(TEXT("Knight defense branch shares one compact column"),Defense->Position.X,Active->Position.X);
            }
            const auto* DefenseLink=Edges.FindByPredicate([](const auto& E){return E.Target==171;});
            TestNotNull(TEXT("Armor still connects to active defense"),DefenseLink);
            if (DefenseLink) {
                TestEqual(TEXT("Armor branches into the defense lane near training"),DefenseLink->Route.Num(),4);
                TestEqual(TEXT("Armor enters active defense straight from above"),DefenseLink->End,Active->Position+FVector2D(92,16));
                TestEqual(TEXT("Defense connection has no final sideways jog"),DefenseLink->Route[2].X,DefenseLink->End.X);
                TestTrue(TEXT("Defense connection turns before the next training row"),DefenseLink->Route[2].Y<Armor->Position.Y+120);
            }
            for(int32 A=0;A<Layout.Nodes.Num();++A)for(int32 B=A+1;B<Layout.Nodes.Num();++B)
            {const auto& P=Layout.Nodes[A];const auto& Q=Layout.Nodes[B];TestTrue(TEXT("Reviewed class nodes do not overlap"),FMath::Abs(P.Position.X-Q.Position.X)>=184||FMath::Abs(P.Position.Y-Q.Position.Y)>=120);}
            for(const auto& Edge:Edges)
            {
                const auto* Target=Catalog.FindByPredicate([&Edge](const auto& V){return V.Number==Edge.Target;});
                const TArray<FVector2D> Route=Edge.Route.IsEmpty()?TArray<FVector2D>{Edge.Start,Edge.End}:Edge.Route;
                for(int32 I=1;I<Route.Num();++I)
                {
                    TestTrue(TEXT("Reviewed class lines are orthogonal"),FMath::IsNearlyEqual(Route[I].X,Route[I-1].X)||FMath::IsNearlyEqual(Route[I].Y,Route[I-1].Y));
                    for(const auto& Other:Layout.Nodes)
                    { if(Other.Number==Edge.Target||Target->Requirements.ContainsByPredicate([&Other](const auto& R){return R.Number==Other.Number;}))continue;
                      TestFalse(*FString::Printf(TEXT("Reviewed line to %d avoids unrelated node %d"),Edge.Target,Other.Number),Intersects(Route[I-1],Route[I],Other.Position+FVector2D(1,1),Other.Position+FVector2D(183,116)));
                    }
                }
            }
        }
        {
            // Rogue reviewed catalog.
            TArray<FCelestSkillSummary> Catalog;
            { FCelestSkillSummary S; S.Number=2; S.MinimumCharacterLevel=1; S.bRaceCore=true; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=17; S.MinimumCharacterLevel=12; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=20; S.MinimumCharacterLevel=37; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=22; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=22; S.MinimumCharacterLevel=15; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=27; S.MinimumCharacterLevel=6; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=201; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=43; S.MinimumCharacterLevel=9; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=144; R.Level=3; S.Requirements.Add(R); } { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=65; S.MinimumCharacterLevel=47; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=126; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=67; S.MinimumCharacterLevel=33; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=43; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=70; S.MinimumCharacterLevel=10; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=27; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=80; S.MinimumCharacterLevel=37; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=191; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=90; S.MinimumCharacterLevel=27; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=188; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=91; S.MinimumCharacterLevel=22; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=188; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=92; S.MinimumCharacterLevel=23; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=188; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=111; S.MinimumCharacterLevel=42; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=17; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=113; S.MinimumCharacterLevel=65; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=189; R.Level=3; S.Requirements.Add(R); } { FCelestLearnedSkill R; R.Number=243; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=115; S.MinimumCharacterLevel=42; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=111; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=126; S.MinimumCharacterLevel=47; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=111; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=133; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=134; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=134; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=135; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=2; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=136; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=137; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=136; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=138; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=139; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=2; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=144; S.MinimumCharacterLevel=4; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=146; S.MinimumCharacterLevel=30; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=43; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=188; S.MinimumCharacterLevel=21; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=43; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=189; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=146; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=191; S.MinimumCharacterLevel=25; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=201; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=2; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=238; S.MinimumCharacterLevel=55; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=80; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=243; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=70; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            const auto Layout=CelestSkillTree::Arrange(Catalog); const auto Edges=CelestSkillTree::Connect(Layout,Catalog);
            const auto* Perfection=Edges.FindByPredicate([](const auto& E){return E.Target==243;});
            TestTrue(TEXT("Technical perfection meets its bypass rail without a final sideways jog"),Perfection && Perfection->Route.Num()==3 && Perfection->Route[1].X==Perfection->End.X);
            const auto* Kunai=Edges.FindByPredicate([](const auto& E){return E.Target==70;});
            TestTrue(TEXT("Kunai stays directly below dark strike with a straight top connection"),Kunai && Kunai->Route.IsEmpty() && Kunai->Start.X==Kunai->End.X);
            const auto* StormBlade=Layout.Nodes.FindByPredicate([](const auto& N){return N.Number==111;});
            const auto* SonicBlade=Layout.Nodes.FindByPredicate([](const auto& N){return N.Number==115;});
            TestTrue(TEXT("Sonic blade branches to the right of storm blade on the same row"),SonicBlade->Position.X>StormBlade->Position.X && SonicBlade->Position.Y==StormBlade->Position.Y);
            for(int32 A=0;A<Layout.Nodes.Num();++A)for(int32 B=A+1;B<Layout.Nodes.Num();++B)
            {const auto& P=Layout.Nodes[A];const auto& Q=Layout.Nodes[B];TestTrue(TEXT("Reviewed class nodes do not overlap"),FMath::Abs(P.Position.X-Q.Position.X)>=184||FMath::Abs(P.Position.Y-Q.Position.Y)>=120);}
            for(const auto& Edge:Edges)
            {
                const auto* Target=Catalog.FindByPredicate([&Edge](const auto& V){return V.Number==Edge.Target;});
                const TArray<FVector2D> Route=Edge.Route.IsEmpty()?TArray<FVector2D>{Edge.Start,Edge.End}:Edge.Route;
                for(int32 I=1;I<Route.Num();++I)
                {
                    TestTrue(TEXT("Reviewed class lines are orthogonal"),FMath::IsNearlyEqual(Route[I].X,Route[I-1].X)||FMath::IsNearlyEqual(Route[I].Y,Route[I-1].Y));
                    for(const auto& Other:Layout.Nodes)
                    { if(Other.Number==Edge.Target||Target->Requirements.ContainsByPredicate([&Other](const auto& R){return R.Number==Other.Number;}))continue;
                      TestFalse(*FString::Printf(TEXT("Reviewed line to %d avoids unrelated node %d"),Edge.Target,Other.Number),Intersects(Route[I-1],Route[I],Other.Position+FVector2D(1,1),Other.Position+FVector2D(183,116)));
                    }
                }
            }
        }
        {
            TArray<FCelestSkillSummary> Catalog;
            { FCelestSkillSummary S; S.Number=5; S.MinimumCharacterLevel=1; S.bRaceCore=true; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=14; S.MinimumCharacterLevel=8; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=21; S.MinimumCharacterLevel=8; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=106; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=25; S.MinimumCharacterLevel=8; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=41; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=45; S.MinimumCharacterLevel=9; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=144; R.Level=3; S.Requirements.Add(R); } { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=67; S.MinimumCharacterLevel=33; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=145; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=75; S.MinimumCharacterLevel=22; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=45; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=106; S.MinimumCharacterLevel=21; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=251; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=114; S.MinimumCharacterLevel=42; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=75; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=126; S.MinimumCharacterLevel=47; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=106; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=133; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=134; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=134; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=135; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=5; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=136; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=137; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=136; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=138; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=139; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=5; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=144; S.MinimumCharacterLevel=4; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=145; S.MinimumCharacterLevel=30; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=45; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=147; S.MinimumCharacterLevel=30; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=149; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=148; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=147; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=149; S.MinimumCharacterLevel=25; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=75; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=150; S.MinimumCharacterLevel=37; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("companion"); { FCelestLearnedSkill R; R.Number=134; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=201; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=5; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=245; S.MinimumCharacterLevel=15; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=246; S.MinimumCharacterLevel=65; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=134; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=247; S.MinimumCharacterLevel=20; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=45; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=248; S.MinimumCharacterLevel=6; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=201; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=249; S.MinimumCharacterLevel=27; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=251; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=250; S.MinimumCharacterLevel=12; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=136; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=251; S.MinimumCharacterLevel=17; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=248; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            const auto Layout=CelestSkillTree::Arrange(Catalog); const auto Edges=CelestSkillTree::Connect(Layout,Catalog);
            if (Catalog.ContainsByPredicate([](const auto& S){return S.Number==244;}))
            {
                auto Pos=[&Layout](int32 N){return Layout.Nodes.FindByPredicate([N](const auto& V){return V.Number==N;})->Position;};
                TestTrue(TEXT("Druid thorn branch lies between club training and ice lance"),Pos(261).X>Pos(132).X && Pos(261).X<Pos(29).X);
                for (int32 Number:{220,253,261})
                {
                    const auto* E=Edges.FindByPredicate([Number](const auto& V){return V.Target==Number;});
                    TestTrue(TEXT("Druid adjusted branch meets its node vertically without a last-minute sideways jog"),E && E->Route.Num()>1 && E->Route.Last().X==E->Route[E->Route.Num()-2].X);
                }
            }
            for(int32 A=0;A<Layout.Nodes.Num();++A)for(int32 B=A+1;B<Layout.Nodes.Num();++B)
            {const auto& P=Layout.Nodes[A];const auto& Q=Layout.Nodes[B];TestTrue(TEXT("Reviewed class nodes do not overlap"),FMath::Abs(P.Position.X-Q.Position.X)>=184||FMath::Abs(P.Position.Y-Q.Position.Y)>=120);}
            for(const auto& Edge:Edges)
            {
                const auto* Target=Catalog.FindByPredicate([&Edge](const auto& V){return V.Number==Edge.Target;});
                const TArray<FVector2D> Route=Edge.Route.IsEmpty()?TArray<FVector2D>{Edge.Start,Edge.End}:Edge.Route;
                for(int32 I=1;I<Route.Num();++I)
                {
                    TestTrue(TEXT("Reviewed class lines are orthogonal"),FMath::IsNearlyEqual(Route[I].X,Route[I-1].X)||FMath::IsNearlyEqual(Route[I].Y,Route[I-1].Y));
                    for(const auto& Other:Layout.Nodes)
                    { if(Other.Number==Edge.Target||Target->Requirements.ContainsByPredicate([&Other](const auto& R){return R.Number==Other.Number;}))continue;
                      TestFalse(*FString::Printf(TEXT("Reviewed line to %d avoids unrelated node %d"),Edge.Target,Other.Number),Intersects(Route[I-1],Route[I],Other.Position+FVector2D(1,1),Other.Position+FVector2D(183,116)));
                    }
                }
            }
        }
        {
            TArray<FCelestSkillSummary> Catalog;
            { FCelestSkillSummary S; S.Number=5; S.MinimumCharacterLevel=1; S.bRaceCore=true; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=13; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=161; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=26; S.MinimumCharacterLevel=15; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=34; S.MinimumCharacterLevel=25; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=75; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=45; S.MinimumCharacterLevel=9; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=144; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=52; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=163; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=61; S.MinimumCharacterLevel=6; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=201; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=75; S.MinimumCharacterLevel=22; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=45; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=77; S.MinimumCharacterLevel=10; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=61; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=96; S.MinimumCharacterLevel=17; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=77; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=106; S.MinimumCharacterLevel=21; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=96; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=109; S.MinimumCharacterLevel=37; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=161; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=114; S.MinimumCharacterLevel=42; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=145; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=127; S.MinimumCharacterLevel=50; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=161; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=128; S.MinimumCharacterLevel=35; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=161; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=133; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=134; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=134; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=135; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=5; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=136; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=137; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=136; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=138; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=139; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=5; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=140; S.MinimumCharacterLevel=20; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=45; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=144; S.MinimumCharacterLevel=4; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=145; S.MinimumCharacterLevel=30; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=75; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=158; S.MinimumCharacterLevel=12; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=161; S.MinimumCharacterLevel=35; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=162; S.MinimumCharacterLevel=33; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=26; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=163; S.MinimumCharacterLevel=55; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=127; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=201; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=5; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=230; S.MinimumCharacterLevel=65; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=233; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=233; S.MinimumCharacterLevel=47; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=106; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            const auto Layout=CelestSkillTree::Arrange(Catalog); const auto Edges=CelestSkillTree::Connect(Layout,Catalog);
            if (Catalog.ContainsByPredicate([](const auto& S){return S.Number==244;}))
            {
                auto Pos=[&Layout](int32 N){return Layout.Nodes.FindByPredicate([N](const auto& V){return V.Number==N;})->Position;};
                TestTrue(TEXT("Druid thorn branch lies between club training and ice lance"),Pos(261).X>Pos(132).X && Pos(261).X<Pos(29).X);
                for (int32 Number:{220,253,261})
                {
                    const auto* E=Edges.FindByPredicate([Number](const auto& V){return V.Target==Number;});
                    TestTrue(TEXT("Druid adjusted branch meets its node vertically without a last-minute sideways jog"),E && E->Route.Num()>1 && E->Route.Last().X==E->Route[E->Route.Num()-2].X);
                }
            }
            for(int32 A=0;A<Layout.Nodes.Num();++A)for(int32 B=A+1;B<Layout.Nodes.Num();++B)
            {const auto& P=Layout.Nodes[A];const auto& Q=Layout.Nodes[B];TestTrue(TEXT("Reviewed class nodes do not overlap"),FMath::Abs(P.Position.X-Q.Position.X)>=184||FMath::Abs(P.Position.Y-Q.Position.Y)>=120);}
            for(const auto& Edge:Edges)
            {
                const auto* Target=Catalog.FindByPredicate([&Edge](const auto& V){return V.Number==Edge.Target;});
                const TArray<FVector2D> Route=Edge.Route.IsEmpty()?TArray<FVector2D>{Edge.Start,Edge.End}:Edge.Route;
                for(int32 I=1;I<Route.Num();++I)
                {
                    TestTrue(TEXT("Reviewed class lines are orthogonal"),FMath::IsNearlyEqual(Route[I].X,Route[I-1].X)||FMath::IsNearlyEqual(Route[I].Y,Route[I-1].Y));
                    for(const auto& Other:Layout.Nodes)
                    { if(Other.Number==Edge.Target||Target->Requirements.ContainsByPredicate([&Other](const auto& R){return R.Number==Other.Number;}))continue;
                      TestFalse(*FString::Printf(TEXT("Reviewed line to %d avoids unrelated node %d"),Edge.Target,Other.Number),Intersects(Route[I-1],Route[I],Other.Position+FVector2D(1,1),Other.Position+FVector2D(183,116)));
                    }
                }
            }
        }
        {
            TArray<FCelestSkillSummary> Catalog;
            { FCelestSkillSummary S; S.Number=1; S.MinimumCharacterLevel=1; S.bRaceCore=true; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=6; S.MinimumCharacterLevel=25; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=9; S.MinimumCharacterLevel=30; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=6; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=29; S.MinimumCharacterLevel=12; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("water"); { FCelestLearnedSkill R; R.Number=30; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=30; S.MinimumCharacterLevel=10; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("water"); { FCelestLearnedSkill R; R.Number=36; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=36; S.MinimumCharacterLevel=6; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=201; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=44; S.MinimumCharacterLevel=9; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=144; R.Level=3; S.Requirements.Add(R); } { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=118; S.MinimumCharacterLevel=65; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("wind"); { FCelestLearnedSkill R; R.Number=221; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=125; S.MinimumCharacterLevel=17; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("wind"); { FCelestLearnedSkill R; R.Number=29; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=132; S.MinimumCharacterLevel=15; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=133; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=134; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=134; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=135; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=1; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=136; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=137; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=136; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=138; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=139; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=1; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=144; S.MinimumCharacterLevel=4; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=193; S.MinimumCharacterLevel=20; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("water"); { FCelestLearnedSkill R; R.Number=44; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=194; S.MinimumCharacterLevel=35; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=9; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=201; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=1; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=203; S.MinimumCharacterLevel=37; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=194; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=204; S.MinimumCharacterLevel=47; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=9; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=212; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=194; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=219; S.MinimumCharacterLevel=23; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=221; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=220; S.MinimumCharacterLevel=27; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=44; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=221; S.MinimumCharacterLevel=22; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("wind"); { FCelestLearnedSkill R; R.Number=125; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=222; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=204; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=225; S.MinimumCharacterLevel=20; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=44; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=244; S.MinimumCharacterLevel=42; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("companion"); { FCelestLearnedSkill R; R.Number=134; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=253; S.MinimumCharacterLevel=55; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("wind"); { FCelestLearnedSkill R; R.Number=244; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=261; S.MinimumCharacterLevel=33; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=30; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            const auto Layout=CelestSkillTree::Arrange(Catalog); const auto Edges=CelestSkillTree::Connect(Layout,Catalog);
            if (Catalog.ContainsByPredicate([](const auto& S){return S.Number==244;}))
            {
                auto Pos=[&Layout](int32 N){return Layout.Nodes.FindByPredicate([N](const auto& V){return V.Number==N;})->Position;};
                TestTrue(TEXT("Druid thorn branch lies between club training and ice lance"),Pos(261).X>Pos(132).X && Pos(261).X<Pos(29).X);
                for (int32 Number:{220,253,261})
                {
                    const auto* E=Edges.FindByPredicate([Number](const auto& V){return V.Target==Number;});
                    TestTrue(TEXT("Druid adjusted branch meets its node vertically without a last-minute sideways jog"),E && E->Route.Num()>1 && E->Route.Last().X==E->Route[E->Route.Num()-2].X);
                }
            }
            for(int32 A=0;A<Layout.Nodes.Num();++A)for(int32 B=A+1;B<Layout.Nodes.Num();++B)
            {const auto& P=Layout.Nodes[A];const auto& Q=Layout.Nodes[B];TestTrue(TEXT("Reviewed class nodes do not overlap"),FMath::Abs(P.Position.X-Q.Position.X)>=184||FMath::Abs(P.Position.Y-Q.Position.Y)>=120);}
            for(const auto& Edge:Edges)
            {
                const auto* Target=Catalog.FindByPredicate([&Edge](const auto& V){return V.Number==Edge.Target;});
                const TArray<FVector2D> Route=Edge.Route.IsEmpty()?TArray<FVector2D>{Edge.Start,Edge.End}:Edge.Route;
                for(int32 I=1;I<Route.Num();++I)
                {
                    TestTrue(TEXT("Reviewed class lines are orthogonal"),FMath::IsNearlyEqual(Route[I].X,Route[I-1].X)||FMath::IsNearlyEqual(Route[I].Y,Route[I-1].Y));
                    for(const auto& Other:Layout.Nodes)
                    { if(Other.Number==Edge.Target||Target->Requirements.ContainsByPredicate([&Other](const auto& R){return R.Number==Other.Number;}))continue;
                      TestFalse(*FString::Printf(TEXT("Reviewed line to %d avoids unrelated node %d"),Edge.Target,Other.Number),Intersects(Route[I-1],Route[I],Other.Position+FVector2D(1,1),Other.Position+FVector2D(183,116)));
                    }
                }
            }
        }
        {
            TArray<FCelestSkillSummary> Catalog;
            { FCelestSkillSummary S; S.Number=1; S.MinimumCharacterLevel=1; S.bRaceCore=true; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=29; S.MinimumCharacterLevel=12; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("water"); { FCelestLearnedSkill R; R.Number=30; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=30; S.MinimumCharacterLevel=10; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("water"); { FCelestLearnedSkill R; R.Number=36; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=36; S.MinimumCharacterLevel=6; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=201; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=44; S.MinimumCharacterLevel=9; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=144; R.Level=3; S.Requirements.Add(R); } { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=54; S.MinimumCharacterLevel=30; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=240; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=58; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=197; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=60; S.MinimumCharacterLevel=20; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=44; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=64; S.MinimumCharacterLevel=17; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=143; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=68; S.MinimumCharacterLevel=12; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=29; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=78; S.MinimumCharacterLevel=55; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=108; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=101; S.MinimumCharacterLevel=65; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=217; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=108; S.MinimumCharacterLevel=23; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=197; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=124; S.MinimumCharacterLevel=21; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=64; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=133; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=134; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=134; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=135; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=1; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=136; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=137; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=136; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=138; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=139; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=1; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=143; S.MinimumCharacterLevel=15; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=44; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=144; S.MinimumCharacterLevel=4; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=197; S.MinimumCharacterLevel=20; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=64; R.Level=3; S.Requirements.Add(R); } { FCelestLearnedSkill R; R.Number=60; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=201; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=1; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=206; S.MinimumCharacterLevel=22; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=197; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=207; S.MinimumCharacterLevel=47; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=197; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=208; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=44; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=217; S.MinimumCharacterLevel=25; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=60; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=239; S.MinimumCharacterLevel=37; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=240; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=240; S.MinimumCharacterLevel=27; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=29; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=242; S.MinimumCharacterLevel=42; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=44; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            const auto Layout=CelestSkillTree::Arrange(Catalog); const auto Edges=CelestSkillTree::Connect(Layout,Catalog);
            if (Catalog.ContainsByPredicate([](const auto& S){return S.Number==244;}))
            {
                auto Pos=[&Layout](int32 N){return Layout.Nodes.FindByPredicate([N](const auto& V){return V.Number==N;})->Position;};
                TestTrue(TEXT("Druid thorn branch lies between club training and ice lance"),Pos(261).X>Pos(132).X && Pos(261).X<Pos(29).X);
                for (int32 Number:{220,253,261})
                {
                    const auto* E=Edges.FindByPredicate([Number](const auto& V){return V.Target==Number;});
                    TestTrue(TEXT("Druid adjusted branch meets its node vertically without a last-minute sideways jog"),E && E->Route.Num()>1 && E->Route.Last().X==E->Route[E->Route.Num()-2].X);
                }
            }
            for(int32 A=0;A<Layout.Nodes.Num();++A)for(int32 B=A+1;B<Layout.Nodes.Num();++B)
            {const auto& P=Layout.Nodes[A];const auto& Q=Layout.Nodes[B];TestTrue(TEXT("Reviewed class nodes do not overlap"),FMath::Abs(P.Position.X-Q.Position.X)>=184||FMath::Abs(P.Position.Y-Q.Position.Y)>=120);}
            for(const auto& Edge:Edges)
            {
                const auto* Target=Catalog.FindByPredicate([&Edge](const auto& V){return V.Number==Edge.Target;});
                const TArray<FVector2D> Route=Edge.Route.IsEmpty()?TArray<FVector2D>{Edge.Start,Edge.End}:Edge.Route;
                for(int32 I=1;I<Route.Num();++I)
                {
                    TestTrue(TEXT("Reviewed class lines are orthogonal"),FMath::IsNearlyEqual(Route[I].X,Route[I-1].X)||FMath::IsNearlyEqual(Route[I].Y,Route[I-1].Y));
                    for(const auto& Other:Layout.Nodes)
                    { if(Other.Number==Edge.Target||Target->Requirements.ContainsByPredicate([&Other](const auto& R){return R.Number==Other.Number;}))continue;
                      TestFalse(*FString::Printf(TEXT("Reviewed line to %d avoids unrelated node %d"),Edge.Target,Other.Number),Intersects(Route[I-1],Route[I],Other.Position+FVector2D(1,1),Other.Position+FVector2D(183,116)));
                    }
                }
            }
        }
        {
            // Summoner reviewed catalog.
            TArray<FCelestSkillSummary> Catalog;
            { FCelestSkillSummary S; S.Number=2; S.MinimumCharacterLevel=1; S.bRaceCore=true; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=7; S.MinimumCharacterLevel=15; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=21; S.MinimumCharacterLevel=8; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=24; S.MinimumCharacterLevel=22; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=184; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=43; S.MinimumCharacterLevel=9; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=144; R.Level=3; S.Requirements.Add(R); } { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=47; S.MinimumCharacterLevel=27; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=24; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=51; S.MinimumCharacterLevel=6; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=201; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=63; S.MinimumCharacterLevel=12; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=21; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=66; S.MinimumCharacterLevel=47; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=24; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=80; S.MinimumCharacterLevel=37; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=183; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=119; S.MinimumCharacterLevel=23; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=43; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=133; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=134; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=134; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=135; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=2; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=136; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=137; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=136; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=138; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=139; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=2; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=142; S.MinimumCharacterLevel=10; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=144; S.MinimumCharacterLevel=4; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=147; S.MinimumCharacterLevel=30; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=43; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=148; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=187; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=183; S.MinimumCharacterLevel=33; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=184; S.MinimumCharacterLevel=21; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=51; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=185; S.MinimumCharacterLevel=42; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=43; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=186; S.MinimumCharacterLevel=42; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=185; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=187; S.MinimumCharacterLevel=20; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=43; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=190; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=148; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=191; S.MinimumCharacterLevel=25; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=142; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=201; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=2; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=229; S.MinimumCharacterLevel=65; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=186; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=262; S.MinimumCharacterLevel=55; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=47; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            const auto Layout=CelestSkillTree::Arrange(Catalog); const auto Edges=CelestSkillTree::Connect(Layout,Catalog);
            if (Catalog.ContainsByPredicate([](const auto& S){return S.Number==244;}))
            {
                auto Pos=[&Layout](int32 N){return Layout.Nodes.FindByPredicate([N](const auto& V){return V.Number==N;})->Position;};
                TestTrue(TEXT("Druid thorn branch lies between club training and ice lance"),Pos(261).X>Pos(132).X && Pos(261).X<Pos(29).X);
                for (int32 Number:{220,253,261})
                {
                    const auto* E=Edges.FindByPredicate([Number](const auto& V){return V.Target==Number;});
                    TestTrue(TEXT("Druid adjusted branch meets its node vertically without a last-minute sideways jog"),E && E->Route.Num()>1 && E->Route.Last().X==E->Route[E->Route.Num()-2].X);
                }
            }
            for(int32 A=0;A<Layout.Nodes.Num();++A)for(int32 B=A+1;B<Layout.Nodes.Num();++B)
            {const auto& P=Layout.Nodes[A];const auto& Q=Layout.Nodes[B];TestTrue(TEXT("Reviewed class nodes do not overlap"),FMath::Abs(P.Position.X-Q.Position.X)>=184||FMath::Abs(P.Position.Y-Q.Position.Y)>=120);}
            for(const auto& Edge:Edges)
            {
                const auto* Target=Catalog.FindByPredicate([&Edge](const auto& V){return V.Number==Edge.Target;});
                const TArray<FVector2D> Route=Edge.Route.IsEmpty()?TArray<FVector2D>{Edge.Start,Edge.End}:Edge.Route;
                for(int32 I=1;I<Route.Num();++I)
                {
                    TestTrue(TEXT("Reviewed class lines are orthogonal"),FMath::IsNearlyEqual(Route[I].X,Route[I-1].X)||FMath::IsNearlyEqual(Route[I].Y,Route[I-1].Y));
                    for(const auto& Other:Layout.Nodes)
                    { if(Other.Number==Edge.Target||Target->Requirements.ContainsByPredicate([&Other](const auto& R){return R.Number==Other.Number;}))continue;
                      TestFalse(*FString::Printf(TEXT("Reviewed line to %d avoids unrelated node %d"),Edge.Target,Other.Number),Intersects(Route[I-1],Route[I],Other.Position+FVector2D(1,1),Other.Position+FVector2D(183,116)));
                    }
                }
            }
        }
        {
            // Ritualist reviewed catalog.
            TArray<FCelestSkillSummary> Catalog;
            { FCelestSkillSummary S; S.Number=2; S.MinimumCharacterLevel=1; S.bRaceCore=true; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=44; S.MinimumCharacterLevel=9; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=144; R.Level=3; S.Requirements.Add(R); } { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=48; S.MinimumCharacterLevel=23; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("fire"); { FCelestLearnedSkill R; R.Number=120; R.Level=3; S.Requirements.Add(R); } { FCelestLearnedSkill R; R.Number=110; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=49; S.MinimumCharacterLevel=6; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=201; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=72; S.MinimumCharacterLevel=12; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=83; S.MinimumCharacterLevel=27; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=48; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=99; S.MinimumCharacterLevel=37; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=83; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=100; S.MinimumCharacterLevel=12; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=103; S.MinimumCharacterLevel=42; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("souls"); { FCelestLearnedSkill R; R.Number=48; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=104; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("souls"); { FCelestLearnedSkill R; R.Number=241; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=105; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("souls"); { FCelestLearnedSkill R; R.Number=104; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=110; S.MinimumCharacterLevel=21; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("fire"); { FCelestLearnedSkill R; R.Number=178; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=120; S.MinimumCharacterLevel=15; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=44; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=133; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=134; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=134; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=135; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=2; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=136; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=137; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=136; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=138; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=139; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=2; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=144; S.MinimumCharacterLevel=4; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=178; S.MinimumCharacterLevel=20; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("fire"); { FCelestLearnedSkill R; R.Number=44; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=180; S.MinimumCharacterLevel=65; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("souls"); { FCelestLearnedSkill R; R.Number=209; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=181; S.MinimumCharacterLevel=30; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=44; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=201; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=2; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=209; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("souls"); { FCelestLearnedSkill R; R.Number=103; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=214; S.MinimumCharacterLevel=22; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("fire"); { FCelestLearnedSkill R; R.Number=178; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=232; S.MinimumCharacterLevel=17; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=49; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=235; S.MinimumCharacterLevel=47; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("fire"); { FCelestLearnedSkill R; R.Number=232; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=236; S.MinimumCharacterLevel=33; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=120; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=237; S.MinimumCharacterLevel=42; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("companion"); { FCelestLearnedSkill R; R.Number=134; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=241; S.MinimumCharacterLevel=55; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("souls"); { FCelestLearnedSkill R; R.Number=120; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            const auto Layout=CelestSkillTree::Arrange(Catalog); const auto Edges=CelestSkillTree::Connect(Layout,Catalog);
            if (Catalog.ContainsByPredicate([](const auto& S){return S.Number==244;}))
            {
                auto Pos=[&Layout](int32 N){return Layout.Nodes.FindByPredicate([N](const auto& V){return V.Number==N;})->Position;};
                TestTrue(TEXT("Druid thorn branch lies between club training and ice lance"),Pos(261).X>Pos(132).X && Pos(261).X<Pos(29).X);
                for (int32 Number:{220,253,261})
                {
                    const auto* E=Edges.FindByPredicate([Number](const auto& V){return V.Target==Number;});
                    TestTrue(TEXT("Druid adjusted branch meets its node vertically without a last-minute sideways jog"),E && E->Route.Num()>1 && E->Route.Last().X==E->Route[E->Route.Num()-2].X);
                }
            }
            const auto ArcaneEdges=Edges.FilterByPredicate([](const auto& E){return E.Target==181;});
            TestEqual(TEXT("Arcane charge has one predecessor"),ArcaneEdges.Num(),1);
            if (ArcaneEdges.Num()==1)
            {
                const auto& E=ArcaneEdges[0];
                TestEqual(TEXT("Spirit to arcane charge uses one direct elbow"),E.Route.Num(),3);
                TestTrue(TEXT("Arcane charge is reached directly from above"),E.Route.Num()==3 && E.Route[1].X==E.Route[2].X);
            }
            for(int32 A=0;A<Layout.Nodes.Num();++A)for(int32 B=A+1;B<Layout.Nodes.Num();++B)
            {const auto& P=Layout.Nodes[A];const auto& Q=Layout.Nodes[B];TestTrue(TEXT("Reviewed class nodes do not overlap"),FMath::Abs(P.Position.X-Q.Position.X)>=184||FMath::Abs(P.Position.Y-Q.Position.Y)>=120);}
            for(const auto& Edge:Edges)
            {
                const auto* Target=Catalog.FindByPredicate([&Edge](const auto& V){return V.Number==Edge.Target;});
                const TArray<FVector2D> Route=Edge.Route.IsEmpty()?TArray<FVector2D>{Edge.Start,Edge.End}:Edge.Route;
                for(int32 I=1;I<Route.Num();++I)
                {
                    TestTrue(TEXT("Reviewed class lines are orthogonal"),FMath::IsNearlyEqual(Route[I].X,Route[I-1].X)||FMath::IsNearlyEqual(Route[I].Y,Route[I-1].Y));
                    for(const auto& Other:Layout.Nodes)
                    { if(Other.Number==Edge.Target||Target->Requirements.ContainsByPredicate([&Other](const auto& R){return R.Number==Other.Number;}))continue;
                      TestFalse(*FString::Printf(TEXT("Reviewed line to %d avoids unrelated node %d"),Edge.Target,Other.Number),Intersects(Route[I-1],Route[I],Other.Position+FVector2D(1,1),Other.Position+FVector2D(183,116)));
                    }
                }
            }
        }
        {
            // Butcher reviewed catalog.
            TArray<FCelestSkillSummary> Catalog;
            { FCelestSkillSummary S; S.Number=2; S.MinimumCharacterLevel=1; S.bRaceCore=true; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=3; S.MinimumCharacterLevel=23; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=11; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=11; S.MinimumCharacterLevel=22; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=77; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=12; S.MinimumCharacterLevel=42; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=173; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=35; S.MinimumCharacterLevel=27; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=3; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=38; S.MinimumCharacterLevel=12; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=77; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=39; S.MinimumCharacterLevel=21; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=38; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=45; S.MinimumCharacterLevel=9; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=144; R.Level=3; S.Requirements.Add(R); } { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=77; S.MinimumCharacterLevel=10; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=87; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=87; S.MinimumCharacterLevel=6; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=201; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=89; S.MinimumCharacterLevel=55; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=11; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=96; S.MinimumCharacterLevel=17; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=77; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=98; S.MinimumCharacterLevel=35; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=35; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=131; S.MinimumCharacterLevel=15; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=133; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=134; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=134; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=135; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=2; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=136; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=137; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=136; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=138; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=139; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=2; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=140; S.MinimumCharacterLevel=20; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=45; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=144; S.MinimumCharacterLevel=4; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=172; S.MinimumCharacterLevel=37; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=131; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=173; S.MinimumCharacterLevel=33; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=140; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=174; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=172; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=175; S.MinimumCharacterLevel=25; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=176; S.MinimumCharacterLevel=30; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=175; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=177; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=176; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=201; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=2; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=227; S.MinimumCharacterLevel=47; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=98; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=234; S.MinimumCharacterLevel=65; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=89; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            const auto Layout=CelestSkillTree::Arrange(Catalog); const auto Edges=CelestSkillTree::Connect(Layout,Catalog);
            if (Catalog.ContainsByPredicate([](const auto& S){return S.Number==244;}))
            {
                auto Pos=[&Layout](int32 N){return Layout.Nodes.FindByPredicate([N](const auto& V){return V.Number==N;})->Position;};
                TestTrue(TEXT("Druid thorn branch lies between club training and ice lance"),Pos(261).X>Pos(132).X && Pos(261).X<Pos(29).X);
                for (int32 Number:{220,253,261})
                {
                    const auto* E=Edges.FindByPredicate([Number](const auto& V){return V.Target==Number;});
                    TestTrue(TEXT("Druid adjusted branch meets its node vertically without a last-minute sideways jog"),E && E->Route.Num()>1 && E->Route.Last().X==E->Route[E->Route.Num()-2].X);
                }
            }
            for(int32 A=0;A<Layout.Nodes.Num();++A)for(int32 B=A+1;B<Layout.Nodes.Num();++B)
            {const auto& P=Layout.Nodes[A];const auto& Q=Layout.Nodes[B];TestTrue(TEXT("Reviewed class nodes do not overlap"),FMath::Abs(P.Position.X-Q.Position.X)>=184||FMath::Abs(P.Position.Y-Q.Position.Y)>=120);}
            for(const auto& Edge:Edges)
            {
                const auto* Target=Catalog.FindByPredicate([&Edge](const auto& V){return V.Number==Edge.Target;});
                const TArray<FVector2D> Route=Edge.Route.IsEmpty()?TArray<FVector2D>{Edge.Start,Edge.End}:Edge.Route;
                for(int32 I=1;I<Route.Num();++I)
                {
                    TestTrue(TEXT("Reviewed class lines are orthogonal"),FMath::IsNearlyEqual(Route[I].X,Route[I-1].X)||FMath::IsNearlyEqual(Route[I].Y,Route[I-1].Y));
                    for(const auto& Other:Layout.Nodes)
                    { if(Other.Number==Edge.Target||Target->Requirements.ContainsByPredicate([&Other](const auto& R){return R.Number==Other.Number;}))continue;
                      TestFalse(*FString::Printf(TEXT("Reviewed line to %d avoids unrelated node %d"),Edge.Target,Other.Number),Intersects(Route[I-1],Route[I],Other.Position+FVector2D(1,1),Other.Position+FVector2D(183,116)));
                    }
                }
            }
        }
        {
            // Shaman reviewed catalog.
            TArray<FCelestSkillSummary> Catalog;
            { FCelestSkillSummary S; S.Number=1; S.MinimumCharacterLevel=1; S.bRaceCore=true; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=6; S.MinimumCharacterLevel=25; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=15; S.MinimumCharacterLevel=10; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=258; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=33; S.MinimumCharacterLevel=42; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=263; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=38; S.MinimumCharacterLevel=12; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=15; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=44; S.MinimumCharacterLevel=9; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=144; R.Level=3; S.Requirements.Add(R); } { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=50; S.MinimumCharacterLevel=27; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=44; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=62; S.MinimumCharacterLevel=55; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=257; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=76; S.MinimumCharacterLevel=47; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=257; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=106; S.MinimumCharacterLevel=21; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=38; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=133; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=134; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=134; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=135; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=1; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=136; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=137; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=136; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=138; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=139; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=1; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=144; S.MinimumCharacterLevel=4; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=149; S.MinimumCharacterLevel=25; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=6; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=192; S.MinimumCharacterLevel=22; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=44; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=201; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=1; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=202; S.MinimumCharacterLevel=30; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=50; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=223; S.MinimumCharacterLevel=33; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=149; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=224; S.MinimumCharacterLevel=23; S.bRaceCore=false; S.Type=TEXT("buff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=44; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=252; S.MinimumCharacterLevel=15; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=254; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=257; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=255; S.MinimumCharacterLevel=37; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=38; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=256; S.MinimumCharacterLevel=65; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=255; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=257; S.MinimumCharacterLevel=42; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=149; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=258; S.MinimumCharacterLevel=8; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=259; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=257; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=263; S.MinimumCharacterLevel=17; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=44; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            const auto Layout=CelestSkillTree::Arrange(Catalog); const auto Edges=CelestSkillTree::Connect(Layout,Catalog);
            if (Catalog.ContainsByPredicate([](const auto& S){return S.Number==244;}))
            {
                auto Pos=[&Layout](int32 N){return Layout.Nodes.FindByPredicate([N](const auto& V){return V.Number==N;})->Position;};
                TestTrue(TEXT("Druid thorn branch lies between club training and ice lance"),Pos(261).X>Pos(132).X && Pos(261).X<Pos(29).X);
                for (int32 Number:{220,253,261})
                {
                    const auto* E=Edges.FindByPredicate([Number](const auto& V){return V.Target==Number;});
                    TestTrue(TEXT("Druid adjusted branch meets its node vertically without a last-minute sideways jog"),E && E->Route.Num()>1 && E->Route.Last().X==E->Route[E->Route.Num()-2].X);
                }
            }
            for(int32 A=0;A<Layout.Nodes.Num();++A)for(int32 B=A+1;B<Layout.Nodes.Num();++B)
            {const auto& P=Layout.Nodes[A];const auto& Q=Layout.Nodes[B];TestTrue(TEXT("Reviewed class nodes do not overlap"),FMath::Abs(P.Position.X-Q.Position.X)>=184||FMath::Abs(P.Position.Y-Q.Position.Y)>=120);}
            for(const auto& Edge:Edges)
            {
                const auto* Target=Catalog.FindByPredicate([&Edge](const auto& V){return V.Number==Edge.Target;});
                const TArray<FVector2D> Route=Edge.Route.IsEmpty()?TArray<FVector2D>{Edge.Start,Edge.End}:Edge.Route;
                for(int32 I=1;I<Route.Num();++I)
                {
                    TestTrue(TEXT("Reviewed class lines are orthogonal"),FMath::IsNearlyEqual(Route[I].X,Route[I-1].X)||FMath::IsNearlyEqual(Route[I].Y,Route[I-1].Y));
                    for(const auto& Other:Layout.Nodes)
                    { if(Other.Number==Edge.Target||Target->Requirements.ContainsByPredicate([&Other](const auto& R){return R.Number==Other.Number;}))continue;
                      TestFalse(*FString::Printf(TEXT("Reviewed line to %d avoids unrelated node %d"),Edge.Target,Other.Number),Intersects(Route[I-1],Route[I],Other.Position+FVector2D(1,1),Other.Position+FVector2D(183,116)));
                    }
                }
            }
        }
        {
            // Luminet reviewed catalog.
            TArray<FCelestSkillSummary> Catalog;
            { FCelestSkillSummary S; S.Number=1; S.MinimumCharacterLevel=1; S.bRaceCore=true; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=8; S.MinimumCharacterLevel=47; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=44; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=9; S.MinimumCharacterLevel=30; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=60; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=29; S.MinimumCharacterLevel=12; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("water"); { FCelestLearnedSkill R; R.Number=36; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=36; S.MinimumCharacterLevel=6; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=201; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=41; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=44; S.MinimumCharacterLevel=9; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=144; R.Level=3; S.Requirements.Add(R); } { FCelestLearnedSkill R; R.Number=201; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=60; S.MinimumCharacterLevel=20; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=44; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=74; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=208; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=101; S.MinimumCharacterLevel=65; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=228; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=116; S.MinimumCharacterLevel=33; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=60; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=117; S.MinimumCharacterLevel=42; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=218; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=133; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=134; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=134; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=135; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=1; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=136; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=137; S.MinimumCharacterLevel=5; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=136; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=138; S.MinimumCharacterLevel=3; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("taming"); { FCelestLearnedSkill R; R.Number=135; R.Level=1; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=139; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=1; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=144; S.MinimumCharacterLevel=4; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=139; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=165; S.MinimumCharacterLevel=22; S.bRaceCore=false; S.Type=TEXT("selfBuff"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=260; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=201; S.MinimumCharacterLevel=2; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=1; R.Level=2; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=208; S.MinimumCharacterLevel=60; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=44; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=211; S.MinimumCharacterLevel=55; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=8; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=213; S.MinimumCharacterLevel=42; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=218; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=215; S.MinimumCharacterLevel=21; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=60; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=216; S.MinimumCharacterLevel=23; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=215; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=217; S.MinimumCharacterLevel=25; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=216; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=218; S.MinimumCharacterLevel=27; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=60; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=228; S.MinimumCharacterLevel=37; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=116; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=231; S.MinimumCharacterLevel=17; S.bRaceCore=false; S.Type=TEXT("skill"); S.TreeBranch=TEXT("general"); { FCelestLearnedSkill R; R.Number=36; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            { FCelestSkillSummary S; S.Number=260; S.MinimumCharacterLevel=10; S.bRaceCore=false; S.Type=TEXT("passive"); S.TreeBranch=TEXT("training"); { FCelestLearnedSkill R; R.Number=41; R.Level=3; S.Requirements.Add(R); } Catalog.Add(S); }
            const auto Layout=CelestSkillTree::Arrange(Catalog); const auto Edges=CelestSkillTree::Connect(Layout,Catalog);
            if (Catalog.ContainsByPredicate([](const auto& S){return S.Number==244;}))
            {
                auto Pos=[&Layout](int32 N){return Layout.Nodes.FindByPredicate([N](const auto& V){return V.Number==N;})->Position;};
                TestTrue(TEXT("Druid thorn branch lies between club training and ice lance"),Pos(261).X>Pos(132).X && Pos(261).X<Pos(29).X);
                for (int32 Number:{220,253,261})
                {
                    const auto* E=Edges.FindByPredicate([Number](const auto& V){return V.Target==Number;});
                    TestTrue(TEXT("Druid adjusted branch meets its node vertically without a last-minute sideways jog"),E && E->Route.Num()>1 && E->Route.Last().X==E->Route[E->Route.Num()-2].X);
                }
            }
            for(int32 A=0;A<Layout.Nodes.Num();++A)for(int32 B=A+1;B<Layout.Nodes.Num();++B)
            {const auto& P=Layout.Nodes[A];const auto& Q=Layout.Nodes[B];TestTrue(TEXT("Reviewed class nodes do not overlap"),FMath::Abs(P.Position.X-Q.Position.X)>=184||FMath::Abs(P.Position.Y-Q.Position.Y)>=120);}
            for(const auto& Edge:Edges)
            {
                const auto* Target=Catalog.FindByPredicate([&Edge](const auto& V){return V.Number==Edge.Target;});
                const TArray<FVector2D> Route=Edge.Route.IsEmpty()?TArray<FVector2D>{Edge.Start,Edge.End}:Edge.Route;
                for(int32 I=1;I<Route.Num();++I)
                {
                    TestTrue(TEXT("Reviewed class lines are orthogonal"),FMath::IsNearlyEqual(Route[I].X,Route[I-1].X)||FMath::IsNearlyEqual(Route[I].Y,Route[I-1].Y));
                    for(const auto& Other:Layout.Nodes)
                    { if(Other.Number==Edge.Target||Target->Requirements.ContainsByPredicate([&Other](const auto& R){return R.Number==Other.Number;}))continue;
                      TestFalse(*FString::Printf(TEXT("Reviewed line to %d avoids unrelated node %d"),Edge.Target,Other.Number),Intersects(Route[I-1],Route[I],Other.Position+FVector2D(1,1),Other.Position+FVector2D(183,116)));
                    }
                }
            }
        }
        {
            FCelestSkillSummary Blessing; Blessing.Number=197;
            FCelestLearnedSkill HealingNeed; HealingNeed.Number=64; HealingNeed.Level=3;
            FCelestLearnedSkill HopeNeed; HopeNeed.Number=60; HopeNeed.Level=3; Blessing.Requirements={HealingNeed,HopeNeed};
            FCelestSkillSummary Healing; Healing.Number=64; Healing.bLearnedLevelKnown=true; Healing.LearnedLevel=3;
            FCelestSkillSummary Hope; Hope.Number=60; Hope.bLearnedLevelKnown=true; Hope.LearnedLevel=2;
            TestFalse(TEXT("Aurora blessing cannot learn with only healing fulfilled"),Blessing.PrerequisitesMet({Healing,Hope}));
            Hope.LearnedLevel=3; Healing.LearnedLevel=2;
            TestFalse(TEXT("Aurora blessing cannot learn with only hope fulfilled"),Blessing.PrerequisitesMet({Healing,Hope}));
            Healing.LearnedLevel=3;
            TestTrue(TEXT("Aurora blessing requires both predecessors"),Blessing.PrerequisitesMet({Healing,Hope}));
        }
    }
    {
        TArray<FCelestSkillSummary> Catalog;
        for (int32 Number:{201,144,45})
        {
            FCelestSkillSummary S; S.Number=Number; S.MinimumCharacterLevel=Number==201?2:Number==144?4:9;
            if (Number==45) for (int32 Parent:{201,144}) { FCelestLearnedSkill R; R.Number=Parent; R.Level=3; S.Requirements.Add(R); }
            Catalog.Add(S);
        }
        const auto Layout=CelestSkillTree::Arrange(Catalog);
        const auto Edges=CelestSkillTree::Connect(Layout,Catalog);
        const auto* WeaponBody=Edges.FindByPredicate([](const auto& E){return E.Target==45 && E.Route.Num()==3;});
        TestTrue(TEXT("Weapon-to-body connection meets the icon vertically without an offset merge stub"),WeaponBody && WeaponBody->Route[1].X==WeaponBody->Route.Last().X && WeaponBody->Junctions.IsEmpty());
    }
    FCelestSkillSummary RootSkill; RootSkill.Number=5; RootSkill.LearnedLevel=1; RootSkill.bLearnedLevelKnown=true;
    FCelestSkillSummary Weapon; Weapon.Number=201; FCelestLearnedSkill Requirement; Requirement.Number=5; Requirement.Level=2; Weapon.Requirements={Requirement};
    TestFalse(TEXT("Training needs race skill rank two"),Weapon.PrerequisitesMet({RootSkill}));
    RootSkill.LearnedLevel=2; TestTrue(TEXT("Race skill rank two opens training"),Weapon.PrerequisitesMet({RootSkill}));
    TestFalse(TEXT("Missing prerequisite cannot be bypassed"),Weapon.PrerequisitesMet({}));
    {
        TArray<FCelestSkillSummary> Starter;
        const TArray<TPair<int32,int32>> Levels={{5,1},{201,2},{139,2},{134,3},{135,3},{138,3},{144,4},{133,5},{136,5},{137,5},{51,6},{14,8},{25,8},{43,9},{142,10},{63,12},{18,15},{53,17},{153,20},{97,21},{37,22},{152,23},{122,27},{154,30},{10,33},{121,37},{150,37},{86,55},{156,60},{157,60},{88,65}};
        for (const auto& L:Levels) { FCelestSkillSummary V; V.Number=L.Key; V.MinimumCharacterLevel=L.Value; V.bRaceCore=V.Number==5; V.Type=V.Number==51?TEXT("skill"):TEXT("passive"); Starter.Add(V); }
        auto Require=[&Starter](int32 N,int32 Parent,int32 Rank=1)
        { auto* Skill=Starter.FindByPredicate([N](const auto& V){return V.Number==N;}); FCelestLearnedSkill R; R.Number=Parent; R.Level=Rank; Skill->Requirements.Add(R); };
        for (int32 N:{201,139,135}) Require(N,5,2);
        Require(134,135,1); Require(138,135,1);
        for (int32 N:{144,14,25,142}) Require(N,139);
        Require(51,201,2); Require(43,201); Require(43,144); Require(133,134); Require(136,135); Require(137,136);
        for (const auto& Pair:TArray<TPair<int32,int32>>{{18,201},{63,51},{53,63},{153,53},{97,53},{37,97},{122,37},{152,37},{154,122},{10,154},{121,122},{150,10}}) Require(Pair.Key,Pair.Value,3);
        Require(86,153,10); Require(156,10,5); Require(157,156,1); Require(88,121,20); Require(88,18,10);
        for (const auto& Pair:TArray<TPair<int32,int32>>{{86,153},{156,10},{157,156},{88,121},{88,18}})
        {
            const auto* Child=Starter.FindByPredicate([&Pair](const auto& S){return S.Number==Pair.Key;});
            const auto* Need=Child->Requirements.FindByPredicate([&Pair](const auto& R){return R.Number==Pair.Value;});
            TArray<FCelestSkillSummary> Parents;
            for (const auto& R:Child->Requirements) { FCelestSkillSummary P; P.Number=R.Number; P.bLearnedLevelKnown=true; P.LearnedLevel=R.Level; Parents.Add(P); }
            Parents.FindByPredicate([&Pair](const auto& P){return P.Number==Pair.Value;})->LearnedLevel=Need->Level-1;
            TestFalse(TEXT("Late hunter skill blocks a predecessor below its exact required rank"),Child->PrerequisitesMet(Parents));
            Parents.FindByPredicate([&Pair](const auto& P){return P.Number==Pair.Value;})->LearnedLevel=Need->Level;
            TestTrue(TEXT("Late hunter skill accepts all exact prerequisite ranks"),Child->PrerequisitesMet(Parents));
        }
        const auto Layout=CelestSkillTree::Arrange(Starter); const auto Connections=CelestSkillTree::Connect(Layout,Starter);
        const auto* WeaponSenses=Connections.FindByPredicate([](const auto& E){return E.Target==43 && E.Start.X==1036;});
        TestTrue(TEXT("Weapon senses rail runs between fire arrow and armor"),WeaponSenses && WeaponSenses->Route.Num()==5 && WeaponSenses->Route[1].X>1092 && WeaponSenses->Route[1].X<1308);
        TestTrue(TEXT("Canvas reserves space left of the attack branch"),Layout.Nodes.FindByPredicate([](const auto& N){return N.Number==51;})->Position.X>=900);
        const auto* RootEdge=Connections.FindByPredicate([](const auto& E){return E.Target==201;});
        TestTrue(TEXT("Race skill has a 100 unit vertical stem before branching"),RootEdge && RootEdge->Route.Num()==4 && RootEdge->Route[0].X==RootEdge->Route[1].X && RootEdge->Route[1].Y-RootEdge->Route[0].Y==100);
        const auto* Roll=Connections.FindByPredicate([](const auto& E){return E.Target==14;});
        const auto* Jump=Connections.FindByPredicate([](const auto& E){return E.Target==25;});
        TestTrue(TEXT("Movement skills share one stem and split point"),Roll && Jump && Roll->Route.Num()==4 && Jump->Route.Num()==4 && Roll->Route[0]==Jump->Route[0] && Roll->Route[1]==Jump->Route[1] && Roll->Route[2]==Jump->Route[2]);
        for (const auto& Edge:Connections)
        {
            if (Edge.Target==134 || Edge.Target==135 || Edge.Target==138) continue;
            const TArray<FVector2D> OrthogonalRoute=Edge.Route.IsEmpty()?TArray<FVector2D>{Edge.Start,Edge.End}:Edge.Route;
            for (int32 Segment=1;Segment<OrthogonalRoute.Num();++Segment)
                TestTrue(TEXT("Reviewed training and movement connections are axis aligned"),FMath::IsNearlyEqual(OrthogonalRoute[Segment].X,OrthogonalRoute[Segment-1].X) || FMath::IsNearlyEqual(OrthogonalRoute[Segment].Y,OrthogonalRoute[Segment-1].Y));
        }
        auto Intersects=[](FVector2D A,FVector2D B,FVector2D Min,FVector2D Max)
        {
            double Low=0,High=1;
            for (int32 Axis=0;Axis<2;++Axis)
            {
                const double D=B[Axis]-A[Axis];
                if (FMath::Abs(D)<.0001) { if (A[Axis]<Min[Axis] || A[Axis]>Max[Axis]) return false; }
                else { double T0=(Min[Axis]-A[Axis])/D,T1=(Max[Axis]-A[Axis])/D; if (T0>T1) Swap(T0,T1); Low=FMath::Max(Low,T0); High=FMath::Min(High,T1); if (Low>High) return false; }
            }
            return true;
        };
        for (const auto& Edge:Connections)
        {
            const auto* TargetSkill=Starter.FindByPredicate([&Edge](const auto& V){return V.Number==Edge.Target;});
            const TArray<FVector2D> Route=Edge.Route.IsEmpty()?TArray<FVector2D>{Edge.Start,Edge.End}:Edge.Route;
            for (const auto& Other:Layout.Nodes)
            {
                if (Other.Number==Edge.Target || TargetSkill->Requirements.ContainsByPredicate([&Other](const auto& R){return R.Number==Other.Number;})) continue;
                for (int32 I=1;I<Route.Num();++I)
                    TestFalse(*FString::Printf(TEXT("Connection to %d avoids unrelated skill %d"),Edge.Target,Other.Number),Intersects(Route[I-1],Route[I],Other.Position+FVector2D(1,1),Other.Position+FVector2D(183,116)));
            }
        }
    }
    {
        FCelestSkillSummary FireSkill; FireSkill.Number=51; FireSkill.bLearnedLevelKnown=true;
        FireSkill.MaximumLevel=20; FireSkill.MinimumCharacterLevel=6; FireSkill.DefinedLearningRanks=20; FireSkill.RankCosts.Init(1,20);
        FCelestLearnedSkill WeaponRequired; WeaponRequired.Number=201; WeaponRequired.Level=2; FireSkill.Requirements.Add(WeaponRequired);
        FCelestSkillSummary WeaponSkill; WeaponSkill.Number=201; WeaponSkill.LearnedLevel=1; WeaponSkill.bLearnedLevelKnown=true;
        TestFalse(TEXT("Fire arrow requires weapon training two"),FireSkill.PrerequisitesMet({WeaponSkill}));
        WeaponSkill.LearnedLevel=2; TestTrue(TEXT("Weapon training two satisfies fire arrow requirement"),FireSkill.PrerequisitesMet({WeaponSkill}));
        for (int32 FireRank=0;FireRank<20;++FireRank) { FireSkill.LearnedLevel=FireRank; TestTrue(TEXT("Unlocked fire arrow ranks can be learned without another character-level gate"),FireSkill.CanLearn(6,1000)); }
        FireSkill.LearnedLevel=5; TestTrue(TEXT("Sixth rank has no invented character level gate"),FireSkill.CanLearn(6,1000));
        FireSkill.RankCosts[5]=-1; TestFalse(TEXT("Unknown costs still block a higher rank"),FireSkill.CanLearn(6,1000)); FireSkill.RankCosts[5]=1;
        FireSkill.LearnedLevel=20; TestFalse(TEXT("Fire arrow cannot exceed the class cap"),FireSkill.CanLearn(80,1000));
    }
    {
        FCelestSkillSummary Predecessor; Predecessor.Number=51; Predecessor.LearnedLevel=2; Predecessor.bLearnedLevelKnown=true;
        FCelestSkillSummary Successor; FCelestLearnedSkill Need; Need.Number=51; Need.Level=3; Successor.Requirements.Add(Need);
        TestFalse(TEXT("Successor stays locked before predecessor rank three"),Successor.PrerequisitesMet({Predecessor}));
        Predecessor.LearnedLevel=3; TestTrue(TEXT("Predecessor rank three opens successor"),Successor.PrerequisitesMet({Predecessor}));
    }
    {
        FCelestPlayState ToolbarState; ToolbarState.ToolbarSettings.bIsLocked=false;
        FCelestSkillSummary ToolbarAttack; ToolbarAttack.Number=51; ToolbarAttack.LearnedLevel=1; ToolbarAttack.bLearnedLevelKnown=true; ToolbarAttack.Type=TEXT("skill");
        TestTrue(TEXT("Learned active skill can bind number row"),CelestToolbarSkills::Assign(ToolbarState,{ToolbarAttack},51,1,0));
        ToolbarState.ToolbarSettings.bIsLocked=true;
        TestFalse(TEXT("Locked toolbar rejects moving skills"),CelestToolbarSkills::Assign(ToolbarState,{ToolbarAttack},51,0,1));
        TestEqual(TEXT("Rejected move preserves original binding"),ToolbarState.ToolbarSkills[0].Bar,1);
        ToolbarState.ToolbarSettings.bIsLocked=false;
        TestTrue(TEXT("Skill can move to F row"),CelestToolbarSkills::Assign(ToolbarState,{ToolbarAttack},51,0,1));
        TestEqual(TEXT("Moving a skill does not duplicate it"),ToolbarState.ToolbarSkills.Num(),1);
        ToolbarAttack.Type=TEXT("passive"); TestFalse(TEXT("Passive skill cannot be bound"),CelestToolbarSkills::Assign(ToolbarState,{ToolbarAttack},51,1,0));
        ToolbarAttack.Type=TEXT("skill"); ToolbarAttack.LearnedLevel=0; TestFalse(TEXT("Unlearned skill cannot be bound"),CelestToolbarSkills::Assign(ToolbarState,{ToolbarAttack},51,1,0));
        TestFalse(TEXT("Invalid skill row rejected"),CelestToolbarSkills::Assign(ToolbarState,{},51,3,0));
        FCelestSkillSummary PetSkill=ToolbarAttack; PetSkill.Number=133; PetSkill.Type=TEXT("skill"); PetSkill.LearnedLevel=1;
        TestTrue(TEXT("Taming can bind left companion dock"),CelestToolbarSkills::Assign(ToolbarState,{PetSkill},133,2,0));
        FCelestSkillSummary PowerSkill=PetSkill; PowerSkill.Number=150; PowerSkill.Type=TEXT("buff");
        TestFalse(TEXT("Companion power is not a left dock command"),CelestToolbarSkills::Assign(ToolbarState,{PowerSkill},150,2,1));
        TestTrue(TEXT("Companion power can bind right dock"),CelestToolbarSkills::Assign(ToolbarState,{PowerSkill},150,3,0));
        PetSkill.Number=226; TestTrue(TEXT("Special companion can bind fifth left slot"),CelestToolbarSkills::Assign(ToolbarState,{PetSkill},226,2,4));
        TestFalse(TEXT("Ordinary command cannot replace reserved fifth slot"),CelestToolbarSkills::Assign(ToolbarState,{PowerSkill},150,2,4));
        ToolbarState.ToolbarSettings.bIsLocked=true;
        TestFalse(TEXT("Locked bar prevents clearing"),CelestToolbarSkills::Remove(ToolbarState,3,0,150,TEXT("")));
        ToolbarState.ToolbarSettings.bIsLocked=false;
        TestFalse(TEXT("Stale drag cannot remove a different skill"),CelestToolbarSkills::Remove(ToolbarState,3,0,133,TEXT("")));
        TestTrue(TEXT("Dragging out clears exactly the original binding"),CelestToolbarSkills::Remove(ToolbarState,3,0,150,TEXT("")));
        const FString ItemForRemoval=FString::ChrN(32,'a'); ToolbarState.Inventory.AddItemX(ItemForRemoval); ToolbarState.Inventory.AssignItem(ItemForRemoval,0,2,false);
        TestTrue(TEXT("Item reference can be removed"),CelestToolbarSkills::Remove(ToolbarState,0,2,0,ItemForRemoval));
        TestEqual(TEXT("Clearing a toolbar item preserves inventory contents"),ToolbarState.Inventory.Entries.Num(),1);
        ToolbarState.ToolbarSkills.RemoveAll([](const auto& B){return B.Number!=51;});
        FCelestLearnedSkill ToolbarRank; ToolbarRank.Number=51; ToolbarRank.Level=1; ToolbarState.LearnedSkills.Add(ToolbarRank);
        TestTrue(TEXT("Learned bindings serialize with the play save"),CelestPlayProtocol::SaveBody(Lease,4,TEXT("fixture-save-0004"),false,ToolbarState,Body));
        TestTrue(TEXT("Save contains skill toolbar field"),Body.Contains(TEXT("toolbarSkills")));
    }
    const FString WithCare=WithStats.Replace(TEXT("\"position\":\"12,34,56\""),
        TEXT(R"("position":"12,34,56","companions":[{"id":"dddddddddddddddddddddddddddddddd","variant":"world-gray-wolf","level":10,"experience":0,"skillpoints":0,"formationSlot":0,"trust":14,"care":{"version":1,"kills":40,"feedings":2,"hungerMilliseconds":1800123,"legacyTrust":0,"diet":0,"berries":0,"iron":0,"poison":0,"evolution":0}}])"));
    FCelestAdmission CareAdmission;
    TestTrue(TEXT("Native admission restores persistent care"),CelestPlayProtocol::ParseAdmission(WithCare,CareAdmission));
    if(CareAdmission.State.Companions.Num())
    {
        const auto& Pet=CareAdmission.State.Companions[0];
        TestEqual(TEXT("Partial hunger hour survives native parsing"),Pet.HungerMilliseconds,1800123);
        TestEqual(TEXT("Separate feeding count survives native parsing"),Pet.TrustFeedings,2);
        TestTrue(TEXT("Native care snapshot can be saved"),CelestPlayProtocol::SaveBody(Lease,5,TEXT("fixture-save-0005"),false,CareAdmission.State,Body));
        TestTrue(TEXT("Native save includes the care timer"),Body.Contains(TEXT("1800123"))&&Body.Contains(TEXT("hungerMilliseconds")));
    }
    TestFalse(TEXT("Inconsistent care trust is rejected on admission"),CelestPlayProtocol::ParseAdmission(WithCare.Replace(TEXT("\"trust\":14"),TEXT("\"trust\":15")),CareAdmission));
    TestFalse(TEXT("Fractional hunger milliseconds are rejected"),CelestPlayProtocol::ParseAdmission(WithCare.Replace(TEXT("1800123"),TEXT("1800123.5")),CareAdmission));
    return true;
}
#endif
