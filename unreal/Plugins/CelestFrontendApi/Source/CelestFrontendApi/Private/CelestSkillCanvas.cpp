#include "CelestSkillCanvas.h"
#include "CelestItemSlotWidget.h"
#include "CelestPlayerController.h"
#include "CelestSkillNodeWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "CelestUiStyle.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"

void UCelestSkillCanvas::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    auto* Background=WidgetTree->ConstructWidget<UBorder>(); Background->SetPadding(FMargin(0));
    Background->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("0B141D")),0,FLinearColor::Transparent,0));
    if (auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/UI/Materials/M_UI_SkillMist.M_UI_SkillMist"),nullptr,LOAD_NoWarn))
    {
        MistMaterial=UMaterialInstanceDynamic::Create(Material,this);
        FSlateBrush MistBrush; MistBrush.SetResourceObject(MistMaterial);
        MistBrush.DrawAs=ESlateBrushDrawType::Image; MistBrush.TintColor=FLinearColor::White;
        Background->SetBrush(MistBrush);
        Background->SetBrushColor(FLinearColor::White);
    }
    Background->SetClipping(EWidgetClipping::ClipToBounds); WidgetTree->RootWidget=Background;
    auto* Viewport=WidgetTree->ConstructWidget<UCanvasPanel>(); Background->AddChild(Viewport);
    Content=WidgetTree->ConstructWidget<UCanvasPanel>(); ContentSlot=Viewport->AddChildToCanvas(Content); ContentSlot->SetSize(Dimensions);
    Content->SetRenderTransformPivot(FVector2D::ZeroVector);
}
void UCelestSkillCanvas::SetDimensions(FVector2D Value) { Dimensions=Value; if (ContentSlot) ContentSlot->SetSize(Value); }
void UCelestSkillCanvas::ClampOffset(FVector2D View)
{
    auto& Offset=PanState->Offset;
    if (SharedView.X>0) View=SharedView;
    const FVector2D Scaled=Dimensions*GetZoom();
    Offset.X=FMath::Clamp(Offset.X,FMath::Min(24.,View.X-Scaled.X-24.),24.);
    Offset.Y=FMath::Clamp(Offset.Y,FMath::Min(24.,View.Y-Scaled.Y-24.),24.);
    ContentSlot->SetPosition(Offset-FragmentOrigin);
}
void UCelestSkillCanvas::NativeTick(const FGeometry& Geometry,float Delta)
{
    Super::NativeTick(Geometry,Delta); const auto View=Geometry.GetLocalSize();
    if (MistMaterial && View.X>0 && View.Y>0)
    {
        const FVector4 Viewport(View.X,View.Y,FragmentOrigin.X,FragmentOrigin.Y);
        if (!Viewport.Equals(CachedMistViewport))
        {
            MistMaterial->SetVectorParameterValue(TEXT("Viewport"),FLinearColor(Viewport.X,Viewport.Y,Viewport.Z,Viewport.W));
            CachedMistViewport=Viewport;
        }
    }
    const FVector2D FullView=SharedView.X>0?SharedView:View;
    if (!PanState->bPositioned && FullView.X>0) { PanState->Offset={(FullView.X-Dimensions.X*GetZoom())*.5,16}; PanState->bPositioned=true; }
    Content->SetRenderScale(FVector2D(GetZoom(),GetZoom()));
    ClampOffset(View);
}
void UCelestSkillCanvas::ZoomAt(int32 Steps,FVector2D MousePoint,FVector2D View)
{
    auto& Offset=PanState->Offset;
    MousePoint+=FragmentOrigin;
    const FVector2D Point=(MousePoint-Offset)/GetZoom();
    PanState->ZoomStep=FMath::Clamp(PanState->ZoomStep+Steps,0,4);
    Content->SetRenderScale(FVector2D(GetZoom(),GetZoom()));
    Offset=MousePoint-Point*GetZoom(); ClampOffset(View);
}
FReply UCelestSkillCanvas::NativeOnMouseWheel(const FGeometry& Geometry,const FPointerEvent& Event)
{
    const float Delta=Event.GetWheelDelta();
    if (!FMath::IsNearlyZero(Delta)) ZoomAt(Delta<0?1:-1,Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()),Geometry.GetLocalSize());
    return FReply::Handled();
}
FReply UCelestSkillCanvas::NativeOnMouseButtonDown(const FGeometry& Geometry,const FPointerEvent& Event)
{
    if (Event.GetEffectingButton()==EKeys::LeftMouseButton || Event.GetEffectingButton()==EKeys::RightMouseButton)
        return FReply::Handled().CaptureMouse(TakeWidget());
    return Super::NativeOnMouseButtonDown(Geometry,Event);
}
FReply UCelestSkillCanvas::NativeOnMouseButtonUp(const FGeometry& Geometry,const FPointerEvent& Event)
{
    if (HasMouseCapture()) return FReply::Handled().ReleaseMouseCapture();
    return Super::NativeOnMouseButtonUp(Geometry,Event);
}
FReply UCelestSkillCanvas::NativeOnMouseMove(const FGeometry& Geometry,const FPointerEvent& Event)
{
    if (!HasMouseCapture()) return Super::NativeOnMouseMove(Geometry,Event);
    PanState->Offset+=Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())-Geometry.AbsoluteToLocal(Event.GetLastScreenSpacePosition());
    ClampOffset(Geometry.GetLocalSize()); return FReply::Handled();
}

bool UCelestSkillCanvas::NativeOnDrop(const FGeometry&,const FDragDropEvent& Event,UDragDropOperation* Operation)
{
    auto* Drag=Cast<UCelestItemDragOperation>(Operation); if (!Drag) return false;
    for (auto* Child:Content->GetAllChildren())
        if (Cast<UCelestSkillNodeWidget>(Child) && Child->GetCachedGeometry().IsUnderLocation(Event.GetScreenSpacePosition())) return true;
    if (auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer())) PC->RequestRemoveToolbarBinding(Drag);
    return true;
}
