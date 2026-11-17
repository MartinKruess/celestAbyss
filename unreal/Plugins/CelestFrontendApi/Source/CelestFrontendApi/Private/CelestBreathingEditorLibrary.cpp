#include "CelestBreathingEditorLibrary.h"
#include "CelestBreathing.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#if WITH_EDITOR
#include "Animation/AnimBlueprintGeneratedClass.h"
#include "AnimGraphNode_LinkedInputPose.h"
#include "AnimGraphNode_Root.h"
#include "AnimationGraphSchema.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "AssetRegistry/AssetRegistryModule.h"
#endif

void UCelestBreathingEditorLibrary::PreviewAnimationPose(USkeletalMeshComponent* Mesh,UAnimSequence* Animation,float Seconds)
{
#if WITH_EDITOR
    if(!IsValid(Mesh)||!IsValid(Animation)||!FMath::IsFinite(Seconds))return;
    Mesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    Mesh->SetAnimation(Animation);Mesh->SetPosition(FMath::Clamp(Seconds,0.f,Animation->GetPlayLength()),false);
    Mesh->TickAnimation(0.f,false);Mesh->RefreshBoneTransforms();Mesh->MarkRenderTransformDirty();Mesh->MarkRenderDynamicDataDirty();
#endif
}

UAnimBlueprint* UCelestBreathingEditorLibrary::CreateBreathingLayer(USkeleton* Skeleton)
{
#if WITH_EDITOR
    const TCHAR* Path=TEXT("/Game/Combat/Animations/ABP_CelestBreathing");
    if(auto* Existing=LoadObject<UAnimBlueprint>(nullptr,TEXT("/Game/Combat/Animations/ABP_CelestBreathing.ABP_CelestBreathing"),nullptr,LOAD_NoWarn)) return Existing;
    if(!Skeleton) return nullptr;
    auto* Package=CreatePackage(Path);
    auto* BP=Cast<UAnimBlueprint>(FKismetEditorUtilities::CreateBlueprint(UCelestBreathingAnimInstance::StaticClass(),Package,TEXT("ABP_CelestBreathing"),BPTYPE_Normal,UAnimBlueprint::StaticClass(),UAnimBlueprintGeneratedClass::StaticClass()));
    if(!BP) return nullptr;
    BP->TargetSkeleton=Skeleton;
    UEdGraph* Graph=nullptr;
    for(const auto& Candidate:BP->FunctionGraphs) if(Candidate->GetFName()==TEXT("AnimGraph")) Graph=Candidate;
    if(!Graph)
    {
        Graph=FBlueprintEditorUtils::CreateNewGraph(BP,TEXT("AnimGraph"),UEdGraph::StaticClass(),UAnimationGraphSchema::StaticClass());
        FBlueprintEditorUtils::AddFunctionGraph(BP,Graph,false,static_cast<UClass*>(nullptr));
    }
    UAnimGraphNode_Root* Root=nullptr;
    for(const auto& Node:Graph->Nodes) if(auto* Candidate=Cast<UAnimGraphNode_Root>(Node.Get())) Root=Candidate;
    if(!Root)
    {
        FGraphNodeCreator<UAnimGraphNode_Root> Creator(*Graph);
        Root=Creator.CreateNode(); Creator.Finalize();
    }
    FGraphNodeCreator<UAnimGraphNode_LinkedInputPose> Creator(*Graph);
    auto* Input=Creator.CreateNode(); Input->NodePosX=-300; Creator.Finalize();
    UEdGraphPin *Out=nullptr,*In=nullptr;
    for(auto* Pin:Input->Pins) if(Pin->Direction==EGPD_Output) Out=Pin;
    for(auto* Pin:Root->Pins) if(Pin->Direction==EGPD_Input) In=Pin;
    if(!Out || !In || !Graph->GetSchema()->TryCreateConnection(Out,In)) return nullptr;
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
    FKismetEditorUtilities::CompileBlueprint(BP);
    if(BP->Status==BS_Error) return nullptr;
    FAssetRegistryModule::AssetCreated(BP);
    BP->MarkPackageDirty();
    return BP;
#else
    return nullptr;
#endif
}
