#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestArrowProjectile.h"
#include "CelestFireArrowVisual.h"
#include "CelestArrowSkillVisual.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestPlayTypes.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonWriter.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "TimerManager.h"

class FArrowRetentionCheck : public IAutomationLatentCommand
{
    UWorld* World;TArray<ACelestArrowProjectile*> Arrows;FAutomationTestBase* Test;bool bPrimed=false;
public:
    FArrowRetentionCheck(UWorld* W,TArray<ACelestArrowProjectile*> A,FAutomationTestBase* T):World(W),Arrows(MoveTemp(A)),Test(T){}
    bool Update()override
    {
        // Pending timers become active on one frame; advance their clock on the next.
        if(!bPrimed){World->GetTimerManager().Tick(0.f);bPrimed=true;return false;}
        World->GetTimerManager().Tick(20.1f);
        for(auto* A:Arrows)Test->TestTrue(TEXT("Retention timer removes arrows after twenty seconds"),A->IsActorBeingDestroyed());
        GEngine->DestroyWorldContext(World);World->DestroyWorld(false);return true;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestArrowTest,"Celest.Arrow.Execution",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestArrowTest::RunTest(const FString&)
{
    FString Path;if(!FParse::Value(FCommandLine::Get(),TEXT("CelestHunterFixtures="),Path)){AddWarning(TEXT("Provide -CelestHunterFixtures for the complete hunter test"));return true;}
    FString Text;TArray<TSharedPtr<FJsonValue>> Cases;
    if(!TestTrue(TEXT("Real hunter fixtures load"),FFileHelper::LoadFileToString(Text,*Path))||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases))return false;
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    auto* Pawn=World->SpawnActor<ACelestCharacter>(FVector(0,0,150),FRotator::ZeroRotator);
    auto* State=World->SpawnActor<ACelestPlayerState>();Pawn->SetPlayerState(State);
    auto* Target=World->SpawnActor<ACelestCreature>(FVector(500,0,150),FRotator::ZeroRotator);Target->InitializeCreature(1,100000,0,0);
    int32 Executed=0;
    TArray<ACelestArrowProjectile*> Retained;
    for(const auto& Case:Cases)
    {
        FString Json;FJsonSerializer::Serialize(Case->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&Json));
        FCelestAdmission A;if(!TestTrue(TEXT("Actual hunter admission parses"),CelestPlayProtocol::ParseAdmission(Json,A)))continue;
        State->Load(A);Pawn->CastingSkill=0;Pawn->AutoAttack={};Pawn->PendingArrowWaves.Reset();Pawn->ArrowWaveTarget.Reset();World->GetTimerManager().ClearTimer(Pawn->ArrowWaveTimer);
        const auto Skill=State->Skills[0];const auto Rank=Skill.ProjectileRanks[Skill.LearnedLevel-1];
        const double Mana=State->Mana.Current,HP=State->Health.Current,Before=Target->Health;
        TSet<ACelestArrowProjectile*> Previous;for(TActorIterator<ACelestArrowProjectile> It(World);It;++It)Previous.Add(*It);
        // Reproduce pressing a skill while the previous shot is still lowering the bow.
        Pawn->BowPresentation=4;Pawn->BowShotUntil=World->GetTimeSeconds()+.25;
        Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);
        if(Rank.CastSeconds>0){
            TestEqual(TEXT("Arrow cast start does not pay"),State->Mana.Current,Mana);
            TestEqual(TEXT("Casting owns the drawn pose before release"),Pawn->BowPresentation,uint8(3));
            if(Skill.Number==51)TestTrue(TEXT("Fire arrow has a visible preparation interval"),Rank.CastSeconds>=.25);
            int32 DuringCast=0;for(TActorIterator<ACelestArrowProjectile> It(World);It;++It)if(!Previous.Contains(*It)&&!It->IsActorBeingDestroyed())++DuringCast;
            TestEqual(TEXT("No arrow leaves before cast completion"),DuringCast,0);
            Pawn->CompleteSkillCast();
            TestEqual(TEXT("Release uses recovery, not a late drawing pose"),Pawn->BowPresentation,uint8(4));
        }
        for(int32 Wave=1;Wave<Rank.ArrowWaves.Num();++Wave)Pawn->ReleaseArrowWave();
        int32 Expected=0;for(int32 Count:Rank.ArrowWaves)Expected+=Count;
        TArray<ACelestArrowProjectile*> Shots;for(TActorIterator<ACelestArrowProjectile> It(World);It;++It)if(!Previous.Contains(*It)&&!It->IsActorBeingDestroyed())Shots.Add(*It);
        TestEqual(FString::Printf(TEXT("Skill %d produces its catalog arrow count"),Skill.Number),Shots.Num(),Expected);
        TestEqual(TEXT("Arrows do not deal instant launch damage"),Target->Health,Before);
        TestTrue(TEXT("Entire Salve pays mana only once"),FMath::IsNearlyEqual(State->Mana.Current,Mana-Rank.Mana,1e-6));
        TestEqual(TEXT("Self heal is deferred, no false Entzug effect"),State->Health.Current,HP);
        TestTrue(TEXT("Cooldown starts after release"),State->SkillCooldownRemaining(Skill.Number,World->GetTimeSeconds())>0);
        const double Damage=Rank.BaseDamage+State->Stats.Get(TEXT("physicalAttack"));
        for(auto* Shot:Shots)
        {
            TestEqual(TEXT("Only Feuerpfeil receives the replicated fire style"),Shot->bFireArrow,Skill.Number==51);
            TestEqual(TEXT("Reference effects are bound to the intended skill only"),Shot->SkillVisualStyle,CelestArrowStyle::ForSkill(Skill.Number));
            TestEqual(TEXT("Reference effect is created only for its three skills"),IsValid(Shot->SkillVisual),CelestArrowStyle::ForSkill(Skill.Number)!=0);
            TestEqual(TEXT("Only Feuerpfeil creates local flame visuals"),IsValid(Shot->FireVisual),Skill.Number==51);
            if(Shot->FireVisual)
            {
                Shot->FireVisual->AdvanceVisual(.05f);
                TestFalse(TEXT("Fire does not extend backwards at release"),Shot->FireVisual->Cards[0]->IsVisible());
                Shot->Advance(.02);Shot->FireVisual->AdvanceVisual(.02f);
                TestTrue(TEXT("Fire appears ahead of the release point"),Shot->FireVisual->Cards[0]->IsVisible());
            }
            TestEqual(TEXT("Physical damage snapshot uses actual attack and skill base"),Shot->DamageSnapshot,Damage);
            TestTrue(TEXT("Approved textured arrow mesh is installed"),Shot->Mesh->GetStaticMesh()!=nullptr);
            Shot->Advance(.6);
            TestTrue(TEXT("Swept arrow hits the real target"),Shot->bStuck);
            TestFalse(TEXT("Impact stops the attached flight flame"),IsValid(Shot->FireVisual));
            TestFalse(TEXT("Impact stops reference flight filaments"),IsValid(Shot->SkillVisual));
            TestEqual(TEXT("Arrow is attached to the hit component"),Shot->GetAttachParentActor(),static_cast<AActor*>(Target));
            TestTrue(TEXT("Arrow tip ends five cm behind the near cube face"),FMath::IsNearlyEqual(Shot->GetActorLocation().X,455.,.1));
            TestTrue(TEXT("Impact schedules twenty seconds retention"),FMath::IsNearlyEqual(Shot->GetLifeSpan(),20.,.01));
            const double AfterImpact=Target->Health;Shot->Advance(1.);FHitResult Hit;Hit.HitObjectHandle=FActorInstanceHandle(Target);Shot->Impact(Hit);
            TestEqual(TEXT("Stuck arrow cannot damage a second time"),Target->Health,AfterImpact);Retained.Add(Shot);
        }
        TestTrue(TEXT("Each actual collision applies exactly one physical hit"),FMath::IsNearlyEqual(Target->Health,Before-Expected*Damage,.05));
        const double Paid=State->Mana.Current;Pawn->ServerCastToolbarSkill_Implementation(1,0,Target);TestEqual(TEXT("Cooldown retry is free"),State->Mana.Current,Paid);
        ++Executed;
    }
    TestEqual(TEXT("All six hunter attack skills execute"),Executed,6);
    if(Retained.Num()>1)
    {
        TestTrue(TEXT("Repeated shots from the same location have distinct impacts"),FVector::Distance(Retained[0]->GetActorLocation(),Retained[1]->GetActorLocation())>1.);
        const FVector Before=Retained[0]->GetActorLocation();Target->AddActorWorldOffset(FVector(0,100,0));
        TestTrue(TEXT("Embedded arrow follows target movement"),Retained[0]->GetActorLocation().Equals(Before+FVector(0,100,0),.01));
    }
    State->Character.ClassKey=TEXT("hunter");State->SkillCooldowns.Reset();Pawn->AutoAttack={};
    const double ManaBefore=State->Mana.Current;
    TSet<ACelestArrowProjectile*> Existing;for(TActorIterator<ACelestArrowProjectile> It(World);It;++It)Existing.Add(*It);
    TestTrue(TEXT("Single hunter autoattack releases a real arrow without a bow"),Pawn->TryUnarmedMagic(Target,false));
    TestEqual(TEXT("Autoattack does not spend mana"),State->Mana.Current,ManaBefore);
    TestFalse(TEXT("Attack cadence prevents duplicate immediate autoattack"),Pawn->TryUnarmedMagic(Target,false));
    for(TActorIterator<ACelestArrowProjectile> It(World);It;++It)if(!Existing.Contains(*It))TestEqual(TEXT("Autoattack excludes skill-only damage bonuses"),It->DamageSnapshot,State->Stats.Get(TEXT("physicalAttack")));
    // The real surface sweep must stop at an intervening wall, never the back face.
    auto* Obstacle=World->SpawnActor<AActor>();auto* Box=NewObject<UBoxComponent>(Obstacle);Obstacle->SetRootComponent(Box);
    Box->InitBoxExtent(FVector(10,100,100));Box->SetCollisionProfileName(TEXT("BlockAll"));Box->RegisterComponent();Obstacle->SetActorLocation(FVector(200,1000,150));
    auto* FarTarget=World->SpawnActor<ACelestCreature>(FVector(500,1000,150),FRotator::ZeroRotator);FarTarget->InitializeCreature(1,1000,0,0);
    auto* Blocked=World->SpawnActor<ACelestArrowProjectile>(FVector(0,1000,150),FRotator::ZeroRotator);Blocked->Launch(FarTarget,10,42);Blocked->Advance(.6);
    TestEqual(TEXT("First blocking object receives the arrow"),Blocked->GetAttachParentActor(),Obstacle);
    TestEqual(TEXT("Arrow cannot damage through the obstacle"),FarTarget->Health,1000.);
    TestTrue(TEXT("Wall embed depth is five centimetres"),FMath::IsNearlyEqual(Blocked->GetActorLocation().X,195.,.1));
    auto* Burst=World->SpawnActor<ACelestFireArrowVisual>();Burst->BurstAtSurface(FVector(450,0,150),FVector(-1,0,0));
    Burst->AdvanceVisual(.05f);
    TestTrue(TEXT("Impact burst emits cosmetic particles"),Burst->Cards.ContainsByPredicate([](const auto& C){return C->IsVisible();}));
    for(int32 I=0;I<12;++I)Burst->AdvanceVisual(.1f);
    TestTrue(TEXT("Fire effect cleans itself up before embedded arrow expiry"),Burst->IsActorBeingDestroyed());
    for(auto* A:Retained)TestFalse(TEXT("Retained arrows exist before expiry"),A->IsActorBeingDestroyed());
    ADD_LATENT_AUTOMATION_COMMAND(FArrowRetentionCheck(World,Retained,this));return true;
}
#endif
