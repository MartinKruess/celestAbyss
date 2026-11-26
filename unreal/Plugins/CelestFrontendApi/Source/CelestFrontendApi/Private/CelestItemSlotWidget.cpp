#include "CelestItemSlotWidget.h"
#include "CelestCompanionState.h"
#include "CelestCompanionPortrait.h"
#include "CelestCompanionCare.h"
#include "CelestCompanionActor.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/IMenu.h"
#include "Framework/Commands/UIAction.h"
#include "CelestItemPopover.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "CelestSkillIcons.h"
#include "CelestItemIcons.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestSkillTooltipWidget.h"
#include "CelestSlotLayout.h"
#include "CelestDragPreview.h"
#include "CelestItemTooltip.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "InputCoreTypes.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/ProgressBar.h"
#include "Components/UniformGridPanel.h"
#include "GameFramework/GameStateBase.h"
#include "Engine/Texture2D.h"
void UCelestItemSlotWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized(); SetVisibility(ESlateVisibility::Visible);
    auto* Box=MakeCelestSlot(WidgetTree,TEXT("ItemSlotFrame"),56); WidgetTree->RootWidget=Box;
    auto* Border=Cast<UBorder>(Box->GetChildAt(0)); auto* Overlay=Cast<UOverlay>(Border->GetChildAt(0));
    SkillIcon=WidgetTree->ConstructWidget<UImage>(); SkillIcon->SetVisibility(ESlateVisibility::Collapsed);
    auto* PictureSlot=Overlay->AddChildToOverlay(SkillIcon); PictureSlot->SetHorizontalAlignment(HAlign_Fill); PictureSlot->SetVerticalAlignment(VAlign_Fill);
    CooldownShade=WidgetTree->ConstructWidget<UBorder>();CooldownShade->SetBrushColor(FLinearColor(0,0,0,.6f));CooldownShade->SetPadding(FMargin(0));
    CooldownShade->SetHorizontalAlignment(HAlign_Center);CooldownShade->SetVerticalAlignment(VAlign_Center);
    auto* ShadeSlot=Overlay->AddChildToOverlay(CooldownShade);ShadeSlot->SetHorizontalAlignment(HAlign_Fill);ShadeSlot->SetVerticalAlignment(VAlign_Fill);
    CooldownLabel=WidgetTree->ConstructWidget<UTextBlock>();CooldownLabel->SetFont(CelestUi::CompactFont(15,true));CooldownLabel->SetColorAndOpacity(CelestUi::Ink());CooldownShade->AddChild(CooldownLabel);
    auto* ProgressSize=WidgetTree->ConstructWidget<USizeBox>();ProgressSize->SetHeightOverride(4);
    auto* ProgressSlot=Overlay->AddChildToOverlay(ProgressSize);ProgressSlot->SetHorizontalAlignment(HAlign_Fill);ProgressSlot->SetVerticalAlignment(VAlign_Bottom);
    CooldownProgress=WidgetTree->ConstructWidget<UProgressBar>();ProgressSize->AddChild(CooldownProgress);CooldownProgress->SetFillColorAndOpacity(CelestUi::Experience());
    ProgressSize->SetVisibility(ESlateVisibility::HitTestInvisible);
    CooldownShade->SetVisibility(ESlateVisibility::Collapsed);CooldownProgress->SetVisibility(ESlateVisibility::Collapsed);
    Label=WidgetTree->ConstructWidget<UTextBlock>(); Label->SetFont(CelestUi::CompactFont(12,true)); Label->SetColorAndOpacity(FLinearColor::White);
    Label->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* Position=Overlay->AddChildToOverlay(Label); Position->SetHorizontalAlignment(HAlign_Center); Position->SetVerticalAlignment(VAlign_Center);
    KeyLabel=WidgetTree->ConstructWidget<UTextBlock>(); KeyLabel->SetFont(CelestUi::CompactFont(10)); KeyLabel->SetColorAndOpacity(CelestUi::Muted());
    KeyLabel->SetVisibility(ESlateVisibility::HitTestInvisible); Overlay->AddChildToOverlay(KeyLabel);
    Refresh();
}
void UCelestItemSlotWidget::Configure(int32 InBar,int32 InIndex,const FString& InKey,float Size)
{ if (auto* Box=Cast<USizeBox>(WidgetTree->RootWidget)) { Box->SetWidthOverride(Size); Box->SetHeightOverride(Size); } Bar=InBar; Index=InIndex; if (KeyLabel) KeyLabel->SetText(FText::FromString(InKey)); Refresh(); }
void UCelestItemSlotWidget::SetCompanionHighlight(bool bSelected)
{
    auto* Box=CastChecked<USizeBox>(WidgetTree->RootWidget);
    auto* Border=CastChecked<UBorder>(Box->GetChildAt(0));
    Border->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("142737")),4,
        CelestUi::Color(bSelected ? TEXT("D8B77D") : TEXT("3C5363"))));
}
void UCelestItemSlotWidget::NativeConstruct()
{
    Super::NativeConstruct(); if(bDragPreview)return;
    auto* PC=GetOwningPlayer(); State=PC ? PC->GetPlayerState<ACelestPlayerState>() : nullptr;
    if (State.IsValid()) Changed=State->StatsChanged.AddUObject(this,&UCelestItemSlotWidget::Refresh);
    Refresh();
}
void UCelestItemSlotWidget::NativeDestruct()
{ CloseItemActions(); if (State.IsValid()) State->StatsChanged.Remove(Changed); Changed.Reset(); State.Reset(); Super::NativeDestruct(); }
void UCelestItemSlotWidget::NativeTick(const FGeometry& Geometry,float DeltaTime)
{
    Super::NativeTick(Geometry,DeltaTime);RefreshSkillCooldown();
    if((Bar!=-1&&Bar!=-2)||!FSlateApplication::IsInitialized())return;
    // A click menu owns the inspection layer until it closes.
    if(FSlateApplication::Get().AnyMenusVisible())
    {if(GetToolTip())SetToolTip(nullptr);}
    else if(!GetToolTip()&&!GetToolTipText().IsEmpty())Refresh();
}
void UCelestItemSlotWidget::RefreshSkillCooldown()
{
    if(bDragPreview||!CooldownShade||!SkillIcon)return;
    const auto* Skill=State.IsValid()?State->Skills.FindByPredicate([this](const auto& S){return S.Number==SkillNumber;}):nullptr;
    const double Now=GetWorld()&&GetWorld()->GetGameState()?GetWorld()->GetGameState()->GetServerWorldTimeSeconds():GetWorld()?GetWorld()->GetTimeSeconds():0.;
    double Remaining=Skill?State->SkillCooldownRemaining(SkillNumber,Now):0.;
    const auto* Cooldown=Skill?State->SkillCooldowns.FindByPredicate([this](const auto& C){return C.Number==SkillNumber;}):nullptr;
    const auto* Rank=Skill&&Skill->ProjectileRanks.IsValidIndex(Skill->LearnedLevel-1)?&Skill->ProjectileRanks[Skill->LearnedLevel-1]:nullptr;
    const auto* BuffRank=Skill&&Skill->MovementBuffRanks.IsValidIndex(Skill->LearnedLevel-1)?&Skill->MovementBuffRanks[Skill->LearnedLevel-1]:nullptr;
    const double RequiredMana=State.IsValid()?State->EffectiveSkillMana(Rank?Rank->Mana:BuffRank?BuffRank->Mana:0.,SkillNumber):0.;
    const bool bManaMissing=(Rank||BuffRank)&&(!State->Mana.bReady||State->Mana.Current<RequiredMana);
    double Duration = Cooldown ? Cooldown->Duration : 0.;
    if (!Skill && State.IsValid() && !InstanceId.IsEmpty())
    {
        const auto& Bag = State->Progress.Inventory;
        const auto& Items = Bar == -2 ? Bag.StorageEntries : Bag.Entries;
        const auto* Item = Items.FindByPredicate([this](const auto& Entry) { return Entry.InstanceId == InstanceId; });
        const auto* Definition = Item ? Bag.Definition(Item->DefinitionId) : nullptr;
        if (Definition)
        {
            const auto* ItemCooldown = Bag.Cooldowns.FindByPredicate([Definition](const auto& Entry)
            {
                return Entry.DefinitionId == Definition->Key;
            });
            if (ItemCooldown)
            {
                const FDateTime UtcNow = FDateTime::UtcNow();
                const double NowUtc = UtcNow.ToUnixTimestamp() + UtcNow.GetMillisecond() / 1000.;
                Remaining = FMath::Max(0., ItemCooldown->UntilUtc - NowUtc);
                Duration = FMath::CeilToDouble(Definition->CooldownSeconds);
            }
        }
    }
    if (SkillNumber==70 && Cooldown && Cooldown->FollowupsLeft>0 && !State->bDead &&
        Now<=Cooldown->StartsAt && Cooldown->NextFollowupAt<=Cooldown->StartsAt+1e-6)
    {
        const bool bReady=Now+1e-6>=Cooldown->NextFollowupAt;
        SkillIcon->SetRenderOpacity(1.f);
        CooldownShade->SetVisibility(ESlateVisibility::HitTestInvisible);
        CooldownShade->SetBrushColor(bReady ? FLinearColor(.02f,.32f,.11f,.9f) : FLinearColor(.28f,.14f,.02f,.85f));
        const double ReadyInterval=Cooldown->StartsAt-Cooldown->NextFollowupAt;
        CooldownProgress->SetVisibility(ESlateVisibility::HitTestInvisible);
        CooldownProgress->SetPercent(ReadyInterval>0 ? float(FMath::Clamp((Cooldown->StartsAt-Now)/ReadyInterval,0.,1.)) : 0.f);
        const FString Prompt=bReady ? TEXT("Jetzt") : FString::Printf(TEXT("%.1f s"),FMath::CeilToDouble((Cooldown->NextFollowupAt-Now)*10.)/10.);
        const FText Text=FText::FromString(FString::Printf(TEXT("%d×\n%s"),int32(Cooldown->FollowupsLeft),*Prompt));
        CooldownLabel->SetJustification(ETextJustify::Center);
        if (!CooldownLabel->GetText().EqualTo(Text)) CooldownLabel->SetText(Text);
        return;
    }
    CooldownShade->SetBrushColor(FLinearColor(0,0,0,.6f));
    SkillIcon->SetRenderOpacity((Remaining>0||bManaMissing)? .35f:1.f);
    CooldownShade->SetVisibility(Remaining>0?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    CooldownProgress->SetVisibility(Remaining>0?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    if(Remaining>0)
    {
        const FText Text=FText::FromString(Remaining<1?FString::Printf(TEXT("%.1f"),Remaining):FString::FromInt(FMath::CeilToInt(Remaining)));
        if(!CooldownLabel->GetText().EqualTo(Text))CooldownLabel->SetText(Text);
        CooldownProgress->SetPercent(Duration>0?float(FMath::Clamp(Remaining/Duration,0.,1.)):0.f);
    }
}
void UCelestItemSlotWidget::Refresh()
{
    if (bDragPreview||!Label) return;
    InstanceId.Reset(); SkillNumber=0;
    bCompanionCard=false;
    if (Bar==CompanionBar)
    {
        const auto* Pet=State.IsValid() ? State->Progress.Companions.FindByPredicate([this](const auto& Entry)
            {return Entry.FormationSlot==Index;}) : nullptr;
        if (Pet) InstanceId=Pet->Id;
        const auto* Data=Pet ? CelestCompanions::Definition(Pet->Variant) : nullptr;
        Label->SetText(FText::FromString(Data ? FString::Printf(TEXT("Stufe %d"),Pet->Level) : TEXT("Leer")));
        if (auto* Position=Cast<UOverlaySlot>(Label->Slot))
        {
            Position->SetHorizontalAlignment(HAlign_Center);
            Position->SetVerticalAlignment(VAlign_Bottom);
        }
        FSlateBrush Portrait;
        const bool HasPortrait=Pet&&CelestItemIconBrush(CelestCompanions::PortraitSource(*Pet),Portrait);
        SkillIcon->SetBrush(HasPortrait?Portrait:FSlateBrush());
        SkillIcon->SetVisibility(HasPortrait?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
        SetToolTipText(Data ? FText::FromString(CelestCompanions::PortraitTooltip(*Pet)) : FText::GetEmpty());
        return;
    }
    if (State.IsValid() && State->bCharacterLoaded)
    {
        const auto& Bag=State->Progress.Inventory;
        if (Bar<0) { const auto& Items=Bar==-2?Bag.StorageEntries:Bag.Entries;if (auto* Entry=Items.FindByPredicate([&](const auto& E){return E.Slot==Index;})) InstanceId=Entry->InstanceId; }
        else if (Bar==0 && Bag.Toolbar.IsValidIndex(Index)) InstanceId=Bag.Toolbar[Index];
        if (Bar>=0) if (const auto* Binding=State->Progress.ToolbarSkills.FindByPredicate([this](const auto& B){return B.Bar==Bar && B.Index==Index;})) SkillNumber=Binding->Number;
    }
    const auto* Item=State.IsValid()?(Bar==-2?State->Progress.Inventory.StorageEntries:State->Progress.Inventory.Entries).FindByPredicate([&](const auto& E){return E.InstanceId==InstanceId;}):nullptr;
    const auto* ItemDef=Item?State->Progress.Inventory.Definition(Item->DefinitionId):nullptr;
    if(ItemActionMenu.IsValid()&&ActionItemId!=InstanceId)CloseItemActions();
    if(ItemActionMenu.IsValid()&&ItemActionInfo&&Item)UpdateCelestItemAmount(ItemActionInfo,Item->Amount);
    bCompanionCard=ItemDef && CelestCompanions::IsCard(ItemDef->Key);
    FCelestItemDefinition CardView;
    const auto* CardPet=bCompanionCard&&State.IsValid()?State->Progress.Companions.FindByPredicate([this](const auto& Pet){return Pet.Id==InstanceId;}):nullptr;
    if(CardPet){CardView=CelestCompanions::PortraitCard(*ItemDef,*CardPet);ItemDef=&CardView;}
    Label->SetText(FText::FromString(bCompanionCard ? FString(TEXT("Pet")) : Item&&ItemDef
        ? FString::Printf(TEXT("%s\n%d"),ItemDef->Health>0?TEXT("HP"):ItemDef->Mana>0?TEXT("MP"):TEXT("X"),Item->Amount)
        : FString{}));
    if (SkillNumber>0)
    {
        SkillIcon->SetBrush(FSlateBrush());
        SkillIcon->SetBrushFromTexture(CelestSkillIcon(SkillNumber));
    }
    FSlateBrush ItemBrush;
    const bool bItemIcon=SkillNumber==0&&ItemDef&&CelestItemIconBrush(ItemDef->Thumbnail,ItemBrush,ItemDef->ThumbnailRegion);
    if(bItemIcon)
    {
        SkillIcon->SetBrush(ItemBrush);
        Label->SetText(FText::AsNumber(Item->Amount));
    }
    if(auto* Position=Cast<UOverlaySlot>(Label->Slot))
    {Position->SetHorizontalAlignment(bItemIcon?HAlign_Right:HAlign_Center);Position->SetVerticalAlignment(bItemIcon?VAlign_Bottom:VAlign_Center);}
    SkillIcon->SetVisibility(SkillNumber>0||bItemIcon?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    RefreshSkillCooldown();
    const auto* BoundSkill=State.IsValid()?State->Skills.FindByPredicate([this](const auto& S){return S.Number==SkillNumber;}):nullptr;
    if (BoundSkill)
    {
        if (!SkillTooltip) SkillTooltip=CreateWidget<UCelestSkillTooltipWidget>(GetOwningPlayer());
        SkillTooltip->Configure(*BoundSkill,State->Progress.Level,State->Progress.Skillpoints,State->Skills);
        // SetToolTip creates a new Slate tooltip even for the same UWidget.
        // Vital/stat refreshes must not restart a tooltip that is already open.
        if(GetToolTip()!=SkillTooltip)SetToolTip(SkillTooltip);
    }
    else
    {
        const bool bBindingStone = ItemDef && ItemDef->Key.StartsWith(TEXT("binding-stone-"), ESearchCase::CaseSensitive);
        const bool bStoredMaterial = bBindingStone || bCompanionCard;
        FString Help;
        if (bBindingStone)
            Help = TEXT("Zähmreagenz: Im Inventar mitführen, Kreatur auswählen und Tamen einsetzen.");
        if (bCompanionCard)
        {
            Help = TEXT("Begleiterkarte: Ziehe sie aus dem Inventar in die Formation.");
        }
        // Hover describes the item; explicit actions live in the click menu.
        if(Bar>=0&&!bStoredMaterial)Help=TEXT("Klick: benutzen");
        if(ItemActionMenu.IsValid()||(FSlateApplication::IsInitialized()&&FSlateApplication::Get().AnyMenusVisible()))return;
        const FString Identification=CardPet?CelestCompanions::CardIdentification(*CardPet):FString{};
        const FText Tooltip=ItemDef?CelestItemInfo(*ItemDef,Item->Amount,*(Identification+TEXT("\n")+Help)):FText::GetEmpty();
        if(Tooltip.IsEmpty()){SetToolTip(nullptr);SetToolTipText(FText::GetEmpty());}
        else if(!GetToolTipText().EqualTo(Tooltip)||!GetToolTip()||GetToolTip()==SkillTooltip)
        {SetToolTipText(Tooltip);SetToolTip(MakeCelestItemInfoBox(this,*ItemDef,Item->Amount,Item->Category,*Help,false,Identification));}
    }
}
FReply UCelestItemSlotWidget::NativeOnMouseButtonDown(const FGeometry&,const FPointerEvent& Event)
{
    bItemDragStarted=false;bShiftItemPress=Event.IsShiftDown();
    if (Bar==CompanionBar && Event.GetEffectingButton()==EKeys::LeftMouseButton)
    {
        CompanionSelected.ExecuteIfBound(Index);
        return InstanceId.IsEmpty() ? FReply::Handled() : UWidgetBlueprintLibrary::DetectDragIfPressed(Event,this,EKeys::LeftMouseButton).NativeReply;
    }
    if (Bar==CompanionBar) return FReply::Handled();
    if(Event.GetEffectingButton()==EKeys::RightMouseButton&&!InstanceId.IsEmpty())
    {
        const auto* Item=State.IsValid()?State->Progress.Inventory.Entries.FindByPredicate(
            [this](const auto& Entry){return Entry.InstanceId==InstanceId;}):nullptr;
        const bool bFood=Item&&(CelestCompanions::AcceptsFood(TEXT("world-blue-slime"),Item->DefinitionId)||
            CelestCompanions::AcceptsFood(TEXT("world-gray-wolf"),Item->DefinitionId));
        if(Bar<0||bFood){OpenItemActions(Event.GetScreenSpacePosition());return FReply::Handled();}
    }
    if(Event.GetEffectingButton()==EKeys::RightMouseButton&&!InstanceId.IsEmpty()&&(Bar==-2 || !bCompanionCard))
    {if(auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer())){if(Bar==-2)PC->RequestItemTransfer(InstanceId,false);else PC->RequestUseItem(InstanceId);}return FReply::Handled();}
    if (InstanceId.IsEmpty() && SkillNumber==0) return Bar>=0?FReply::Handled():FReply::Unhandled();
    if (Bar>=0 && State.IsValid() && State->Progress.ToolbarSettings.bIsLocked) return FReply::Handled();
    return UWidgetBlueprintLibrary::DetectDragIfPressed(Event,this,EKeys::LeftMouseButton).NativeReply;
}
FReply UCelestItemSlotWidget::NativeOnMouseButtonDoubleClick(const FGeometry&,const FPointerEvent& Event)
{
    if(Bar>=0&&Event.GetEffectingButton()==EKeys::LeftMouseButton)return FReply::Handled();
    if(Event.GetEffectingButton()==EKeys::LeftMouseButton&&!InstanceId.IsEmpty())
    {bItemDragStarted=false;HandleItemClick(Event.IsShiftDown(),true);return FReply::Handled();}
    return FReply::Unhandled();
}
FReply UCelestItemSlotWidget::NativeOnMouseButtonUp(const FGeometry&,const FPointerEvent& Event)
{
    if(Bar>=0&&SkillNumber>0&&Event.GetEffectingButton()==EKeys::LeftMouseButton&&!bItemDragStarted)
    {if(auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer()))PC->RequestActivateSkill(Bar,Index);return FReply::Handled();}
    if(Bar<0&&Event.GetEffectingButton()==EKeys::LeftMouseButton&&!InstanceId.IsEmpty()&&!bItemDragStarted)
    {const bool bShift=bShiftItemPress;bShiftItemPress=false;if(HandleItemClick(bShift,false))return FReply::Handled();}
    if(Bar>=0&&Event.GetEffectingButton()==EKeys::LeftMouseButton&&!InstanceId.IsEmpty()&&!bItemDragStarted)
    {if(auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer()))PC->RequestUseItem(InstanceId);return FReply::Handled();}
    return FReply::Unhandled();
}
void UCelestItemSlotWidget::NativeOnDragDetected(const FGeometry&,const FPointerEvent&,UDragDropOperation*& Operation)
{
    if ((InstanceId.IsEmpty() && SkillNumber==0) || (Bar>=0 && State.IsValid() && State->Progress.ToolbarSettings.bIsLocked)) return;
    CloseItemActions();
    bItemDragStarted=true;
    auto* Drag=NewObject<UCelestItemDragOperation>(); Drag->InstanceId=InstanceId; Drag->SkillNumber=SkillNumber;
    Drag->SourceBar=Bar; Drag->SourceIndex=Index; Drag->SourceController=Cast<ACelestPlayerController>(GetOwningPlayer());
    if (Bar>=0 && Drag->SourceController.IsValid()) Drag->SourceController->BeginToolbarDrag();
    auto* Visual=MakeCelestDragPreview(Drag,SkillIcon->GetBrush(),SkillIcon->GetVisibility()!=ESlateVisibility::Collapsed,
        SkillNumber>0?FText::GetEmpty():Label->GetText());
    Drag->DefaultDragVisual=Visual; Drag->Pivot=EDragPivot::CenterCenter; Operation=Drag;
}
bool UCelestItemSlotWidget::NativeOnDrop(const FGeometry&,const FDragDropEvent& Event,UDragDropOperation* Operation)
{
    auto* Drag=Cast<UCelestItemDragOperation>(Operation); auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer());
    if (!Drag || !PC) return false;
    if (Bar==CompanionBar)
    {
        if (Drag->SourceBar==CompanionBar || Drag->SourceBar==-1)
            PC->RequestMoveCompanion(Drag->InstanceId,Index,INDEX_NONE);
        return true;
    }
    if (Drag->SourceBar==CompanionBar)
    {
        if (Bar==-1) PC->RequestMoveCompanion(Drag->InstanceId,INDEX_NONE,Index);
        return true;
    }
    // An invalid target consumes the drop but never clears the source.
    if (Bar>=0) { if (Drag->SkillNumber>0) PC->RequestToolbarSkill(Drag->SkillNumber,Bar,Index); else PC->RequestToolbarItem(Drag->InstanceId,Bar,Index); }
    else if(Drag->SkillNumber==0)
    {
        if(Bar==-2&&Drag->SourceBar==-1)PC->RequestItemTransfer(Drag->InstanceId,true);
        else if(Bar==-1&&Drag->SourceBar==-2)PC->RequestItemTransfer(Drag->InstanceId,false);
        else if(Bar==-1&&Drag->SourceBar==-1){if(Event.IsShiftDown())PC->RequestSplitStack(Drag->InstanceId,false,Index);else PC->RequestMoveItem(Drag->InstanceId,Index);}
        else if(Bar==-2&&Drag->SourceBar==-2){if(Event.IsShiftDown())PC->RequestSplitStack(Drag->InstanceId,true,Index);else PC->RequestMoveItem(Drag->InstanceId,Index,true);}
    }
    return true;
}

void UCelestItemSlotWidget::CloseItemActions()
{
    auto Menu=ItemActionMenu.Pin();ItemActionMenu.Reset();ActionItemId.Reset();
    ItemActionInfo=nullptr;
    if(Menu)Menu->Dismiss();
    if(WidgetTree&&WidgetTree->RootWidget)SetCompanionHighlight(false);
}

bool UCelestItemSlotWidget::OpenItemActions(const FVector2D& ScreenPosition)
{
    auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer());
    if(!PC||!State.IsValid()||!State->bCharacterLoaded||Bar< -2)return false;
    const auto& Bag=State->Progress.Inventory;
    const auto& Items=Bar==-2?Bag.StorageEntries:Bag.Entries;
    const auto* Item=Items.FindByPredicate([this](const auto& Entry){return Entry.InstanceId==InstanceId;});
    const auto* Definition=Item?Bag.Definition(Item->DefinitionId):nullptr;
    if(!Definition)return false;
    CloseItemActions();
    const FString ItemId=InstanceId;
    TWeakObjectPtr<ACelestPlayerController> WeakPlayer(PC);
    auto Body=SNew(SVerticalBox);
    const auto* CardPet=CelestCompanions::IsCard(Definition->Key)?State->Progress.Companions.FindByPredicate([this](const auto& Pet){return Pet.Id==InstanceId;}):nullptr;
    const auto CardView=CardPet?CelestCompanions::PortraitCard(*Definition,*CardPet):*Definition;
    const FString PetHelp=CardPet?TEXT("Begleiterkarte: Ziehe sie aus dem Inventar in die Formation."):FString{};
    ItemActionInfo=MakeCelestItemInfoBox(this,CardView,Item->Amount,Item->Category,*PetHelp,true,
        CardPet?CelestCompanions::CardIdentification(*CardPet):FString{},CardPet?CelestCompanions::Description(*CardPet):FString{});
    Body->AddSlot().AutoHeight()[ItemActionInfo->TakeWidget()];
    Body->AddSlot().AutoHeight().Padding(14,0,14,8)
        [SNew(STextBlock).Font(CelestUi::CompactFont(13,true)).ColorAndOpacity(CelestUi::Accent()).Text(FText::FromString(TEXT("Aktionen")))];
    static const FButtonStyle ActionStyle=[](){auto Style=CelestUi::Button(false);Style.SetNormalPadding(FMargin(12,8));Style.SetPressedPadding(FMargin(12,9,12,7));return Style;}();
    bool bHasAction=false;
    auto AddAction=[&](const FString& Title,FExecuteAction Execute,FCanExecuteAction CanExecute=FCanExecuteAction())
    {
        Body->AddSlot().AutoHeight().Padding(14,0,14,8)
            [SNew(SButton).ButtonStyle(&ActionStyle).HAlign(HAlign_Left)
                .IsEnabled_Lambda([CanExecute](){return !CanExecute.IsBound()||CanExecute.Execute();})
                .OnClicked_Lambda([Execute](){Execute.ExecuteIfBound();return FReply::Handled();})
                [SNew(STextBlock).Font(CelestUi::CompactFont(13)).ColorAndOpacity(CelestUi::Ink()).Text(FText::FromString(Title))]];
        bHasAction=true;
    };
    if(Bar!=-2&&(Definition->Health>0||Definition->Mana>0))
        AddAction(TEXT("Benutzen"),FExecuteAction::CreateLambda([WeakPlayer,ItemId]()
            {if(WeakPlayer.IsValid())WeakPlayer->RequestUseItem(ItemId);}));
    if(Bar!=-2)for(TActorIterator<ACelestCompanionActor> It(GetWorld());It;++It)
    {
        if(It->GetOwner()!=PC||!It->IsAlive())continue;
        const auto* Pet=State->Progress.Companions.FindByPredicate([&](const auto& Entry)
            {return Entry.FormationSlot==It->GetHudFormationSlot();});
        if(!Pet||!CelestCompanions::AcceptsFood(Pet->Variant,Item->DefinitionId))continue;
        const FString PetId=Pet->Id;
        AddAction(TEXT("Verfüttern · ")+CelestCompanions::DisplayName(*Pet),FExecuteAction::CreateLambda([WeakPlayer,PetId,ItemId]()
        {
            if(!WeakPlayer.IsValid())return;
            const auto* Current=WeakPlayer->GetPlayerState<ACelestPlayerState>();
            if(Current)WeakPlayer->ServerFeedCompanion(PetId,ItemId,Current->Progress.Inventory.Revision);
        }));
    }
    if(Bar<0&&Item->Amount>1)
    {
        const bool bStorage=Bar==-2;
        auto FreeSlot=[WeakPlayer,bStorage]() -> int32
        {
            const auto* Current=WeakPlayer.IsValid()?WeakPlayer->GetPlayerState<ACelestPlayerState>():nullptr;
            if(!Current)return INDEX_NONE;
            const auto& Entries=bStorage?Current->Progress.Inventory.StorageEntries:Current->Progress.Inventory.Entries;
            for(int32 Slot=0;Slot<FCelestInventoryState::Capacity;++Slot)
                if(!Entries.ContainsByPredicate([Slot](const auto& Entry){return Entry.Slot==Slot;}))return Slot;
            return INDEX_NONE;
        };
        AddAction(TEXT("Aufteilen"),FExecuteAction::CreateLambda([WeakPlayer,ItemId,bStorage,FreeSlot]()
        {const int32 Slot=FreeSlot();if(WeakPlayer.IsValid()&&Slot!=INDEX_NONE)WeakPlayer->RequestSplitStack(ItemId,bStorage,Slot);}),
            FCanExecuteAction::CreateLambda([WeakPlayer,ItemId,bStorage,FreeSlot]()
        {
            const auto* Current=WeakPlayer.IsValid()?WeakPlayer->GetPlayerState<ACelestPlayerState>():nullptr;
            if(!Current)return false;
            const auto& Entries=bStorage?Current->Progress.Inventory.StorageEntries:Current->Progress.Inventory.Entries;
            const auto* Entry=Entries.FindByPredicate([&](const auto& Value){return Value.InstanceId==ItemId;});
            return Entry&&Entry->Amount>1&&FreeSlot()!=INDEX_NONE;
        }));
    }
    if(Bar<0&&PC->IsStorageOpen())
    {
        const bool bDeposit=Bar==-1;
        AddAction(bDeposit?TEXT("Einlagern"):TEXT("Entnehmen"),FExecuteAction::CreateLambda([WeakPlayer,ItemId,bDeposit]()
            {if(WeakPlayer.IsValid())WeakPlayer->RequestItemTransfer(ItemId,bDeposit,true);}));
    }
    if(!bHasAction)Body->AddSlot().AutoHeight().Padding(14,0,14,14)
        [SNew(STextBlock).Font(CelestUi::CompactFont(13)).ColorAndOpacity(CelestUi::Muted()).Text(FText::FromString(TEXT("Keine Aktionen verfügbar")))];
    SetToolTip(nullptr); // Keep the cached text for hover after dismissal.
    FVector2D Anchor=ScreenPosition;
    if(Bar<0)for(const UPanelWidget* Parent=GetParent();Parent;Parent=Parent->GetParent())
    if(const auto* Grid=Cast<UUniformGridPanel>(Parent))
    {
        const auto& Geometry=Grid->GetCachedGeometry();
        const FVector2D Left=Geometry.GetAbsolutePosition();
        // Keep the slots exposed so another item can replace the card in one click.
        if(Left.X>404.)Anchor.X=Left.X-404.;
        else Anchor.X=Geometry.LocalToAbsolute(FVector2D(Geometry.GetLocalSize().X,0)).X;
        break;
    }
    auto Popup=OpenCelestItemPopover(TakeWidget(),SNew(SBox).WidthOverride(380)[Body],Anchor);
    if(!Popup){ItemActionInfo=nullptr;Refresh();return false;}
    ItemActionMenu=Popup;ActionItemId=ItemId;SetCompanionHighlight(true);
    Popup->GetOnMenuDismissed().AddWeakLambda(this,[this](TSharedRef<IMenu> Closed)
    {
        if(ItemActionMenu.Pin()!=Closed)return;
        ItemActionMenu.Reset();ActionItemId.Reset();ItemActionInfo=nullptr;
        SetCompanionHighlight(false);Refresh();
    });
    return true;
}

ECelestItemClickAction UCelestItemSlotWidget::ResolveItemClick(int32 SourceBar,bool bStorageOpen,bool bShift,bool bDoubleClick)
{
    if(bStorageOpen&&(SourceBar==-1||SourceBar==-2)&&(bShift||bDoubleClick))
    {
        if(SourceBar==-1)return bShift?ECelestItemClickAction::DepositAmount:ECelestItemClickAction::DepositAll;
        return bShift?ECelestItemClickAction::WithdrawAmount:ECelestItemClickAction::WithdrawAll;
    }
    if(!bShift&&(SourceBar==-1||SourceBar==-2))return ECelestItemClickAction::OpenActions;
    if(bDoubleClick&&!bShift&&SourceBar>=0)return ECelestItemClickAction::Use;
    return ECelestItemClickAction::None;
}
bool UCelestItemSlotWidget::HandleItemClick(bool bShift,bool bDoubleClick)
{
    auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer());if(!PC)return false;
    const auto Action=ResolveItemClick(Bar,PC->IsStorageOpen(),bShift,bDoubleClick);
    if(Action==ECelestItemClickAction::None)return false;
    if(Action==ECelestItemClickAction::OpenActions)return OpenItemActions(FSlateApplication::Get().GetCursorPos());
    if(Action==ECelestItemClickAction::Use){if(!bCompanionCard)PC->RequestUseItem(InstanceId);}
    else {CloseItemActions();PC->RequestItemTransfer(InstanceId,Action==ECelestItemClickAction::DepositAll||Action==ECelestItemClickAction::DepositAmount,
        Action==ECelestItemClickAction::DepositAmount||Action==ECelestItemClickAction::WithdrawAmount);}
    return true;
}

void UCelestItemDragOperation::Drop_Implementation(const FPointerEvent& Event)
{ Super::Drop_Implementation(Event); if (SourceController.IsValid()) SourceController->EndToolbarDrag(); }
void UCelestItemDragOperation::DragCancelled_Implementation(const FPointerEvent& Event)
{ Super::DragCancelled_Implementation(Event); if (SourceController.IsValid()) SourceController->EndToolbarDrag(); }
void UCelestToolbarClearZone::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    auto* Area=WidgetTree->ConstructWidget<UBorder>(); Area->SetBrushColor(FLinearColor::Transparent); Area->SetPadding(FMargin(0)); WidgetTree->RootWidget=Area;
}
bool UCelestToolbarClearZone::NativeOnDrop(const FGeometry&,const FDragDropEvent&,UDragDropOperation* Operation)
{
    auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer()); return PC && PC->RequestRemoveToolbarBinding(Cast<UCelestItemDragOperation>(Operation));
}
