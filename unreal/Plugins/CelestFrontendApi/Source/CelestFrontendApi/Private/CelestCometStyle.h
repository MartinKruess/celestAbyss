#pragma once
#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace CelestMagic
{
    inline const FName EnergyColorParameter(TEXT("EnergyColor"));
    inline const FName HotColorParameter(TEXT("HotColor"));
    inline const FLinearColor StrikeGold(.59f,.28f,.026f);
    inline const FLinearColor StrikeWhite(1.36f,1.14f,.78f);

    inline UMaterialInstanceDynamic* TintComet(UStaticMeshComponent& Component,
                                               const FLinearColor& Energy, const FLinearColor& Hot)
    {
        auto* Tint=Component.CreateDynamicMaterialInstance(0);
        if(Tint)
        {
            Tint->SetVectorParameterValue(EnergyColorParameter,Energy);
            Tint->SetVectorParameterValue(HotColorParameter,Hot);
        }
        return Tint;
    }

    inline void ApplyCometStyle(UStaticMeshComponent* Component,uint8 Style,const TCHAR* Part)
    {
        if(!Component)return;
        const TCHAR* Classes[]={TEXT("Herbalist"),TEXT("Ritualist"),TEXT("Luminet"),TEXT("Healer")};
        const FString Name=FString::Printf(TEXT("MI_AutoAttack_%s_%s"),Classes[FMath::Min<uint8>(Style,3)],Part);
        const FString Path=TEXT("/Game/Combat/Materials/AutoAttacks/")+Name+TEXT(".")+Name;
        if(auto* Material=LoadObject<UMaterialInterface>(nullptr,*Path,nullptr,LOAD_NoWarn))Component->SetMaterial(0,Material);
    }
}
