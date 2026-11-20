#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestWeaponTransitionZone.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "Components/BoxComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestWeaponTransitionTest,"Celest.Weapons.TransitionZones",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestWeaponTransitionTest::RunTest(const FString&)
{
    const FVector E(100,250,180);
    auto Cross=[&](FVector A,FVector B,bool Expected) {
        const auto R=ACelestWeaponTransitionZone::Crossing(A,B,E);
        TestTrue(TEXT("Perimeter is crossed"),R.IsSet());
        if(R.IsSet())TestEqual(TEXT("Crossing requests correct side"),R.GetValue(),Expected);
    };
    auto Quiet=[&](FVector A,FVector B) {
        TestFalse(TEXT("No perimeter means no request"),ACelestWeaponTransitionZone::Crossing(A,B,E).IsSet());
    };
    Cross({200,0,0},{50,0,0},false);Cross({50,0,0},{-200,0,0},false);
    Cross({-200,0,0},{-50,0,0},true);Cross({-50,0,0},{200,0,0},true);
    Quiet({50,0,0},{-50,0,0});Quiet({20,0,0},{20,0,0});
    Cross({50,0,0},{200,0,0},true); // Return over the same outer edge.
    for(double Y:{-300.,300.})
    {
        Cross({-50,Y,0},{-50,0,0},false);Cross({50,Y,0},{50,0,0},true);
        Cross({-50,0,0},{-50,Y,0},false);Cross({50,0,0},{50,Y,0},true);
    }
    Cross({-500,0,0},{500,0,0},true);Cross({500,0,0},{-500,0,0},false);
    Cross({200,0,0},{100,0,0},false);Cross({100,0,0},{200,0,0},true);
    Quiet({200,400,0},{-200,400,0});Quiet({200,0,300},{-200,0,300});

    auto* W=UWorld::CreateWorld(EWorldType::Game,false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(W);
    W->InitializeActorsForPlay(FURL());
    auto* C=W->SpawnActor<ACelestCharacter>();auto* S=W->SpawnActor<ACelestPlayerState>();
    auto* PC=W->SpawnActor<ACelestPlayerController>();PC->SetPlayerState(S);PC->Possess(C);C->SetPlayerState(S);
    S->bCharacterLoaded=true;S->Health.Current=S->Health.Maximum=100;S->Character.ClassKey=TEXT("villian");
    auto* Z=W->SpawnActor<ACelestWeaponTransitionZone>(FVector(1000,2000,100),FRotator(0,90,0));
    Z->SetActorScale3D({2,1,1});
    auto Move=[&](FVector Local){C->SetActorLocation(Z->GetActorTransform().TransformPosition(Local));Z->Tick(0);};
    C->SetFieldWeaponsDrawn(true);Move({200,0,0});Move({50,0,0});
    TestFalse(TEXT("Rotated scaled zone stows from combat side"),C->bFieldWeaponsDrawn);
    Move({-50,100,0});TestFalse(TEXT("Turning inside keeps stowed"),C->bFieldWeaponsDrawn);
    Move({-200,100,0});TestFalse(TEXT("Second border preserves stowed"),C->bFieldWeaponsDrawn);
    Move({-50,0,0});TestTrue(TEXT("Leaving safe side requests drawn"),C->bFieldWeaponsDrawn);
    Move({200,0,0});TestTrue(TEXT("Second border preserves drawn"),C->bFieldWeaponsDrawn);

    C->BowPresentation=0;C->UpdateWeaponTransition(0);
    C->BowPresentation=1;C->UpdateWeaponTransition(.2f);
    if(TestNotNull(TEXT("Selected draw exists"),C->WeaponTransitionClip.Get()))
    {
        const double First=C->WeaponTransitionPosition;
        C->SetFieldWeaponsDrawn(true);C->UpdateWeaponTransition(.2f);
        TestTrue(TEXT("Same desired state advances instead of restarting"),C->WeaponTransitionPosition>First);
        const double BeforeReverse=C->WeaponTransitionPosition;
        C->BowPresentation=0;C->UpdateWeaponTransition(.1f);
        TestTrue(TEXT("Reversal continues from current source pose"),FMath::IsNearlyEqual(C->WeaponTransitionPosition,BeforeReverse-.1,.001));
        C->UpdateWeaponTransition(0);TestTrue(TEXT("Standing still does not reset transition"),C->bWeaponTransitionActive);
        C->UpdateWeaponTransition(5);TestFalse(TEXT("Stowing finishes even without movement"),C->bWeaponTransitionActive);
        TestFalse(TEXT("Equipment is stowed after return"),C->IsWeaponEquipped());
        C->BowPresentation=1;C->UpdateWeaponTransition(5);TestTrue(TEXT("Drawing finishes equipped"),C->IsWeaponEquipped());
        C->SetWeaponMounted(true);TestTrue(TEXT("Mount request is retained"),C->bWeaponMounted);
    }
    C->SetWeaponMounted(false);C->SetFieldWeaponsDrawn(true);
    C->ServerSetBowReady_Implementation(false);C->Tick(0);
    TestEqual(TEXT("Untargeted Rogue retains field stance"),int32(C->BowPresentation),1);
    C->ServerSetBowReady_Implementation(true);C->Tick(0);
    TestEqual(TEXT("Target selection alone requests reviewed fourth Rogue pose"),int32(C->BowPresentation),3);
    TestFalse(TEXT("Selecting a target does not start autoattack"),C->bAutoAttackActive);
    C->GetCharacterMovement()->Velocity=FVector(450,0,0);C->Tick(0);
    TestEqual(TEXT("Running with target retains drawn combat state"),int32(C->BowPresentation),3);
    C->ServerSetBowReady_Implementation(false);C->Tick(0);
    TestEqual(TEXT("Clearing target returns to field stance during movement"),int32(C->BowPresentation),1);
    C->SetFieldWeaponsDrawn(false);C->ServerSetBowReady_Implementation(true);C->Tick(0);
    TestEqual(TEXT("Safe area still overrides selected target"),int32(C->BowPresentation),0);
    C->SetFieldWeaponsDrawn(true);C->SetWeaponMounted(true);C->Tick(0);
    TestEqual(TEXT("Mount still overrides selected target"),int32(C->BowPresentation),0);
    C->SetWeaponMounted(false);C->ServerSetBowReady_Implementation(false);
    C->GetCharacterMovement()->Velocity=FVector::ZeroVector;
    auto* CastProperty=FindFProperty<FIntProperty>(C->GetClass(),TEXT("CastingSkill"));
    if(TestNotNull(TEXT("Confirmed cast state is reflected"),CastProperty))
    for(const TCHAR* Class:{TEXT("adventurer"),TEXT("knight"),TEXT("villian"),TEXT("hunter"),TEXT("summoner")})
    {
        S->Character.ClassKey=Class;C->SetFieldWeaponsDrawn(false);
        for(int32 Call:{136,137})
        {
            CastProperty->SetPropertyValue_InContainer(C,Call);C->Tick(0);
            TestEqual(TEXT("Companion call in safe area leaves weapon stowed"),int32(C->BowPresentation),0);
        }
        C->SetFieldWeaponsDrawn(true);CastProperty->SetPropertyValue_InContainer(C,136);C->Tick(0);
        TestEqual(TEXT("Companion call outside retains field stance"),int32(C->BowPresentation),1);
        CastProperty->SetPropertyValue_InContainer(C,0);
    }
    auto* Run=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Combat/Animations/Rogue/Locomotion/A_Rogue_FieldRun"));
    TestNotNull(TEXT("Chosen dagger running clip is bound"),Run);
    GEngine->DestroyWorldContext(W);W->DestroyWorld(false);return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestWeaponTransitionLocomotionTest,"Celest.Animation.WeaponTransitionLocomotion",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestWeaponTransitionLocomotionTest::RunTest(const FString&)
{
    auto* Mesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"));
    auto* Walk=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd"));
    auto* Layer=LoadClass<UAnimInstance>(nullptr,TEXT("/Game/Combat/Animations/ABP_CelestBreathing.ABP_CelestBreathing_C"));
    if(!TestNotNull(TEXT("Mesh"),Mesh)||!TestNotNull(TEXT("Locomotion"),Walk)||!TestNotNull(TEXT("Postprocess"),Layer))return false;
    const auto Init=UWorld::InitializationValues().AllowAudioPlayback(false).CreatePhysicsScene(false).CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false);
    auto* W=UWorld::CreateWorld(EWorldType::Game,false,NAME_None,nullptr,true,ERHIFeatureLevel::Num,&Init);
    auto* C=W->SpawnActor<ACelestCharacter>();auto* S=W->SpawnActor<ACelestPlayerState>();C->SetPlayerState(S);S->bCharacterLoaded=true;
    auto* Body=C->GetMesh();Body->SetSkeletalMeshAsset(Mesh);Body->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    Body->PlayAnimation(Walk,true);Body->SetOverridePostProcessAnimBP(Layer,true);
    C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);C->GetCharacterMovement()->Velocity=FVector(450,0,0);
    for(const TCHAR* Key:{TEXT("villian"),TEXT("adventurer"),TEXT("butcher"),TEXT("knight"),TEXT("hunter"),TEXT("summoner")})
    {
        S->Character.ClassKey=Key;C->BowPresentation=0;C->bWeaponTransitionInitialized=false;C->UpdateWeaponTransition(0);
        C->BowPresentation=2;C->UpdateWeaponTransition(.01f);C->WeaponTransitionWeight=1;
        if(!TestNotNull(TEXT("Selected draw overlay"),C->WeaponTransitionClip.Get()))continue;
        for(int32 Frame=0;Frame<=40;++Frame)
        {
            C->WeaponTransitionPosition=C->WeaponTransitionClip->GetPlayLength()*Frame/40.;
            Body->SetDisablePostProcessBlueprint(false);Body->TickAnimation(1.f/60,false);Body->RefreshBoneTransforms();
            TMap<FName,FTransform> Lower;
            for(const TCHAR* Bone:{TEXT("root"),TEXT("pelvis"),TEXT("thigh_l"),TEXT("thigh_r"),TEXT("calf_l"),TEXT("calf_r"),TEXT("foot_l"),TEXT("foot_r")})Lower.Add(Bone,Body->GetSocketTransform(Bone,RTS_Component));
            Body->SetDisablePostProcessBlueprint(true);Body->TickAnimation(0,false);Body->RefreshBoneTransforms();
            for(const auto& Bone:Lower)TestTrue(FString::Printf(TEXT("%s draw/stow preserves %s"),Key,*Bone.Key.ToString()),Bone.Value.Equals(Body->GetSocketTransform(Bone.Key,RTS_Component),.001));
        }
    }
    S->Character.ClassKey=TEXT("villian");C->BowPresentation=3;C->WeaponTransitionWeight=0;
    C->GetCharacterMovement()->Velocity=FVector::ZeroVector;
    auto* Fight=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Combat/Animations/Rogue/Stances/A_Rogue_Fight"));
    Body->SetDisablePostProcessBlueprint(true);Body->PlayAnimation(Fight,false);Body->SetPosition(0,false);
    Body->TickAnimation(0,false);Body->RefreshBoneTransforms();
    const double ReviewedPelvis=Body->GetSocketTransform(TEXT("pelvis"),RTS_Component).GetLocation().Z;
    Body->PlayAnimation(Walk,true);Body->SetDisablePostProcessBlueprint(false);
    for(int32 I=0;I<120;++I){Body->TickAnimation(1.f/60,false);Body->RefreshBoneTransforms();}
    for(int32 I=0;I<60;++I)
    {
        Body->TickAnimation(.011f+float(I%3)*.006f,false);Body->RefreshBoneTransforms();
        const double Actual=Body->GetSocketTransform(TEXT("pelvis"),RTS_Component).GetLocation().Z;
        TestTrue(FString::Printf(TEXT("Reviewed Rogue Fight crouch retained: %.3f vs authored %.3f"),Actual,ReviewedPelvis),
            FMath::Abs(Actual-ReviewedPelvis)<.2);
    }
    W->DestroyWorld(false);return true;
}
#endif
