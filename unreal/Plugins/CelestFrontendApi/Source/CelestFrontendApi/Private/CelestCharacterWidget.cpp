#include "CelestCharacterWidget.h"
#include "CelestClassIdentity.h"
#include "CelestPlayerState.h"
#include "CelestCloseButton.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "CelestPlayerController.h"
#include "CelestCharacterHudLayout.h"
#include "CelestClassEmblems.h"
#include "CelestBuffStrip.h"
#include "CelestBuffTooltip.h"
#include "CelestCompanionActor.h"
#include "CelestCompanionState.h"
#include "CelestSkillIcons.h"
#include "EngineUtils.h"
#include "Components/Image.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "GameFramework/GameStateBase.h"
#include "TimerManager.h"
namespace
{
    constexpr int32 CompanionBuffNumbers[] = {75,150};
    FString N(double Value) { FNumberFormattingOptions Format; Format.SetMaximumFractionalDigits(2); return FText::AsNumber(Value, &Format).ToString(); }
    float Fraction(double Current, double Max) { return Max > 0 ? static_cast<float>(FMath::Clamp(Current / Max, 0.0, 1.0)) : 0; }
}
void UCelestCharacterWidget::NativeOnInitialized()
{
    SetIsFocusable(true);
    Super::NativeOnInitialized();
    if (!Detailed())
    {
        // The saved Blueprint already owns named controls. Reconstructing controls
        // with those names in the same tree can leave the displayed Slate widgets
        // detached from the controls receiving stat events. Use a fresh tree and
        // discard cached Slate resources before creating the runtime HUD.
        ReleaseSlateResources(true);
        WidgetTree = NewObject<UWidgetTree>(this, TEXT("CelestRuntimeHUDTree"));
        BuildCelestCharacterHud(WidgetTree);
        BuildCompanionCards();
        SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        Title = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("Title")));
        HUDLevel=Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("HUDLevel")));
        ClassEmblem=Cast<UImage>(WidgetTree->FindWidget(TEXT("ClassEmblem")));
        HPText = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("HPText"))); MPText = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("MPText")));
        HPBar = Cast<UProgressBar>(WidgetTree->FindWidget(TEXT("HPBar"))); MPBar = Cast<UProgressBar>(WidgetTree->FindWidget(TEXT("MPBar")));
    }
    if (Detailed() && !ShowSkills()) { BuildStatusPanel(); return; }
    // A Blueprint subclass may supply its own tree and read GetCharacterState in the change event.
    if (WidgetTree->RootWidget)
    {
        if (CloseButton) CloseButton->OnClicked.AddDynamic(this, &UCelestCharacterWidget::Close);
        if (!Detailed())
        {
            // Apply shared typography to the saved HUD Blueprint as well as the native fallback.
            if (Title) Title->SetFont(CelestUi::Font(14));
            if (HPText) HPText->SetFont(CelestUi::Font(11));
            if (MPText) MPText->SetFont(CelestUi::Font(11));
            if (XPText) XPText->SetVisibility(ESlateVisibility::Collapsed);
            if (XPBar) XPBar->SetVisibility(ESlateVisibility::Collapsed);
            SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        }
        return;
    }
    auto* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(); WidgetTree->RootWidget = Canvas;
    auto* Box = WidgetTree->ConstructWidget<USizeBox>(); Box->SetWidthOverride(Detailed() ? 570 : 330);
    if (Detailed()) Box->SetHeightOverride(680);
    auto* PanelSlot = Canvas->AddChildToCanvas(Box); PanelSlot->SetAutoSize(true);
    if (Detailed()) { PanelSlot->SetAnchors(FAnchors(0.5f)); PanelSlot->SetAlignment(FVector2D(0.5f)); }
    else PanelSlot->SetPosition(FVector2D(24, 24));
    auto* Border = WidgetTree->ConstructWidget<UBorder>(); Border->SetPadding(FMargin(18));
    Border->SetBrushColor(FLinearColor(0.025f, 0.04f, 0.065f, 0.94f)); Box->AddChild(Border);
    auto* Column = WidgetTree->ConstructWidget<UVerticalBox>(); Border->AddChild(Column);
    auto Text = [this, Column]() { auto* T = WidgetTree->ConstructWidget<UTextBlock>(); T->SetFont(CelestUi::Font()); T->SetAutoWrapText(true); Column->AddChildToVerticalBox(T)->SetPadding(FMargin(0, 3)); return T; };
    auto Bar = [this, Column](FLinearColor Color) { auto* B = WidgetTree->ConstructWidget<UProgressBar>(); B->SetFillColorAndOpacity(Color); Column->AddChildToVerticalBox(B)->SetPadding(FMargin(0, 2)); return B; };
    Title = Text(); Title->SetFont(CelestUi::HeadingFont()); HPText = Text(); HPBar = Bar(FLinearColor(0.65f, 0.08f, 0.1f));
    MPText = Text(); MPBar = Bar(FLinearColor(0.08f, 0.25f, 0.8f));
    XPText = Text(); XPBar = Bar(FLinearColor(0.6f, 0.45f, 0.1f));
    if (Detailed())
    {
        auto* Scroll = WidgetTree->ConstructWidget<UScrollBox>(); Column->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        Values = WidgetTree->ConstructWidget<UTextBlock>(); Values->SetFont(CelestUi::Font()); Values->SetAutoWrapText(true); Scroll->AddChild(Values);
        auto* Button = WidgetTree->ConstructWidget<UButton>(); auto* Label = WidgetTree->ConstructWidget<UTextBlock>();
        Label->SetText(FText::FromString(ShowSkills() ? TEXT("Schliessen (K)") : TEXT("Schliessen (C)"))); Label->SetFont(CelestUi::Font()); Label->SetColorAndOpacity(FSlateColor(FLinearColor::Black));
        Button->AddChild(Label); Column->AddChildToVerticalBox(Button)->SetPadding(FMargin(0, 10, 0, 0)); Button->OnClicked.AddDynamic(this, &UCelestCharacterWidget::Close);
    }
    else { XPText->SetVisibility(ESlateVisibility::Collapsed); XPBar->SetVisibility(ESlateVisibility::Collapsed); SetVisibility(ESlateVisibility::HitTestInvisible); }
}

void UCelestCharacterWidget::BuildStatusPanel()
{
    // Replace the legacy saved Blueprint layout as well as the native fallback.
    HPText = nullptr; MPText = nullptr; XPText = nullptr; Values = nullptr;
    HPBar = nullptr; MPBar = nullptr; XPBar = nullptr;
    StatLabels.Reset();
    auto* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(); WidgetTree->RootWidget = Canvas;
    auto* Size = WidgetTree->ConstructWidget<USizeBox>(); Size->SetWidthOverride(684);
    auto* Anchor = Canvas->AddChildToCanvas(Size); Anchor->SetAnchors(FAnchors(.5f,CelestUi::InventoryWindowTopAnchor));
    Anchor->SetAlignment(FVector2D(.5f,0)); Anchor->SetAutoSize(true);
    auto* Panel = WidgetTree->ConstructWidget<UBorder>(); Panel->SetBrush(CelestUi::Panel());
    Panel->SetPadding(FMargin(24,20)); Size->AddChild(Panel);
    auto* Column = WidgetTree->ConstructWidget<UVerticalBox>(); Panel->AddChild(Column);
    auto MakeText = [this](const FString& Text, const FSlateFontInfo& Font, FLinearColor Color)
    {
        auto* Label = WidgetTree->ConstructWidget<UTextBlock>(); Label->SetText(FText::FromString(Text));
        Label->SetFont(Font); Label->SetColorAndOpacity(Color); return Label;
    };
    auto* Header = WidgetTree->ConstructWidget<UHorizontalBox>();
    Column->AddChildToVerticalBox(Header)->SetPadding(FMargin(0,0,0,10));
    Title = MakeText(TEXT("Charakterwerte"),CelestUi::EventFont(17),CelestUi::Ink());
    auto* TitleSlot = Header->AddChildToHorizontalBox(Title); TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); TitleSlot->SetVerticalAlignment(VAlign_Center);
    auto* CloseSize = WidgetTree->ConstructWidget<USizeBox>(); CloseSize->SetWidthOverride(28); CloseSize->SetHeightOverride(28);
    Header->AddChildToHorizontalBox(CloseSize)->SetVerticalAlignment(VAlign_Center);
    CloseButton = WidgetTree->ConstructWidget<UCelestCloseButton>(); CloseSize->AddChild(CloseButton);
    CloseButton->SetToolTipText(FText::FromString(TEXT("Charakterwerte schließen (C)")));
    CloseButton->OnClicked.AddUniqueDynamic(this,&UCelestCharacterWidget::Close);
    auto Line = [this](UHorizontalBox* Row)
    {
        auto* Height = WidgetTree->ConstructWidget<USizeBox>(); Height->SetHeightOverride(1);
        auto* Slot = Row->AddChildToHorizontalBox(Height); Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); Slot->SetVerticalAlignment(VAlign_Center);
        auto* Rule = WidgetTree->ConstructWidget<UBorder>(); Rule->SetPadding(FMargin(0));
        Rule->SetBrushColor(CelestUi::Color(TEXT("344D60"))); Height->AddChild(Rule);
    };
    auto Section = [&](const TCHAR* Name)
    {
        auto* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
        Column->AddChildToVerticalBox(Row)->SetPadding(FMargin(0,10,0,9));
        Line(Row);
        auto* Label = MakeText(Name,CelestUi::Font(15),CelestUi::Color(TEXT("D8B77D")));
        Row->AddChildToHorizontalBox(Label)->SetPadding(FMargin(16,0)); Line(Row);
    };
    auto Pair = [&](const TCHAR* LeftKey,const TCHAR* LeftName,const TCHAR* RightKey,const TCHAR* RightName)
    {
        auto* Row = WidgetTree->ConstructWidget<UHorizontalBox>(); Column->AddChildToVerticalBox(Row)->SetPadding(FMargin(0,5));
        auto Cell = [&](const TCHAR* Key,const TCHAR* Name,bool Right)
        {
            auto* CellBox = WidgetTree->ConstructWidget<UHorizontalBox>(); auto* CellSlot = Row->AddChildToHorizontalBox(CellBox);
            CellSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); CellSlot->SetPadding(Right?FMargin(20,0,0,0):FMargin(0,0,20,0));
            if (!Key) return;
            auto* Label = MakeText(Name,CelestUi::Font(13),CelestUi::Muted());
            auto* LabelSlot = CellBox->AddChildToHorizontalBox(Label); LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); LabelSlot->SetVerticalAlignment(VAlign_Center);
            auto* Value = MakeText(TEXT("—"),CelestUi::Font(13),CelestUi::Ink());
            Value->SetJustification(ETextJustify::Right); CellBox->AddChildToHorizontalBox(Value)->SetVerticalAlignment(VAlign_Center);
            StatLabels.Add(Key,Value);
        };
        Cell(LeftKey,LeftName,false); Cell(RightKey,RightName,true);
    };
    Section(TEXT("Ressourcen"));
    Pair(TEXT("maxHealth"),TEXT("Max Leben"),TEXT("maxMana"),TEXT("Max Mana"));
    Pair(TEXT("healthRegen"),TEXT("Lebensregeneration"),TEXT("manaRegen"),TEXT("Manaregeneration"));
    Section(TEXT("Attribute"));
    Pair(TEXT("strength"),TEXT("Stärke"),TEXT("vitality"),TEXT("Vitalität"));
    Pair(TEXT("intelligence"),TEXT("Intelligenz"),TEXT("wisdom"),TEXT("Willenskraft"));
    Pair(TEXT("dexterity"),TEXT("Geschick"),TEXT("agility"),TEXT("Agilität"));
    Pair(TEXT("luck"),TEXT("Glück"),nullptr,nullptr);
    Section(TEXT("Kampfwerte"));
    Pair(TEXT("physicalAttack"),TEXT("Physischer Angriff"),TEXT("magicalAttack"),TEXT("Magischer Angriff"));
    Pair(TEXT("physicalDefense"),TEXT("Physische Verteidigung"),TEXT("magicalDefense"),TEXT("Magische Verteidigung"));
    Pair(TEXT("attackSpeed"),TEXT("Angriffstempo"),TEXT("movementSpeed"),TEXT("Bewegungstempo"));
    Pair(TEXT("accuracy"),TEXT("Trefferchance"),TEXT("dodge"),TEXT("Ausweichen"));
    Pair(TEXT("critChanceRating"),TEXT("Kritische Trefferchance"),TEXT("criticalDamageBonus"),TEXT("Kritischer Schaden"));
    Pair(TEXT("penetration"),TEXT("Durchdringung"),TEXT("block"),TEXT("Block"));
    Pair(TEXT("maxStamina"),TEXT("Max Ausdauer"),nullptr,nullptr);
}
void UCelestCharacterWidget::RefreshStatusPanel()
{
    if (StatLabels.IsEmpty()) return;
    const bool Ready = State.IsValid() && State->bCharacterLoaded && State->Stats.Revision > 0;
    for (auto& Entry : StatLabels)
    {
        const FCelestStatValue* Value = Ready ? State->Stats.Values.FindByPredicate([&](const FCelestStatValue& V){ return V.Key == Entry.Key; }) : nullptr;
        FString Text = TEXT("—");
        if (Value && Value->bKnown)
        {
            const bool Percent = Entry.Key == TEXT("attackSpeed") || Entry.Key == TEXT("movementSpeed") || Entry.Key == TEXT("criticalDamageBonus");
            // Stamina is stored as a normalized pool; present one full pool as 100 units.
            const double Scale = Percent || Entry.Key == TEXT("maxStamina") ? 100.0 : 1.0;
            Text = N(State->CombatStat(FName(*Entry.Key)) * Scale) + (Percent ? TEXT(" %") : TEXT(""));
        }
        Entry.Value->SetText(FText::FromString(Text));
    }
}

void UCelestCharacterWidget::BuildCompanionCards()
{
    CompanionBuffTooltips.Reset();
    auto* Cards=CastChecked<UVerticalBox>(WidgetTree->FindWidget(TEXT("HudCompanionCards")));
    auto* Row=WidgetTree->ConstructWidget<UHorizontalBox>();
    Cards->AddChildToVerticalBox(Row)->SetPadding(FMargin(0,0,0,4));
    for (int32 SlotIndex=0; SlotIndex<CelestCompanions::FormationCapacity; ++SlotIndex)
    {
        auto* Cell=WidgetTree->ConstructWidget<USizeBox>();
        Cell->SetMinDesiredHeight(36);
        auto* CellSlot=Row->AddChildToHorizontalBox(Cell);
        CellSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

        const FName ButtonName(*FString::Printf(TEXT("HudCompanionButton%d"),SlotIndex));
        auto* Button=WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(),ButtonName);
        Cell->AddChild(Button);
        Button->SetToolTipText(FText::FromString(TEXT("Begleiter fokussieren (B)")));
        auto* Content=WidgetTree->ConstructWidget<UVerticalBox>();
        Content->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        auto* ContentSlot=CastChecked<UButtonSlot>(Button->AddChild(Content));
        ContentSlot->SetHorizontalAlignment(HAlign_Fill);ContentSlot->SetVerticalAlignment(VAlign_Fill);
        ContentSlot->SetPadding(FMargin(6,3));
        if (SlotIndex==0) Button->OnClicked.AddDynamic(this,&UCelestCharacterWidget::SelectFirstCompanion);
        if (SlotIndex==1) Button->OnClicked.AddDynamic(this,&UCelestCharacterWidget::SelectSecondCompanion);
        if (SlotIndex==2) Button->OnClicked.AddDynamic(this,&UCelestCharacterWidget::SelectThirdCompanion);

        const FName TitleName(*FString::Printf(TEXT("HudCompanionName%d"),SlotIndex));
        auto* Name=WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),TitleName);
        Name->SetFont(CelestUi::CompactFont(11,true));
        Name->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
        Name->SetColorAndOpacity(CelestUi::Ink());
        Content->AddChildToVerticalBox(Name);

        auto* Track=WidgetTree->ConstructWidget<USizeBox>();
        Track->SetHeightOverride(12);
        Content->AddChildToVerticalBox(Track)->SetHorizontalAlignment(HAlign_Fill);
        auto* Layer=WidgetTree->ConstructWidget<UOverlay>();
        Track->AddChild(Layer);
        const FName BarName(*FString::Printf(TEXT("HudCompanionHealth%d"),SlotIndex));
        auto* Bar=WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(),BarName);
        FProgressBarStyle Style;
        Style.SetBackgroundImage(CelestUi::Rounded(CelestUi::Color(TEXT("09131F")),3,FLinearColor::Transparent,0));
        Style.SetFillImage(CelestUi::Rounded(CelestUi::Color(TEXT("BE3B4C")),3,FLinearColor::Transparent,0));
        Bar->SetWidgetStyle(Style);
        Bar->SetFillColorAndOpacity(FLinearColor::White);
        auto* BarSlot=Layer->AddChildToOverlay(Bar);
        BarSlot->SetHorizontalAlignment(HAlign_Fill);
        BarSlot->SetVerticalAlignment(VAlign_Fill);
        const FName StatusName(*FString::Printf(TEXT("HudCompanionStatus%d"),SlotIndex));
        auto* Status=WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),StatusName);
        Status->SetFont(CelestUi::CompactFont(8,true));
        Status->SetColorAndOpacity(CelestUi::Ink());
        auto* StatusSlot=Layer->AddChildToOverlay(Status);
        StatusSlot->SetHorizontalAlignment(HAlign_Center);
        StatusSlot->SetVerticalAlignment(VAlign_Center);

        auto* Buffs=WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),
            FName(*FString::Printf(TEXT("HudCompanionBuffs%d"),SlotIndex)));
        Buffs->SetVisibility(ESlateVisibility::Collapsed);
        Content->AddChildToVerticalBox(Buffs)->SetHorizontalAlignment(HAlign_Center);
        for (int32 Number : CompanionBuffNumbers)
        {
            auto* IconBox=WidgetTree->ConstructWidget<USizeBox>();
            IconBox->SetWidthOverride(16);
            IconBox->SetHeightOverride(16);
            Buffs->AddChildToHorizontalBox(IconBox)->SetPadding(FMargin(1,2,1,0));
            auto* Icon=WidgetTree->ConstructWidget<UImage>();
            Icon->SetBrushFromTexture(CelestSkillIcon(Number));
            Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
            IconBox->AddChild(Icon);
            CompanionBuffTooltips.Add(UCelestBuffTooltip::Attach(*WidgetTree,*IconBox,Number));
        }
    }
    auto* EmptySide=WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("HudCompanionEmptySide"));
    Row->AddChildToHorizontalBox(EmptySide)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
}

void UCelestCharacterWidget::SelectCompanionCard(int32 SlotIndex)
{
    if (auto* PC=GetOwningPlayer<ACelestPlayerController>()) PC->SetCompanionFocus(SlotIndex);
}

void UCelestCharacterWidget::RefreshCompanionCards()
{
    auto* Cards=WidgetTree->FindWidget(TEXT("HudCompanionCards"));
    if (!Cards) return;
    const auto* PC=GetOwningPlayer<ACelestPlayerController>();
    const bool bReady=PC && State.IsValid() && State->bCharacterLoaded;
    const ACelestCompanionActor* Active[CelestCompanions::FormationCapacity]{};
    if (bReady && GetWorld())
        for (TActorIterator<ACelestCompanionActor> Pet(GetWorld()); Pet; ++Pet)
        {
            const int32 SlotIndex=Pet->GetHudFormationSlot();
            if (Pet->GetOwner()==PC && !Pet->IsActorBeingDestroyed() && SlotIndex>=0 && SlotIndex<UE_ARRAY_COUNT(Active))
                Active[SlotIndex]=*Pet;
        }
    bool bHasCards=false;
    bool bHasBuffCountdown=false;
    const auto* GameState=GetWorld() ? GetWorld()->GetGameState() : nullptr;
    const double Now=GameState ? GameState->GetServerWorldTimeSeconds() : GetWorld() ? GetWorld()->GetTimeSeconds() : 0.;
    const auto SetCardStyle=[](UButton& Button,bool bSelected)
    {
        auto Style=CelestUi::Button(false);
        Style.SetNormalPadding(FMargin(5,2)).SetPressedPadding(FMargin(5,2));
        const auto Color=CelestUi::Color(bSelected ? TEXT("D8B77D") : TEXT("344D60"));
        const auto Brush=CelestUi::Rounded(CelestUi::Color(TEXT("152A3A")),4,Color);
        Style.SetNormal(Brush).SetHovered(CelestUi::Rounded(CelestUi::Color(TEXT("28445B")),4,Color)).SetPressed(Brush);
        Button.SetStyle(Style);
    };
    int32 VisibleCards=0;
    for (int32 SlotIndex=0; SlotIndex<CelestCompanions::FormationCapacity; ++SlotIndex)
    {
        const auto* Pet=bReady ? State->Progress.Companions.FindByPredicate([SlotIndex](const auto& Entry)
            {return Entry.FormationSlot==SlotIndex;}) : nullptr;
        const auto* Data=Pet ? CelestCompanions::Definition(Pet->Variant) : nullptr;
        auto* Button=CastChecked<UButton>(WidgetTree->FindWidget(FName(*FString::Printf(TEXT("HudCompanionButton%d"),SlotIndex))));
        auto* Cell=CastChecked<USizeBox>(Button->GetParent());
        const bool bActive=Data && Active[SlotIndex];
        Cell->SetVisibility(bActive ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
        CastChecked<UHorizontalBoxSlot>(Cell->Slot)->SetPadding(FMargin(VisibleCards>0 ? 6 : 0,0,0,0));
        if (!Data) continue;
        if (!Active[SlotIndex]) continue;

        bHasCards=true;
        ++VisibleCards;
        SetCardStyle(*Button,PC->GetCompanionFocus()==SlotIndex);

        auto* Name=CastChecked<UTextBlock>(WidgetTree->FindWidget(FName(*FString::Printf(TEXT("HudCompanionName%d"),SlotIndex))));
        Name->SetText(FText::FromString(CelestCompanions::DisplayName(*Pet)));
        auto* Bar=CastChecked<UProgressBar>(WidgetTree->FindWidget(FName(*FString::Printf(TEXT("HudCompanionHealth%d"),SlotIndex))));
        const float Health=Active[SlotIndex]->GetHealthFraction();
        Bar->SetPercent(Health);
        auto* Status=CastChecked<UTextBlock>(WidgetTree->FindWidget(FName(*FString::Printf(TEXT("HudCompanionStatus%d"),SlotIndex))));
        Status->SetText(FText::FromString(FString::Printf(TEXT("%d %%"),FMath::RoundToInt(Health*100.f))));
        auto* Buffs=CastChecked<UHorizontalBox>(WidgetTree->FindWidget(FName(*FString::Printf(TEXT("HudCompanionBuffs%d"),SlotIndex))));
        bool bHasBuff=false;
        for (int32 Index=0; Index<UE_ARRAY_COUNT(CompanionBuffNumbers); ++Index)
        {
            const int32 Number=CompanionBuffNumbers[Index];
            double EndsAt=0.;
            const auto Bonus=Active[SlotIndex]->SupportForHud(Number,EndsAt);
            const bool bShowing=EndsAt>Now;
            Buffs->GetChildAt(Index)->SetVisibility(bShowing ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
            if (!bShowing)
                continue;

            bHasBuff=true;
            const auto* Skill=State->Skills.FindByPredicate([Number](const auto& Entry){return Entry.Number==Number;});
            const FString BuffName=Skill && !Skill->Name.IsEmpty() ? Skill->Name :
                FString(Number==75 ? TEXT("Verstärkung des Körpers") : TEXT("Macht des Begleiters"));
            TArray<TPair<FString,FString>> BuffValues;
            const auto Append=[&BuffValues](const TCHAR* Label,double Value) {
                if (Value>0.) BuffValues.Emplace(Label,TEXT("+")+N(Value));
            };
            Append(TEXT("Stärke"),Bonus.Strength);
            Append(TEXT("Vitalität"),Bonus.Vitality);
            Append(TEXT("Geschick"),Bonus.Dexterity);
            Append(TEXT("Willenskraft"),Bonus.Wisdom);
            auto* Tooltip=CompanionBuffTooltips[SlotIndex*UE_ARRAY_COUNT(CompanionBuffNumbers)+Index].Get();
            Tooltip->Update(BuffName, TEXT("Begleiterbuff"), Skill ? Skill->Description : FString(), EndsAt-Now, BuffValues);
        }
        Buffs->SetVisibility(bHasBuff ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
        bHasBuffCountdown|=bHasBuff;
    }
    auto* Group=CastChecked<UVerticalBox>(Cards);
    WidgetTree->FindWidget(TEXT("HudCompanionEmptySide"))->SetVisibility(
        VisibleCards==1 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    Group->SetVisibility(bHasCards ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
    if (GetWorld())
    {
        auto& Timers=GetWorld()->GetTimerManager();
        if (!bHasBuffCountdown) Timers.ClearTimer(CompanionBuffCountdown);
        else if (!Timers.IsTimerActive(CompanionBuffCountdown))
            Timers.SetTimer(CompanionBuffCountdown,this,&UCelestCharacterWidget::RefreshCompanionCards,.25f,true);
    }
}

void UCelestCharacterWidget::BindState(ACelestPlayerState* NewState)
{
    if (State.IsValid()) State->StatsChanged.Remove(ChangeHandle);
    State = NewState; ChangeHandle.Reset();
    if(!Detailed())if(auto* Buffs=Cast<UCelestBuffStrip>(WidgetTree->FindWidget(TEXT("ActiveBuffStrip"))))Buffs->BindState(NewState);
    if (State.IsValid()) ChangeHandle = State->StatsChanged.AddUObject(this, &UCelestCharacterWidget::Refresh);
    Refresh();
}
void UCelestCharacterWidget::NativeConstruct()
{ Super::NativeConstruct(); if (auto* PC = GetOwningPlayer()) BindState(PC->GetPlayerState<ACelestPlayerState>()); }
void UCelestCharacterWidget::NativeDestruct()
{
    if (State.IsValid()) State->StatsChanged.Remove(ChangeHandle);
    ChangeHandle.Reset();
    if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(CompanionBuffCountdown);
    Super::NativeDestruct();
}
void UCelestCharacterWidget::Refresh()
{
    RefreshStatusPanel();
    if (!Detailed()) RefreshCompanionCards();
    if (Title && HPText && MPText && HPBar && MPBar)
    {
        const bool Ready = State.IsValid() && State->bCharacterLoaded && State->Stats.Revision > 0 && State->Health.bReady && State->Mana.bReady;
        Title->SetText(FText::FromString(Ready ? (Detailed() ? FString::Printf(TEXT("%s | %s | Level %d | SP %d"), *State->Character.CharacterName, *CelestClasses::DisplayName(State->Character.ClassKey,State->Character.bAdvancedClass), State->Progress.Level, State->Progress.Skillpoints) :
            State->Character.CharacterName) : TEXT("Charakterwerte werden geladen …")));
        if(HUDLevel) HUDLevel->SetText(Ready?FText::AsNumber(State->Progress.Level):FText::GetEmpty());
        const FString ClassKey=Ready?State->Character.ClassKey:FString();
        if(ClassEmblem && DisplayedClassKey!=ClassKey)
        {
            DisplayedClassKey=ClassKey;
            auto* Texture=CelestClassEmblem(ClassKey);
            ClassEmblem->SetBrushFromTexture(Texture);
            ClassEmblem->SetVisibility(Texture?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden);
        }
        FNumberFormattingOptions VitalFormat;
        VitalFormat.SetMaximumFractionalDigits(0);
        VitalFormat.SetRoundingMode(ERoundingMode::ToNegativeInfinity);
        const auto VitalNumber = [&VitalFormat](double Value) { return FText::AsNumber(Value, &VitalFormat).ToString(); };
        HPText->SetText(FText::FromString(Ready ? (Detailed() ? TEXT("HP  ") : TEXT("")) + VitalNumber(State->Health.Current) + TEXT(" / ") + VitalNumber(State->Health.Maximum) : TEXT("— / —")));
        MPText->SetText(FText::FromString(Ready ? (Detailed() ? TEXT("Mana  ") : TEXT("")) + VitalNumber(State->Mana.Current) + TEXT(" / ") + VitalNumber(State->Mana.Maximum) : TEXT("— / —")));
        if (XPText) XPText->SetText(FText::FromString(Ready ? TEXT("XP  ") + N(State->Progress.Experience) + TEXT(" / ") + (State->Stats.NeededExperience ? N(State->Stats.NeededExperience) : TEXT("Max")) : TEXT("XP --")));
        HPBar->SetPercent(Ready ? Fraction(State->Health.Current, State->Health.Maximum) : 0);
        MPBar->SetPercent(Ready ? Fraction(State->Mana.Current, State->Mana.Maximum) : 0);
        if (XPBar) XPBar->SetPercent(Ready ? Fraction(State->Progress.Experience, State->Stats.NeededExperience) : 0);
        if (Values)
        {
            FString Content;
            if (Ready)
            {
                if (ShowSkills())
                {
                    Content = FString::Printf(TEXT("SKILLS (%d) | Datenansicht\nLernen und Aktivieren folgen separat.\n\n"), State->Skills.Num());
                    if (!State->bSkillsLoaded) Content += TEXT("Skills werden geladen ...");
                    for (const auto& S : State->Skills)
                    {
                        Content += FString::Printf(TEXT("#%d %s [%s]\nAb Charakterlevel: %s | Max. Stufe: %d | SP erste Stufe: %s\nLernstand: %s\n%s\n\n"), S.Number, *S.Name, *S.Type,
                            S.MinimumCharacterLevel < 0 ? TEXT("offen") : *FString::FromInt(S.MinimumCharacterLevel), S.MaximumLevel,
                            S.FirstPointCost < 0 ? TEXT("offen") : *FString::FromInt(S.FirstPointCost),
                            S.bLearnedLevelKnown ? *FString::FromInt(S.LearnedLevel) : TEXT("noch nicht angebunden"), *S.Description);
                    }
                }
                else
                {
                    auto Append=[&Content,this](const FCelestStatValue& V)
                    {
                        const bool Critical=V.Key==TEXT("criticalDamageBonus");
                        Content+=V.Label+TEXT(": ")+(V.bKnown?TEXT(""):TEXT("Bekannter Zusatz "))+N(Critical?V.Value*100:State->CombatStat(V.Key))+(Critical?TEXT(" % Zusatzschaden"):TEXT(""))+TEXT("\n");
                    };
                    Content=TEXT("ATTRIBUTE\n");
                    for (const auto& V:State->Stats.Values) if(V.bAttribute) Append(V);
                    Content+=TEXT("\nKAMPF- UND CHARAKTERWERTE\n");
                    for (const auto& V:State->Stats.Values) if(!V.bAttribute && V.Key!=TEXT("healthRegen") && V.Key!=TEXT("manaRegen")) Append(V);
                    Content+=TEXT("\nREGENERATION · ALLE 3 SEKUNDEN\n");
                    for (const auto& V:State->Stats.Values) if(V.Key==TEXT("healthRegen") || V.Key==TEXT("manaRegen")) Append(V);
                    for (const auto& Notice : State->Stats.Notices) Content += TEXT("\n") + Notice;
                }
            }
            Values->SetText(FText::FromString(Content));
        }
    }
    OnCharacterValuesChanged();
}
void UCelestCharacterWidget::Close()
{ if (auto* PC = Cast<ACelestPlayerController>(GetOwningPlayer())) { if (ShowSkills()) PC->ToggleSkills(); else PC->ToggleCharacterStats(); } }
ACelestPlayerState* UCelestCharacterWidget::GetCharacterState() const { return State.Get(); }
