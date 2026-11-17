#include "CelestCharacterStats.h"
#include "CelestPlayerState.h"
#include "CelestStamina.h"
#include "CelestCombatDamage.h"
#include "CelestTrainingTarget.h"
#include "CelestMagicProjectile.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/DamageEvents.h"
#include "TimerManager.h"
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
    double ArmorDamage=0,ArmorReduction=0;
    TestTrue(TEXT("Zero-defense physical hit accepted"),CelestCombat::CalculatePlayerDamage(100,0,66,ECelestDamageType::Physical,ArmorDamage,ArmorReduction));
    TestEqual(TEXT("Zero defense takes full damage"),ArmorDamage,100.);
    CelestCombat::CalculatePlayerDamage(100,92.9,66,ECelestDamageType::Physical,ArmorDamage,ArmorReduction);
    TestEqual(TEXT("Richard below armor threshold takes full damage"),ArmorDamage,100.);
    CelestCombat::CalculatePlayerDamage(100,215.688,66,ECelestDamageType::Physical,ArmorDamage,ArmorReduction);
    TestTrue(TEXT("Approved physical anchor halves damage"),FMath::IsNearlyEqual(ArmorDamage,50.,1e-9));
    CelestCombat::CalculatePlayerDamage(100,214.368,66,ECelestDamageType::Magical,ArmorDamage,ArmorReduction);
    TestTrue(TEXT("Approved magical anchor halves damage"),FMath::IsNearlyEqual(ArmorDamage,50.,1e-9));
    CelestCombat::CalculatePlayerDamage(100,215.688,132,ECelestDamageType::Physical,ArmorDamage,ArmorReduction);
    TestTrue(TEXT("Higher attacker level reduces armor effectiveness"),FMath::IsNearlyEqual(ArmorDamage,100.,1e-9));
    TestFalse(TEXT("Invalid attacker level rejected"),CelestCombat::CalculatePlayerDamage(100,10,0,ECelestDamageType::Physical,ArmorDamage,ArmorReduction));
    TestFalse(TEXT("Negative damage cannot become healing"),CelestCombat::CalculatePlayerDamage(-100,10,66,ECelestDamageType::Physical,ArmorDamage,ArmorReduction));
    TestFalse(TEXT("Invalid defense rejected"),CelestCombat::CalculatePlayerDamage(100,-1,66,ECelestDamageType::Physical,ArmorDamage,ArmorReduction));
    FCelestStaminaPool Pool;
    Pool.Advance(100,true,false); TestTrue(TEXT("100 seconds running exhausts 100 stamina"),FMath::IsNearlyZero(Pool.Current));
    Pool.Advance(2,false,false); TestTrue(TEXT("Recovery waits two seconds after running"),FMath::IsNearlyZero(Pool.Current));
    Pool.Advance(1,false,false); TestTrue(TEXT("Walking recovers three percent per second"),FMath::IsNearlyEqual(Pool.Current,.03));
    TestFalse(TEXT("Jump rejected below five stamina"),Pool.Jump());
    Pool.Current=.5; TestTrue(TEXT("Jump can spend five stamina"),Pool.Jump());
    TestTrue(TEXT("Jump costs exactly five stamina"),FMath::IsNearlyEqual(Pool.Current,.45));
    Pool.Advance(1,false,true); TestTrue(TEXT("No recovery during jump"),FMath::IsNearlyEqual(Pool.Current,.45));
    Pool.Advance(2.5,false,false); TestTrue(TEXT("Recovery accounts only for time after landing pause"),FMath::IsNearlyEqual(Pool.Current,.465));
    Pool.Maximum=2; Pool.Current=1; Pool.RecoveryDelay=0; Pool.Advance(1,false,false);
    TestTrue(TEXT("Recovery scales with maximum stamina"),FMath::IsNearlyEqual(Pool.Current,1.06));
    Pool.Advance(100,false,false); TestEqual(TEXT("Recovery is capped at maximum"),Pool.Current,2.);
    Pool.Advance(-1,true,false); TestEqual(TEXT("Negative time cannot change stamina"),Pool.Current,2.);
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
    auto* RegenWorld=UWorld::CreateWorld(EWorldType::Game,false);
    auto* RegenState=RegenWorld->SpawnActor<ACelestPlayerState>();
    FCelestAdmission RegenAdmission; RegenAdmission.State.Level=1; RegenAdmission.State.bHasVitals=true;
    RegenAdmission.State.CurrentHealth=50; RegenAdmission.State.CurrentMana=10;
    RegenAdmission.StatProfile=Profile; RegenAdmission.StatProfile.RegenerationIntervalSeconds=3;
    auto AddBase=[&RegenAdmission](const TCHAR* Key,double Value,bool Attribute=false) {
        FCelestStatValue V;V.Key=Key;V.Value=Value;V.bKnown=true;V.bAttribute=Attribute;RegenAdmission.StatProfile.Base.Add(V);
    };
    AddBase(TEXT("healthRegen"),12);AddBase(TEXT("manaRegen"),25);AddBase(TEXT("block"),0);AddBase(TEXT("physicalDefense"),0);
    AddBase(TEXT("strength"),0,true);AddBase(TEXT("physicalAttack"),0);
    FCelestStatConversion StrengthRule;StrengthRule.Attribute=TEXT("strength");StrengthRule.Target=TEXT("physicalAttack");StrengthRule.Factor=1.8;RegenAdmission.StatProfile.Conversions.Add(StrengthRule);
    FCelestSkillSummary Permanent;Permanent.Number=500;Permanent.Type=TEXT("passive");Permanent.LearnedLevel=1;Permanent.bLearnedLevelKnown=true;Permanent.MaximumLevel=2;
    FCelestPassiveStatColumn Bonus;Bonus.Key=TEXT("vitality");Bonus.Values={10,20};Permanent.PassiveStats.Add(Bonus);
    Bonus.Key=TEXT("block");Bonus.Values={2,4};Permanent.PassiveStats.Add(Bonus);
    Bonus.Key=TEXT("strength");Bonus.SourceAttribute=TEXT("vitality");Bonus.Values={.1,.2};Permanent.PassiveStats.Add(Bonus);
    Bonus.Key=TEXT("manaRegen");Bonus.SourceAttribute=NAME_None;Bonus.bFraction=true;Bonus.Values={.1,.2};Permanent.PassiveStats.Add(Bonus);
    RegenAdmission.Skills.Add(Permanent);
    for (const double Saved : {350.,500.,900.,0.})
    {
        auto Reload=RegenAdmission; Reload.State.CurrentHealth=Saved;
        FCelestPassiveStatColumn ManaBonus; ManaBonus.Key=TEXT("maxMana"); ManaBonus.Values={400,400};
        Reload.Skills[0].PassiveStats.Add(ManaBonus); Reload.State.CurrentMana=350;
        RegenState->Load(Reload);
        TestEqual(TEXT("Saved HP clamps only against the complete passive maximum"),RegenState->Health.Current,FMath::Min(Saved,500.));
        TestEqual(TEXT("Saved mana above base max survives passive calculation"),RegenState->Mana.Current,350.);
    }
    RegenState->Load(RegenAdmission);
    TestEqual(TEXT("Learned passive contributes attributes once on admission"),RegenState->Health.Maximum,500.);
    TestEqual(TEXT("Learned passive contributes block without a weapon"),RegenState->Stats.Get(TEXT("block")),2.);
    TestEqual(TEXT("Attribute-derived passive strength converts into attack once"),RegenState->Stats.Get(TEXT("physicalAttack")),1.8);
    TestEqual(TEXT("Passive maximum increase does not heal"),RegenState->Health.Current,50.);
    RegenState->RegenerateVitals();
    TestEqual(TEXT("One HP regeneration tick restores its exact amount"),RegenState->Health.Current,62.);
    TestEqual(TEXT("Percentage regeneration bonus applies after the flat amount"),RegenState->Mana.Current,37.5);
    RegenState->Skills[0].LearnedLevel=2;RegenState->RefreshLearnedStats();RegenState->RefreshLearnedStats();
    TestEqual(TEXT("Rank refresh replaces passive bonus rather than accumulating"),RegenState->Health.Maximum,800.);
    TestEqual(TEXT("Rank upgrade updates block immediately"),RegenState->Stats.Get(TEXT("block")),4.);
    TestEqual(TEXT("Rank refresh preserves actual health"),RegenState->Health.Current,62.);
    RegenState->Health.Current=799;RegenState->Mana.Current=99;RegenState->RegenerateVitals();
    TestEqual(TEXT("HP regeneration clamps at maximum"),RegenState->Health.Current,800.);
    TestEqual(TEXT("Mana regeneration clamps at maximum"),RegenState->Mana.Current,100.);
    RegenState->ChangeHealth(-10); RegenState->SpendMana(10);
    TestTrue(TEXT("Damage pauses health regeneration"),RegenState->IsHealthRegenerationPaused());
    RegenState->RegenerateVitals();
    TestEqual(TEXT("Health cannot regenerate during damage cooldown"),RegenState->Health.Current,790.);
    TestEqual(TEXT("Mana regenerates independently during damage cooldown"),RegenState->Mana.Current,100.);
    RegenWorld->GetTimerManager().Tick(0.f); // Activate pending timers in this isolated world.
    { TGuardValue<uint64> SimulatedFrame(GFrameCounter,GFrameCounter+1); RegenWorld->GetTimerManager().Tick(3.1f); }
    TestFalse(TEXT("Health recovery unlocks three seconds after last damage"),RegenState->IsHealthRegenerationPaused());
    RegenState->RegenerateVitals();
    TestEqual(TEXT("Health regeneration resumes after damage cooldown"),RegenState->Health.Current,800.);
    for(auto& Value:RegenState->Stats.Values) if(Value.Key==TEXT("physicalDefense")) Value.Value=215.688;
    RegenState->Health.Current=800;
    CelestCombat::FRatings GuaranteedAttacker;GuaranteedAttacker.BaseHitChance=1;GuaranteedAttacker.Penetration=350;
    for(auto& Value:RegenState->Stats.Values)if(Value.Key==TEXT("dodge")||Value.Key==TEXT("additionalBlockChance"))Value.Value=0;
    TestTrue(TEXT("Server damage entry point uses live physical armor"),FMath::IsNearlyEqual(RegenState->ReceiveCombatHit({100,0},66,GuaranteedAttacker),50.,1e-9));
    TestTrue(TEXT("Armored damage pauses HP regeneration"),RegenState->IsHealthRegenerationPaused());
    TestEqual(TEXT("Damage entry point rejects invalid input"),RegenState->ReceiveCombatDamage(-100,66,ECelestDamageType::Physical),0.);
    RegenState->Health.Current=20;
    TestEqual(TEXT("Lethal damage clamps to remaining health"),RegenState->ReceiveCombatHit({100,0},66,GuaranteedAttacker),20.);
    TestEqual(TEXT("Dead characters reject further combat damage"),RegenState->ReceiveCombatHit({100,0},66,GuaranteedAttacker),0.);
    RegenState->Health.Current=0;RegenState->Mana.Current=0;RegenState->RegenerateVitals();
    TestEqual(TEXT("Regeneration cannot resurrect a dead character"),RegenState->Health.Current,0.);
    TestEqual(TEXT("Dead character does not regenerate mana"),RegenState->Mana.Current,0.);
    auto* Training=RegenWorld->SpawnActor<ACelestTrainingTarget>();
    TestEqual(TEXT("Training target receives engine damage"),Training->TakeDamage(100,FDamageEvent(),nullptr,nullptr),100.f);
    Training->TakeDamage(100,FDamageEvent(),nullptr,nullptr);
    TestEqual(TEXT("Training target counts repeated hits"),Training->Hits.Count,2);
    TestEqual(TEXT("Training damage accumulates without a health cap"),Training->Hits.TotalDamage,200.);
    TestEqual(TEXT("Training health reflects actual received damage"),Training->Health,800.);
    TestFalse(TEXT("Training target survives repeated damage"),Training->IsActorBeingDestroyed());
    TestEqual(TEXT("Training target rejects negative damage"),Training->TakeDamage(-1,FDamageEvent(),nullptr,nullptr),0.f);
    TestEqual(TEXT("Invalid damage does not increment hit count"),Training->Hits.Count,2);
    auto* Projectile=RegenWorld->SpawnActor<ACelestMagicProjectile>(FVector(200,0,100),FRotator::ZeroRotator);
    Projectile->Launch(Training->GetActorLocation(),111.38);
    FHitResult MagicHit(Training,Cast<UPrimitiveComponent>(Training->GetRootComponent()),Training->GetActorLocation(),FVector::UpVector);
    Projectile->Impact(MagicHit);
    TestEqual(TEXT("Projectile collision delivers one actual hit"),Training->Hits.Count,3);
    TestTrue(TEXT("Projectile uses the captured magic attack instead of fixed test damage"),FMath::IsNearlyEqual(Training->Hits.LastDamage,111.38,1e-4));
    Projectile->Impact(MagicHit);
    TestEqual(TEXT("Duplicate collision notification cannot deal damage twice"),Training->Hits.Count,3);
    CelestMagic::FFlightPath Paths[3];
    const FVector FlightStart(0,0,100),FlightEnd(500,0,100);
    for(uint8 Variant=0;Variant<3;++Variant)
    {
        Paths[Variant].Build(FlightStart,FlightEnd,FVector(-1,0,0),Variant);
        TestTrue(TEXT("Every curve starts at the casting hand"),Paths[Variant].AtDistance(0).Equals(FlightStart,.001));
        TestTrue(TEXT("All three curves end at exactly the same target point"),Paths[Variant].AtDistance(Paths[Variant].Length).Equals(FlightEnd,.001));
        TestTrue(TEXT("Every curve shares the final straight target approach"),Paths[Variant].AtDistance(Paths[Variant].Length-30).Equals(FVector(470,0,100),.001));
        TestTrue(TEXT("Curved travel uses arc length rather than straight-line lifetime"),Paths[Variant].Length>500);
        const double Step=CelestMagic::FlightSpeed*.01;
        for(double Distance=Step;Distance<Paths[Variant].Length;Distance+=Step)
            TestTrue(TEXT("Arc-length sampling maintains projectile speed through bends"),FMath::Abs(FVector::Distance(Paths[Variant].AtDistance(Distance-Step),Paths[Variant].AtDistance(Distance))-Step)<.05);
    }
    TestTrue(TEXT("First shot bows to the caster right"),Paths[0].AtDistance(175).Y>30);
    TestTrue(TEXT("Second shot bows to the caster left"),Paths[1].AtDistance(175).Y<-30);
    TestTrue(TEXT("Third shot bows upward"),Paths[2].AtDistance(175).Z>130);
    TestTrue(TEXT("Side curves have symmetric lengths"),FMath::IsNearlyEqual(Paths[0].Length,Paths[1].Length,.001));
    Training->TakeDamage(5000,FDamageEvent(),nullptr,nullptr);
    TestEqual(TEXT("Target health clamps at zero after overkill"),Training->Health,0.);
    TestFalse(TEXT("Empty training health does not destroy the fixture"),Training->IsActorBeingDestroyed());
    RegenWorld->DestroyWorld(false);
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
