#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMetaData.h"
#include "CelestBreathing.generated.h"

UENUM(BlueprintType)
enum class ECelestBreathStyle : uint8
{
    Quiet,
    Charging,
    Forceful,
    Authored,
    Suppressed
};

/** Set once on an animation family. Times are fractions of the source clip,
 * so effort follows casting speed while the independent quiet breath does not. */
UCLASS(BlueprintType, EditInlineNew, CollapseCategories)
class CELESTFRONTENDAPI_API UCelestBreathingProfile : public UAnimMetaData
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breathing") ECelestBreathStyle Style=ECelestBreathStyle::Quiet;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breathing", meta=(ClampMin="0", ClampMax="1")) float InhaleStart=.15f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breathing", meta=(ClampMin="0", ClampMax="1")) float InhaleEnd=.45f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breathing", meta=(ClampMin="0", ClampMax="1")) float ExhaleStart=.55f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breathing", meta=(ClampMin="0", ClampMax="1")) float ExhaleEnd=.75f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Breathing", meta=(ClampMin="0", ClampMax="2")) float Strength=1.f;
};

/** Native post-process layer; preserves the locomotion graph and montage slots. */
UCLASS(Transient)
class CELESTFRONTENDAPI_API UCelestBreathingAnimInstance : public UAnimInstance
{
    GENERATED_BODY()
protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;
};
