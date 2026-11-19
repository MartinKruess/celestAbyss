#pragma once
#include "CelestCompanionState.h"
#include "CelestItemIcons.h"

namespace CelestCompanions
{
    inline FString PortraitSource(const FCelestCompanionRecord& Pet)
    {
        if(Pet.Variant==TEXT("world-gray-wolf"))return TEXT("PetPortraits/GrayWolf");
        if(Pet.Variant!=TEXT("world-blue-slime"))return {};
        return Pet.Evolution==1?TEXT("PetPortraits/GiantBlueSlime"):Pet.Evolution==2?TEXT("PetPortraits/IronSlime"):
            Pet.Evolution==3?TEXT("PetPortraits/PoisonSlime"):TEXT("PetPortraits/BlueSlime");
    }
    inline FString PortraitTooltip(const FCelestCompanionRecord& Pet)
    {
        const auto* Data=Definition(Pet.Variant);
        const FString Type=Pet.Variant==TEXT("world-blue-slime")?FString(SlimeFormName(Pet.Evolution)):Data?FString(Data->Type):FString{};
        return FString::Printf(TEXT("%s\n%s · Stufe %d"),*DisplayName(Pet),*Type,Pet.Level);
    }
    inline FCelestItemDefinition PortraitCard(const FCelestItemDefinition& Definition,const FCelestCompanionRecord& Pet)
    {
        auto View=Definition;
        View.Name=DisplayName(Pet);
        const auto Source=PortraitSource(Pet);
        if(!Source.IsEmpty()){View.Thumbnail=Source;View.ThumbnailRegion=FVector4(0,0,0,0);}
        return View;
    }
    inline FString CardIdentification(const FCelestCompanionRecord& Pet)
    {
        const auto* Data=Definition(Pet.Variant);
        const FString Type=Pet.Variant==TEXT("world-blue-slime")?FString(SlimeFormName(Pet.Evolution)):Data?FString(Data->Type):FString{};
        return DisplayName(Pet)==Type?FString::Printf(TEXT("Stufe %d"),Pet.Level):FString::Printf(TEXT("%s · Stufe %d"),*Type,Pet.Level);
    }
    inline FString Description(const FCelestCompanionRecord& Pet,const FString& Language=TEXT("de"))
    {
        if(Pet.Variant==TEXT("world-blue-slime"))return SlimeFormDescription(Pet.Evolution,Language);
        const auto* Data=Definition(Pet.Variant);
        return Data?FString(Data->Description):FString{};
    }
}
