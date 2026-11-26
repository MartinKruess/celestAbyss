#pragma once
#include "CoreMinimal.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Brushes/SlateRoundedBoxBrush.h"

// Shared presentation tokens. Use these for subsequent windows rather than copying colors.
namespace CelestUi
{
    inline constexpr float InventoryWindowTopAnchor = .22f;
    inline FLinearColor Color(const TCHAR* Hex) { return FLinearColor(FColor::FromHex(Hex)); }
    inline FLinearColor Ink() { return Color(TEXT("EEF3F0")); }
    inline FLinearColor Muted() { return Color(TEXT("A6BBC8")); }
    inline FLinearColor Accent() { return Color(TEXT("70DAC3")); }
    inline FLinearColor Experience() { return Color(TEXT("50E6C4")); }
    inline FLinearColor Stamina() { return Color(TEXT("F0D57C")); }
    inline FLinearColor Error() { return Color(TEXT("FFAA9B")); }
    inline FSlateFontInfo NamedFont(const TCHAR* Asset, int32 Size, bool BoldFallback = false)
    {
        if (const auto* FontObject = LoadObject<UObject>(nullptr, Asset, nullptr, LOAD_NoWarn))
            return FSlateFontInfo(FontObject, Size, "Default");
        // The isolated test host has no game content; keep it usable without UI assets.
        return FSlateFontInfo(LoadObject<UObject>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto")), Size, BoldFallback ? "Bold" : "Regular");
    }
    inline FSlateFontInfo CompactFont(int32 Size, bool Bold = false)
    { return NamedFont(Bold ? TEXT("/Game/UI/Fonts/InterSemibold_Font.InterSemibold_Font") : TEXT("/Game/UI/Fonts/InterRegular_Font.InterRegular_Font"), Size, Bold); }
    inline FSlateFontInfo Font(int32 Size = 14, bool Bold = false)
    { return NamedFont(TEXT("/Game/UI/Fonts/Marcellus_Font.Marcellus_Font"), Size); }
    inline FSlateFontInfo HeadingFont(int32 Size = 18)
    { return Font(Size); }
    inline FSlateFontInfo EventFont(int32 Size, bool Emphasis = true)
    { return NamedFont(Emphasis ? TEXT("/Game/UI/Fonts/CinzelSemibold_Font.CinzelSemibold_Font") : TEXT("/Game/UI/Fonts/CinzelRegular_Font.CinzelRegular_Font"), Size, Emphasis); }
    inline FSlateBrush Rounded(const FLinearColor& Fill, float Radius, const FLinearColor& Outline, float Width = 1)
    {
        FSlateBrush Brush = FSlateRoundedBoxBrush(Fill, Radius);
        Brush.OutlineSettings.Color = Outline; Brush.OutlineSettings.Width = Width;
        return Brush;
    }
    inline FSlateBrush Panel()
    { return Rounded(Color(TEXT("101F30")), 14, Color(TEXT("344D60"))); }
    inline FButtonStyle Button(bool Primary = true)
    {
        FButtonStyle S;
        S.SetNormal(Rounded(Primary ? Accent() : Color(TEXT("1B3145")), 6, Primary ? Accent() : Color(TEXT("496277"))));
        S.SetHovered(Rounded(Primary ? Color(TEXT("A1EEDC")) : Color(TEXT("28445B")), 6, Accent()));
        S.SetPressed(Rounded(Primary ? Color(TEXT("4ABCA6")) : Color(TEXT("152A3D")), 6, Accent()));
        S.SetDisabled(Rounded(Color(TEXT("28414B")), 6, Color(TEXT("38515A"))));
        S.SetNormalPadding(FMargin(16, 12)); S.SetPressedPadding(FMargin(16, 13, 16, 11));
        return S;
    }
    inline FEditableTextBoxStyle Input()
    {
        FEditableTextBoxStyle S;
        S.SetFont(Font(14)); S.SetPadding(FMargin(14, 12));
        S.SetForegroundColor(Ink()); S.SetFocusedForegroundColor(Ink());
        S.SetReadOnlyForegroundColor(Muted()); S.SetBackgroundColor(FLinearColor::White);
        S.SetBackgroundImageNormal(Rounded(Color(TEXT("0A1725")), 6, Color(TEXT("486075"))));
        S.SetBackgroundImageHovered(Rounded(Color(TEXT("102438")), 6, Color(TEXT("7996A9"))));
        S.SetBackgroundImageFocused(Rounded(Color(TEXT("102438")), 6, Accent(), 2));
        S.SetBackgroundImageReadOnly(Rounded(Color(TEXT("132435")), 6, Color(TEXT("344D60"))));
        S.TextStyle.SetColorAndOpacity(Ink());
        return S;
    }
}
