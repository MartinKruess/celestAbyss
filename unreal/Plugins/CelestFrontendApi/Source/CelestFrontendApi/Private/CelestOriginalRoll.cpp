#include "CelestOriginalRoll.h"
#include "Animation/AnimSequence.h"
#include "GameFramework/Character.h"
UAnimSequence* CelestOriginalRoll::Clip() {
 return LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Combat/Animations/Candidates/Mixamo20261029/A_Mixamo_Stand_To_Roll.A_Mixamo_Stand_To_Roll"));
}
FVector CelestOriginalRoll::Offset(float Seconds) {
 auto* A=Clip(); if(!A)return FVector::ZeroVector;
 const auto First=A->ExtractRootTrackTransform(FAnimExtractContext(0.,false),nullptr).GetTranslation();
 auto Delta=A->ExtractRootTrackTransform(FAnimExtractContext(double(FMath::Clamp(Seconds,0.f,A->GetPlayLength())),false),nullptr).GetTranslation()-First;
 Delta.Z=0;return Delta;
}
float CelestOriginalRoll::Duration() {
 auto* A=Clip();return A?FMath::Max(0.f,A->GetPlayLength()-StartSeconds)/PlayRate:0.f;
}
FVector CelestOriginalRoll::Travel(float ElapsedSeconds) {
 return Offset(StartSeconds+ElapsedSeconds*PlayRate)-Offset(StartSeconds);
}
bool FRootMotionSource_CelestOriginalRoll::Matches(const FRootMotionSource* Other) const {
 if(!FRootMotionSource::Matches(Other))return false;
 const auto* R=static_cast<const FRootMotionSource_CelestOriginalRoll*>(Other);
 return Start.Equals(R->Start,.1)&&Heading.Equals(R->Heading,.001);
}
void FRootMotionSource_CelestOriginalRoll::PrepareRootMotion(float SimulationTime,float MovementTickTime,const ACharacter& Character,const UCharacterMovementComponent&) {
 RootMotionParams.Clear();
 if(MovementTickTime>SMALL_NUMBER){
  const FVector Goal=Start+Heading.RotateVector(CelestOriginalRoll::Travel(GetTime()+SimulationTime));
  FVector Velocity=(Goal-Character.GetActorLocation())/MovementTickTime;Velocity.Z=0;
  RootMotionParams.Set(FTransform(Velocity));
 }
 SetTime(GetTime()+SimulationTime);
}
bool FRootMotionSource_CelestOriginalRoll::NetSerialize(FArchive& Ar,UPackageMap* Map,bool& bSuccess) {
 FRootMotionSource::NetSerialize(Ar,Map,bSuccess);Ar<<Start;Ar<<Heading;bSuccess=bSuccess&&!Ar.IsError();return true;
}
