#pragma once
#include "CelestUiStyle.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"

inline UWidget* MakeCelestCoin(UObject* Outer,const TCHAR* RimColor,const TCHAR* Highlight,const TCHAR* FaceColor,const TCHAR* Shadow)
{
    auto* Size=NewObject<USizeBox>(Outer);Size->SetWidthOverride(16);Size->SetHeightOverride(16);
    Size->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* Rim=NewObject<UBorder>(Outer);Rim->SetBrush(CelestUi::Rounded(CelestUi::Color(RimColor),8,CelestUi::Color(Highlight),1));
    Rim->SetPadding(FMargin(3));Size->AddChild(Rim);
    auto* Face=NewObject<UBorder>(Outer);Face->SetBrush(CelestUi::Rounded(CelestUi::Color(FaceColor),5,CelestUi::Color(Shadow),1));
    Face->SetPadding(FMargin(0));Rim->AddChild(Face);
    return Size;
}

inline UWidget* MakeCelestGoldCoin(UObject* Outer)
{
    return MakeCelestCoin(Outer,TEXT("D8A52C"),TEXT("FFE8A0"),TEXT("EBC557"),TEXT("A67919"));
}
