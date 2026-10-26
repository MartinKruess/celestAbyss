#include "CelestToolbarLockIcon.h"
#include "CelestUiStyle.h"
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"

namespace
{
class SLockGlyph : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SLockGlyph) {} SLATE_ATTRIBUTE(bool, Locked) SLATE_END_ARGS()
    void Construct(const FArguments& Args) { Locked = Args._Locked; }
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(20, 20); }
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out,
        int32 Layer, const FWidgetStyle& Style, bool Enabled) const override
    {
        const bool Closed = Locked.Get(true);
        const auto Color = (Closed ? CelestUi::Color(TEXT("E3BD72")) : CelestUi::Experience()) * Style.GetColorAndOpacityTint();
        const auto Effect = Enabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
        const FVector2D Scale = Geometry.GetLocalSize() / 20.;
        auto Draw = [&](TArray<FVector2D> Points)
        {
            for (auto& Point : Points) Point *= Scale;
            FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points, Effect, Color, true, 1.6f);
        };
        Draw({{5,9},{15,9},{16,10},{16,17},{15,18},{5,18},{4,17},{4,10},{5,9}});
        TArray<FVector2D> Shackle;
        const float Offset = Closed ? 0.f : 3.f;
        Shackle.Add({6 + Offset, 9}); Shackle.Add({6 + Offset, 6});
        for (int32 Index = 0; Index <= 16; ++Index)
        {
            const float Angle = PI + PI * Index / 16;
            Shackle.Add({10 + Offset + 4 * FMath::Cos(Angle), 6 + 4 * FMath::Sin(Angle)});
        }
        if (Closed) Shackle.Add({14,9});
        Draw(Shackle); Draw({{10,12},{10,15}});
        return Layer;
    }
private:
    TAttribute<bool> Locked;
};
class SDockGlyph : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SDockGlyph) {} SLATE_ATTRIBUTE(int32, Mode) SLATE_END_ARGS()
    void Construct(const FArguments& Args) { Mode = Args._Mode; }
    virtual FVector2D ComputeDesiredSize(float) const override { return {20,20}; }
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out,
        int32 Layer, const FWidgetStyle& Style, bool Enabled) const override
    {
        const int32 Value = Mode.Get(0);
        const auto Color = CelestUi::Ink() * Style.GetColorAndOpacityTint();
        const auto Effect = Enabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
        auto Draw = [&](TArray<FVector2D> Points)
        {
            for (auto& Point : Points) Point *= Geometry.GetLocalSize() / 20.;
            FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points, Effect, Color, true, 1.6f);
        };
        if (Value == 0) Draw({{4,10},{16,10}});
        // Fixed left/right positions mirror the optional docks; no tiny arrowheads.
        if (Value == 1 || Value == 2) Draw({{5,4},{5,16}});
        if (Value == 2 || Value == 3) Draw({{15,4},{15,16}});
        return Layer;
    }
private:
    TAttribute<int32> Mode;
};
}
TSharedRef<SWidget> UCelestToolbarLockIcon::RebuildWidget()
{
    const TWeakObjectPtr<UCelestToolbarLockIcon> Self(this);
    return SNew(SLockGlyph).Locked_Lambda([Self]() { return !Self.IsValid() || Self->bLocked; });
}
TSharedRef<SWidget> UCelestToolbarDockIcon::RebuildWidget()
{
    const TWeakObjectPtr<UCelestToolbarDockIcon> Self(this);
    return SNew(SDockGlyph).Mode_Lambda([Self]() { return Self.IsValid() ? Self->Mode : 0; });
}
