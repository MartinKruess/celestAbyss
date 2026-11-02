#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestArrowSkillVisual.h"
#include "CelestArrowProjectile.h"
#include "CelestCreature.h"
#include "CelestPrototypeBow.h"
#include "Components/SceneComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestArrowVisualTest,"Celest.ArrowVisual.ReferenceStyles",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestArrowVisualTest::RunTest(const FString&)
{
    auto* W=UWorld::CreateWorld(EWorldType::Game,false);
    auto* Target=W->SpawnActor<ACelestCreature>(FVector(500,0,150),FRotator::ZeroRotator);Target->InitializeCreature(1,1000,0,0);
    const double HP=Target->Health;
    auto* Surface=Cast<UPrimitiveComponent>(Target->GetRootComponent());
    for(uint8 Style=1;Style<=3;++Style)
    {
        auto* V=W->SpawnActor<ACelestArrowSkillVisual>();V->FollowProjectile(Target,Style);
        Target->AddActorWorldOffset(FVector(250,0,0));V->AdvanceVisual(.05f);
        TestFalse(TEXT("Cosmetic filaments are not replicated actors"),V->GetIsReplicated());
        TestEqual(TEXT("Cosmetics cannot block real projectiles"),V->Core->GetCollisionEnabled(),ECollisionEnabled::NoCollision);
        TestTrue(TEXT("Filament material is loaded"),V->Core->GetMaterial(0)!=nullptr);
        int32 Visible=0;double Radius=0;
        for(const auto& T:V->CoreTransforms)if(T.GetScale3D().Z>0)
        {++Visible;const FVector D=T.GetLocation()-Target->GetActorLocation();Radius=FMath::Max(Radius,FVector(0,D.Y,D.Z).Size());}
        TestTrue(TEXT("Every reference style emits actual three-dimensional filaments"),Visible>5);
        if(Style==3){TestTrue(TEXT("Reinforced arrow contains three sampled spirals"),Visible>=145);TestTrue(TEXT("Reinforced spirals have a broad spatial silhouette"),Radius>18);}
        if(Style==1)TestTrue(TEXT("Precision remains narrow around the arrow"),Radius<8);
        V->StopFlight();for(int32 I=0;I<9;++I)V->AdvanceVisual(.1f);
        TestTrue(TEXT("Stopped flight cleans up its local actor"),V->IsActorBeingDestroyed());
        Target->AddActorWorldOffset(FVector(-250,0,0));
    }
    auto* Arrow=W->SpawnActor<ACelestArrowProjectile>(FVector(-300,0,150),FRotator::ZeroRotator);Arrow->Launch(Target,10,1,false,3);
    TestFalse(TEXT("Full arrow cannot appear backwards through shooter at spawn"),Arrow->Mesh->IsVisible());
    Arrow->Advance(.02);
    TestTrue(TEXT("Arrow is revealed during forward travel"),Arrow->Mesh->IsVisible());
    TestTrue(TEXT("Early visible arrow length is less than its full eighty cm"),Arrow->Mesh->GetRelativeScale3D().X<.5);
    FVector Release,Normal;Arrow->GetReleasePlane(Release,Normal);
    const FVector Rear=Arrow->Mesh->GetComponentLocation();
    TestTrue(TEXT("Visible arrow rear stays ahead of release plane"),FVector::DotProduct(Rear-Release,Normal)>-.02);
    Arrow->SkillVisual->AdvanceVisual(.02f);
    for(const auto& T:Arrow->SkillVisual->CoreTransforms)if(T.GetScale3D().Z>0)
    {
        const FVector Half=T.GetUnitAxis(EAxis::Z)*T.GetScale3D().Z*50.;
        TestTrue(TEXT("Unrolling spiral never extends behind its release plane"),FMath::Min(FVector::DotProduct(T.GetLocation()-Half-Release,Normal),FVector::DotProduct(T.GetLocation()+Half-Release,Normal))>=1.98);
    }
    Arrow->Advance(.12);Arrow->SkillVisual->AdvanceVisual(.05f);
    TestTrue(TEXT("Arrow reaches full length after clearing the release point"),FMath::IsNearlyEqual(Arrow->Mesh->GetRelativeScale3D().X,1.));
    auto* HeldBow=W->SpawnActor<ACelestPrototypeBow>();HeldBow->Tags.Add(TEXT("HunterTestBow"));HeldBow->AttachToActor(Target,FAttachmentTransformRules::KeepRelativeTransform);HeldBow->SetActorRelativeLocation(FVector(45,0,18));HeldBow->SetDrawAmount(1.f);
    auto* Charge=W->SpawnActor<ACelestArrowSkillVisual>();Charge->FollowCast(Target,3);Charge->AdvanceVisual(.05f);
    TestTrue(TEXT("Charge emits on the actual nocked arrow"),Charge->CoreTransforms.Num()>5);
    for(const auto& T:Charge->CoreTransforms)if(T.GetScale3D().Z>0)
    {
        const double X=T.GetLocation().X-HeldBow->ArrowRest->GetComponentLocation().X;
        TestTrue(TEXT("Compressed cast spirals stay on the nocked arrow"),X>=0&&X<30.);
    }
    Charge->StopFlight();
    auto* Shock=W->SpawnActor<ACelestArrowSkillVisual>();Shock->BurstAtSurface(FVector(450,0,150),FVector(-1,0,0),Surface,2);
    TestEqual(TEXT("Shock splits into three surface-following directions"),Shock->SurfaceArcs.Num(),3);
    const FTransform Frame=Surface->GetComponentTransform();
    for(const auto& Arc:Shock->SurfaceArcs)
    {
        TestTrue(TEXT("Every shock arm samples the actual surface"),Arc.LocalPoints.Num()>=6);
        const FVector Origin=Frame.TransformPosition(Arc.LocalPoints[0]);
        TestTrue(TEXT("Shock arm reaches the requested fifteen cm"),FVector::Distance(Origin,Frame.TransformPosition(Arc.LocalPoints.Last()))>=14.9);
        for(const auto& P:Arc.LocalPoints)
        {
            const FVector World=Frame.TransformPosition(P);
            TestTrue(TEXT("Shock stays within about fifteen cm of impact"),FVector::Distance(Origin,World)<=15.8);
            TestTrue(TEXT("Shock lies just outside the actual near face"),FMath::IsNearlyEqual(World.X,449.65,.03));
        }
    }
    Shock->AdvanceVisual(.05f);const FVector Before=Shock->CoreTransforms[0].GetLocation();
    Target->AddActorWorldOffset(FVector(0,100,0));Shock->AdvanceVisual(.02f);
    TestTrue(TEXT("Surface discharge follows movement of the hit body"),Shock->CoreTransforms[0].GetLocation().Equals(Before+FVector(0,100,0),.01));
    for(int32 I=0;I<9;++I)Shock->AdvanceVisual(.1f);
    TestTrue(TEXT("Shock flash does not stay for twenty seconds"),Shock->IsActorBeingDestroyed());
    TestEqual(TEXT("Visual shock alone neither damages nor applies paralysis"),Target->Health,HP);
    W->DestroyWorld(false);return true;
}
#endif
