#include "CelestSkillNodeWidget.h"
#include "CelestUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/Image.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"
#include "CelestItemSlotWidget.h"
#include "CelestSkillTooltipWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"

void UCelestSkillNodeWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    auto* Size=WidgetTree->ConstructWidget<USizeBox>(); Size->SetWidthOverride(184); Size->SetHeightOverride(120); WidgetTree->RootWidget=Size;
    auto* Canvas=WidgetTree->ConstructWidget<UCanvasPanel>(); Size->AddChild(Canvas);
    auto Place=[Canvas](UWidget* Widget,FVector2D Position,FVector2D Dimensions) { auto* Slot=Canvas->AddChildToCanvas(Widget); Slot->SetPosition(Position); Slot->SetSize(Dimensions); };
    if (auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/UI/Materials/M_UI_SkillGlow.M_UI_SkillGlow"),nullptr,LOAD_NoWarn))
    {
        Glow=UMaterialInstanceDynamic::Create(Material,this);
        auto* Aura=WidgetTree->ConstructWidget<UImage>(); Aura->SetBrushFromMaterial(Glow); Aura->SetVisibility(ESlateVisibility::HitTestInvisible);
        Place(Aura,{36,-4},{112,112});
    }
    NodeButton=WidgetTree->ConstructWidget<UButton>();
    Place(NodeButton,{56,16},{72,72});
    Icon=WidgetTree->ConstructWidget<UImage>(); NodeButton->AddChild(Icon);
    if (auto* IconSlot=Cast<UButtonSlot>(Icon->Slot))
    { IconSlot->SetHorizontalAlignment(HAlign_Fill); IconSlot->SetVerticalAlignment(VAlign_Fill); }
    NodeButton->OnClicked.AddDynamic(this,&UCelestSkillNodeWidget::Clicked);
    NodeButton->OnHovered.AddDynamic(this,&UCelestSkillNodeWidget::Hovered);
    NodeButton->OnUnhovered.AddDynamic(this,&UCelestSkillNodeWidget::Unhovered);
    auto* RankBox=WidgetTree->ConstructWidget<UBorder>(); RankBox->SetBrush(CelestUi::Rounded(FLinearColor(0,0,0,.8f),2,FLinearColor::Transparent,0)); RankBox->SetPadding(FMargin(3,1));
    RankBox->SetVisibility(ESlateVisibility::HitTestInvisible); Place(RankBox,{82,65},{43,20});
    RankLabel=WidgetTree->ConstructWidget<UTextBlock>(); RankLabel->SetFont(CelestUi::CompactFont(10)); RankLabel->SetColorAndOpacity(FLinearColor::White); RankLabel->SetJustification(ETextJustify::Center); RankBox->AddChild(RankLabel);
    SetSelected(false);
}
void UCelestSkillNodeWidget::Configure(const FCelestSkillSummary& Skill,int32 CharacterLevel)
{
    Number=Skill.Number; bCanDrag=Skill.bLearnedLevelKnown && Skill.LearnedLevel>0 && Skill.Type!=TEXT("passive");
    // Art placeholders only: this does not classify the skill's damage or scaling.
    const TCHAR* Path=Number%2?TEXT("/Game/UI/Icons/Skills/T_SkillPhysical.T_SkillPhysical"):TEXT("/Game/UI/Icons/Skills/T_SkillMagical.T_SkillMagical");
    Icon->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,Path,nullptr,LOAD_NoWarn));
    const bool LevelLocked=Skill.MinimumCharacterLevel>CharacterLevel;
    Icon->SetRenderOpacity(LevelLocked?.48f:1.f);
    RankLabel->SetText(FText::FromString(Skill.bLearnedLevelKnown?FString::Printf(TEXT("%d / %d"),Skill.LearnedLevel,Skill.MaximumLevel):FString::Printf(TEXT("0 / %d"),Skill.MaximumLevel)));
}
void UCelestSkillNodeWidget::UpdateTooltip(int32 CharacterLevel,int32 Points,const TArray<FCelestSkillSummary>& Catalog)
{
    const auto* Skill=Catalog.FindByPredicate([this](const auto& S){return S.Number==Number;});
    if (!Skill) return;
    if (!Tooltip) { Tooltip=CreateWidget<UCelestSkillTooltipWidget>(GetOwningPlayer()); NodeButton->SetToolTip(Tooltip); }
    Tooltip->Configure(*Skill,CharacterLevel,Points,Catalog);
}
void UCelestSkillNodeWidget::SetSelected(bool Selected)
{
    bSelected=Selected;
    auto Style=CelestUi::Button(false);
    const auto Gold=CelestUi::Color(TEXT("CAA66B"));
    const auto SelectedGold=CelestUi::Color(TEXT("FFD36A"));
    Style.SetNormal(CelestUi::Rounded(CelestUi::Color(TEXT("080E16")),3,Selected?SelectedGold:Gold,Selected?2.f:1.f));
    Style.SetHovered(CelestUi::Rounded(CelestUi::Color(TEXT("2B2418")),3,SelectedGold,2));
    Style.SetPressed(Style.Hovered); Style.SetNormalPadding(FMargin(4)); Style.SetPressedPadding(FMargin(4));
    NodeButton->SetStyle(Style);
    if (Glow) { Glow->SetVectorParameterValue(TEXT("Tint"),Selected?SelectedGold:Gold); Glow->SetScalarParameterValue(TEXT("Strength"),Selected?1.25f:.32f); }
}
void UCelestSkillNodeWidget::Clicked() { Chosen.Broadcast(Number); }
void UCelestSkillNodeWidget::Hovered() { if (Glow) Glow->SetScalarParameterValue(TEXT("Strength"),1.f); }
void UCelestSkillNodeWidget::Unhovered() { if (Glow) Glow->SetScalarParameterValue(TEXT("Strength"),bSelected?1.25f:.32f); }


void UCelestSkillNodeWidget::NativeConstruct()
{
    Super::NativeConstruct();
    NodeButton->TakeWidget()->SetOnMouseDoubleClick(FPointerEventHandler::CreateUObject(this,&UCelestSkillNodeWidget::DoubleClicked));
}
FReply UCelestSkillNodeWidget::DoubleClicked(const FGeometry&,const FPointerEvent& Event)
{
    if (Event.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
    Chosen.Broadcast(Number); LearnRequested.Broadcast(Number); return FReply::Handled();
}

FReply UCelestSkillNodeWidget::NativeOnPreviewMouseButtonDown(const FGeometry&,const FPointerEvent& Event)
{
    if (!bCanDrag || Event.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
    Chosen.Broadcast(Number);
    return UWidgetBlueprintLibrary::DetectDragIfPressed(Event,this,EKeys::LeftMouseButton).NativeReply;
}
void UCelestSkillNodeWidget::NativeOnDragDetected(const FGeometry&,const FPointerEvent&,UDragDropOperation*& Operation)
{
    if (!bCanDrag) return;
    auto* Drag=NewObject<UCelestItemDragOperation>(); Drag->SkillNumber=Number;
    auto* Visual=NewObject<USizeBox>(Drag); Visual->SetWidthOverride(56); Visual->SetHeightOverride(56);
    auto* Picture=NewObject<UImage>(Visual); Picture->SetBrush(Icon->GetBrush()); Visual->AddChild(Picture);
    Drag->DefaultDragVisual=Visual; Drag->Pivot=EDragPivot::CenterCenter; Operation=Drag;
}
