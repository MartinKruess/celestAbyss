#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestSkillCanvas.generated.h"

struct FCelestSkillPanState
{
    FVector2D Offset=FVector2D::ZeroVector;
    int32 ZoomStep=0;
    bool bPositioned=false;
};

// Drag the empty background; child buttons retain normal click handling.
UCLASS()
class CELESTFRONTENDAPI_API UCelestSkillCanvas : public UUserWidget
{
    GENERATED_BODY()
public:
    class UCanvasPanel* GetCanvas() const { return Content; }
    void SetDimensions(FVector2D Value);
    float GetZoom() const { return 1.f-PanState->ZoomStep*.1f; }
    void ShareViewWith(UCelestSkillCanvas* Other) { PanState=Other->PanState; }
    void SetFragment(FVector2D Origin,FVector2D FullView) { FragmentOrigin=Origin; SharedView=FullView; }
    void ZoomAt(int32 Steps,FVector2D MousePoint,FVector2D View);
protected:
    virtual void NativeOnInitialized() override;
    virtual FReply NativeOnMouseButtonDown(const FGeometry&, const FPointerEvent&) override;
    virtual FReply NativeOnMouseButtonUp(const FGeometry&, const FPointerEvent&) override;
    virtual FReply NativeOnMouseMove(const FGeometry&, const FPointerEvent&) override;
    virtual bool NativeOnDrop(const FGeometry&,const FDragDropEvent&,UDragDropOperation*) override;
    virtual FReply NativeOnMouseWheel(const FGeometry&, const FPointerEvent&) override;
    virtual void NativeTick(const FGeometry&, float) override;
private:
    UPROPERTY(Transient) TObjectPtr<class UCanvasPanel> Content;
    UPROPERTY(Transient) TObjectPtr<class UCanvasPanelSlot> ContentSlot;
    UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> MistMaterial;
    FVector4 CachedMistViewport=FVector4(-1,-1,-1,-1);
    FVector2D Dimensions={1400,1600};
    FVector2D FragmentOrigin=FVector2D::ZeroVector,SharedView=FVector2D::ZeroVector;
    TSharedPtr<FCelestSkillPanState> PanState=MakeShared<FCelestSkillPanState>();
    void ClampOffset(FVector2D View);
};
