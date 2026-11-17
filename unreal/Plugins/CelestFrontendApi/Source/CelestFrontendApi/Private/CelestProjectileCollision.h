#pragma once
#include "Components/PrimitiveComponent.h"

namespace CelestProjectileCollision
{
// Reserved projectile object channel. World/Pawn responses remain unchanged;
// projectiles ignore their own channel without per-projectile world scans.
constexpr ECollisionChannel Channel=ECC_GameTraceChannel18;
inline void Configure(UPrimitiveComponent* Shape)
{
    Shape->SetCollisionObjectType(Channel);
    Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
    for(auto C:{ECC_WorldStatic,ECC_WorldDynamic,ECC_Pawn})Shape->SetCollisionResponseToChannel(C,ECR_Block);
}
}
