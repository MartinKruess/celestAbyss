#include "CelestItemSlotWidget.h"
#include "CelestCompanionState.h"
#include "CelestCompanionCare.h"
#include "CelestCompanionActor.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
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
{ if (State.IsValid()) State->StatsChanged.Remove(Changed); Changed.Reset(); State.Reset(); Super::NativeDestruct(); }
void UCelestItemSlotWidget::NativeTick(const FGeometry& Geometry,float DeltaTime)
{Super::NativeTick(Geometry,DeltaTime);RefreshSkillCooldown();}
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
            Position->SetVerticalAlignment(VAlign_Center);
        }
        SkillIcon->SetVisibility(ESlateVisibility::Collapsed);
        SetToolTipText(Data ? FText::FromString(CelestCompanions::DisplayName(*Pet)) : FText::GetEmpty());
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
    bCompanionCard=ItemDef && CelestCompanions::IsCard(ItemDef->Key);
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
            const auto* Pet=State->Progress.Companions.FindByPredicate([this](const auto& Entry){return Entry.Id==InstanceId;});
            if (Pet) Help=CelestCompanions::DisplayName(*Pet)+TEXT("\n")+Help;
        }
        if (Bar == -2)
        {
            if (!Help.IsEmpty()) Help += TEXT("\n\n");
            Help += TEXT("Doppelklick: ganzen Stapel entnehmen · Shift+Klick: Menge wählen\nShift+Ziehen: aufteilen");
        }
        else if (Bar == -1)
        {
            Help += bStoredMaterial ? TEXT("\n\nBei offenem Lager per Doppelklick einlagern")
                : TEXT("Doppelklick: benutzen; bei offenem Lager: ganzen Stapel einlagern");
            Help += TEXT("\nShift+Klick bei offenem Lager: Menge wählen · Shift+Ziehen: aufteilen");
        }
        else if (!bStoredMaterial)
            Help = TEXT("Klick: benutzen");
        const FText Tooltip=ItemDef?CelestItemInfo(*ItemDef,Item->Amount,*Help):FText::GetEmpty();
        if(Tooltip.IsEmpty()){SetToolTip(nullptr);SetToolTipText(FText::GetEmpty());}
        else if(!GetToolTipText().EqualTo(Tooltip)||!GetToolTip()||GetToolTip()==SkillTooltip)
        {SetToolTipText(Tooltip);SetToolTip(MakeCelestItemInfoBox(this,Tooltip));}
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
    if(Event.GetEffectingButton()==EKeys::RightMouseButton&&Bar>=-1&&State.IsValid()&&!InstanceId.IsEmpty())
    {
        auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer());
        const auto& Bag=State->Progress.Inventory;
        const auto* Item=Bag.Entries.FindByPredicate([this](const auto& Entry){return Entry.InstanceId==InstanceId;});
        FMenuBuilder Menu(true,nullptr);bool bHasFoodAction=false;
        if(PC&&Item)for(TActorIterator<ACelestCompanionActor> It(GetWorld());It;++It)
        {
            if(It->GetOwner()!=PC||!It->IsAlive())continue;
            const auto* Pet=State->Progress.Companions.FindByPredicate([&](const auto& Entry){return Entry.FormationSlot==It->GetHudFormationSlot();});
            if(!Pet||!CelestCompanions::AcceptsFood(Pet->Variant,Item->DefinitionId))continue;
            const FString PetId=Pet->Id,FoodId=InstanceId;
            const int32 Revision=Bag.Revision;
            TWeakObjectPtr<ACelestPlayerController> WeakPlayer(PC);
            Menu.AddMenuEntry(FText::FromString(TEXT("Verfüttern · ")+CelestCompanions::DisplayName(*Pet)),FText::GetEmpty(),FSlateIcon(),
                FUIAction(FExecuteAction::CreateLambda([WeakPlayer,PetId,FoodId,Revision]()
                {if(WeakPlayer.IsValid())WeakPlayer->ServerFeedCompanion(PetId,FoodId,Revision);})));
            bHasFoodAction=true;
        }
        if(bHasFoodAction)
        {
            FSlateApplication::Get().PushMenu(TakeWidget(),FWidgetPath(),Menu.MakeWidget(),Event.GetScreenSpacePosition(),FPopupTransitionEffect::ContextMenu);
            return FReply::Handled();
        }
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
    if(Bar<0&&Event.GetEffectingButton()==EKeys::LeftMouseButton&&!InstanceId.IsEmpty()&&!bItemDragStarted&&bShiftItemPress)
    {bShiftItemPress=false;if(HandleItemClick(true,false))return FReply::Handled();}
    if(Bar>=0&&Event.GetEffectingButton()==EKeys::LeftMouseButton&&!InstanceId.IsEmpty()&&!bItemDragStarted)
    {if(auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer()))PC->RequestUseItem(InstanceId);return FReply::Handled();}
    return FReply::Unhandled();
}
void UCelestItemSlotWidget::NativeOnDragDetected(const FGeometry&,const FPointerEvent&,UDragDropOperation*& Operation)
{
    if ((InstanceId.IsEmpty() && SkillNumber==0) || (Bar>=0 && State.IsValid() && State->Progress.ToolbarSettings.bIsLocked)) return;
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

ECelestItemClickAction UCelestItemSlotWidget::ResolveItemClick(int32 SourceBar,bool bStorageOpen,bool bShift,bool bDoubleClick)
{
    if(bStorageOpen&&(SourceBar==-1||SourceBar==-2)&&(bShift||bDoubleClick))
    {
        if(SourceBar==-1)return bShift?ECelestItemClickAction::DepositAmount:ECelestItemClickAction::DepositAll;
        return bShift?ECelestItemClickAction::WithdrawAmount:ECelestItemClickAction::WithdrawAll;
    }
    if(bDoubleClick&&!bShift&&SourceBar>=-1)return ECelestItemClickAction::Use;
    return ECelestItemClickAction::None;
}
bool UCelestItemSlotWidget::HandleItemClick(bool bShift,bool bDoubleClick)
{
    auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer());if(!PC)return false;
    const auto Action=ResolveItemClick(Bar,PC->IsStorageOpen(),bShift,bDoubleClick);
    if(Action==ECelestItemClickAction::None)return false;
    if(Action==ECelestItemClickAction::Use){if(!bCompanionCard)PC->RequestUseItem(InstanceId);}
    else PC->RequestItemTransfer(InstanceId,Action==ECelestItemClickAction::DepositAll||Action==ECelestItemClickAction::DepositAmount,
        Action==ECelestItemClickAction::DepositAmount||Action==ECelestItemClickAction::WithdrawAmount);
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
