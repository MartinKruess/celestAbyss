#include "CelestOriginalRoll.h"
#include "Animation/AnimSequence.h"
#include "GameFramework/Character.h"
#include "CelestArrowProjectile.h"
uint8 CelestOriginalRoll::VariantForClass(const FString& Key) {
 if(Key.Equals(TEXT("adventurer"), ESearchCase::IgnoreCase) ||
    Key.Equals(TEXT("butcher"), ESearchCase::IgnoreCase)) return 3;
 return CelestArrow::IsCrossbowClass(Key)?2:CelestArrow::IsClass(Key)?1:0;
}
UAnimSequence* CelestOriginalRoll::Clip(uint8 Variant) {
 if(Variant==3)return LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Combat/Animations/WeaponRolls/A_Greatsword_Roll.A_Greatsword_Roll"));
 if(Variant==1)if(auto* A=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Combat/Animations/WeaponRolls/A_Bow_Roll.A_Bow_Roll")))return A;
 if(Variant==2)if(auto* A=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Combat/Animations/WeaponRolls/A_Crossbow_Roll.A_Crossbow_Roll")))return A;
 return LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Combat/Animations/Candidates/Mixamo20261029/A_Mixamo_Stand_To_Roll.A_Mixamo_Stand_To_Roll"));
}
FVector CelestOriginalRoll::Offset(float Seconds,uint8 Variant) {
 auto* A=Clip(Variant); if(!A)return FVector::ZeroVector;
 const auto First=A->ExtractRootTrackTransform(FAnimExtractContext(0.,false),nullptr).GetTranslation();
 auto Delta=A->ExtractRootTrackTransform(FAnimExtractContext(double(FMath::Clamp(Seconds,0.f,A->GetPlayLength())),false),nullptr).GetTranslation()-First;
 Delta.Z=0;return Delta;
}
float CelestOriginalRoll::Duration(uint8 Variant) {
 auto* A=Clip(Variant);return A?FMath::Max(0.f,A->GetPlayLength()-StartSeconds)/PlayRate:0.f;
}
FVector CelestOriginalRoll::Travel(float ElapsedSeconds,uint8 Variant) {
 return Offset(StartSeconds+ElapsedSeconds*PlayRate,Variant)-Offset(StartSeconds,Variant);
}
bool FRootMotionSource_CelestOriginalRoll::Matches(const FRootMotionSource* Other) const {
 if(!FRootMotionSource::Matches(Other))return false;
 const auto* R=static_cast<const FRootMotionSource_CelestOriginalRoll*>(Other);
 return Variant==R->Variant&&Start.Equals(R->Start,.1)&&Heading.Equals(R->Heading,.001);
}
void FRootMotionSource_CelestOriginalRoll::PrepareRootMotion(float SimulationTime,float MovementTickTime,const ACharacter& Character,const UCharacterMovementComponent&) {
 RootMotionParams.Clear();
 if(MovementTickTime>SMALL_NUMBER){
  const FVector Goal=Start+Heading.RotateVector(CelestOriginalRoll::Travel(GetTime()+SimulationTime,Variant));
  FVector Velocity=(Goal-Character.GetActorLocation())/MovementTickTime;Velocity.Z=0;
  RootMotionParams.Set(FTransform(Velocity));
 }
 SetTime(GetTime()+SimulationTime);
}
bool FRootMotionSource_CelestOriginalRoll::NetSerialize(FArchive& Ar,UPackageMap* Map,bool& bSuccess) {
 FRootMotionSource::NetSerialize(Ar,Map,bSuccess);Ar<<Start;Ar<<Heading;Ar<<Variant;bSuccess=bSuccess&&!Ar.IsError();return true;
}
