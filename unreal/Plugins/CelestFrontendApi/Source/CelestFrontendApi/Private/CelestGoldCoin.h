#pragma once
#include "CelestUiStyle.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"

inline UWidget* MakeCelestGoldCoin(UObject* Outer)
{
    auto* Size=NewObject<USizeBox>(Outer);Size->SetWidthOverride(16);Size->SetHeightOverride(16);
    Size->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* Rim=NewObject<UBorder>(Outer);Rim->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("D8A52C")),8,CelestUi::Color(TEXT("FFE8A0")),1));
    Rim->SetPadding(FMargin(3));Size->AddChild(Rim);
    auto* Face=NewObject<UBorder>(Outer);Face->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("EBC557")),5,CelestUi::Color(TEXT("A67919")),1));
    Face->SetPadding(FMargin(0));Rim->AddChild(Face);
    return Size;
}
