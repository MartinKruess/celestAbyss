#include "CelestBreathingPose.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "GameFramework/CharacterMovementComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestBreathingEnvelopeTest,"Celest.Animation.Breathing.Profiles",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestBreathingEnvelopeTest::RunTest(const FString&)
{
    using namespace CelestBreathing;
    FSettings P; P.Style=ECelestBreathStyle::Forceful;
    P.InhaleStart=13.f/48; P.InhaleEnd=23.f/48; P.ExhaleStart=26.f/48; P.ExhaleEnd=33.f/48;
    TestEqual(TEXT("No effort before inhaling"),EffortAmount(P,12.f/48),0.f);
    TestEqual(TEXT("Full inhalation"),EffortAmount(P,23.f/48),1.f);
    TestEqual(TEXT("Hold through release preparation"),EffortAmount(P,26.f/48),1.f);
    TestTrue(TEXT("Exhale falls during push"),EffortAmount(P,30.f/48)>0 && EffortAmount(P,30.f/48)<1);
    TestEqual(TEXT("Release completes exhale"),EffortAmount(P,33.f/48),0.f);
    for(float Rate:{.5f,1.f,3.f})
    {
        const float Duration=.8f/Rate, Time=(23.f/60)/Rate;
        TestTrue(TEXT("Effort phase follows casting speed"),FMath::IsNearlyEqual(EffortAmount(P,Time/Duration),1.f,1.e-5f));
    }
    TestTrue(TEXT("Independent four second quiet loop"),FMath::IsNearlyEqual(QuietAmount(1),QuietAmount(5)));
    TestTrue(TEXT("Quiet amplitude remains subtle"),QuietAmount(2)<=.25f);
    for(auto Style:{ECelestBreathStyle::Quiet,ECelestBreathStyle::Authored,ECelestBreathStyle::Suppressed})
    { P.Style=Style; TestEqual(TEXT("No generated effort for quiet or authored clips"),EffortAmount(P,.5),0.f); }
    P.Style=ECelestBreathStyle::Forceful; P.ExhaleEnd=P.ExhaleStart;
    TestEqual(TEXT("Malformed phases do not generate motion"),EffortAmount(P,.5),0.f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestBreathingRigTest,"Celest.Animation.Breathing.Rig",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestBreathingRigTest::RunTest(const FString&)
{
    // Run in the gameplay project, which owns the mannequin. Exercises the
    // real post-process input pose, not just the envelope's implementation.
    auto* Mesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
    auto* Idle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
    auto* Layer=LoadClass<UAnimInstance>(nullptr,TEXT("/Game/Combat/Animations/ABP_CelestBreathing.ABP_CelestBreathing_C"));
    if(!TestNotNull(TEXT("Gameplay mannequin"),Mesh) || !TestNotNull(TEXT("Idle"),Idle) || !TestNotNull(TEXT("Shared graph"),Layer)) return false;
    const auto IVS=UWorld::InitializationValues().AllowAudioPlayback(false).CreatePhysicsScene(false).CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false);
    UWorld* World=UWorld::CreateWorld(EWorldType::Game,false,FName(TEXT("CelestBreathingTestWorld")),nullptr,true,ERHIFeatureLevel::Num,&IVS);
    auto* Actor=World->SpawnActor<AActor>();
    auto* Component=NewObject<USkeletalMeshComponent>(Actor);
    Actor->SetRootComponent(Component); Component->SetSkeletalMeshAsset(Mesh);
    Component->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    Component->SetOverridePostProcessAnimBP(Layer,false);
    Component->RegisterComponent(); Component->PlayAnimation(Idle,true);
    Component->TickAnimation(2.f,false); Component->RefreshBoneTransforms();
    TestNotNull(TEXT("Runtime post-process instance"),Component->GetPostProcessInstance());
    TMap<FName,FTransform> WithBreath;
    for(const TCHAR* Bone:{TEXT("root"),TEXT("pelvis"),TEXT("foot_l"),TEXT("foot_r"),TEXT("spine_03"),TEXT("hand_r"),TEXT("hand_l"),TEXT("ik_hand_r")})
        WithBreath.Add(FName(Bone),Component->GetSocketTransform(FName(Bone),RTS_Component));
    Component->SetDisablePostProcessBlueprint(true); Component->RefreshBoneTransforms();
    for(const TCHAR* Bone:{TEXT("root"),TEXT("pelvis"),TEXT("foot_l"),TEXT("foot_r")})
        TestTrue(TEXT("Root, pelvis and contacts unchanged"),WithBreath[FName(Bone)].Equals(Component->GetSocketTransform(FName(Bone),RTS_Component),.001));
    const double Rise=WithBreath[TEXT("spine_03")].GetLocation().Z-Component->GetSocketTransform(TEXT("spine_03"),RTS_Component).GetLocation().Z;
    TestTrue(FString::Printf(TEXT("Live input pose has subtle chest rise: %.5f cm"),Rise),Rise>.01 && Rise<.2);
    const auto BeforeGrip=Component->GetSocketTransform(TEXT("hand_l"),RTS_Component).GetRelativeTransform(Component->GetSocketTransform(TEXT("hand_r"),RTS_Component));
    TestTrue(TEXT("Two-handed grip remains rigid"),BeforeGrip.Equals(WithBreath[TEXT("hand_l")].GetRelativeTransform(WithBreath[TEXT("hand_r")]),.001));
    TestTrue(TEXT("Hand IK follows hand"),WithBreath[TEXT("hand_r")].Equals(WithBreath[TEXT("ik_hand_r")],.001));
    // Real montage playback: the wind clip already contains its approved breath.
    // Its metadata must suppress the generated layer, including after interruption.
    auto* MainClass=LoadClass<UAnimInstance>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C"));
    auto* Wind=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Combat/Animations/Prototypes/A_WindPalmPush_Draft.A_WindPalmPush_Draft"));
    if(TestNotNull(TEXT("Gameplay animation graph"),MainClass) && TestNotNull(TEXT("Approved wind clip"),Wind))
    {
        auto* Profile=Wind->FindMetaDataByClass<UCelestBreathingProfile>();
        if(TestNotNull(TEXT("Wind has a family breath profile"),Profile))
            TestTrue(TEXT("Wind retains its authored breath"),Profile->Style==ECelestBreathStyle::Authored);
        Component->SetDisablePostProcessBlueprint(false);
        Component->SetAnimInstanceClass(MainClass);
        auto* Main=Component->GetAnimInstance();
        auto* Montage=Main->PlaySlotAnimationAsDynamicMontage(Wind,TEXT("DefaultSlot"),.02f,.1f);
        TestNotNull(TEXT("Wind montage starts"),Montage);
        for(int32 I=0;I<20;++I) { Component->TickAnimation(.02f,false); Component->RefreshBoneTransforms(); }
        const auto Authored=Component->GetSocketTransform(TEXT("spine_03"),RTS_Component);
        Component->SetDisablePostProcessBlueprint(true); Component->RefreshBoneTransforms();
        TestTrue(TEXT("Authored breath never receives a second layer"),Authored.Equals(Component->GetSocketTransform(TEXT("spine_03"),RTS_Component),.001));
        Main->Montage_Stop(0.f,Montage);
        Component->SetDisablePostProcessBlueprint(false);
        for(int32 I=0;I<25;++I) { Component->TickAnimation(.02f,false); Component->RefreshBoneTransforms(); }
        const auto Resumed=Component->GetSocketTransform(TEXT("spine_03"),RTS_Component);
        Component->SetDisablePostProcessBlueprint(true); Component->RefreshBoneTransforms();
        TestTrue(TEXT("Quiet breath resumes after cancellation"),!Resumed.Equals(Component->GetSocketTransform(TEXT("spine_03"),RTS_Component),.001));
    }
    World->DestroyWorld(false);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestWeaponLocomotionTest,"Celest.Animation.WeaponLocomotion",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestWeaponLocomotionTest::RunTest(const FString&)
{
 auto* Mesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"));
 auto* Walk=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd"));
 auto* Layer=LoadClass<UAnimInstance>(nullptr,TEXT("/Game/Combat/Animations/ABP_CelestBreathing.ABP_CelestBreathing_C"));
 if(!TestNotNull(TEXT("Mannequin"),Mesh)||!TestNotNull(TEXT("Original walking clip"),Walk)||!TestNotNull(TEXT("Weapon layer"),Layer))return false;
 const auto IVS=UWorld::InitializationValues().AllowAudioPlayback(false).CreatePhysicsScene(false).CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false);
 auto* W=UWorld::CreateWorld(EWorldType::Game,false,NAME_None,nullptr,true,ERHIFeatureLevel::Num,&IVS);
 auto* C=W->SpawnActor<ACelestCharacter>();auto* S=W->SpawnActor<ACelestPlayerState>();C->SetPlayerState(S);S->bCharacterLoaded=true;
 auto* Component=C->GetMesh();Component->SetSkeletalMeshAsset(Mesh);Component->SetAnimationMode(EAnimationMode::AnimationSingleNode);Component->PlayAnimation(Walk,true);Component->SetOverridePostProcessAnimBP(Layer,true);
 TestNotNull(TEXT("Live postprocess instance"),Component->GetPostProcessInstance());
 for(const TCHAR* ClipPath:{TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd"),TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Jump"),TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Fall_Loop"),TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Land")})
 {
 auto* Clip=LoadObject<UAnimSequence>(nullptr,ClipPath);
 if(!TestNotNull(ClipPath,Clip)){W->DestroyWorld(false);return false;}
 Component->PlayAnimation(Clip,true);
 for(const TCHAR* Key:{TEXT("hunter"),TEXT("summoner"),TEXT("knight")})for(uint8 State:{uint8(0),uint8(1),uint8(2),uint8(3)})for(bool Falling:{false,true})
 {
  S->Character.ClassKey=Key;C->BowPresentation=State;
  // Enter movement from a settled standing weapon pose as well as sampling a complete stride.
  Component->SetDisablePostProcessBlueprint(false);
  C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
  C->GetCharacterMovement()->Velocity=FVector::ZeroVector;
  for(int32 I=0;I<20;++I){Component->TickAnimation(1.f/60,false);Component->RefreshBoneTransforms();}
  if(State==1&&FString(Key)!=TEXT("knight"))
  {
   AddInfo(FString::Printf(TEXT("STANCE %s clip=%s pelvis=%s feet=%s/%s"),Key,ClipPath,*Component->GetSocketLocation(TEXT("pelvis")).ToString(),*Component->GetSocketLocation(TEXT("foot_l")).ToString(),*Component->GetSocketLocation(TEXT("foot_r")).ToString()));
   TMap<FName,FTransform> StandingLower;
   for(const TCHAR* Bone:{TEXT("pelvis"),TEXT("thigh_l"),TEXT("thigh_r"),TEXT("calf_l"),TEXT("calf_r"),TEXT("foot_l"),TEXT("foot_r")})StandingLower.Add(Bone,Component->GetSocketTransform(Bone,RTS_Component));
   const FTransform ArmedHand=Component->GetSocketTransform(TEXT("hand_r"),RTS_Component);
   Component->SetDisablePostProcessBlueprint(true);Component->TickAnimation(0.f,false);Component->RefreshBoneTransforms();
   TestFalse(TEXT("Lowered stance actually evaluates the weapon layer"),ArmedHand.Equals(Component->GetSocketTransform(TEXT("hand_r"),RTS_Component),.001));
   for(const auto& Bone:StandingLower)TestTrue(TEXT("Lowered idle keeps original pelvis and leg height"),Bone.Value.Equals(Component->GetSocketTransform(Bone.Key,RTS_Component),.001));
   Component->SetDisablePostProcessBlueprint(false);
  }
  C->GetCharacterMovement()->SetMovementMode(Falling?MOVE_Falling:MOVE_Walking);
  C->GetCharacterMovement()->Velocity=Falling?FVector(0,0,300):FVector(450,0,0);
  for(int32 Frame=0;Frame<90;++Frame)
  {
   Component->SetDisablePostProcessBlueprint(false);Component->TickAnimation(1.f/60,false);Component->RefreshBoneTransforms();
   if(State==1&&Frame==0)AddInfo(FString::Printf(TEXT("MOVE %s clip=%s pelvis=%s feet=%s/%s"),Key,ClipPath,*Component->GetSocketLocation(TEXT("pelvis")).ToString(),*Component->GetSocketLocation(TEXT("foot_l")).ToString(),*Component->GetSocketLocation(TEXT("foot_r")).ToString()));
   TMap<FName,FTransform> Actual;
   for(const TCHAR* Bone:{TEXT("root"),TEXT("pelvis"),TEXT("thigh_l"),TEXT("thigh_r"),TEXT("calf_l"),TEXT("calf_r"),TEXT("foot_l"),TEXT("foot_r"),TEXT("hand_l"),TEXT("hand_r"),TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_03"),TEXT("spine_04"),TEXT("spine_05"),TEXT("neck_01"),TEXT("head")})Actual.Add(Bone,Component->GetSocketTransform(Bone,RTS_Component));
   if(FString(Key)==TEXT("knight"))for(const TCHAR* Bone:{TEXT("clavicle_l"),TEXT("clavicle_r"),TEXT("upperarm_l"),TEXT("upperarm_r"),TEXT("lowerarm_l"),TEXT("lowerarm_r")})Actual.Add(Bone,Component->GetSocketTransform(Bone,RTS_Component));
   Component->SetDisablePostProcessBlueprint(true);Component->TickAnimation(0.f,false);Component->RefreshBoneTransforms();
   for(const auto& Pair:Actual)
   {
    if(FString(Key)!=TEXT("knight")&&State!=0&&(Pair.Key==TEXT("hand_l")||Pair.Key==TEXT("hand_r")))continue;
    if(State>1&&(Pair.Key.ToString().StartsWith(TEXT("spine_"))||Pair.Key==TEXT("neck_01")||Pair.Key==TEXT("head")))continue;
    const FTransform Base=Component->GetSocketTransform(Pair.Key,RTS_Component);
    const bool Upper=Pair.Key.ToString().StartsWith(TEXT("spine_"))||Pair.Key==TEXT("neck_01")||Pair.Key==TEXT("head")||Pair.Key.ToString().StartsWith(TEXT("hand_"))||Pair.Key.ToString().StartsWith(TEXT("clavicle_"))||Pair.Key.ToString().StartsWith(TEXT("upperarm_"))||Pair.Key.ToString().StartsWith(TEXT("lowerarm_"));
    // Quiet breathing fades out on movement; allow its sub-millimetre torso offset.
    const bool Equal=Upper?(Pair.Value.GetTranslation().Equals(Base.GetTranslation(),.15)&&Pair.Value.GetRotation().AngularDistance(Base.GetRotation())<FMath::DegreesToRadians(.2f)):Pair.Value.Equals(Base,.001);
    if(!Equal)
    {AddError(FString::Printf(TEXT("%s state=%d frame=%d changed locomotion bone %s"),Key,State,Frame,*Pair.Key.ToString()));W->DestroyWorld(false);return false;}
   }
  }
 }
 }
 W->DestroyWorld(false);return true;
}
#endif
