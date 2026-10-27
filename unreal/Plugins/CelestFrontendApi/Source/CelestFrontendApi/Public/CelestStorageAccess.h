#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestStorageAccess.generated.h"
// Shared interaction object only. Personal contents live on the authenticated character, never on this actor.
UCLASS()
class CELESTFRONTENDAPI_API ACelestStorageAccess : public AActor
{
    GENERATED_BODY()
public: ACelestStorageAccess();
};
