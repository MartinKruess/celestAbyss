#include "CelestMagicEditorLibrary.h"
#if WITH_EDITOR
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionConstant3Vector.h"
#include "Misc/PackageName.h"
#include "HAL/FileManager.h"
#include "UObject/SavePackage.h"
namespace
{
    bool SaveAsset(UObject* Asset)
    {
        Asset->MarkPackageDirty();
        const FString File=FPackageName::LongPackageNameToFilename(Asset->GetOutermost()->GetName(),FPackageName::GetAssetPackageExtension());
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(File),true);
        FSavePackageArgs Args; Args.TopLevelFlags=RF_Public|RF_Standalone; Args.SaveFlags=SAVE_NoError;
        return UPackage::SavePackage(Asset->GetOutermost(),Asset,*File,Args);
    }
    TArray<FTransform> Components(const TArray<FTransform>& Local,const FReferenceSkeleton& Ref)
    {
        TArray<FTransform> Out=Local;
        for(int32 I=0;I<Out.Num();++I) if(Ref.GetParentIndex(I)>=0) Out[I]=Local[I]*Out[Ref.GetParentIndex(I)];
        return Out;
    }
    void RotateWorld(TArray<FTransform>& Pose,const FReferenceSkeleton& Ref,int32 Bone,const FQuat& Delta)
    {
        if(Bone<0) return;
        const auto C=Components(Pose,Ref); const int32 Parent=Ref.GetParentIndex(Bone);
        const FQuat New=Delta*C[Bone].GetRotation();
        Pose[Bone].SetRotation((Parent>=0?C[Parent].GetRotation().Inverse()*New:New).GetNormalized());
    }
    TArray<FTransform> ThrowPose(const TArray<FTransform>& Base,const FReferenceSkeleton& Ref,const FVector& Offset,double Twist,double Lean,double PalmForward)
    {
        auto Pose=Base; const FVector Up(0,0,1),Forward(0,1,0);
        const int32 Upper=Ref.FindBoneIndex(TEXT("upperarm_r")),Lower=Ref.FindBoneIndex(TEXT("lowerarm_r")),Hand=Ref.FindBoneIndex(TEXT("hand_r"));
        auto C=Components(Pose,Ref);
        FVector Right=C[Upper].GetLocation()-C[Ref.FindBoneIndex(TEXT("upperarm_l"))].GetLocation(); Right.Z=0; Right.Normalize();
        RotateWorld(Pose,Ref,Ref.FindBoneIndex(TEXT("spine_03")),FQuat(Up,FMath::DegreesToRadians(Twist))*FQuat(Right,FMath::DegreesToRadians(Lean)));
        C=Components(Pose,Ref);
        const FVector Shoulder=C[Upper].GetLocation(),OldElbow=C[Lower].GetLocation(),OldHand=C[Hand].GetLocation();
        const double A=FVector::Distance(Shoulder,OldElbow),B=FVector::Distance(OldElbow,OldHand);
        FVector Goal=Shoulder+Right*Offset.X+Forward*Offset.Y+Up*Offset.Z;
        FVector Direction=(Goal-Shoulder).GetSafeNormal(); const double Distance=FMath::Clamp(FVector::Distance(Goal,Shoulder),FMath::Abs(A-B)+.1,A+B-.5);
        Goal=Shoulder+Direction*Distance;
        // Keep the elbow outside and below the shoulder throughout the throw.
        // The previous upward pole and behind-the-shoulder goal rolled the arm over.
        FVector Pole=Right*.8+Forward*.25-Up; Pole=(Pole-Direction*FVector::DotProduct(Pole,Direction)).GetSafeNormal();
        const double Along=(A*A+Distance*Distance-B*B)/(2*Distance);
        const FVector Elbow=Shoulder+Direction*Along+Pole*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
        RotateWorld(Pose,Ref,Upper,FQuat::FindBetweenNormals((OldElbow-Shoulder).GetSafeNormal(),(Elbow-Shoulder).GetSafeNormal()));
        C=Components(Pose,Ref);
        RotateWorld(Pose,Ref,Lower,FQuat::FindBetweenNormals((C[Hand].GetLocation()-C[Lower].GetLocation()).GetSafeNormal(),(Goal-C[Lower].GetLocation()).GetSafeNormal()));
        C=Components(Pose,Ref);
        // Fingers continue the forearm instead of being locked to world-forward:
        // that lock bent the wrist sharply while the forearm was upright.
        const FVector Fingers=(C[Hand].GetLocation()-C[Lower].GetLocation()).GetSafeNormal();
        FVector Palm=FMath::Lerp(Up,Forward,PalmForward);
        Palm=(Palm-Fingers*FVector::DotProduct(Palm,Fingers)).GetSafeNormal();
        if(Palm.IsNearlyZero()) Palm=(Right-Fingers*FVector::DotProduct(Right,Fingers)).GetSafeNormal();
        // Turn the forearm with the palm, rather than putting all axial rotation
        // into the wrist. Rotation about this axis leaves the hand position intact.
        FVector CurrentPalm=C[Hand].GetRotation().RotateVector(FVector(0,1,0));
        CurrentPalm=(CurrentPalm-Fingers*FVector::DotProduct(CurrentPalm,Fingers)).GetSafeNormal();
        const double Roll=FMath::Atan2(FVector::DotProduct(Fingers,FVector::CrossProduct(CurrentPalm,Palm)),FVector::DotProduct(CurrentPalm,Palm));
        RotateWorld(Pose,Ref,Lower,FQuat(Fingers,Roll));
        C=Components(Pose,Ref);
        const FQuat HandRotation=FRotationMatrix::MakeFromXY(-Fingers,Palm).ToQuat();
        Pose[Hand].SetRotation((C[Ref.GetParentIndex(Hand)].GetRotation().Inverse()*HandRotation).GetNormalized());
        return Pose;
    }
}
#endif
bool UCelestMagicEditorLibrary::BuildMagicAssets()
{
#if WITH_EDITOR
    auto* Idle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
    if(!Idle || !Idle->GetSkeleton() || !Idle->GetDataModel()) return false;
    const auto& Ref=Idle->GetSkeleton()->GetReferenceSkeleton();
    for(const TCHAR* Bone:{TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r"),TEXT("upperarm_l"),TEXT("spine_03")}) if(Ref.FindBoneIndex(Bone)<0) return false;
    auto Base=Ref.GetRefBonePose(); TArray<FName> Names; Idle->GetDataModel()->GetBoneTrackNames(Names);
    for(int32 I=0;I<Base.Num();++I) if(Names.Contains(Ref.GetBoneName(I))) Base[I]=Idle->GetDataModel()->GetBoneTrackTransform(Ref.GetBoneName(I),FFrameNumber(0));
    const auto RestComponents=Components(Base,Ref);
    UE_LOG(LogTemp,Display,TEXT("[CelestMagicAssets] hand=%s shoulder=%s"),*RestComponents[Ref.FindBoneIndex(TEXT("hand_r"))].GetLocation().ToString(),*RestComponents[Ref.FindBoneIndex(TEXT("upperarm_r"))].GetLocation().ToString());
    for(int32 Variant=0;Variant<3;++Variant)
    {
    const FString Name=Variant==0?TEXT("A_UnarmedMagicThrow"):Variant==1?TEXT("A_UnarmedMagicThrowLeft"):TEXT("A_UnarmedMagicThrowUp");
    const FString Path=TEXT("/Game/Combat/Animations/")+Name;
    auto* Animation=LoadObject<UAnimSequence>(nullptr,*(Path+TEXT(".")+Name),nullptr,LOAD_NoWarn);
    if(!Animation) Animation=NewObject<UAnimSequence>(CreatePackage(*Path),*Name,RF_Public|RF_Standalone);
    Animation->SetSkeleton(Idle->GetSkeleton());
    auto& Controller=Animation->GetController(); Controller.InitializeModel(); Controller.OpenBracket(FText::FromString(TEXT("Author unarmed magic throw")),false);
    Controller.RemoveAllBoneTracks(false); Controller.SetFrameRate(FFrameRate(30,1),false); Controller.SetNumberOfFrames(FFrameNumber(24),false);
    // Three departures: outward sweep, inward sweep, upward extension. Keep the
    // wrist/forearm alignment from the corrected first throw in every variant.
    TArray<TArray<FTransform>> Poses;
    if(Variant==0) Poses={Base,ThrowPose(Base,Ref,{30,12,8},-4,-1,1),ThrowPose(Base,Ref,{38,3,10},-7,-2,1),ThrowPose(Base,Ref,{38,36,6},5,3,0),ThrowPose(Base,Ref,{32,30,-20},3,2,0),Base};
    else if(Variant==1) Poses={Base,ThrowPose(Base,Ref,{36,16,8},-4,-1,1),ThrowPose(Base,Ref,{40,8,12},-8,-2,1),ThrowPose(Base,Ref,{-10,48,4},10,4,0),ThrowPose(Base,Ref,{-8,32,-20},6,2,0),Base};
    else Poses={Base,ThrowPose(Base,Ref,{28,15,8},-3,-1,1),ThrowPose(Base,Ref,{26,4,22},-6,-2,1),ThrowPose(Base,Ref,{18,26,45},5,-2,1),ThrowPose(Base,Ref,{18,28,26},3,-1,1),Base};
    const double Times[]={0,.15,.35,.5,.65,.8};
    TArray<TArray<FTransform>> Frames;
    for(int32 Frame=0;Frame<=24;++Frame)
    {
        const double Time=Frame/30.; int32 Segment=0; while(Segment<4 && Time>Times[Segment+1]) ++Segment;
        const double Linear=FMath::Clamp((Time-Times[Segment])/(Times[Segment+1]-Times[Segment]),0.,1.);
        const double Alpha=Linear*Linear*(3-2*Linear);
        auto Pose=Base; for(int32 I=0;I<Pose.Num();++I) Pose[I].Blend(Poses[Segment][I],Poses[Segment+1][I],Alpha);
        Frames.Add(MoveTemp(Pose));
    }
    for(int32 I=0;I<Ref.GetRawBoneNum();++I)
    {
        TArray<FVector3f> Positions,Scales; TArray<FQuat4f> Rotations;
        for(const auto& Frame:Frames) { Positions.Add(FVector3f(Frame[I].GetLocation())); Rotations.Add(FQuat4f(Frame[I].GetRotation())); Scales.Add(FVector3f(Frame[I].GetScale3D())); }
        Controller.AddBoneCurve(Ref.GetBoneName(I),false);
        if(!Controller.SetBoneTrackKeys(Ref.GetBoneName(I),Positions,Rotations,Scales,false)) { Controller.CloseBracket(false); return false; }
    }
    Controller.NotifyPopulated(); Controller.CloseBracket(false); Animation->PostEditChange();
    if(!SaveAsset(Animation)) return false;
    UE_LOG(LogTemp,Display,TEXT("[CelestMagicAssets] Saved gesture variant=%d asset=%s"),Variant,*Name);
    }
    const FString MaterialPath=TEXT("/Game/Combat/Materials/M_EnergyOrb");
    auto* Material=LoadObject<UMaterial>(nullptr,*(MaterialPath+TEXT(".M_EnergyOrb")),nullptr,LOAD_NoWarn);
    if(!Material)
    {
        Material=NewObject<UMaterial>(CreatePackage(*MaterialPath),TEXT("M_EnergyOrb"),RF_Public|RF_Standalone);
        Material->SetShadingModel(MSM_Unlit);
        auto* Color=NewObject<UMaterialExpressionConstant3Vector>(Material); Color->Constant=FLinearColor(.08f,1.6f,5.f);
        Material->GetExpressionCollection().AddExpression(Color); Material->GetEditorOnlyData()->EmissiveColor.Expression=Color;
        Material->PostEditChange();
    }
    if(!SaveAsset(Material)) return false;
    UE_LOG(LogTemp,Display,TEXT("[CelestMagicAssets] Saved three own 0.8s gestures (release .5s) and emissive energy material; shared animations unchanged."));
    return true;
#else
    return false;
#endif
}
