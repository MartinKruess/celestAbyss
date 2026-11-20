#pragma once
#include "Engine/DataAsset.h"
#include "Curves/CurveVector.h"
#include "CelestSummonProfile.generated.h"

struct FCelestSummonPose
{
    FVector Offset=FVector::ZeroVector,Scale=FVector::OneVector;
    bool bActive=false,bHappy=false;
};

struct FCelestSummonPlacement
{
    FVector PortalGround=FVector::ZeroVector,Landing=FVector::ZeroVector,ExitDirection=FVector::ZeroVector;
};

/** Cosmetic creature entry settings. No costs, damage or persisted pet state. */
UCLASS(BlueprintType)
class CELESTFRONTENDAPI_API UCelestSummonProfile : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Placement") float ForwardOffset=150.f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Placement") float RightOffset=250.f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Portal") float OpeningWidth=100.f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Portal") float OpeningHeight=150.f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Portal") float StartBehind=65.f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Portal") float ExitDistance=85.f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Motion") float HopStart=.25f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Motion") float LandAt=1.10f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Motion") float HopHeight=48.f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Motion") float HappyStart=1.25f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Motion") float HappyEnd=1.95f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Motion") float Duration=2.15f;
    // Optional per-creature trajectory: seconds -> portal-local forward/side/up cm.
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Motion") TObjectPtr<UCurveVector> ExitMotion;
    bool IsUsable() const;
    FCelestSummonPose Evaluate(double Age) const;
    FCelestSummonPlacement Place(const FVector& OwnerGround,const FVector& OwnerForward,double Size) const;
    static bool InsideOpening(const FVector& Point,const FVector& Center,const FVector& Normal,double Width,double Height);
};
