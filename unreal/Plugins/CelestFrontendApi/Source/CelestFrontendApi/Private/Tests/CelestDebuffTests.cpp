#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCharacter.h"
#include "CelestCreature.h"
#include "CelestTrainingTarget.h"
#include "CelestCombatHit.h"
#include "CelestPlayTypes.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestDebuffTest,"Celest.Debuffs.Targets",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestDebuffTest::RunTest(const FString&)
{
    const auto* Execution=FindFProperty<FArrayProperty>(FCelestProjectileRank::StaticStruct(),TEXT("Debuffs"));
    TestTrue(TEXT("All-rank debuff execution data is excluded from client replication"),Execution&&Execution->HasAnyPropertyFlags(CPF_RepSkip));
    TSet<FName> ClientFields;
    for(const TCHAR* Field:{TEXT("DanceHitCount"),TEXT("AreaRadiusCentimeters"),TEXT("Mana"),TEXT("CastSeconds"),TEXT("CooldownSeconds"),TEXT("ArrowWaves"),TEXT("bPhysicalDirect"),TEXT("bPhysicalProjectile"),TEXT("bStatusOnly"),TEXT("bCharge"),TEXT("RangeCentimeters")})ClientFields.Add(FName(Field));
    for(TFieldIterator<FProperty> It(FCelestProjectileRank::StaticStruct());It;++It)
    {
        const bool ExpectedServerOnly=!ClientFields.Contains(It->GetFName());
        TestEqual(*FString::Printf(TEXT("Projectile rank replication contract: %s"),*It->GetName()),It->HasAnyPropertyFlags(CPF_RepSkip),ExpectedServerOnly);
    }
    TSet<FName> BuffClientFields={TEXT("DashStaminaReduction"),TEXT("MinimumIceCooldownSeconds"),TEXT("IceCooldownReduction"),TEXT("bToggle"),TEXT("Mana"),TEXT("CastSeconds"),TEXT("CooldownSeconds"),TEXT("DurationSeconds")};
    for(TFieldIterator<FProperty> It(FCelestMovementBuffRank::StaticStruct());It;++It)
        TestEqual(*FString::Printf(TEXT("Buff rank replication contract: %s"),*It->GetName()),It->HasAnyPropertyFlags(CPF_RepSkip),!BuffClientFields.Contains(It->GetFName()));
    for(const TCHAR* Name:{TEXT("PassiveStats"),TEXT("SacrificeHealthFractions"),TEXT("SacrificeDamageFractions"),TEXT("PassiveHealthDrainRanks"),TEXT("AttackTriggerRanks"),TEXT("TargetProcRanks"),TEXT("SuccessfulAttackRanks"),TEXT("ReactiveCritRanks"),TEXT("ProtectionRanks"),TEXT("TargetedModifierRanks"),TEXT("CatalogName")})
    {
        const auto* Field=FindFProperty<FProperty>(FCelestSkillSummary::StaticStruct(),Name);
        TestTrue(*FString::Printf(TEXT("Dedicated-only catalogue field: %s"),Name),Field&&Field->HasAnyPropertyFlags(CPF_RepSkip));
    }
    // Explicit client consumers: identity/tree/tooltip data, input costs and current modifier results.
    const TSet<FName> SummaryClientFields={TEXT("Number"),TEXT("Name"),TEXT("Type"),TEXT("bMagicalAction"),TEXT("Description"),TEXT("TooltipCategory"),TEXT("TooltipRows"),TEXT("PassiveCooldownReductions"),TEXT("bIceAttack"),TEXT("bElectricAttack"),TEXT("DisplayManaMultiplier"),TEXT("DisplayCooldownReduction"),TEXT("DisplayCastReduction"),TEXT("bCanReceiveLevelBonus"),TEXT("bHasLevelBonus"),TEXT("DashRanks"),TEXT("ProjectileRanks"),TEXT("MovementBuffRanks"),TEXT("HealingRanks"),TEXT("BuffUnavailableReason"),TEXT("MaximumLevel"),TEXT("MinimumCharacterLevel"),TEXT("FirstPointCost"),TEXT("LearnedLevel"),TEXT("bLearnedLevelKnown"),TEXT("RankCosts"),TEXT("bFurtherLevelsDefined"),TEXT("bRaceCore"),TEXT("Requirements"),TEXT("TreeBranch"),TEXT("DefinedLearningRanks"),TEXT("FurtherPrerequisiteLevel"),TEXT("bFractionalPrerequisites"),TEXT("DiscoveryLevel")};
    for(TFieldIterator<FProperty> It(FCelestSkillSummary::StaticStruct());It;++It)
        TestEqual(*FString::Printf(TEXT("Summary replication contract: %s"),*It->GetName()),
            It->HasAnyPropertyFlags(CPF_RepSkip),!SummaryClientFields.Contains(It->GetFName()));
    auto* W=UWorld::CreateWorld(EWorldType::Game,false);W->TimeSeconds=10;
    auto* SourcePC=W->SpawnActor<ACelestPlayerController>();auto* Source=W->SpawnActor<ACelestPlayerState>();SourcePC->SetPlayerState(Source);Source->bCharacterLoaded=true;Source->Progress.Level=1;
    auto* Monster=W->SpawnActor<ACelestCreature>(FVector(600,0,150),FRotator::ZeroRotator);Monster->InitializeCreature(1,10000,0,0);Monster->PhysicalDefense=1000;Monster->MagicalDefense=1000;
    auto* Target=W->SpawnActor<ACelestPlayerState>();Target->bCharacterLoaded=true;Target->Health=CelestStats::ClampVital(10000,10000);Target->Progress.Level=1;
    auto* PC=W->SpawnActor<ACelestPlayerController>();auto* C=W->SpawnActor<ACelestCharacter>(FVector(0,500,150),FRotator::ZeroRotator);PC->SetPlayerState(Target);PC->Possess(C);C->SetPlayerState(Target);
    for(auto* S:{Source,Target})for(const auto& P:TArray<TPair<FName,double>>{{TEXT("physicalAttack"),100},{TEXT("magicalAttack"),100},{TEXT("physicalDefense"),0},{TEXT("magicalDefense"),0},{TEXT("accuracy"),350}})
    {FCelestStatValue V;V.Key=P.Key;V.Value=P.Value;S->Stats.Values.Add(V);}
    auto Spec=[](const TCHAR* Key,const TCHAR* Kind,double Value,double Seconds,const TCHAR* Stat=TEXT(""))
    {FCelestDebuffSpec E;E.Key=Key;E.Group=Key;E.Kind=Kind;E.Value=Value;E.Seconds=Seconds;E.Stat=Stat;return E;};
    auto A=Spec(TEXT("weakness"),TEXT("stat"),.2,2,TEXT("physicalAttack"));
    auto B=A;B.Key=TEXT("other");B.Group=B.Key;B.Value=.3;B.Seconds=4;
    Target->ApplyDebuffEffect(1,Source,SourcePC,A);Target->ApplyDebuffEffect(2,Source,SourcePC,B);
    TestEqual(TEXT("Different skills add: 20 plus 30 percent"),Target->CombatStat(TEXT("physicalAttack")),50.);
    TestEqual(TEXT("Base stat was not overwritten"),Target->Stats.Get(TEXT("physicalAttack")),100.);
    Target->ApplyDebuffEffect(1,Source,SourcePC,A);TestEqual(TEXT("Reapplication does not stack"),Target->Debuffs.Num(),2);
    W->TimeSeconds=12.1;Target->ProcessDebuffs();TestEqual(TEXT("Only expired reduction is removed"),Target->CombatStat(TEXT("physicalAttack")),70.);
    W->TimeSeconds=14.1;Target->ProcessDebuffs();TestEqual(TEXT("All expiration restores effective stat"),Target->CombatStat(TEXT("physicalAttack")),100.);
    W->TimeSeconds=20;
    const auto Root=Spec(TEXT("root"),TEXT("root"),0,3);
    Target->ApplyDebuffEffect(16,Monster,nullptr,Root);Monster->ApplyDebuffEffect(16,Source,SourcePC,Root);
    TestTrue(TEXT("Both target types are rooted"),Target->IsRooted()&&Monster->GetMovementMultiplier()==0);
    TestFalse(TEXT("Root is not stun"),Target->IsStunned());
    FCelestSkillSummary Physical;FCelestProjectileRank R;R.bPhysicalDirect=true;Physical.ProjectileRanks.Add(R);
    FCelestSkillSummary Magic;Magic.bMagicalAction=true;
    TestTrue(TEXT("Root permits physical and magical attacks"),Target->CanUseSkill(Physical)&&Target->CanUseSkill(Magic));
    for(const TCHAR* Kind:{TEXT("stun"),TEXT("dazed"),TEXT("freeze"),TEXT("paralysis")})
    {
        Target->ApplyDebuffEffect(97,Monster,nullptr,Spec(Kind,Kind,0,1));
        TestTrue(TEXT("Hard control blocks movement and both attack types"),Target->IsStunned()&&!Target->CanUseSkill(Physical)&&!Target->CanUseSkill(Magic));
        Target->ClearDebuffs();
    }
    Target->ApplyDebuffEffect(220,Monster,nullptr,Spec(TEXT("silence"),TEXT("spellSuppression"),0,3));
    TestTrue(TEXT("Silence blocks spells but permits physical skills"),!Target->CanUseSkill(Magic)&&Target->CanUseSkill(Physical));Target->ClearDebuffs();
    // Guaranteed block versus a guaranteed hit: status only arrives after real damage.
    FCelestStatValue Block;Block.Key=TEXT("additionalBlockChance");Block.Value=1;Target->Stats.Values.Add(Block);
    CelestCombat::FRatings Attacker;Attacker.Accuracy=350;
    TestEqual(TEXT("Blocked NPC hit deals no damage"),Monster->AttackPlayer(Target,{100,0},{},97,{Root}),0.);
    TestTrue(TEXT("Blocked hit cannot root player"),Target->Debuffs.IsEmpty());Target->Stats.Values.Pop();
    TestTrue(TEXT("Landed hit applies status to player"),Target->ReceiveCombatHit({100,0},1,Attacker,{},16,{Root},Source,SourcePC)>0&&Target->IsRooted());Target->ClearDebuffs();
    auto Dot=Spec(TEXT("poison"),TEXT("dot"),60,3);
    Target->ApplyDebuffEffect(152,Monster,nullptr,Dot);const double Before=Target->Health.Current;
    W->TimeSeconds=21;Target->ProcessDebuffs();TestEqual(TEXT("NPC DoT ticks on player"),Target->Health.Current,Before-60);
    W->TimeSeconds=21.5;Target->ApplyDebuffEffect(152,Monster,nullptr,Dot);
    W->TimeSeconds=22;Target->ProcessDebuffs();TestEqual(TEXT("Refresh preserves due tick, no stack"),Target->Health.Current,Before-120);TestEqual(TEXT("One refreshed poison entry"),Target->Debuffs.Num(),1);
    W->TimeSeconds=24.5;Target->ProcessDebuffs();TestEqual(TEXT("Boundary tick included and poison then removed"),Target->Health.Current,Before-240);TestTrue(TEXT("Poison expires"),Target->Debuffs.IsEmpty());
    Monster->Debuffs.Reset();Monster->AdditionalBlockChance=1;
    auto Hit=CelestCombat::HitEvent({100,0});Hit.SkillNumber=16;Hit.Debuffs={Root};
    TestEqual(TEXT("Blocked hit cannot apply creature debuff"),Monster->TakeDamage(100,Hit,SourcePC,C),0.f);
    TestTrue(TEXT("Creature still has no effect after full block"),Monster->Debuffs.IsEmpty());Monster->AdditionalBlockChance=0;
    auto* Dummy=W->SpawnActor<ACelestTrainingTarget>(FVector(1500,0,150),FRotator::ZeroRotator);Dummy->Health=0;
    Dummy->TakeDamage(100,Hit,SourcePC,C);TestEqual(TEXT("Unbreakable zero-health DPS fixture receives hit effects"),Dummy->Debuffs.Num(),1);
    auto Invalid=Dot;Invalid.Seconds=-1;TestFalse(TEXT("Invalid effects rejected"),Target->ApplyDebuffEffect(1,Monster,nullptr,Invalid));
    FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;
    if(!FParse::Value(FCommandLine::Get(),TEXT("CelestDebuffFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases))AddError(TEXT("Missing debuff backend fixtures"));
    else for(const auto& V:Cases)
    {
        FString Json;FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&Json));FCelestAdmission Admission;
        if(!TestTrue(TEXT("Real debuff admission parses"),CelestPlayProtocol::ParseAdmission(Json,Admission)))continue;
        const auto& Skill=Admission.Skills[0];const auto& Effects=Skill.ProjectileRanks.Last().Debuffs;
        TestTrue(TEXT("Resolved skill transports effects"),!Effects.IsEmpty());
        Monster->Debuffs.Reset();Target->ClearDebuffs();
        auto Guaranteed=Effects;for(auto& E:Guaranteed)E.Chance=1;
        CelestDebuffs::ApplyHitEffects(Monster,Source,SourcePC,Skill.Number,Guaranteed);
        CelestDebuffs::ApplyHitEffects(Target,Source,SourcePC,Skill.Number,Guaranteed);
        TestEqual(TEXT("Same payload applies to monster and player"),Monster->Debuffs.Num(),Target->Debuffs.Num());
        TestEqual(TEXT("Every effect has its own runtime entry"),Target->Debuffs.Num(),Guaranteed.Num());
        auto Obj=V->AsObject()->GetArrayField(TEXT("skillCatalog"))[0]->AsObject()->GetArrayField(TEXT("projectileRanks"))[0]->AsObject();
        Obj->GetArrayField(TEXT("debuffs"))[0]->AsObject()->SetNumberField(TEXT("chance"),2);
        FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&Json));TestFalse(TEXT("Malformed admission rejected"),CelestPlayProtocol::ParseAdmission(Json,Admission));
    }
    Target->ClearDebuffs();Monster->Debuffs.Reset();Target->Health.Current=1;
    Target->ApplyDebuffEffect(152,Monster,nullptr,Dot);W->TimeSeconds+=1;Target->ProcessDebuffs();
    TestTrue(TEXT("Lethal DoT enters death and clears all effects safely"),Target->bDead&&Target->Debuffs.IsEmpty());
    Target->Deactivate();TestTrue(TEXT("Logout clears player debuffs"),Target->Debuffs.IsEmpty());
    W->DestroyWorld(false);return true;
}
#endif
