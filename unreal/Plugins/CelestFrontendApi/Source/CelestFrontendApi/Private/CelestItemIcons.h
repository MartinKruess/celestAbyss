#pragma once
#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"

// Only locally imported, approved catalog references can resolve to a texture.
inline bool CelestItemIconBrush(const FString& Source,FSlateBrush& Brush,const FVector4& Region=FVector4(0,0,0,0))
{
    const TCHAR* Path=nullptr;
#include "CelestAssignedItemIcons.inl"
    if(Source==TEXT("PetPortraits/GrayWolf"))Path=TEXT("/Game/UI/Icons/Inventory/T_CompanionGrayWolf.T_CompanionGrayWolf");
    if(Source==TEXT("PetPortraits/BlueSlime"))Path=TEXT("/Game/UI/Icons/Inventory/T_CompanionBlueSlime.T_CompanionBlueSlime");
    if(Source==TEXT("PetPortraits/GiantBlueSlime"))Path=TEXT("/Game/UI/Icons/Inventory/T_CompanionGiantBlueSlime.T_CompanionGiantBlueSlime");
    if(Source==TEXT("PetPortraits/IronSlime"))Path=TEXT("/Game/UI/Icons/Inventory/T_CompanionIronSlime.T_CompanionIronSlime");
    if(Source==TEXT("PetPortraits/PoisonSlime"))Path=TEXT("/Game/UI/Icons/Inventory/T_CompanionPoisonSlime.T_CompanionPoisonSlime");
    if(!Path)return false;
    auto* Texture=LoadObject<UTexture2D>(nullptr,Path,nullptr,LOAD_NoWarn);
    if(!Texture)return false;
    Brush=FSlateBrush();Brush.SetResourceObject(Texture);
    Brush.ImageSize=FVector2D(52,52);Brush.DrawAs=ESlateBrushDrawType::Image;
    if(Region.Z>0&&Region.W>0)
    {
        // The approved brew sheet is 1536x1024 before texture downscaling.
        if(Source!=TEXT("ItemImages/Originals/Elixiere0.png")||Region.X<0||Region.Y<0||Region.X+Region.Z>1536||Region.Y+Region.W>1024)return false;
        Brush.SetUVRegion(FBox2D(FVector2D(Region.X/1536.,Region.Y/1024.),FVector2D((Region.X+Region.Z)/1536.,(Region.Y+Region.W)/1024.)));
    }
    return true;
}
