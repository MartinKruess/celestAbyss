#pragma once
#include "CoreMinimal.h"
#include "GameFramework/RootMotionSource.h"
#include "CelestOriginalRoll.generated.h"
class UAnimSequence;
namespace CelestOriginalRoll {
// Gameplay playback speed; original asset keys and travel distance stay intact.
inline constexpr float PlayRate = 2.f;
// Trial: omit frames 0 and 1 of this 60 fps source without editing the asset.
inline constexpr float StartSeconds = 2.f / 60.f;
uint8 VariantForClass(const FString& ClassKey);
UAnimSequence* Clip(uint8 Variant=0);
float Duration(uint8 Variant=0);
FVector Travel(float ElapsedSeconds,uint8 Variant=0);
FVector Offset(float Seconds,uint8 Variant=0);
}
// Original root XY path, with authored height/rotation remaining in the visual pose.
USTRUCT()
struct FRootMotionSource_CelestOriginalRoll : public FRootMotionSource {
 GENERATED_BODY()
 FVector Start=FVector::ZeroVector;
 FQuat Heading=FQuat::Identity;
 uint8 Variant=0; // Client consumes this to evaluate the same movement curve as the Dedicated.
 virtual FRootMotionSource* Clone() const override { return new FRootMotionSource_CelestOriginalRoll(*this); }
 virtual UScriptStruct* GetScriptStruct() const override { return StaticStruct(); }
 virtual bool Matches(const FRootMotionSource* Other) const override;
 virtual void PrepareRootMotion(float SimulationTime,float MovementTickTime,const ACharacter& Character,const UCharacterMovementComponent& Movement) override;
 virtual bool NetSerialize(FArchive& Ar,UPackageMap* Map,bool& bSuccess) override;
};
template<> struct TStructOpsTypeTraits<FRootMotionSource_CelestOriginalRoll> : TStructOpsTypeTraitsBase2<FRootMotionSource_CelestOriginalRoll> { enum {WithNetSerializer=true,WithCopy=true}; };
