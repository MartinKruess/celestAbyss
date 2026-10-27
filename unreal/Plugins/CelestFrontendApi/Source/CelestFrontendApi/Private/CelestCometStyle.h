#pragma once
#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"

namespace CelestMagic
{
    inline void ApplyCometStyle(UStaticMeshComponent* Component,uint8 Style,const TCHAR* Part)
    {
        if(!Component)return;
        const TCHAR* Classes[]={TEXT("Herbalist"),TEXT("Ritualist"),TEXT("Luminet"),TEXT("Healer")};
        const FString Name=FString::Printf(TEXT("MI_AutoAttack_%s_%s"),Classes[FMath::Min<uint8>(Style,3)],Part);
        const FString Path=TEXT("/Game/Combat/Materials/AutoAttacks/")+Name+TEXT(".")+Name;
        if(auto* Material=LoadObject<UMaterialInterface>(nullptr,*Path,nullptr,LOAD_NoWarn))Component->SetMaterial(0,Material);
    }
}
