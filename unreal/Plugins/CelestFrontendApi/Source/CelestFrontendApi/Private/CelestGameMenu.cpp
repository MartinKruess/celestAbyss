#include "CelestGameMenu.h"
#include "CelestCloseButton.h"
#include "CelestFrontendFlowSubsystem.h"
#include "CelestPlayerController.h"
#include "CelestUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/NativeWidgetHost.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Input/Events.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"

namespace
{
constexpr float SlideDuration=.22f;
constexpr float MinPanelWidth=390.f;
constexpr float MinTileColumnWidth=128.f;
constexpr float TilePadding=4.f;
constexpr double CompactTileWidthScale=.88*.90;
constexpr double MinGapForFiveTiles=7.;
constexpr float PanelLeftPadding=16.f;
constexpr float PanelRightPadding=8.f;
using FIconPaths=TArray<TArray<FVector2D>>;

struct FMenuTile
{
    const TCHAR* Title;
    FIconPaths Paths;
    FName Action=NAME_None;
};

class SGameMenuIcon : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SGameMenuIcon) {}
        SLATE_ARGUMENT(FIconPaths, Paths)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args) { Paths=Args._Paths; }
    virtual FVector2D ComputeDesiredSize(float) const override { return {24,24}; }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geometry,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle& Style,bool bEnabled) const override
    {
        const FVector2D Scale=Geometry.GetLocalSize()/24.;
        const FLinearColor Ink=CelestUi::Ink()*Style.GetColorAndOpacityTint();
        const auto Effect=bEnabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
        for (auto Path : Paths)
        {
            for (auto& Point : Path) Point*=Scale;
            FSlateDrawElement::MakeLines(Out,Layer,Geometry.ToPaintGeometry(),Path,Effect,Ink,true,1.5f);
        }
        return Layer;
    }

private:
    FIconPaths Paths;
};
}

void UCelestGameMenu::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    SetIsFocusable(true);
    auto* Canvas=WidgetTree->ConstructWidget<UCanvasPanel>();
    Canvas->SetClipping(EWidgetClipping::ClipToBounds);
    WidgetTree->RootWidget=Canvas;

    auto* Backdrop=WidgetTree->ConstructWidget<UBorder>();
    Backdrop->SetBrush(FSlateColorBrush(FLinearColor(0.f,0.f,0.f,.28f)));
    Backdrop->OnMouseButtonDownEvent.BindDynamic(this,&UCelestGameMenu::OnBackdropMouseDown);
    auto* BackdropSlot=Canvas->AddChildToCanvas(Backdrop);
    BackdropSlot->SetAnchors(FAnchors(0,0,1,1));
    BackdropSlot->SetOffsets(FMargin(0));

    Panel=WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("GameMenuPanel"));
    Panel->SetBrush(FSlateColorBrush(CelestUi::Color(TEXT("101F30"))));
    Panel->SetPadding(FMargin(PanelLeftPadding,8,PanelRightPadding,6));
    auto* PanelSlot=Canvas->AddChildToCanvas(Panel);
    PanelSlot->SetAnchors(FAnchors(2.f/3.f,0,1,1));
    PanelSlot->SetOffsets(FMargin(0));
    auto* Column=WidgetTree->ConstructWidget<UVerticalBox>();
    Panel->AddChild(Column);

    auto MakeText=[this](const TCHAR* Value,const FSlateFontInfo& Font,FLinearColor Color)
    {
        auto* Label=WidgetTree->ConstructWidget<UTextBlock>();
        Label->SetText(FText::FromString(Value));
        Label->SetFont(Font);
        Label->SetColorAndOpacity(Color);
        return Label;
    };
    auto* Header=WidgetTree->ConstructWidget<UHorizontalBox>();
    Column->AddChildToVerticalBox(Header)->SetPadding(FMargin(4,0,4,9));
    auto* Heading=Header->AddChildToHorizontalBox(MakeText(TEXT("Spielmenü"),CelestUi::EventFont(17),CelestUi::Ink()));
    Heading->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    Heading->SetVerticalAlignment(VAlign_Center);
    auto* CloseFrame=WidgetTree->ConstructWidget<USizeBox>();
    CloseFrame->SetWidthOverride(28);
    CloseFrame->SetHeightOverride(28);
    Header->AddChildToHorizontalBox(CloseFrame)->SetVerticalAlignment(VAlign_Center);
    CloseButton=WidgetTree->ConstructWidget<UCelestCloseButton>();
    CloseButton->SetToolTipText(FText::FromString(TEXT("Spielmenü schließen (Esc)")));
    CloseButton->OnClicked.AddDynamic(this,&UCelestGameMenu::CloseMenu);
    CloseFrame->AddChild(CloseButton);

    MenuScroll=WidgetTree->ConstructWidget<UScrollBox>();
    MenuScroll->SetAllowOverscroll(false);
    MenuScroll->SetClipping(EWidgetClipping::ClipToBoundsAlways);
    Column->AddChildToVerticalBox(MenuScroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    Sections=WidgetTree->ConstructWidget<UVerticalBox>();
    MenuScroll->AddChild(Sections);
    auto AddGroup=[&,this](const TCHAR* Title,const TArray<FMenuTile>& Tiles)
    {
        Sections->AddChildToVerticalBox(MakeText(Title,CelestUi::CompactFont(13,true),CelestUi::Accent()))
            ->SetPadding(FMargin(4,0,0,4));
        auto* Grid=WidgetTree->ConstructWidget<UUniformGridPanel>();
        Grid->SetSlotPadding(FMargin(TilePadding));
        TileGroups.Add(Grid);
        Sections->AddChildToVerticalBox(Grid)->SetPadding(FMargin(0,0,0,12));
        for (int32 Index=0; Index<Tiles.Num(); ++Index)
        {
            const FMenuTile& Tile=Tiles[Index];
            const bool bAvailable=!Tile.Action.IsNone();
            auto* Frame=WidgetTree->ConstructWidget<USizeBox>();
            Frame->SetHeightOverride(70);
            auto* TilePosition=Grid->AddChildToUniformGrid(Frame,Index/TileColumns,Index%TileColumns);
            TilePosition->SetHorizontalAlignment(HAlign_Fill);
            TilePosition->SetVerticalAlignment(VAlign_Fill);

            auto* Button=WidgetTree->ConstructWidget<UButton>();
            auto Style=CelestUi::Button(false);
            Style.SetNormalPadding(FMargin(4)).SetPressedPadding(FMargin(4));
            Style.SetNormal(CelestUi::Rounded(CelestUi::Color(TEXT("152A3A")),8.f,CelestUi::Color(TEXT("496277"))));
            Style.SetDisabled(CelestUi::Rounded(CelestUi::Color(TEXT("132535")),8.f,CelestUi::Color(TEXT("344D60"))));
            Button->SetStyle(Style);
            Button->SetIsEnabled(bAvailable);
            if (bAvailable)
            {
                FScriptDelegate Activate;
                Activate.BindUFunction(this,Tile.Action);
                Button->OnClicked.Add(Activate);
            }
            else
            {
                Frame->SetToolTipText(FText::FromString(TEXT("In Vorbereitung")));
            }
            Frame->AddChild(Button);

            auto* Content=WidgetTree->ConstructWidget<UVerticalBox>();
            Content->SetVisibility(ESlateVisibility::HitTestInvisible);
            Button->AddChild(Content);
            auto* Icon=WidgetTree->ConstructWidget<UNativeWidgetHost>();
            TileIcons.Add({Icon,Tile.Paths});
            auto* IconSlot=Content->AddChildToVerticalBox(Icon);
            IconSlot->SetHorizontalAlignment(HAlign_Center);
            IconSlot->SetPadding(FMargin(0,0,0,5));
            auto* Label=MakeText(Tile.Title,CelestUi::CompactFont(11,true),bAvailable ? CelestUi::Ink() : CelestUi::Muted());
            Label->SetJustification(ETextJustify::Center);
            Label->SetAutoWrapText(true);
            Content->AddChildToVerticalBox(Label)->SetHorizontalAlignment(HAlign_Fill);
        }
        Grid->AddChildToUniformGrid(WidgetTree->ConstructWidget<USpacer>(),0,TileColumns-1);
    };

    AddGroup(TEXT("Grundfunktionen"),{
        {TEXT("Charakter"),{{{12,3},{15,5},{15,8},{12,10},{9,8},{9,5},{12,3}},{{5,21},{5,17},{8,13},{16,13},{19,17},{19,21}}},GET_FUNCTION_NAME_CHECKED(UCelestGameMenu,OpenCharacter)},
        {TEXT("Inventar"),{{{5,9},{8,6},{16,6},{19,9},{19,21},{5,21},{5,9}},{{9,6},{9,3},{15,3},{15,6}},{{8,13},{16,13},{16,18},{8,18},{8,13}}},GET_FUNCTION_NAME_CHECKED(UCelestGameMenu,OpenInventory)},
        {TEXT("Skills"),{{{4,4},{8,5},{19,16}},{{16,18},{21,13}},{{4,4},{5,8},{16,19}},{{20,4},{16,5},{5,16}},{{3,13},{8,18}},{{20,4},{19,8},{8,19}}},GET_FUNCTION_NAME_CHECKED(UCelestGameMenu,OpenSkills)},
        {TEXT("Map"),{{{3,6},{9,3},{15,6},{21,3},{21,18},{15,21},{9,18},{3,21},{3,6}},{{9,3},{9,18}},{{15,6},{15,21}}}},
        {TEXT("Questbuch"),{{{5,3},{18,3},{18,18},{21,18},{19,21},{5,21},{5,3}},{{8,8},{15,8}},{{8,12},{15,12}},{{8,16},{13,16}}}}
    });
    AddGroup(TEXT("Berufe"),{
        {TEXT("Berufe"),{{{8,21},{5,18},{13,10},{10,7},{14,3},{21,10},{17,14},{15,12},{8,21}}}},
        {TEXT("Crafting"),{{{3,7},{21,7},{19,11},{15,13},{15,17},{18,20},{6,20},{9,17},{9,13},{5,11},{3,7}}}}
    });
    AddGroup(TEXT("Sammlung"),{
        {TEXT("Begleiter"),{{{5,18},{7,14},{12,12},{17,14},{19,18},{16,21},{12,19},{8,21},{5,18}},{{5,7},{6,10},{3,10},{3,7},{5,7}},{{10,3},{11,7},{8,7},{8,3},{10,3}},{{16,3},{17,7},{14,7},{14,3},{16,3}},{{21,7},{22,10},{19,10},{19,7},{21,7}}},GET_FUNCTION_NAME_CHECKED(UCelestGameMenu,OpenCompanions)},
        {TEXT("Reittiere"),{{{5,21},{5,16},{9,12},{9,8},{13,3},{14,8},{19,12},{18,15},{14,15},{11,21},{5,21}},{{14,11},{15,11}}}},
        {TEXT("Erfolge"),{{{7,4},{17,4},{17,11},{14,15},{10,15},{7,11},{7,4}},{{7,6},{3,6},{4,11},{7,12}},{{17,6},{21,6},{20,11},{17,12}},{{12,15},{12,21}},{{8,21},{16,21}}}},
        {TEXT("Titel"),{{{12,3},{17,6},{17,12},{12,15},{7,12},{7,6},{12,3}},{{8,13},{6,21},{10,19},{12,21},{13,15}},{{16,13},{18,21},{14,19}}}},
        {TEXT("Sammeln"),{{{3,7},{10,3},{17,7},{10,11},{3,7}},{{3,7},{3,15},{10,19},{10,11}},{{10,19},{17,15},{17,7}},{{17,12},{21,14},{21,19},{16,22},{12,20}}}},
        {TEXT("Bestiarium"),{{{3,5},{8,5},{12,8},{16,5},{21,5},{21,18},{16,18},{12,21},{8,18},{3,18},{3,5}},{{12,8},{12,21}}}}
    });
    AddGroup(TEXT("Gemeinschaft"),{
        {TEXT("Gruppe"),{{{8,4},{11,6},{11,9},{8,11},{5,9},{5,6},{8,4}},{{3,20},{3,16},{6,13},{10,13},{13,16},{13,20}},{{15,5},{18,5},{20,7},{20,9},{18,11},{15,10}},{{16,13},{19,13},{22,16},{22,20}}}},
        {TEXT("Gilde"),{{{12,3},{20,6},{19,15},{12,21},{5,15},{4,6},{12,3}},{{8,11},{11,14},{16,9}}}},
        {TEXT("Freunde"),{{{4,4},{20,4},{20,20},{4,20},{4,4}},{{12,7},{14,9},{12,11},{10,9},{12,7}},{{8,17},{8,15},{10,13},{14,13},{16,15},{16,17}}}},
        {TEXT("Postfach"),{{{3,5},{21,5},{21,19},{3,19},{3,5}},{{3,5},{12,13},{21,5}}}},
        {TEXT("Ranglisten"),{{{3,20},{21,20}},{{5,20},{5,13},{9,13},{9,20}},{{10,20},{10,4},{14,4},{14,20}},{{15,20},{15,9},{19,9},{19,20}}}}
    });
    AddGroup(TEXT("Allgemeines"),{
        {TEXT("Optionen"),{{{4,6},{20,6}},{{4,12},{20,12}},{{4,18},{20,18}},{{9,4},{9,8}},{{15,10},{15,14}},{{8,16},{8,20}}}},
        {TEXT("Hilfe"),{{{8,7},{9,4},{15,4},{17,7},{16,10},{12,13},{12,16}},{{12,20},{12,21}}}}
    });
    Status=MakeText(TEXT(""),CelestUi::CompactFont(13),CelestUi::Muted());
    Status->SetAutoWrapText(true);
    Column->AddChildToVerticalBox(Status)->SetPadding(FMargin(4,4,4,0));

    auto* FooterFrame=WidgetTree->ConstructWidget<UScaleBox>();
    FooterFrame->SetStretch(EStretch::ScaleToFit);
    FooterFrame->SetStretchDirection(EStretchDirection::DownOnly);
    Column->AddChildToVerticalBox(FooterFrame)->SetPadding(FMargin(4,4,4,0));
    Footer=WidgetTree->ConstructWidget<UHorizontalBox>();
    auto* FooterSlot=CastChecked<UScaleBoxSlot>(FooterFrame->SetContent(Footer));
    FooterSlot->SetHorizontalAlignment(HAlign_Right);
    FooterSlot->SetVerticalAlignment(VAlign_Bottom);
    const TArray<FMenuTile> SystemActions{
        {TEXT("Charaktere"),{{{4,8},{20,8},{17,5}},{{20,16},{4,16},{7,19}}},GET_FUNCTION_NAME_CHECKED(UCelestGameMenu,Characters)},
        {TEXT("Abmelden"),{{{11,4},{4,4},{4,20},{11,20}},{{9,12},{21,12},{17,8}},{{21,12},{17,16}}},GET_FUNCTION_NAME_CHECKED(UCelestGameMenu,Logout)},
        {TEXT("Beenden"),{{{12,3},{12,11}},{{8,5},{4,9},{4,15},{8,20},{16,20},{20,15},{20,9},{16,5}}},GET_FUNCTION_NAME_CHECKED(UCelestGameMenu,Quit)}
    };
    for (const FMenuTile& Action : SystemActions)
    {
        auto* Frame=WidgetTree->ConstructWidget<USizeBox>();
        Frame->SetHeightOverride(30);
        Footer->AddChildToHorizontalBox(Frame)->SetPadding(FMargin(Footer->GetChildrenCount()>1 ? 6.f : 0.f,0,0,0));

        auto* Button=WidgetTree->ConstructWidget<UButton>();
        auto Style=CelestUi::Button(false);
        Style.SetNormalPadding(FMargin(8,3)).SetPressedPadding(FMargin(8,3));
        Button->SetStyle(Style);
        FScriptDelegate Activate;
        Activate.BindUFunction(this,Action.Action);
        Button->OnClicked.Add(Activate);
        Frame->AddChild(Button);

        auto* Content=WidgetTree->ConstructWidget<UHorizontalBox>();
        Content->SetVisibility(ESlateVisibility::HitTestInvisible);
        Button->AddChild(Content);
        auto* IconFrame=WidgetTree->ConstructWidget<USizeBox>();
        IconFrame->SetWidthOverride(15);
        IconFrame->SetHeightOverride(15);
        auto* IconSlot=Content->AddChildToHorizontalBox(IconFrame);
        IconSlot->SetPadding(FMargin(0,0,5,0));
        IconSlot->SetVerticalAlignment(VAlign_Center);
        auto* Icon=WidgetTree->ConstructWidget<UNativeWidgetHost>();
        TileIcons.Add({Icon,Action.Paths});
        IconFrame->AddChild(Icon);
        Content->AddChildToHorizontalBox(MakeText(Action.Title,CelestUi::CompactFont(11,true),CelestUi::Ink()))
            ->SetVerticalAlignment(VAlign_Center);
    }
}

void UCelestGameMenu::NativeConstruct()
{
    Super::NativeConstruct();
    for (const FTileIcon& TileIcon : TileIcons)
    {
        if (auto* Host=TileIcon.Host.Get()) Host->SetContent(SNew(SGameMenuIcon).Paths(TileIcon.Paths));
    }
    SlideElapsed=0.f;
    Panel->SetRenderOpacity(0.f);
    MenuScroll->ScrollToStart();
    if (auto* Instance=GetGameInstance())
        if (auto* Flow=Instance->GetSubsystem<UCelestFrontendFlowSubsystem>())
            FlowHandle=Flow->Changed.AddUObject(this,&UCelestGameMenu::RefreshStatus);
    RefreshStatus();
}

void UCelestGameMenu::NativeDestruct()
{
    if (auto* Instance=GetGameInstance())
        if (auto* Flow=Instance->GetSubsystem<UCelestFrontendFlowSubsystem>()) Flow->Changed.Remove(FlowHandle);
    FlowHandle.Reset();
    Super::NativeDestruct();
}

void UCelestGameMenu::NativeTick(const FGeometry& Geometry,float DeltaTime)
{
    Super::NativeTick(Geometry,DeltaTime);
    const float ViewportWidth=Geometry.GetLocalSize().X;
    const float PanelWidth=FMath::Clamp(ViewportWidth/3.f,FMath::Min(MinPanelWidth,ViewportWidth),ViewportWidth);
    auto* PanelSlot=CastChecked<UCanvasPanelSlot>(Panel->Slot);
    const float LeftOffset=ViewportWidth/3.f-PanelWidth;
    if (PanelSlot->GetOffsets().Left!=LeftOffset) PanelSlot->SetOffsets(FMargin(LeftOffset,0,0,0));
    UpdateTileColumns(PanelWidth);
    if (SlideElapsed>=SlideDuration) return;
    SlideElapsed=FMath::Min(SlideElapsed+DeltaTime,SlideDuration);
    const float Offset=FMath::InterpEaseOut(1.f,0.f,SlideElapsed/SlideDuration,3.f);
    Panel->SetRenderTranslation({PanelWidth*Offset,0});
    Panel->SetRenderOpacity(1.f);
}

void UCelestGameMenu::UpdateTileColumns(double PanelWidth)
{
    const double CachedWidth=Sections->GetCachedGeometry().GetLocalSize().X;
    const double AvailableWidth=CachedWidth>0. ? CachedWidth : PanelWidth-PanelLeftPadding-PanelRightPadding;
    const int32 BaseColumns=FMath::Clamp(FMath::FloorToInt(AvailableWidth/MinTileColumnWidth),1,4);
    const double TileWidth=FMath::Max(0.,AvailableWidth/BaseColumns-2.*TilePadding)*CompactTileWidthScale;
    const bool bFitsFive=BaseColumns==4 && (TileWidth+MinGapForFiveTiles)*5.<=AvailableWidth;
    const int32 Columns=bFitsFive ? 5 : BaseColumns;
    const float SidePadding=FMath::Max(0.,(AvailableWidth/Columns-TileWidth)*.5);
    const FMargin SlotPadding(SidePadding,TilePadding);
    const bool bColumnsChanged=TileColumns!=Columns;
    TileColumns=Columns;
    for (const auto& Grid : TileGroups)
    {
        if (!FMath::IsNearlyEqual(Grid->GetSlotPadding().Left,SidePadding)) Grid->SetSlotPadding(SlotPadding);
        if (!bColumnsChanged) continue;
        const int32 TileCount=Grid->GetChildrenCount()-1;
        for (int32 Index=0; Index<TileCount; ++Index)
        {
            auto* TilePosition=CastChecked<UUniformGridSlot>(Grid->GetChildAt(Index)->Slot);
            TilePosition->SetRow(Index/Columns);
            TilePosition->SetColumn(Index%Columns);
        }
        CastChecked<UUniformGridSlot>(Grid->GetChildAt(TileCount)->Slot)->SetColumn(Columns-1);
    }
}

FReply UCelestGameMenu::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& KeyEvent)
{
    if (KeyEvent.GetKey()==EKeys::Escape && !KeyEvent.IsControlDown() && !KeyEvent.IsAltDown() &&
        !KeyEvent.IsShiftDown() && !KeyEvent.IsCommandDown())
    {
        if (!KeyEvent.IsRepeat()) CloseMenu();
        return FReply::Handled();
    }
    return Super::NativeOnPreviewKeyDown(Geometry,KeyEvent);
}

void UCelestGameMenu::RefreshStatus()
{
    auto* Instance=GetGameInstance();
    const auto* Flow=Instance ? Instance->GetSubsystem<UCelestFrontendFlowSubsystem>() : nullptr;
    const bool bSaving=Flow && Flow->GetStep()==ECelestFrontendStep::Saving;
    MenuScroll->SetIsEnabled(!bSaving);
    Footer->SetIsEnabled(!bSaving);
    CloseButton->SetIsEnabled(!bSaving);
    const FString Message=Flow ? Flow->GetStatus() : FString{};
    Status->SetText(FText::FromString(Message));
    Status->SetVisibility(Message.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}

FEventReply UCelestGameMenu::OnBackdropMouseDown(FGeometry, const FPointerEvent& Event)
{
    if (Event.GetEffectingButton()!=EKeys::LeftMouseButton) return FEventReply(false);
    CloseMenu();
    return FEventReply(true);
}

void UCelestGameMenu::CloseMenu() { if (auto* PC=GetOwningPlayer<ACelestPlayerController>()) PC->ToggleMenu(); }
void UCelestGameMenu::Characters() { if (auto* PC=GetOwningPlayer<ACelestPlayerController>()) PC->SaveAndLeave(false); }
void UCelestGameMenu::Logout() { if (auto* PC=GetOwningPlayer<ACelestPlayerController>()) PC->SaveAndLeave(true); }
void UCelestGameMenu::Quit() { if (auto* PC=GetOwningPlayer<ACelestPlayerController>()) PC->QuitGame(); }
void UCelestGameMenu::OpenCharacter() { if (auto* PC=GetOwningPlayer<ACelestPlayerController>()) PC->ToggleCharacterStats(); }
void UCelestGameMenu::OpenInventory() { if (auto* PC=GetOwningPlayer<ACelestPlayerController>()) PC->ToggleInventory(); }
void UCelestGameMenu::OpenSkills() { if (auto* PC=GetOwningPlayer<ACelestPlayerController>()) PC->ToggleSkills(); }
void UCelestGameMenu::OpenCompanions()
{
    if (auto* PC=GetOwningPlayer<ACelestPlayerController>())
    {
        PC->ToggleMenu();
        PC->OpenCompanionFormation(INDEX_NONE);
    }
}
