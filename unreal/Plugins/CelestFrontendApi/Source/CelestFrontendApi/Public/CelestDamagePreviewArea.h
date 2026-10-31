#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestDamagePreviewArea.generated.h"

UCLASS()
class CELESTFRONTENDAPI_API ACelestDamagePreviewArea : public AActor
{
    GENERATED_BODY()
public:
    ACelestDamagePreviewArea();
    virtual void BeginPlay() override;
};
