#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestArrowProjectile.h"
#include "CelestTrainingTarget.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "TimerManager.h"

class FCrossbowExplosionCheck : public IAutomationLatentCommand
{
 UWorld* W;ACelestTrainingTarget* Target;FAutomationTestBase* Test;double Before;int32 Phase=0;
public:
 FCrossbowExplosionCheck(UWorld* InW,ACelestTrainingTarget* InTarget,FAutomationTestBase* InTest,double InBefore):W(InW),Target(InTarget),Test(InTest),Before(InBefore){}
 bool Update()override
 {
  if(Phase++==0){W->GetTimerManager().Tick(0);return false;}
  if(Phase==2){W->GetTimerManager().Tick(1.9f);Test->TestEqual(TEXT("No explosion before two seconds"),Target->Health,Before);return false;}
  if(Phase==3){W->GetTimerManager().Tick(.2f);Test->TestTrue(TEXT("One delayed physical explosion applies snapshot damage"),FMath::IsNearlyEqual(Target->Health,Before-434.,.01));return false;}
  W->GetTimerManager().Tick(2.f);Test->TestTrue(TEXT("Explosion cannot repeat"),FMath::IsNearlyEqual(Target->Health,Before-434.,.01));
  GEngine->DestroyWorldContext(W);W->DestroyWorld(false);return true;
 }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestCrossbowAutoAttackTest,"Celest.AutoAttack.Crossbow",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestCrossbowAutoAttackTest::RunTest(const FString&)
{
    TestTrue(TEXT("Night hunter uses physical ranged autoattacks"),CelestArrow::IsAutoAttackClass(TEXT("summoner")));
    TestTrue(TEXT("Hunter remains supported"),CelestArrow::IsAutoAttackClass(TEXT("hunter")));
    TestFalse(TEXT("Night hunter does not inherit hunter skill dispatch"),CelestArrow::IsClass(TEXT("summoner")));
    TestFalse(TEXT("Melee classes do not become crossbow users"),CelestArrow::IsAutoAttackClass(TEXT("knight")));
    TestEqual(TEXT("Crossbow approach distance is ten metres"),CelestCombatRange::ForAutoAttack(TEXT("summoner")),1000.);
    TestEqual(TEXT("Bow approach distance remains twelve metres"),CelestCombatRange::ForAutoAttack(TEXT("hunter")),1200.);
    auto* W=UWorld::CreateWorld(EWorldType::Game,false);W->TimeSeconds=10;GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(W);
    auto* C=W->SpawnActor<ACelestCharacter>(FVector(0,0,150),FRotator::ZeroRotator);
    auto* PC=W->SpawnActor<ACelestPlayerController>();auto* S=W->SpawnActor<ACelestPlayerState>();
    PC->SetPlayerState(S);PC->Possess(C);C->SetPlayerState(S);S->SetOwner(PC);
    S->bCharacterLoaded=true;S->Character.ClassKey=TEXT("summoner");
    S->Health=CelestStats::ClampVital(1000,1000);S->Mana=CelestStats::ClampVital(100,100);
    C->GetCharacterMovement()->SetMovementMode(MOVE_None);
    for(const auto& P:TArray<TPair<FName,double>>{{TEXT("physicalAttack"),100},{TEXT("attackSpeed"),1}})
    {FCelestStatValue V;V.Key=P.Key;V.Value=P.Value;S->Stats.Values.Add(V);}
    auto* Target=W->SpawnActor<ACelestTrainingTarget>(FVector(500,0,150),FRotator::ZeroRotator);
    C->ServerToggleAutoAttack_Implementation(Target);
    TestTrue(TEXT("Public toggle enables night hunter autoattack"),C->AutoAttack.bEnabled);
    TestTrue(TEXT("Normal dispatch starts a physical projectile"),C->TryUnarmedMagic(Target,true));
    int32 Count=0;for(TActorIterator<ACelestArrowProjectile> It(W);It;++It){++Count;TestTrue(TEXT("Projectile counts as a basic attack"),It->bBasicAttack);}
    TestEqual(TEXT("One request spawns one projectile"),Count,1);
    TestFalse(TEXT("Repeated input cannot bypass attack speed"),C->TryUnarmedMagic(Target,true));
    C->StopAutoAttack();C->AutoAttack={};Target->SetActorLocation(FVector(1300,0,150));
    TestFalse(TEXT("Out-of-range shots are rejected by authority"),C->TryUnarmedMagic(Target,true));
    Target->SetActorLocation(FVector(500,0,150));C->GetCharacterMovement()->Velocity=FVector(100,0,0);
    TestFalse(TEXT("Moving cannot fire a crossbow autoattack"),C->TryUnarmedMagic(Target,true));
    C->GetCharacterMovement()->Velocity=FVector::ZeroVector;C->AutoAttack={};
    for(TActorIterator<ACelestArrowProjectile> It(W);It;++It)It->Destroy();
    auto Install=[&](int32 Number,TArray<int32> Waves,double Cast=0.)
    {
        S->Skills.Reset();S->SkillCooldowns.Reset();S->Mana=CelestStats::ClampVital(10000,10000);C->CastingSkill=0;C->AutoAttack={};
        FCelestSkillSummary Skill;Skill.Number=Number;Skill.Type=TEXT("skill");Skill.bLearnedLevelKnown=true;Skill.LearnedLevel=1;Skill.MaximumLevel=1;
        FCelestProjectileRank R;R.BaseDamage=Number==47?334:243;R.Mana=10;R.CooldownSeconds=10;R.CastSeconds=Cast;R.ArrowWaves=Waves;
        if(Number==47){R.ExplosiveShots=3;R.ExplosionDelay=2.;}
        Skill.ProjectileRanks.Add(R);S->Skills.Add(Skill);S->Progress.ToolbarSkills.Reset();FCelestToolbarSkill B;B.Bar=1;B.Index=0;B.Number=Number;S->Progress.ToolbarSkills.Add(B);
    };
    Install(51,{1},.25);C->ServerCastToolbarSkill_Implementation(1,0,Target);
    TestEqual(TEXT("Fire arrow waits for cast"),C->CastingSkill,51);C->CompleteSkillCast();
    ACelestArrowProjectile* Fire=nullptr;for(TActorIterator<ACelestArrowProjectile> It(W);It;++It)if(!It->IsActorBeingDestroyed())Fire=*It;
    TestTrue(TEXT("Night hunter fire arrow keeps existing fire visuals"),Fire&&Fire->bFireArrow);if(Fire)Fire->Destroy();
    Install(24,{1,1});C->ServerCastToolbarSkill_Implementation(1,0,Target);
    int32 First=0;for(TActorIterator<ACelestArrowProjectile> It(W);It;++It)if(!It->IsActorBeingDestroyed())++First;
    TestEqual(TEXT("Double shot first release contains one arrow"),First,1);TestTrue(TEXT("Second arrow is delayed"),W->GetTimerManager().IsTimerActive(C->ArrowWaveTimer));
    C->ReleaseArrowWave();int32 Both=0;for(TActorIterator<ACelestArrowProjectile> It(W);It;++It)if(!It->IsActorBeingDestroyed())++Both;
    TestEqual(TEXT("Double shot releases exactly two arrows"),Both,2);TestEqual(TEXT("Double shot pays once"),S->Mana.Current,9990.);
    for(TActorIterator<ACelestArrowProjectile> It(W);It;++It)It->Destroy();
    Install(47,{1});C->ServerCastToolbarSkill_Implementation(1,0,nullptr);
    TestEqual(TEXT("Activation without target grants no charges"),C->ExplosiveShotsRemaining,0);
    TestEqual(TEXT("Activation without target costs no mana"),S->Mana.Current,10000.);
    C->ServerCastToolbarSkill_Implementation(1,0,Target);
    TestEqual(TEXT("Targeted activation grants three additional charges"),C->ExplosiveShotsRemaining,3);
    int32 ActivationCount=0;
    for(TActorIterator<ACelestArrowProjectile> It(W);It;++It)if(!It->IsActorBeingDestroyed())
    {
        ++ActivationCount;TestEqual(TEXT("Activation projectile carries physical attack plus skill base"),It->DamageSnapshot,434.);
        TestEqual(TEXT("Activation projectile does not consume a follow-up explosion"),It->ExplosionDamage,0.);
        Target->Health=1000;It->HitEffects.bGuaranteedHit=true;FHitResult Hit;Hit.HitObjectHandle=FActorInstanceHandle(Target);Hit.ImpactPoint=Target->GetActorLocation();It->Impact(Hit);
        TestTrue(TEXT("Activation arrow deals damage on impact"),Target->Health<1000);It->Destroy();
    }
    TestEqual(TEXT("Exactly one initial damage arrow"),ActivationCount,1);
    C->ServerCastToolbarSkill_Implementation(1,0,nullptr);TestEqual(TEXT("Cooldown retry cannot pay twice"),S->Mana.Current,9990.);
    Target->InitializeCreature(1,100000,0,0);
    C->AutoAttack={};C->AutoAttack.bEnabled=true;C->SoulMarkedTarget=Target;C->SoulMarkUntil=W->GetTimeSeconds()+7;
    TestFalse(TEXT("Soul mark pauses basic arrows"),C->TryArrowAutoAttack(Target,true));
    TestTrue(TEXT("Pause preserves enabled autoattack toggle"),C->AutoAttack.bEnabled);
    TestEqual(TEXT("Pause consumes no explosive charges"),C->ExplosiveShotsRemaining,3);
    C->SoulMarkUntil=W->GetTimeSeconds(); // Existing launch checks below also verify resume at expiry.
    ACelestArrowProjectile* Explosive=nullptr;
    for(int32 I=0;I<4;++I)
    {
        C->AutoAttack={};TestTrue(TEXT("Basic arrow launches"),C->TryArrowAutoAttack(Target,true));
        ACelestArrowProjectile* Latest=nullptr;for(TActorIterator<ACelestArrowProjectile> It(W);It;++It)if(!It->IsActorBeingDestroyed()&&*It!=Explosive)Latest=*It;
        if(Latest){TestEqual(TEXT("Only first three launched arrows are charged"),Latest->ExplosionDamage,I<3?434.:0.);if(!Explosive)Explosive=Latest;else Latest->Destroy();}
    }
    TestEqual(TEXT("Exactly three charges consumed"),C->ExplosiveShotsRemaining,0);
    if(!Explosive){GEngine->DestroyWorldContext(W);W->DestroyWorld(false);return false;}
    Explosive->HitEffects.bGuaranteedHit=true;
    FHitResult Hit;Hit.HitObjectHandle=FActorInstanceHandle(Target);Hit.ImpactPoint=Target->GetActorLocation();Explosive->Impact(Hit);
    const double BeforeExplosion=Target->Health;
    TestTrue(TEXT("Initial arrow already damages target"),BeforeExplosion<100000);
    ADD_LATENT_AUTOMATION_COMMAND(FCrossbowExplosionCheck(W,Target,this,BeforeExplosion));return true;
}
#endif
