#include "CelestCloseButton.h"
#include "CelestUiStyle.h"
#include "Components/ButtonSlot.h"
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"

namespace
{
class SCloseGlyph : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SCloseGlyph) {} SLATE_END_ARGS()
    void Construct(const FArguments&) {}
    virtual FVector2D ComputeDesiredSize(float) const override { return {20,20}; }
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out,
        int32 Layer, const FWidgetStyle& Style, bool Enabled) const override
    {
        const FVector2D Center = Geometry.GetLocalSize() * .5f;
        const float Half = FMath::Min(Geometry.GetLocalSize().X, Geometry.GetLocalSize().Y) * .35f;
        const auto Effect = Enabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
        const auto Color = CelestUi::Ink() * Style.GetColorAndOpacityTint();
        for (const float Direction : {-1.f, 1.f})
        {
            const TArray<FVector2D> Points = {Center + FVector2D(-Half, Direction * Half), Center + FVector2D(Half, -Direction * Half)};
            FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points, Effect, Color, true, 1.6f);
        }
        return Layer;
    }
};
}
TSharedRef<SWidget> UCelestCloseIcon::RebuildWidget() { return SNew(SCloseGlyph); }

TSharedRef<SWidget> UCelestCloseButton::RebuildWidget()
{
    auto Style = CelestUi::Button(false);
    Style.SetNormalPadding(FMargin(4)); Style.SetPressedPadding(FMargin(4)); SetStyle(Style);
    if (!GetContent())
    {
        auto* Icon = NewObject<UCelestCloseIcon>(this);
        Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
        auto* IconSlot = Cast<UButtonSlot>(AddChild(Icon));
        IconSlot->SetPadding(FMargin(0));
        IconSlot->SetHorizontalAlignment(HAlign_Center); IconSlot->SetVerticalAlignment(VAlign_Center);
    }
    return Super::RebuildWidget();
}
