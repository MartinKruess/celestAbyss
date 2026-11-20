#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestSummonProfile.h"
#include "CelestRecallProfile.h"
#include "TimerManager.h"
#include "CelestCompanionActor.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "Engine/Engine.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestPortalSummonTest,"Celest.Companions.PortalSummon",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestPortalSummonTest::RunTest(const FString&)
{
    auto* P=NewObject<UCelestSummonProfile>();
    TestTrue(TEXT("Default entry settings are ordered and finite"),P->IsUsable());
    const auto Placement=P->Place(FVector::ZeroVector,FVector::ForwardVector,1.3);
    TestTrue(TEXT("Portal lies 2 to 3 meters forward-right of owner"),Placement.PortalGround.Size2D()>=200.&&Placement.PortalGround.Size2D()<=300.&&Placement.PortalGround.X>0&&Placement.PortalGround.Y>0);
    TestTrue(TEXT("Exit crosses left into the free space ahead"),Placement.ExitDirection.Equals(FVector(0,-1,0))&&Placement.Landing.X>0&&Placement.Landing.Y<Placement.PortalGround.Y&&Placement.Landing.Y>80.);
    const auto Turned=P->Place(FVector(500,100,0),FVector::RightVector,1.3);
    TestTrue(TEXT("Placement rotates with player facing"),(Turned.PortalGround-FVector(500,100,0)).Equals(FRotator(0,90,0).RotateVector(Placement.PortalGround),.001));
    TestTrue(TEXT("Whole body starts behind plane"),P->Evaluate(0).Offset.X<-40.);
    TestTrue(TEXT("Takeoff preserves the preparation squash without a scale snap"),
        P->Evaluate(P->HopStart-.0001).Scale.Equals(P->Evaluate(P->HopStart+.0001).Scale,.001));
    const auto Peak=P->Evaluate((P->HopStart+P->LandAt)*.5);
    TestTrue(TEXT("Entry has a raised middle and volume-preserving squash"),Peak.Offset.Z>40.&&
        FMath::IsNearlyEqual(Peak.Scale.X*Peak.Scale.Y*Peak.Scale.Z,1.));
    TestTrue(TEXT("Land before Happy Face"),P->Evaluate(P->LandAt+.01).Offset.Z==0&&!P->Evaluate(P->LandAt+.01).bHappy);
    TestTrue(TEXT("Landing uses Happy Face window"),P->Evaluate(1.5).bHappy);
    TestFalse(TEXT("Completed entry is not replayed for a late viewer"),P->Evaluate(P->Duration+1).bActive);
    TestFalse(TEXT("Behind the plane remains hidden"),P->InsideOpening({-1,0,0},{0,0,0},{1,0,0},100,150));
    TestTrue(TEXT("Front center is visible"),P->InsideOpening({1,0,0},{0,0,0},{1,0,0},100,150));
    TestFalse(TEXT("Outside opening remains hidden"),P->InsideOpening({1,60,0},{0,0,0},{1,0,0},100,150));
    TestTrue(TEXT("Rotated portal uses its own exit direction"),P->InsideOpening({0,1,0},{0,0,0},{0,1,0},100,150));
    auto* W=UWorld::CreateWorld(EWorldType::Game,false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(W);W->InitializeActorsForPlay(FURL());W->TimeSeconds=10;
    auto* A=W->SpawnActor<ACelestCompanionActor>();auto* B=W->SpawnActor<ACelestCompanionActor>();
    for(auto* Pet:{A,B}){Pet->bSlimePresentation=true;Pet->RefreshSize();}
    TestTrue(TEXT("Pets own separate material instances"),A->SlimeMaterial!=B->SlimeMaterial);
    A->SummonProfile=P;A->SummonStartedAt=10;A->SummonPlaneGround=FVector::ZeroVector;A->SummonYaw=0;
    A->UpdatePortalSummon();
    TestEqual(TEXT("Summoned body owns its clipping plane"),A->SlimeMaterial->K2_GetScalarParameterValue(TEXT("PortalMaskEnabled")),1.f);
    TestEqual(TEXT("Nearby pet is not clipped"),B->SlimeMaterial->K2_GetScalarParameterValue(TEXT("PortalMaskEnabled")),0.f);
    W->TimeSeconds=11.5;A->UpdateSlimeVisual(0);A->UpdatePortalSummon();
    TestEqual(TEXT("Existing Happy Face is used"),A->SlimeMaterial->K2_GetScalarParameterValue(TEXT("FaceExpression")),2.f);
    TestEqual(TEXT("Fully emerged body no longer uses the plane during its landing smile"),A->SlimeMaterial->K2_GetScalarParameterValue(TEXT("PortalMaskEnabled")),0.f);
    TestEqual(TEXT("Small blue body can show its temporary landing smile"),A->SlimeMaterial->K2_GetScalarParameterValue(TEXT("FaceVisible")),1.f);
    W->TimeSeconds=13.;A->UpdateSlimeVisual(0);A->UpdatePortalSummon();
    TestEqual(TEXT("Portal mask is disabled after completion"),A->SlimeMaterial->K2_GetScalarParameterValue(TEXT("PortalMaskEnabled")),0.f);
    TestEqual(TEXT("Normal face visibility rule resumes"),A->SlimeMaterial->K2_GetScalarParameterValue(TEXT("FaceVisible")),0.f);
    A->UpdatePortalSummon();TestFalse(TEXT("Old plane never rearms"),A->bPortalMaskActive);
    auto* Recall=LoadObject<UCelestRecallProfile>(nullptr,TEXT("/Game/Creatures/Summoning/DA_BlueSlime_Recall"));
    TestNotNull(TEXT("Blue recall profile is installed"),Recall);
    if(Recall)
    {
        TestTrue(TEXT("Recall settings and surface sample budget are valid"),Recall->IsUsable());
        TestEqual(TEXT("Body stays intact throughout farewell and beam"),Recall->Progress(Recall->DissolveAt()),0.);
        TestEqual(TEXT("Body disappears before the last fragments and portal"),Recall->Progress(Recall->Duration()-Recall->CloseDuration),1.);
        for(const auto& Point:Recall->SurfacePoints)
            TestTrue(TEXT("Cell births occur strictly within dissolve"),Recall->CellThreshold(Point,Recall->LocalCellSize)>0.&&Recall->CellThreshold(Point,Recall->LocalCellSize)<1.);
        A->CurrentHealth=A->MaxHealth=100.;
        A->SlimeAttackStartedAt=12.;A->bSlimeContactResolved=false;
        TestTrue(TEXT("Authority starts recall"),A->StartPortalRecall());
        TestTrue(TEXT("Recall retains actor for the visual sequence"),IsValid(A)&&A->IsRecalling());
        TestFalse(TEXT("Recall is no longer a combat target"),A->IsAlive());
        TestFalse(TEXT("Repeated recall cannot restart the sequence"),A->StartPortalRecall());
        TestTrue(TEXT("Pending attack is canceled before dissolve"),A->bSlimeContactResolved&&A->SlimeAttackStartedAt<0);
        TestTrue(TEXT("Portal sits above the actual body"),A->RecallPortalPosition.Z>A->SlimeBody->Bounds.Origin.Z+A->SlimeBody->Bounds.BoxExtent.Z);
        W->TimeSeconds=13.+Recall->DissolveAt()+Recall->DissolveDuration*.5;
        A->UpdatePortalRecall();
        TestTrue(TEXT("Recalled body uses spatial dissolve"),A->SlimeMaterial->K2_GetScalarParameterValue(TEXT("RecallDissolveProgress"))>.49f);
        TestEqual(TEXT("Neighbor remains intact"),B->SlimeMaterial->K2_GetScalarParameterValue(TEXT("RecallDissolveProgress")),0.f);
        TestEqual(TEXT("Fragment budget is fixed"),A->RecallFragmentStarts.Num(),Recall->SurfacePoints.Num());
        W->GetTimerManager().Tick(0.f);
        {TGuardValue<uint64> Frame(GFrameCounter,GFrameCounter+1);W->GetTimerManager().Tick(float(Recall->Duration()+.1));}
        TestTrue(TEXT("Authority removes actor after the complete sequence"),A->IsActorBeingDestroyed());
    }
    GEngine->DestroyWorldContext(W);W->DestroyWorld(false);return true;
}
#endif
