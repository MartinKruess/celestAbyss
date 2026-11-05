#pragma once
#include "CoreMinimal.h"
class AActor;
namespace CelestBreakerVisual
{
    // Local visual actors only. Called by the existing shield multicast.
    void Preload(AActor* Caster);
    void Start(AActor* Caster,const FVector& Target,bool Blue);
    void Contact(AActor* Caster,int32 Stage);
    void Cancel(AActor* Caster);
}
