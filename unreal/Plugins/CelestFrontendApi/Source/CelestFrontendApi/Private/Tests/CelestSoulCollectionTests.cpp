#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "TimerManager.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestTrainingTarget.h"
#include "CelestArrowProjectile.h"
#include "CelestPlayTypes.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonSerializer.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestSoulCollectionTest,"Celest.Skills.SoulCollection",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestSoulCollectionTest::RunTest(const FString&)
{
    FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;FCelestAdmission Admission;bool Found=false;
    if(!FParse::Value(FCommandLine::Get(),TEXT("CelestLearningFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases)){AddError(TEXT("Missing 13-class fixture"));return false;}
    for(const auto& V:Cases)if(V->AsObject()->GetObjectField(TEXT("character"))->GetStringField(TEXT("class"))==TEXT("summoner"))
    {FString Json;FJsonSerializer::Serialize(V->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&Json));Found=CelestPlayProtocol::ParseAdmission(Json,Admission);break;}
    if(!TestTrue(TEXT("Soul rank transport parses"),Found))return false;
    auto* W=UWorld::CreateWorld(EWorldType::Game,false);W->TimeSeconds=10;
    auto* PC=W->SpawnActor<ACelestPlayerController>();auto* S=W->SpawnActor<ACelestPlayerState>();PC->SetPlayerState(S);
    auto* C=W->SpawnActor<ACelestCharacter>(FVector(0,0,150),FRotator::ZeroRotator);PC->Possess(C);C->SetPlayerState(S);
    for(auto& Skill:Admission.Skills)if(Skill.Number==185||Skill.Number==186)Skill.LearnedLevel=1;
    S->Load(Admission);S->Mana.Current=S->Mana.Maximum;
    C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    auto* T=W->SpawnActor<ACelestCreature>(FVector(300,0,150),FRotator::ZeroRotator);T->InitializeCreature(1,100000,0,0);
    auto Bind=[&](int32 Number){FCelestToolbarSkill B;B.Bar=1;B.Index=0;B.Number=Number;S->Progress.ToolbarSkills={B};};
    auto Latest=[&](){ACelestArrowProjectile* R=nullptr;for(TActorIterator<ACelestArrowProjectile> I(W);I;++I)if(!I->bStuck&&!I->IsActorBeingDestroyed())R=*I;return R;};
    auto Hit=[&](ACelestArrowProjectile* A){if(!A)return;A->HitEffects.bGuaranteedHit=true;FHitResult H(T,Cast<UPrimitiveComponent>(T->GetRootComponent()),T->GetActorLocation(),FVector(-1,0,0));A->Impact(H);};
    TestTrue(TEXT("Actual target visible and in range"),CelestCombatRange::VisibleWithin(C,T,1000));
    TestTrue(TEXT("Actual mark resource available"),S->CanPayAttackSkill(40));
    Bind(186);C->ServerCastToolbarSkill_Implementation(1,0,T);TestNull(TEXT("Collector cannot shoot without mark"),Latest());
    Bind(185);const double Before=S->Mana.Current;C->ServerCastToolbarSkill_Implementation(1,0,T);auto* Mark=Latest();
    TestNotNull(TEXT("Paid mark uses actual arrow"),Mark);TestEqual(TEXT("Mark prepays twenty uses"),S->Mana.Current,Before-40.);
    TestNull(TEXT("No mark before confirmed impact"),C->SoulMarkedTarget.Get());const double Health=T->Health;Hit(Mark);
    TestEqual(TEXT("Mark deals no damage"),T->Health,Health);TestEqual(TEXT("Mark target confirmed"),C->SoulMarkedTarget.Get(),T);
    const double Until=C->SoulMarkUntil;const uint32 Session=C->SoulSession;
    TestEqual(TEXT("Mark lasts seven seconds"),Until-W->TimeSeconds,7.);
    Bind(186);C->ServerCastToolbarSkill_Implementation(1,0,T);auto* First=Latest();TestNotNull(TEXT("Collector releases immediately"),First);
    TestEqual(TEXT("Visible recovery is .25 seconds"),S->SkillCooldownRemaining(186,W->TimeSeconds),.25);
    TestEqual(TEXT("No point before impact"),int32(C->SoulCount),0);Hit(First);TestEqual(TEXT("Confirmed hit grants one"),int32(C->SoulCount),1);
    Hit(First);TestEqual(TEXT("Duplicate impact cannot grant again"),int32(C->SoulCount),1);
    C->ServerCastToolbarSkill_Implementation(1,0,T);TestNull(TEXT("Spam during recovery cannot release"),Latest());
    W->TimeSeconds=C->SoulNextRelease;C->ServerSetSoulCollectorHeld_Implementation(1,0,true);
    C->ServerCastToolbarSkill_Implementation(1,0,T);auto* Blocked=Latest();
    TestTrue(TEXT("Holding schedules next shot"),W->GetTimerManager().IsTimerActive(C->SoulRepeatTimer));
    C->ServerSetSoulCollectorHeld_Implementation(1,0,false);TestFalse(TEXT("Releasing key cancels repetition"),W->GetTimerManager().IsTimerActive(C->SoulRepeatTimer));
    T->AdditionalBlockChance=1;Hit(Blocked);TestEqual(TEXT("Fully blocked hit still grants one"),int32(C->SoulCount),2);T->AdditionalBlockChance=0;
    W->TimeSeconds=C->SoulNextRelease;C->ServerCastToolbarSkill_Implementation(1,0,T);auto* Missed=Latest();
    if(Missed){Missed->SoulSession=Session-1;Hit(Missed);}
    TestEqual(TEXT("Stale-session impact grants no point"),int32(C->SoulCount),2);
    for(int32 I=C->SoulApplications;I<25;++I){W->TimeSeconds=C->SoulNextRelease;C->ServerCastToolbarSkill_Implementation(1,0,T);if(I<24)Hit(Latest());}
    TestEqual(TEXT("25 releases fit within seven seconds"),C->SoulApplications,25);
    TestTrue(TEXT("Last release precedes window end"),W->TimeSeconds<Until);
    TestEqual(TEXT("Collection costs no additional mana"),S->Mana.Current,Before-40.);
    auto* InFlight=Latest();W->TimeSeconds=Until+.3;const uint8 BeforeLate=C->SoulCount;
    Hit(InFlight);TestEqual(TEXT("Timely release counts after window while in flight"),int32(C->SoulCount),int32(BeforeLate)+1);
    C->ServerCastToolbarSkill_Implementation(1,0,T);TestNull(TEXT("Expired mark rejects new collection"),Latest());
    W->TimeSeconds=Until+1.51;TestFalse(TEXT("Beyond flight grace cannot grant"),C->ConfirmSoulHit(T,Session,false,T->GetActorLocation()));
    auto* Dummy=W->SpawnActor<ACelestTrainingTarget>(FVector(500,0,150),FRotator::ZeroRotator);
    C->SoulMarkedTarget=Dummy;C->SoulMarkUntil=W->TimeSeconds+5;C->SoulCount=0;
    const bool TrainingTest=FParse::Param(FCommandLine::Get(),TEXT("CelestSoulTrainingTest"));
    TestEqual(TEXT("Training target requires explicit development flag"),C->ConfirmSoulHit(Dummy,Session,false,Dummy->GetActorLocation()),TrainingTest);
    TestEqual(TEXT("Training target grants zero by default, one only in test mode"),int32(C->SoulCount),TrainingTest?1:0);
    C->ResetSoulCollection();TestFalse(TEXT("Old session cannot reopen mark"),C->ConfirmSoulHit(T,Session,true,T->GetActorLocation()));TestEqual(TEXT("Reset clears points"),int32(C->SoulCount),0);
    W->DestroyWorld(false);
    return true;
}
#endif
