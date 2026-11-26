#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestMeleeAutoAttack.h"
#include "CelestButcherAutoAttackContact.h"
#include "CelestCharacter.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestTrainingTarget.h"
#include "CelestCombatRange.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestMeleeAutoAttackTest,"Celest.AutoAttack.Melee",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestMeleeAutoAttackTest::RunTest(const FString&)
{
    TestEqual(TEXT("Main hand is full damage"),CelestMeleeAuto::Damage(100,false),100.);
    TestEqual(TEXT("Off hand is ninety percent"),CelestMeleeAuto::Damage(100,true),90.);
    TestTrue(TEXT("Base cycle uses stored 1.3 melee rate"),FMath::IsNearlyEqual(CelestMeleeAuto::Cycle(1),1./1.3));
    TestEqual(TEXT("Speed cap is two cycles, hence four separate dual hits per second"),CelestMeleeAuto::Cycle(3.5),.5);
    TestEqual(TEXT("Slow doubles cycle length"),CelestMeleeAuto::Cycle(3.5,.5),1.);
    TestEqual(TEXT("Melee autoattack approach is two metres"),CelestCombatRange::ForAutoAttack(TEXT("druid")),200.);
    TestEqual(TEXT("villian autoattack range"),CelestCombatRange::ForAutoAttack(TEXT("villian")),80.);
    TestEqual(TEXT("knight autoattack range"),CelestCombatRange::ForAutoAttack(TEXT("knight")),110.);
    TestEqual(TEXT("adventurer autoattack range"),CelestCombatRange::ForAutoAttack(TEXT("adventurer")),135.);
    TestEqual(TEXT("butcher autoattack range"),CelestCombatRange::ForAutoAttack(TEXT("butcher")),130.);
    TestEqual(TEXT("gladiator autoattack range"),CelestCombatRange::ForAutoAttack(TEXT("gladiator")),200.);
    TestEqual(TEXT("Druid spells retain their magic range"),CelestCombatRange::ForClass(TEXT("druid")),1000.);
    TestEqual(TEXT("Hunter autoattack remains twelve metres"),CelestCombatRange::ForAutoAttack(TEXT("hunter")),1200.);
    auto* W=UWorld::CreateWorld(EWorldType::Game,false);W->TimeSeconds=10;
    auto* C=W->SpawnActor<ACelestCharacter>(FVector(0,0,150),FRotator::ZeroRotator);
    auto* PC=W->SpawnActor<ACelestPlayerController>();auto* S=W->SpawnActor<ACelestPlayerState>();
    PC->SetPlayerState(S);PC->Possess(C);C->SetPlayerState(S);S->SetOwner(PC);
    C->GetCharacterMovement()->SetMovementMode(MOVE_None);
    S->bCharacterLoaded=true;S->Health=CelestStats::ClampVital(1000,1000);S->Mana=CelestStats::ClampVital(100,100);
    for(const auto& P:TArray<TPair<FName,double>>{{TEXT("physicalAttack"),100},{TEXT("attackSpeed"),1},{TEXT("accuracy"),350},{TEXT("penetration"),350}})
    {FCelestStatValue V;V.Key=P.Key;V.Value=P.Value;S->Stats.Values.Add(V);}
    auto* Target=W->SpawnActor<ACelestTrainingTarget>(FVector(200,0,150),FRotator::ZeroRotator);
    Target->PhysicalDefense=0;Target->MagicalDefense=0;
    uint64 TimerFrame=GFrameCounter+100;
    auto Advance=[&](float Delta){W->TimeSeconds+=Delta;TGuardValue<uint64> Frame(GFrameCounter,TimerFrame++);W->GetTimerManager().Tick(Delta);};
    auto Reset=[&](const TCHAR* Key)
    {
        C->StopAutoAttack();C->AutoAttack={};C->CastingSkill=0;S->Character.ClassKey=Key;S->bDead=false;S->Debuffs.Reset();
        C->GetCharacterMovement()->Velocity=FVector::ZeroVector;Target->bDead=false;Target->Health=1000;Target->Hits={};Target->SetActorLocation(FVector(CelestCombatRange::ForAutoAttack(Key),0,150));
        Advance(0);
    };
    auto Start=[&](){C->ServerToggleAutoAttack_Implementation(Target);TestTrue(TEXT("Public dispatch reaches melee path"),C->TryUnarmedMagic(Target,true));Advance(0);};
    for(const TCHAR* Key:{TEXT("butcher"),TEXT("adventurer"),TEXT("shaman"),TEXT("druid"),TEXT("knight"),TEXT("gladiator"),TEXT("villian")})
    {
        Reset(Key);Start();
        TestEqual(TEXT("No instantaneous damage on input"),Target->Hits.Count,0);
        TestFalse(TEXT("Repeated requests cannot accelerate windup"),C->TryUnarmedMagic(Target,true));
        Advance(.1f);TestEqual(TEXT("First contact respects windup"),Target->Hits.Count,0);
        Advance(.1f);TestEqual(TEXT("One first-hand hit"),Target->Hits.Count,1);
        TestEqual(TEXT("Full first-hand damage through physical resolver"),Target->Hits.LastDamage,100.);
        Advance(.2f);TestEqual(TEXT("Second hand is not simultaneous"),Target->Hits.Count,1);
        Advance(.2f);
        const bool Dual=CelestMeleeAuto::IsDual(Key);
        TestEqual(TEXT("Only dual classes deliver a second hit"),Target->Hits.Count,Dual?2:1);
        TestEqual(TEXT("Per-cycle raw total is 100 or 190"),Target->Hits.TotalDamage,Dual?190.:100.);
        if(Dual)TestEqual(TEXT("Off hand is independently resolved at ninety"),Target->Hits.LastDamage,90.);
        TestFalse(TEXT("Pair does not permit an early next cycle"),C->TryUnarmedMagic(Target,true));
        Advance(.2f);TestTrue(TEXT("Next cycle becomes ready at normal cadence"),C->TryUnarmedMagic(Target,true));
    }
    Reset(TEXT("gladiator"));Start();Advance(.2f);C->StopAutoAttack();Advance(.5f);
    TestEqual(TEXT("Stop cancels second hand"),Target->Hits.Count,1);
    Reset(TEXT("villian"));Start();Advance(.2f);C->BeginSkillAction(.1);Advance(.5f);
    TestEqual(TEXT("Skill interrupts pending second hand"),Target->Hits.Count,1);
    Reset(TEXT("gladiator"));Start();Advance(.2f);Target->SetActorLocation(FVector(900,0,150));Advance(.5f);
    TestEqual(TEXT("Target leaving range cancels second hit"),Target->Hits.Count,1);
    Reset(TEXT("gladiator"));Start();Advance(.2f);C->GetCharacterMovement()->Velocity=FVector(30,0,0);Advance(.5f);
    TestEqual(TEXT("Movement cancels remaining hit"),Target->Hits.Count,1);
    Reset(TEXT("gladiator"));Start();Advance(.2f);S->bDead=true;Advance(.5f);
    TestEqual(TEXT("Dead source cannot finish a pair"),Target->Hits.Count,1);
    Reset(TEXT("gladiator"));Start();Advance(.2f);Target->bDead=true;Advance(.5f);
    TestEqual(TEXT("Dead target cannot receive second hit"),Target->Hits.Count,1);
    Reset(TEXT("gladiator"));Start();Advance(.2f);C->ServerUpdateAutoAttackTarget_Implementation(nullptr);Advance(.5f);
    TestEqual(TEXT("Target change cancels previous pair"),Target->Hits.Count,1);
    Reset(TEXT("gladiator"));Start();Advance(.2f);S->bCharacterLoaded=false;Advance(.5f);
    TestEqual(TEXT("Logout cancels pending hit"),Target->Hits.Count,1);S->bCharacterLoaded=true;
    Reset(TEXT("gladiator"));Start();Advance(.2f);
    FCelestDebuffSpec Control;Control.Key=TEXT("auto-test-control");Control.Kind=TEXT("stun");Control.Seconds=5;
    TestTrue(TEXT("Real stun effect is applied"),CelestDebuffs::Apply(S->Debuffs,999,Target,nullptr,Control,W->TimeSeconds));Advance(.5f);
    TestEqual(TEXT("Stun cancels second hand"),Target->Hits.Count,1);
    Reset(TEXT("gladiator"));
    Control.Kind=TEXT("spellSuppression");TestTrue(TEXT("Real silence effect is applied"),CelestDebuffs::Apply(S->Debuffs,999,Target,nullptr,Control,W->TimeSeconds));
    Start();Advance(.2f);Advance(.5f);TestEqual(TEXT("Silence does not disable physical weapon attacks"),Target->Hits.Count,2);
    Reset(TEXT("gladiator"));
    Control.Kind=TEXT("root");TestTrue(TEXT("Real root effect is applied"),CelestDebuffs::Apply(S->Debuffs,999,Target,nullptr,Control,W->TimeSeconds));
    Start();Advance(.7f);Advance(.5f);TestEqual(TEXT("Root alone still permits stationary melee"),Target->Hits.Count,2);
    Reset(TEXT("gladiator"));Start();Advance(.2f);
    auto* Obstacle=W->SpawnActor<AActor>();auto* Box=NewObject<UBoxComponent>(Obstacle);Obstacle->SetRootComponent(Box);
    Box->InitBoxExtent(FVector(10,100,100));Box->SetCollisionProfileName(TEXT("BlockAll"));Box->RegisterComponent();Obstacle->SetActorLocation(FVector(100,0,150));
    Advance(.5f);TestEqual(TEXT("Wall appearing between hands prevents second hit"),Target->Hits.Count,1);
    C->StopAutoAttack();
    Obstacle->Destroy();
    using namespace CelestMeleeWeaponContact;
    struct FWeaponTest
    {
        const TCHAR* Class;
        double TargetDistance;
    };
    const FWeaponTest Weapons[] = {{TEXT("butcher"), 115.}, {TEXT("adventurer"), 115.}, {TEXT("knight"), 95.}};
    for (const auto& Entry : Weapons)
    {
        const auto Weapon = WeaponForClass(Entry.Class);
        for (uint8 Index = 0; Index < 3; ++Index)
        {
            const auto& SwingPath = Swing(Weapon, Index);
            const auto Contact = [&]()
            {
                return SweepBlade(Weapon, *Target, FTransform::Identity, Index, SwingPath.ContactStart, SwingPath.ContactEnd);
            };
            const FString Label = FString::Printf(TEXT("%s strike %d"), Entry.Class, Index + 1);
            Target->SetActorLocation(FVector(0, Entry.TargetDistance, 118));
            TestTrue(Label + TEXT(" reaches the target in front of the mesh"), Contact());
            Target->SetActorLocation(FVector(0, -Entry.TargetDistance, 118));
            TestFalse(Label + TEXT(" misses the target behind it"), Contact());
            Target->SetActorLocation(FVector(0, Entry.TargetDistance, 350));
            TestFalse(Label + TEXT(" misses the target above it"), Contact());
        }
    }

    auto* Quinn = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
    if (TestNotNull(TEXT("Axe test uses the project player mesh"), Quinn))
    {
        C->GetMesh()->SetSkeletalMeshAsset(Quinn);
        C->GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -89), FRotator(0, -90, 0));
        for (const auto& Entry : Weapons)
        {
            const double Distance = Entry.TargetDistance;
            const auto Weapon = WeaponForClass(Entry.Class);
            const auto& Strike = Swing(Weapon, 0);
            const float EndTime = float(Strike.ContactEnd / Strike.Length() * SwingCycle(Weapon, 0, CelestMeleeAuto::Cycle(1.)) + .02);
            Reset(Entry.Class);
            C->MeleeComboExpires = 0.;
            Target->SetActorLocation(FVector(Distance, 0, 150));
            Start();Advance(.20f);
            TestEqual(TEXT("The old fixed timer cannot apply blade damage"),Target->Hits.Count,0);
            Advance(EndTime - .20f);
            TestEqual(TEXT("The first blade window hits the selected target once"),Target->Hits.Count,1);
            Advance(.05f);
            TestEqual(TEXT("Additional overlap cannot repeat the damage"),Target->Hits.Count,1);

            Reset(Entry.Class);
            C->MeleeComboExpires = 0.;
            Target->SetActorLocation(FVector(Distance, 0, 150));
            Start();
            Target->SetActorLocation(FVector(-Distance, 0, 150));
            Advance(EndTime);
            TestEqual(TEXT("Teleporting behind while in melee reach dodges the committed swing"),Target->Hits.Count,0);
            TestEqual(TEXT("A miss clears the pending swing"),C->PendingMeleeHand,INDEX_NONE);
        }
    }
    const double AverageCycle = CelestMeleeAuto::Cycle(1.3);
    const double KnightRate = Swing(EWeapon::KnightSword, 0).Length() / SwingCycle(EWeapon::KnightSword, 0, AverageCycle);
    double ComboTime = 0.;
    for (int32 Index = 0; Index < 3; ++Index)
    {
        const double Cycle = SwingCycle(EWeapon::KnightSword, Index, AverageCycle);
        TestTrue(TEXT("Knight footwork plays at one source rate across all three swings"),
            FMath::IsNearlyEqual(Swing(EWeapon::KnightSword, Index).Length() / Cycle, KnightRate));
        ComboTime += Cycle;
    }
    TestTrue(TEXT("Three knight strikes retain the total duration set by attack speed"),
        FMath::IsNearlyEqual(ComboTime, 3. * AverageCycle));
    C->StopAutoAttack();W->DestroyWorld(false);return true;
}
#endif
