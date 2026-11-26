#include "CelestToolbarWidget.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestToolbarLockIcon.h"
#include "CelestCompanionState.h"
#include "CelestCompanionPortrait.h"
#include "InputCoreTypes.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "CelestUiStyle.h"
#include "CelestSlotLayout.h"
#include "CelestItemSlotWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/Border.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/Spacer.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Widgets/SBoxPanel.h"

namespace
{
constexpr float ToolbarDown = 5.f;
constexpr float FormationCardWidth = 97.f;
constexpr float FormationScale = .95f;
constexpr float FormationCardSidePadding = 5.f;
constexpr float FormationCardGap = 4.75f;
constexpr float ExperienceHeight = 8.f;
constexpr float StaminaHeight = 5.f;
constexpr float StaminaGap = 4.f;
float SegmentFill(double Fraction, int32 Segment) { return static_cast<float>(FMath::Clamp(Fraction * 10 - Segment, 0., 1.)); }

void BuildEdgeToolbar(UWidgetTree& Tree,UCanvasPanel& Canvas,ACelestPlayerController* Player)
{
    constexpr float RailWidth=15.f;
    constexpr float IconSize=11.f;
    auto* Rail=Tree.ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("ToolbarRightEdge"));
    Rail->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("0C1926")).CopyWithNewOpacity(.9f),
        0.f,CelestUi::Color(TEXT("344D60"))));
    Rail->SetPadding(FMargin(0));
    Rail->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    auto* Anchor=Canvas.AddChildToCanvas(Rail);
    Anchor->SetAnchors(FAnchors(1.f,2.f/3.f,1.f,1.f));
    Anchor->SetOffsets(FMargin(-RailWidth,0,RailWidth,0));
    auto* Column=Tree.ConstructWidget<UVerticalBox>();
    Rail->AddChild(Column);
    Column->AddChildToVerticalBox(Tree.ConstructWidget<USpacer>())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

    auto Image=[&Tree](const TCHAR* Asset)
    {
        auto* Icon=Tree.ConstructWidget<UImage>();
        Icon->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,Asset,nullptr,LOAD_NoWarn));
        return Icon;
    };
    auto Stroke=[&Tree](UCanvasPanel& Icon,FVector2D Position,FVector2D Size,float Radius)
    {
        auto* Shape=Tree.ConstructWidget<UBorder>();
        Shape->SetBrush(CelestUi::Rounded(CelestUi::Ink(),Radius,FLinearColor::Transparent,0.f));
        auto* Slot=Icon.AddChildToCanvas(Shape);
        Slot->SetPosition(Position);
        Slot->SetSize(Size);
    };
    auto AddShortcut=[&](FName Name,const TCHAR* Tooltip,UWidget* Icon)
    {
        auto* Row=Tree.ConstructWidget<USizeBox>();
        Row->SetHeightOverride(19.f);
        Column->AddChildToVerticalBox(Row);
        auto* Button=Tree.ConstructWidget<UButton>(UButton::StaticClass(),Name);
        auto Style=CelestUi::Button(false);
        Style.SetNormal(CelestUi::Rounded(FLinearColor::Transparent,0.f,FLinearColor::Transparent,0.f));
        Style.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
        Button->SetStyle(Style);
        Button->SetToolTipText(FText::FromString(Tooltip));
        Row->AddChild(Button);
        auto* IconFrame=Tree.ConstructWidget<USizeBox>();
        IconFrame->SetWidthOverride(IconSize);
        IconFrame->SetHeightOverride(IconSize);
        IconFrame->SetVisibility(ESlateVisibility::HitTestInvisible);
        IconFrame->AddChild(Icon);
        auto* Content=CastChecked<UButtonSlot>(Button->AddChild(IconFrame));
        Content->SetPadding(FMargin(0));
        return Button;
    };
    auto* CharacterIcon=Tree.ConstructWidget<UCanvasPanel>();
    Stroke(*CharacterIcon,{3.5,1},{4,4},2.f);
    Stroke(*CharacterIcon,{1.5,6},{8,4},2.f);
    auto* MenuIcon=Tree.ConstructWidget<UCanvasPanel>();
    for (int32 Line=0; Line<3; ++Line) Stroke(*MenuIcon,{1,2.0+3.0*Line},{9,1},.5f);

    auto* Character=AddShortcut(TEXT("ToolbarEdgeCharacter"),TEXT("Charakterwerte (C)"),CharacterIcon);
    auto* Inventory=AddShortcut(TEXT("ToolbarEdgeInventory"),TEXT("Inventar (I)"),
        Image(TEXT("/Game/UI/Icons/T_LucideLayers.T_LucideLayers")));
    auto* Skills=AddShortcut(TEXT("ToolbarEdgeSkills"),TEXT("Fähigkeiten (K)"),
        Image(TEXT("/Game/UI/Icons/T_LucideSwords.T_LucideSwords")));
    auto* Menu=AddShortcut(TEXT("ToolbarEdgeMenu"),TEXT("Spielmenü"),MenuIcon);
    if (Player)
    {
        Character->OnClicked.AddUniqueDynamic(Player,&ACelestPlayerController::ToggleCharacterStats);
        Inventory->OnClicked.AddUniqueDynamic(Player,&ACelestPlayerController::ToggleInventory);
        Skills->OnClicked.AddUniqueDynamic(Player,&ACelestPlayerController::ToggleSkills);
        Menu->OnClicked.AddUniqueDynamic(Player,&ACelestPlayerController::ToggleMenu);
    }
}
}
void UCelestToolbarWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    // The frame passes hit testing through to interactive slots and controls.
    SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    auto Text = [&](const FString& Value, int32 Font, FLinearColor Color)
    {
        auto* T = WidgetTree->ConstructWidget<UTextBlock>(); T->SetText(FText::FromString(Value));
        T->SetFont(CelestUi::CompactFont(Font)); T->SetColorAndOpacity(Color); return T;
    };
    auto* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(); WidgetTree->RootWidget = Canvas;
    auto* ToolbarRow = WidgetTree->ConstructWidget<UHorizontalBox>();
    auto* Anchor = Canvas->AddChildToCanvas(ToolbarRow);
    Anchor->SetAnchors(FAnchors(.5f, 1));
    Anchor->SetAlignment(FVector2D(.5f, 1));
    Anchor->SetPosition(FVector2D(0, -5 + ToolbarDown));
    Anchor->SetAutoSize(true);
    constexpr float FormationWidth = FormationCardWidth * FormationScale;
    constexpr float FormationGap = 18.f;
    // Balance the formation column so the action slots stay centered.
    auto* LeftSpace = WidgetTree->ConstructWidget<USpacer>();
    LeftSpace->SetSize({FormationWidth + FormationGap, 0});
    ToolbarRow->AddChildToHorizontalBox(LeftSpace);
    auto* Main = WidgetTree->ConstructWidget<UVerticalBox>();
    ToolbarRow->AddChildToHorizontalBox(Main)->SetVerticalAlignment(VAlign_Bottom);
    auto* FormationSpace = WidgetTree->ConstructWidget<USizeBox>();
    FormationSpace->SetWidthOverride(FormationWidth);
    auto* FormationSlot = ToolbarRow->AddChildToHorizontalBox(FormationSpace);
    FormationSlot->SetPadding(FMargin(FormationGap,0,0,ExperienceHeight+StaminaGap+StaminaHeight));
    FormationSlot->SetVerticalAlignment(VAlign_Fill);
    auto* FormationSizer = WidgetTree->ConstructWidget<UScaleBox>();
    FormationSizer->SetStretch(EStretch::UserSpecified);
    FormationSizer->SetUserSpecifiedScale(FormationScale);
    FormationSpace->AddChild(FormationSizer);
    auto* Formation = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("ToolbarFormationCards"));
    CastChecked<UScaleBoxSlot>(FormationSizer->AddChild(Formation))->SetVerticalAlignment(VAlign_Fill);
    BuildFormationCards(*Formation);
    auto* Frame = WidgetTree->ConstructWidget<UBorder>(); Frame->SetPadding(FMargin(14, 12));
    Frame->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("0C1926")).CopyWithNewOpacity(.5f), 8, CelestUi::Color(TEXT("496277"))));
    Frame->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    auto MakeSlot = [&](const FString& Key, const FName Name, float Size) { return MakeCelestSlot(WidgetTree, Name, Size, Key); };
    auto MakeDockSlot=[&](int32 Bar,int32 Index,FName Name,const FString& Key)
    {
        auto* Box=MakeSlot(TEXT(""),Name,48);
        if (GetOwningPlayer())
        {
            Box->ClearChildren(); auto* Cell=CreateWidget<UCelestItemSlotWidget>(GetOwningPlayer()); Cell->TakeWidget(); Cell->Configure(Bar,Index,Key,48); Box->AddChild(Cell);
        }
        return Box;
    };
    DockRow = WidgetTree->ConstructWidget<UHorizontalBox>(); Main->AddChildToVerticalBox(DockRow);
    auto DockFrame = [&]()
    {
        auto* Dock = WidgetTree->ConstructWidget<UBorder>(); Dock->SetPadding(FMargin(12, 8));
        Dock->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("0C1926")).CopyWithNewOpacity(.5f), 6, CelestUi::Color(TEXT("496277"))));
        Dock->SetVisibility(ESlateVisibility::SelfHitTestInvisible); return Dock;
    };
    LeftDock = DockFrame(); LeftDock->Rename(TEXT("ToolbarCompanionDock")); DockRow->AddChildToHorizontalBox(LeftDock);
    auto* PetRow = WidgetTree->ConstructWidget<UHorizontalBox>(); LeftDock->AddChild(PetRow);
    for (int32 Index = 0; Index < 4; ++Index)
        PetRow->AddChildToHorizontalBox(MakeDockSlot(2,Index,*FString::Printf(TEXT("CompanionSlot_%d"),Index),TEXT("")))->SetPadding(FMargin(0, 0, 4, 0));
    ExtraCompanionSlot = MakeDockSlot(2,4,TEXT("CompanionExtraSlot"),TEXT("42")); PetRow->AddChildToHorizontalBox(ExtraCompanionSlot);
    ExtraCompanionSlot->SetRenderOpacity(.4f); ExtraCompanionSlot->SetVisibility(ESlateVisibility::Collapsed);
    DockRow->AddChildToHorizontalBox(WidgetTree->ConstructWidget<USpacer>())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    // Active class skills can be assigned to this dock.
    RightDock = DockFrame(); RightDock->Rename(TEXT("ToolbarClassDock"));
    auto* ExtraRow = WidgetTree->ConstructWidget<UHorizontalBox>(); RightDock->AddChild(ExtraRow);
    for (int32 Index = 0; Index < 4; ++Index)
        ExtraRow->AddChildToHorizontalBox(MakeDockSlot(3,Index,*FString::Printf(TEXT("ClassExtraSlot_%d"),Index),TEXT("")))->SetPadding(FMargin(0, 0, Index == 3 ? 0 : 4, 0));
    DockRow->AddChildToHorizontalBox(RightDock);
    Main->AddChildToVerticalBox(Frame);
    auto* BarRow = WidgetTree->ConstructWidget<UHorizontalBox>(); Frame->AddChild(BarRow);
    auto* Actions = WidgetTree->ConstructWidget<UVerticalBox>(); BarRow->AddChildToHorizontalBox(Actions);
    Actions->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    for (int32 Row = 0; Row < 2; ++Row)
    {
        auto* Line = WidgetTree->ConstructWidget<UHorizontalBox>(); Actions->AddChildToVerticalBox(Line)->SetPadding(FMargin(0, 0, 0, Row ? 0 : 6));
        for (int32 Index = 0; Index < 10; ++Index)
        {
            const FString Key = Row ? FString::FromInt((Index + 1) % 10) : TEXT("F") + FString::FromInt(Index + 1);
            auto* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), *FString::Printf(TEXT("ToolbarSlot_%d_%d"), Row, Index));
            Box->SetWidthOverride(56); Box->SetHeightOverride(56);
            auto* ItemSlot=GetOwningPlayer() ? CreateWidget<UCelestItemSlotWidget>(GetOwningPlayer()) : nullptr;
            if (ItemSlot) { ItemSlot->TakeWidget(); ItemSlot->Configure(Row,Index,Key); Box->AddChild(ItemSlot); }
            else Box->AddChild(MakeSlot(Key,NAME_None,56));
            Line->AddChildToHorizontalBox(Box)->SetPadding(FMargin(0, 0, Index == 9 ? 0 : 6, 0));
        }
    }
    auto* Controls = WidgetTree->ConstructWidget<UVerticalBox>();
    auto* ControlSlot = BarRow->AddChildToHorizontalBox(Controls); ControlSlot->SetPadding(FMargin(8,0,0,0)); ControlSlot->SetVerticalAlignment(VAlign_Fill);
    auto* LockSize = WidgetTree->ConstructWidget<USizeBox>(); LockSize->SetWidthOverride(28); LockSize->SetHeightOverride(28);

    EditingLockButton = WidgetTree->ConstructWidget<UCelestToolbarLockButton>(UCelestToolbarLockButton::StaticClass(), TEXT("ToolbarEditingLock"));
    LockSize->AddChild(EditingLockButton);
    FButtonStyle LockStyle;
    LockStyle.SetNormal(CelestUi::Rounded(CelestUi::Color(TEXT("142737")), 3, CelestUi::Color(TEXT("496277"))));
    LockStyle.SetHovered(CelestUi::Rounded(CelestUi::Color(TEXT("263E4E")), 3, CelestUi::Color(TEXT("E3BD72"))));
    LockStyle.SetPressed(CelestUi::Rounded(CelestUi::Color(TEXT("0C1926")), 3, CelestUi::Color(TEXT("E3BD72"))));
    LockStyle.SetDisabled(CelestUi::Rounded(CelestUi::Color(TEXT("142737")), 3, CelestUi::Color(TEXT("344D60"))));
    LockStyle.SetNormalPadding(FMargin(4)); LockStyle.SetPressedPadding(FMargin(4)); EditingLockButton->SetStyle(LockStyle);
    EditingLockIcon = WidgetTree->ConstructWidget<UCelestToolbarLockIcon>(); EditingLockIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
    EditingLockButton->AddChild(EditingLockIcon);
    EditingLockButton->OnClicked.AddUniqueDynamic(this, &UCelestToolbarWidget::ToggleEditingLocked);
    auto* ModeSize = WidgetTree->ConstructWidget<USizeBox>(); ModeSize->SetWidthOverride(28); ModeSize->SetHeightOverride(28);
    Controls->AddChildToVerticalBox(ModeSize);
    Controls->AddChildToVerticalBox(WidgetTree->ConstructWidget<USpacer>())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    Controls->AddChildToVerticalBox(LockSize);
    Controls->AddChildToVerticalBox(WidgetTree->ConstructWidget<USpacer>())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    DockModeButton = WidgetTree->ConstructWidget<UCelestToolbarLockButton>(UCelestToolbarLockButton::StaticClass(), TEXT("ToolbarDockMode"));
    DockModeButton->SetStyle(LockStyle); ModeSize->AddChild(DockModeButton);
    DockModeIcon = WidgetTree->ConstructWidget<UCelestToolbarDockIcon>(); DockModeIcon->SetVisibility(ESlateVisibility::HitTestInvisible); DockModeButton->AddChild(DockModeIcon);
    DockModeButton->OnClicked.AddUniqueDynamic(this, &UCelestToolbarWidget::CycleDockMode);
    auto* ExpSize = WidgetTree->ConstructWidget<USizeBox>(); ExpSize->SetWidthOverride(28); ExpSize->SetHeightOverride(28);
    Controls->AddChildToVerticalBox(ExpSize);
    ExperienceToggleButton = WidgetTree->ConstructWidget<UCelestToolbarLockButton>(UCelestToolbarLockButton::StaticClass(), TEXT("ToolbarEXPToggle"));
    auto ExpStyle = LockStyle; ExpStyle.SetNormalPadding(FMargin(2)); ExpStyle.SetPressedPadding(FMargin(2));
    ExperienceToggleButton->SetStyle(ExpStyle); ExpSize->AddChild(ExperienceToggleButton);
    ExperienceToggleLabel = Text(TEXT("EXP"), 7, CelestUi::Muted()); ExperienceToggleLabel->SetFont(CelestUi::CompactFont(7,true));
    ExperienceToggleLabel->SetJustification(ETextJustify::Center);
    ExperienceToggleLabel->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* ExpLabelSlot = Cast<UButtonSlot>(ExperienceToggleButton->AddChild(ExperienceToggleLabel));
    ExpLabelSlot->SetHorizontalAlignment(HAlign_Center); ExpLabelSlot->SetVerticalAlignment(VAlign_Center);
    ExperienceToggleButton->OnClicked.AddUniqueDynamic(this, &UCelestToolbarWidget::ToggleExperiencePinned);
    SetEditingLocked(bEditingLocked); RefreshDockMode();
    auto* XPSize = WidgetTree->ConstructWidget<USizeBox>(); XPSize->SetHeightOverride(ExperienceHeight);
    Main->AddChildToVerticalBox(XPSize)->SetPadding(FMargin(8, 0, 8, 0));
    ExperienceHoverArea = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ToolbarXPHoverArea"));
    ExperienceHoverArea->SetPadding(FMargin(0)); ExperienceHoverArea->SetBrushColor(FLinearColor::Transparent);
    ExperienceHoverArea->SetVerticalAlignment(VAlign_Center); ExperienceHoverArea->SetVisibility(ESlateVisibility::Visible); XPSize->AddChild(ExperienceHoverArea);
    auto* XPLine = WidgetTree->ConstructWidget<USizeBox>(); XPLine->SetHeightOverride(5); ExperienceHoverArea->AddChild(XPLine);
    auto* XP = WidgetTree->ConstructWidget<UHorizontalBox>(); XP->SetVisibility(ESlateVisibility::HitTestInvisible); XPLine->AddChild(XP);
    FProgressBarStyle XPStyle;
    XPStyle.SetBackgroundImage(CelestUi::Rounded(CelestUi::Color(TEXT("167A70")).CopyWithNewOpacity(.35f), 2, CelestUi::Color(TEXT("14584F")), 1));
    XPStyle.SetFillImage(CelestUi::Rounded(FLinearColor::White, 2, FLinearColor::Transparent, 0));
    for (int32 Index = 0; Index < 10; ++Index)
    {
        auto* Segment = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), *FString::Printf(TEXT("ToolbarXP_%d"), Index));
        Segment->SetWidgetStyle(XPStyle); Segment->SetFillColorAndOpacity(CelestUi::Experience()); Segment->SetPercent(0);
        auto* SegmentSlot = XP->AddChildToHorizontalBox(Segment); SegmentSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        SegmentSlot->SetPadding(FMargin(0, 0, Index == 9 ? 0 : 3, 0)); ExperienceSegments.Add(Segment);
    }
    ExperienceLabel = Text(TEXT("—"), 11, CelestUi::Ink());
    ExperienceReadout = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ToolbarXPReadout")); ExperienceReadout->SetPadding(FMargin(8, 5));
    ExperienceReadout->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("142737")).CopyWithNewOpacity(.96f), 4, CelestUi::Experience().CopyWithNewOpacity(.5f), 1));
    ExperienceReadout->AddChild(ExperienceLabel);
    auto* ReadoutSlot = Canvas->AddChildToCanvas(ExperienceReadout); ReadoutSlot->SetAnchors(FAnchors(.5f, 1));
    ReadoutSlot->SetAlignment(FVector2D(.5f, 1)); ReadoutSlot->SetPosition(FVector2D(0, -25 + ToolbarDown)); ReadoutSlot->SetAutoSize(true); ReadoutSlot->SetZOrder(10);
    RefreshExperienceVisibility();
    StaminaArea=WidgetTree->ConstructWidget<USizeBox>(); StaminaArea->SetHeightOverride(StaminaHeight);
    Main->AddChildToVerticalBox(StaminaArea)->SetPadding(FMargin(0,StaminaGap,0,0));
    StaminaBar=WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(),TEXT("ToolbarStamina"));
    StaminaBar->SetWidgetStyle(XPStyle); StaminaBar->SetFillColorAndOpacity(CelestUi::Stamina()); StaminaArea->AddChild(StaminaBar);
    BuildEdgeToolbar(*WidgetTree,*Canvas,GetOwningPlayer<ACelestPlayerController>());
    Refresh();
}
void UCelestToolbarWidget::BindState(ACelestPlayerState* NewState)
{
    if (State.Get() != NewState) bSettingsLoaded = false;
    if (State.IsValid()) State->StatsChanged.Remove(ChangeHandle);
    State = NewState; ChangeHandle.Reset();
    if (State.IsValid()) ChangeHandle = State->StatsChanged.AddUObject(this, &UCelestToolbarWidget::Refresh);
    Refresh();
}
void UCelestToolbarWidget::ToggleEditingLocked() { SetEditingLocked(!bEditingLocked); }
void UCelestToolbarWidget::CycleDockMode()
{
    if (bEditingLocked) return;
    DockMode = (DockMode + 1) % 4;
    RefreshDockMode();
    SendSettings();
}
void UCelestToolbarWidget::RefreshDockMode()
{
    if (!DockRow || !DockModeIcon) return;
    DockRow->SetVisibility(DockMode == 0 ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
    LeftDock->SetVisibility(DockMode == 1 || DockMode == 2 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Hidden);
    RightDock->SetVisibility(DockMode == 2 || DockMode == 3 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Hidden);
    DockModeIcon->Mode = DockMode; DockModeIcon->InvalidateLayoutAndVolatility();
    const TCHAR* Labels[] = {TEXT("Keine Zusatzleisten → nur links"), TEXT("Nur links → beide Zusatzleisten"), TEXT("Beide Zusatzleisten → nur rechts"), TEXT("Nur rechts → keine Zusatzleisten")};
    DockModeButton->SetToolTipText(FText::FromString(Labels[DockMode]));
    RefreshExperienceVisibility();
}
void UCelestToolbarWidget::ToggleExperiencePinned()
{
    bExperiencePinned = !bExperiencePinned;
    RefreshExperienceVisibility();
}
void UCelestToolbarWidget::RefreshExperienceVisibility()
{
    if (ExperienceToggleLabel) ExperienceToggleLabel->SetColorAndOpacity(bExperiencePinned ? CelestUi::Experience() : CelestUi::Muted());
    const FText Tooltip = FText::FromString(bExperiencePinned ?
        TEXT("EXP dauerhaft eingeblendet – auf Hover-Anzeige wechseln") : TEXT("EXP-Fortschritt dauerhaft einblenden"));
    // Replacing the tooltip during mouse motion restarts Slate's hover popup.
    if (ExperienceToggleButton && !ExperienceToggleButton->GetToolTipText().EqualTo(Tooltip)) ExperienceToggleButton->SetToolTipText(Tooltip);
    if (!ExperienceReadout) return;
    ExperienceReadout->SetVisibility(bExperiencePinned || bExperienceHovered ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    // Keep the pinned readout inside the gap between the optional docks, above F6.
    // A fifth companion slot shifts that gap half a slot to the right.
    if (ExperienceLabel)
    {
        ExperienceLabel->SetJustification(ETextJustify::Center);
        ExperienceLabel->SetAutoWrapText(false);
        ExperienceLabel->SetWrapTextAt(0.f);
    }
    if (auto* Position = Cast<UCanvasPanelSlot>(ExperienceReadout->Slot))
    {
        const bool ExtraSlot = ExtraCompanionSlot && ExtraCompanionSlot->GetVisibility() != ESlateVisibility::Collapsed;
        Position->SetPosition(FVector2D(bExperiencePinned && ExtraSlot ? 26.f : 0.f, (bExperiencePinned ? -161.f : -25.f) + ToolbarDown));
    }
}
bool UCelestToolbarWidget::CanAssignToBar(ECelestToolbarBar Bar, ECelestToolbarEntryKind Entry) const
{
    if (bEditingLocked) return false;
    switch (Bar)
    {
    case ECelestToolbarBar::Skills: return Entry == ECelestToolbarEntryKind::Skill || Entry == ECelestToolbarEntryKind::SpecialSkill;
    case ECelestToolbarBar::ItemsAndSkills: return Entry == ECelestToolbarEntryKind::Skill || Entry == ECelestToolbarEntryKind::SpecialSkill || Entry == ECelestToolbarEntryKind::Item;
    case ECelestToolbarBar::LeftSpecialSkills: return Entry == ECelestToolbarEntryKind::SpecialSkill;
    case ECelestToolbarBar::RightSpecialSkills: return Entry == ECelestToolbarEntryKind::Skill || Entry == ECelestToolbarEntryKind::SpecialSkill;
    default: return false;
    }
}
void UCelestToolbarWidget::SetEditingLocked(bool bLocked)
{
    bEditingLocked = bLocked;
    if (DockModeButton) DockModeButton->SetIsEnabled(!bLocked);
    if (EditingLockIcon) { EditingLockIcon->bLocked = bLocked; EditingLockIcon->InvalidateLayoutAndVolatility(); }
    if (EditingLockButton) EditingLockButton->SetToolTipText(FText::FromString(bLocked ?
        TEXT("Hotkey-Leiste gesperrt – zum Bearbeiten entsperren") : TEXT("Hotkey-Leiste entsperrt – zum Sperren klicken")));
    SendSettings();
}
void UCelestToolbarWidget::SendSettings()
{
    if (!bSettingsLoaded) return;
    if (auto* PC = Cast<ACelestPlayerController>(GetOwningPlayer())) PC->ServerSetToolbarSettings(DockMode, bEditingLocked);
}
void UCelestToolbarWidget::NativeConstruct()
{
    Super::NativeConstruct();
    for (int32 SlotIndex=0; SlotIndex<CelestCompanions::FormationCapacity; ++SlotIndex)
    {
        auto* Button=GetWidgetFromName(FName(*FString::Printf(TEXT("HudFormationButton%d"),SlotIndex)));
        Button->TakeWidget()->SetOnMouseDoubleClick(FPointerEventHandler::CreateWeakLambda(this,
            [this,SlotIndex](const FGeometry&,const FPointerEvent& Event)
            {
                if (Event.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
                if (auto* PC=GetOwningPlayer<ACelestPlayerController>()) PC->OpenCompanionFormation(SlotIndex);
                return FReply::Handled();
            }));
    }
    if (auto* PC=GetOwningPlayer()) BindState(PC->GetPlayerState<ACelestPlayerState>());
}
void UCelestToolbarWidget::NativeDestruct()
{ if (State.IsValid()) State->StatsChanged.Remove(ChangeHandle); ChangeHandle.Reset(); Super::NativeDestruct(); }
void UCelestToolbarWidget::BuildFormationCards(UVerticalBox& Formation)
{
    auto* WolfPortrait=LoadObject<UTexture2D>(nullptr,
        TEXT("/Game/UI/Icons/Inventory/T_CompanionGrayWolf.T_CompanionGrayWolf"),nullptr,LOAD_NoWarn);
    for (int32 SlotIndex=0; SlotIndex<CelestCompanions::FormationCapacity; ++SlotIndex)
    {
        auto* FormationCell=WidgetTree->ConstructWidget<USizeBox>();
        FormationCell->SetWidthOverride(FormationCardWidth);
        FormationCell->SetMinDesiredHeight(62.f);
        Formation.AddChildToVerticalBox(FormationCell);
        auto* FormationButton=WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(),
            FName(*FString::Printf(TEXT("HudFormationButton%d"),SlotIndex)));
        auto* CardOverlay=WidgetTree->ConstructWidget<UOverlay>();FormationCell->AddChild(CardOverlay);
        auto* ButtonSlot=CardOverlay->AddChildToOverlay(FormationButton);ButtonSlot->SetHorizontalAlignment(HAlign_Fill);ButtonSlot->SetVerticalAlignment(VAlign_Fill);
        auto* FormationContent=WidgetTree->ConstructWidget<UVerticalBox>();
        FormationContent->SetVisibility(ESlateVisibility::HitTestInvisible);
        auto* ContentSlot=CastChecked<UButtonSlot>(FormationButton->AddChild(FormationContent));
        ContentSlot->SetPadding(FMargin(0));
        ContentSlot->SetHorizontalAlignment(HAlign_Fill);
        auto* PortraitBox=WidgetTree->ConstructWidget<USizeBox>();
        PortraitBox->SetWidthOverride(43.f);
        PortraitBox->SetHeightOverride(43.f);
        auto* PortraitSlot=FormationContent->AddChildToVerticalBox(PortraitBox);
        PortraitSlot->SetHorizontalAlignment(HAlign_Center);
        PortraitSlot->SetPadding(FMargin(0,0,0,2.f));
        auto* Portrait=WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(),
            FName(*FString::Printf(TEXT("HudFormationPortrait%d"),SlotIndex)));
        Portrait->SetBrushFromTexture(WolfPortrait);
        PortraitBox->AddChild(Portrait);
        auto* FormationLabel=WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),
            FName(*FString::Printf(TEXT("HudFormationLabel%d"),SlotIndex)));
        FormationLabel->SetFont(CelestUi::CompactFont(9,true));
        FormationLabel->SetColorAndOpacity(CelestUi::Ink());
        FormationLabel->SetJustification(ETextJustify::Center);
        FormationLabel->SetWrapTextAt(FormationCardWidth - 2.f * FormationCardSidePadding);
        FormationLabel->SetWrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping);
        FormationContent->AddChildToVerticalBox(FormationLabel);
        auto* BadgeSize=WidgetTree->ConstructWidget<USizeBox>();
        BadgeSize->SetWidthOverride(18.f);
        BadgeSize->SetHeightOverride(18.f);
        BadgeSize->SetVisibility(ESlateVisibility::HitTestInvisible);
        auto* BadgeSlot=CardOverlay->AddChildToOverlay(BadgeSize);
        BadgeSlot->SetHorizontalAlignment(HAlign_Right);
        BadgeSlot->SetVerticalAlignment(VAlign_Top);
        BadgeSlot->SetPadding(FMargin(0,2,2,0));
        auto* Badge=WidgetTree->ConstructWidget<UBorder>();Badge->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("09131F")),9.f,CelestUi::Color(TEXT("A6BBC8")),1));Badge->SetPadding(FMargin(0));Badge->SetHorizontalAlignment(HAlign_Center);Badge->SetVerticalAlignment(VAlign_Center);BadgeSize->AddChild(Badge);
        auto* Level=WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),FName(*FString::Printf(TEXT("HudFormationLevel%d"),SlotIndex)));
        Level->SetFont(CelestUi::CompactFont(9,true));Level->SetColorAndOpacity(CelestUi::Ink());Level->SetJustification(ETextJustify::Center);Badge->AddChild(Level);
        if (SlotIndex==0) FormationButton->OnClicked.AddDynamic(this,&UCelestToolbarWidget::SelectFirstFormationCard);
        if (SlotIndex==1) FormationButton->OnClicked.AddDynamic(this,&UCelestToolbarWidget::SelectSecondFormationCard);
        if (SlotIndex==2) FormationButton->OnClicked.AddDynamic(this,&UCelestToolbarWidget::SelectThirdFormationCard);

    }
}

void UCelestToolbarWidget::SelectFormationCard(int32 SlotIndex)
{
    if (auto* PC=GetOwningPlayer<ACelestPlayerController>()) PC->SelectCompanionSlot(SlotIndex);
}

void UCelestToolbarWidget::RefreshFormationCards()
{
    const auto* PC=GetOwningPlayer<ACelestPlayerController>();
    const bool bReady=PC && State.IsValid() && State->bCharacterLoaded;
    int32 VisibleCards=0;
    for (int32 SlotIndex=0; SlotIndex<CelestCompanions::FormationCapacity; ++SlotIndex)
    {
        const auto* Pet=bReady ? State->Progress.Companions.FindByPredicate([SlotIndex](const auto& Entry)
            {return Entry.FormationSlot==SlotIndex;}) : nullptr;
        const auto* Data=Pet ? CelestCompanions::Definition(Pet->Variant) : nullptr;
        auto* FormationButton=CastChecked<UButton>(WidgetTree->FindWidget(FName(*FString::Printf(TEXT("HudFormationButton%d"),SlotIndex))));
        auto* Card=FormationButton->GetParent()->GetParent();
        Card->SetVisibility(Data ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
        if (!Data) continue;
        CastChecked<UVerticalBoxSlot>(Card->Slot)->SetPadding(FMargin(0,VisibleCards>0 ? FormationCardGap : 0,0,0));
        ++VisibleCards;

        const auto Color=CelestUi::Color(PC->GetCompanionSelection()==SlotIndex ? TEXT("D8B77D") : TEXT("344D60"));
        auto Style=CelestUi::Button(false);
        const FMargin CardPadding(FormationCardSidePadding,2);
        Style.SetNormalPadding(CardPadding).SetPressedPadding(CardPadding);
        const auto Brush=CelestUi::Rounded(CelestUi::Color(TEXT("152A3A")),4,Color);
        Style.SetNormal(Brush).SetHovered(Brush).SetPressed(Brush);
        FormationButton->SetStyle(Style);
        auto* FormationLabel=CastChecked<UTextBlock>(WidgetTree->FindWidget(FName(*FString::Printf(TEXT("HudFormationLabel%d"),SlotIndex))));
        const FText FormationName=FText::FromString(CelestCompanions::DisplayName(*Pet));
        FormationLabel->SetText(FormationName);
        auto* Level=CastChecked<UTextBlock>(WidgetTree->FindWidget(FName(*FString::Printf(TEXT("HudFormationLevel%d"),SlotIndex))));
        Level->SetText(FText::AsNumber(Pet->Level));
        auto* Portrait=CastChecked<UImage>(WidgetTree->FindWidget(FName(*FString::Printf(TEXT("HudFormationPortrait%d"),SlotIndex))));
        FSlateBrush PetBrush;
        const bool HasPortrait=CelestItemIconBrush(CelestCompanions::PortraitSource(*Pet),PetBrush);
        Portrait->SetBrush(HasPortrait?PetBrush:FSlateBrush());
        Portrait->SetVisibility(HasPortrait?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden);
    }
    auto* Column=GetWidgetFromName(TEXT("ToolbarFormationCards"));
    if (auto Slate=StaticCastSharedPtr<SVerticalBox>(Column->GetCachedWidget()))
    {
        for (int32 SlotIndex=0; SlotIndex<CelestCompanions::FormationCapacity; ++SlotIndex)
        {
            auto& CardSlot=Slate->GetSlot(SlotIndex);
            if (VisibleCards==CelestCompanions::FormationCapacity) CardSlot.SetFillContentHeight(1.f,0.f);
            else CardSlot.SetAutoHeight();
        }
    }
}

void UCelestToolbarWidget::Refresh()
{
    if (!ExperienceLabel) return;
    RefreshFormationCards();
    // Apply admission settings once. Later stat replication must not undo local clicks
    // while their reliable RPC is still travelling to the Dedicated Server.
    if (!bSettingsLoaded && State.IsValid() && State->bCharacterLoaded)
    {
        DockMode = FMath::Clamp(State->Progress.ToolbarSettings.Mode, 0, 3);
        SetEditingLocked(State->Progress.ToolbarSettings.bIsLocked);
        RefreshDockMode(); bSettingsLoaded = true;
    }
    const bool Ready = State.IsValid() && State->bCharacterLoaded && State->Stats.Revision > 0;
    if(StaminaBar)
    {
        const bool Available=Ready && State->Stamina.bReady && State->Stamina.Maximum>0;
        StaminaBar->SetPercent(Available?State->Stamina.Current/State->Stamina.Maximum:0);
        StaminaArea->SetVisibility(Available && State->Stamina.Current<State->Stamina.Maximum-1e-6?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden);
    }
    const double Progress = Ready ? (State->Stats.NeededExperience > 0 ? FMath::Clamp(static_cast<double>(State->Progress.Experience) / State->Stats.NeededExperience, 0., 1.) : 1.) : 0.;
    for (int32 Index = 0; Index < ExperienceSegments.Num(); ++Index) ExperienceSegments[Index]->SetPercent(SegmentFill(Progress, Index));
    ExperienceLabel->SetText(FText::FromString(!Ready ? TEXT("—") : FString::Printf(TEXT("%.2f\u00a0%%"), Progress * 100)));
    const bool Extra = Ready && State->Skills.ContainsByPredicate([](const auto& Skill) { return Skill.MinimumCharacterLevel == 42 && (Skill.Number == 226 || Skill.Number == 244); });
    ExtraCompanionSlot->SetVisibility(Extra ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
    ExtraCompanionSlot->SetRenderOpacity(Ready && State->Progress.Level >= 42 ? 1.f : .4f);
    RefreshExperienceVisibility();
}

void UCelestToolbarWidget::NativeOnMouseEnter(const FGeometry& Geometry, const FPointerEvent& Event)
{
    Super::NativeOnMouseEnter(Geometry, Event);
    UpdateExperienceHover(Event);
}
FReply UCelestToolbarWidget::NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
    UpdateExperienceHover(Event);
    return FReply::Unhandled();
}
void UCelestToolbarWidget::NativeOnMouseLeave(const FPointerEvent& Event)
{
    Super::NativeOnMouseLeave(Event);
    bExperienceHovered = false;
    RefreshExperienceVisibility();
}
void UCelestToolbarWidget::UpdateExperienceHover(const FPointerEvent& Event)
{
    if (!ExperienceHoverArea || !ExperienceReadout) return;
    const bool Hovered = ExperienceHoverArea->GetCachedGeometry().IsUnderLocation(Event.GetScreenSpacePosition());
    if (bExperienceHovered == Hovered) return;
    bExperienceHovered = Hovered;
    RefreshExperienceVisibility();
}
