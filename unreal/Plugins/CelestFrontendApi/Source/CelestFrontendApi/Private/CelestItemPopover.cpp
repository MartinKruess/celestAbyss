#include "CelestItemPopover.h"
#include "CelestUiStyle.h"
#include "Framework/Application/IMenu.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"

TSharedPtr<IMenu> OpenCelestItemPopover(const TSharedRef<SWidget>& Parent,const TSharedRef<SWidget>& Content,const FVector2D& ScreenPosition)
{
    FSlateApplication::Get().DismissAllMenus();
    static const FSlateBrush Panel=CelestUi::Panel();
    static const FButtonStyle CloseStyle=[](){auto Style=CelestUi::Button(false);Style.SetNormalPadding(FMargin(6,3));return Style;}();
    auto Handle=MakeShared<TWeakPtr<IMenu>>();
    auto Card=SNew(SBorder).BorderImage(&Panel).Padding(0)
        [SNew(SOverlay)
            +SOverlay::Slot()[Content]
            +SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(8)
            [SNew(SButton).ButtonStyle(&CloseStyle).OnClicked_Lambda([Handle]()
                {if(auto Open=Handle->Pin())Open->Dismiss();return FReply::Handled();})
                [SNew(STextBlock).Font(CelestUi::CompactFont(12,true)).ColorAndOpacity(CelestUi::Ink()).Text(FText::FromString(TEXT("×")))]]];
    // A managed popup stays fixed after opening and handles outside clicks and replacement.
    auto Popup=FSlateApplication::Get().PushMenu(Parent,FWidgetPath(),Card,ScreenPosition+FVector2D(12,0),FPopupTransitionEffect::ContextMenu);
    *Handle=Popup;
    return Popup;
}
