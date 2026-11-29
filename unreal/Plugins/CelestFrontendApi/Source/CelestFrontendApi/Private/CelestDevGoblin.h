#pragma once

#include "CelestDevMonster.h"
#include "CelestDevGoblin.generated.h"

UCLASS(NotBlueprintable)
class ACelestDevGoblin : public ACelestDevMonster
{
    GENERATED_BODY()

public:
    ACelestDevGoblin();

protected:
    virtual const TCHAR* FixtureDisplayName() const override { return TEXT("Waldgoblin"); }

private:
    UPROPERTY()
    TObjectPtr<class UStaticMeshComponent> GoblinBody;
};
