#include "CelestSkillsWidget.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestChoiceButton.h"
#include "CelestCloseButton.h"
#include "CelestSkillNodeWidget.h"
#include "CelestSkillTreeLinks.h"
#include "CelestSkillCanvas.h"
#include "CelestSkillTreeLayout.h"
#include "CelestUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/ScaleBox.h"

namespace
{
    FString Kind(const FCelestSkillSummary& Skill)
    {
        if (Skill.Type == TEXT("passive")) return TEXT("Passiv");
        if (Skill.Type == TEXT("selfBuff")) return TEXT("Selbstbuff");
        if (Skill.Type == TEXT("buff")) return TEXT("Buff");
        return TEXT("Aktiv");
    }

}
UTextBlock* UCelestSkillsWidget::MakeText(const FString& Value, int32 Size, bool Muted)
{
    auto* Label = WidgetTree->ConstructWidget<UTextBlock>();
    Label->SetText(FText::FromString(Value)); Label->SetFont(CelestUi::Font(Size));
    Label->SetColorAndOpacity(Muted ? CelestUi::Muted() : CelestUi::Ink()); Label->SetAutoWrapText(true);
    return Label;
}
void UCelestSkillsWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized(); SetIsFocusable(true);
    auto* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(); WidgetTree->RootWidget = Canvas;
    SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    auto Background=[&](const FName Name)
    {
        auto* B=WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(),Name);
        B->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("101F2D")),0,FLinearColor::Transparent,0));
        B->SetVisibility(ESlateVisibility::Visible); B->SetPadding(FMargin(0)); Canvas->AddChildToCanvas(B); return B;
    };
    MainBackground=Background(TEXT("SkillsMainBackground"));
    LeftWing=Background(TEXT("SkillsLeftWing")); RightWing=Background(TEXT("SkillsRightWing"));
    auto* Header=WidgetTree->ConstructWidget<UHorizontalBox>();
    HeaderSlot=Canvas->AddChildToCanvas(Header);
    auto* Heading=MakeText(TEXT("Fähigkeiten"),18); Heading->SetAutoWrapText(false);
    auto* HeadingSlot=Header->AddChildToHorizontalBox(Heading); HeadingSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); HeadingSlot->SetVerticalAlignment(VAlign_Center);
    Points=MakeText(TEXT("Skillpunkte: —"),14); Points->SetAutoWrapText(false); Points->SetColorAndOpacity(CelestUi::Accent());
    auto* PointsSlot=Header->AddChildToHorizontalBox(Points); PointsSlot->SetPadding(FMargin(16,0,20,0)); PointsSlot->SetVerticalAlignment(VAlign_Center);
    auto* CloseSize=WidgetTree->ConstructWidget<USizeBox>(); CloseSize->SetWidthOverride(28); CloseSize->SetHeightOverride(28);
    Header->AddChildToHorizontalBox(CloseSize)->SetVerticalAlignment(VAlign_Center);
    auto* CloseButton=WidgetTree->ConstructWidget<UCelestCloseButton>(); CloseSize->AddChild(CloseButton);
    CloseButton->SetToolTipText(FText::FromString(TEXT("Fähigkeiten schließen (K)"))); CloseButton->OnClicked.AddDynamic(this,&UCelestSkillsWidget::Close);
    PanCanvas=CreateWidget<UCelestSkillCanvas>(GetOwningPlayer()); PanCanvas->TakeWidget();
    TreeSlot=Canvas->AddChildToCanvas(PanCanvas); TreeCanvas=PanCanvas->GetCanvas();
    LowerLeftCanvas=CreateWidget<UCelestSkillCanvas>(GetOwningPlayer()); LowerLeftCanvas->ShareViewWith(PanCanvas); LowerLeftCanvas->TakeWidget();
    LowerRightCanvas=CreateWidget<UCelestSkillCanvas>(GetOwningPlayer()); LowerRightCanvas->ShareViewWith(PanCanvas); LowerRightCanvas->TakeWidget();
    LowerLeftSlot=Canvas->AddChildToCanvas(LowerLeftCanvas); LowerRightSlot=Canvas->AddChildToCanvas(LowerRightCanvas);
    Empty=MakeText(TEXT("Skills werden geladen …"),14,true); auto* EmptySlot=Canvas->AddChildToCanvas(Empty); EmptySlot->SetPosition({24,64}); EmptySlot->SetAutoSize(true);
    auto* DetailPanel=WidgetTree->ConstructWidget<UBorder>();
    DetailPanel->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("0B1826")),0,CelestUi::Color(TEXT("344D60")))); DetailPanel->SetPadding(FMargin(16));
    DetailSlot=Canvas->AddChildToCanvas(DetailPanel);
    auto* DetailColumn = WidgetTree->ConstructWidget<UVerticalBox>(); DetailPanel->AddChild(DetailColumn);
    DetailTitle = MakeText(TEXT("Skill auswählen"),22); DetailColumn->AddChildToVerticalBox(DetailTitle)->SetPadding(FMargin(0,0,0,14));
    DetailMeta = MakeText(TEXT(""),14,true); DetailColumn->AddChildToVerticalBox(DetailMeta)->SetPadding(FMargin(0,0,0,20));
    Requirements=MakeText(TEXT(""),14,true);
    DetailColumn->AddChildToVerticalBox(Requirements)->SetPadding(FMargin(0,0,0,20));
    auto* DetailScroll = WidgetTree->ConstructWidget<UScrollBox>(); DetailColumn->AddChildToVerticalBox(DetailScroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    DetailDescription = MakeText(TEXT("Wähle links eine Fähigkeit, um ihre Beschreibung anzusehen.")); DetailScroll->AddChild(DetailDescription);
    LearnButton=WidgetTree->ConstructWidget<UButton>(); LearnButton->SetStyle(CelestUi::Button(true));
    LearnLabel=MakeText(TEXT("Lernen"),14); LearnLabel->SetAutoWrapText(false); LearnButton->AddChild(LearnLabel);
    LearnButton->OnClicked.AddDynamic(this,&UCelestSkillsWidget::Learn);
    DetailColumn->AddChildToVerticalBox(LearnButton)->SetPadding(FMargin(0,16,0,0));

}
void UCelestSkillsWidget::BindState(ACelestPlayerState* NewState)
{
    if (State.IsValid()) State->StatsChanged.Remove(Changed);
    State=NewState; Changed.Reset(); bHasCatalog=false;
    if (State.IsValid()) Changed=State->StatsChanged.AddUObject(this,&UCelestSkillsWidget::Refresh);
    Refresh();
}
void UCelestSkillsWidget::NativeConstruct()
{ Super::NativeConstruct(); if (auto* PC=GetOwningPlayer()) BindState(PC->GetPlayerState<ACelestPlayerState>()); }
void UCelestSkillsWidget::NativeDestruct()
{ if (State.IsValid()) State->StatsChanged.Remove(Changed); Changed.Reset(); State.Reset(); Super::NativeDestruct(); }
void UCelestSkillsWidget::Refresh()
{
    if (!Points) return;
    const bool Ready=State.IsValid() && State->bCharacterLoaded;
    Points->SetText(FText::FromString(Ready ? FString::Printf(TEXT("Level %d  ·  Skillpunkte: %d"),State->Progress.Level,State->Progress.Skillpoints) : TEXT("Skillpunkte: —")));
    uint32 Hash=Ready ? GetTypeHash(State->Progress.Level) : 0;
    Hash=HashCombine(Hash,GetTypeHash(State.IsValid() && State->bSkillsLoaded));
    if (State.IsValid()) for (const auto& Skill:State->Skills)
    {
        Hash=HashCombine(Hash,GetTypeHash(Skill.Number)); Hash=HashCombine(Hash,GetTypeHash(Skill.Name));
        Hash=HashCombine(Hash,GetTypeHash(Skill.Description)); Hash=HashCombine(Hash,GetTypeHash(Skill.Type));
        Hash=HashCombine(Hash,GetTypeHash(Skill.MinimumCharacterLevel)); Hash=HashCombine(Hash,GetTypeHash(Skill.MaximumLevel));
        Hash=HashCombine(Hash,GetTypeHash(Skill.FirstPointCost)); Hash=HashCombine(Hash,GetTypeHash(Skill.LearnedLevel));
        Hash=HashCombine(Hash,GetTypeHash(Skill.bLearnedLevelKnown));
    }
    if (!bHasCatalog || Hash!=CatalogHash) { CatalogHash=Hash; bHasCatalog=true; RebuildCards(); }
    RefreshSelection();
    if (PendingAnimation>0 && State.IsValid())
    {
        const auto* Skill=State->Skills.FindByPredicate([this](const auto& S){return S.Number==PendingAnimation;});
        if (Skill && Skill->LearnedLevel>=PendingRank && Links) { for (const auto& L:AllLinks) { L->AnimationTarget=PendingAnimation; L->Preview(); } PendingAnimation=0; }
    }
}
void UCelestSkillsWidget::RebuildCards()
{
    if (!TreeCanvas) return;
    Nodes.Reset(); AllLinks.Reset();
    TArray<const FCelestSkillSummary*> Visible;
    if (State.IsValid() && State->bSkillsLoaded) for (const auto& Skill:State->Skills) Visible.Add(&Skill);
    Visible.Sort([](const FCelestSkillSummary& A,const FCelestSkillSummary& B)
    { if (A.bRaceCore!=B.bRaceCore) return A.bRaceCore; return A.MinimumCharacterLevel==B.MinimumCharacterLevel ? A.Number<B.Number : A.MinimumCharacterLevel<B.MinimumCharacterLevel; });
    Empty->SetVisibility(Visible.IsEmpty()?ESlateVisibility::SelfHitTestInvisible:ESlateVisibility::Collapsed);
    if (!Visible.ContainsByPredicate([this](const auto* S){return S->Number==SelectedNumber;})) SelectedNumber=Visible.IsEmpty()?INDEX_NONE:Visible[0]->Number;
    const auto Layout=CelestSkillTree::Arrange(State.IsValid()?State->Skills:TArray<FCelestSkillSummary>());
    for (auto* Fragment:{PanCanvas.Get(),LowerLeftCanvas.Get(),LowerRightCanvas.Get()})
    {
    auto* FragmentCanvas=Fragment->GetCanvas(); FragmentCanvas->ClearChildren(); Fragment->SetDimensions(Layout.Dimensions);
    Links=WidgetTree->ConstructWidget<UCelestSkillTreeLinks>(); AllLinks.Add(Links); Links->Dimensions=Layout.Dimensions; Links->Selected=SelectedNumber;
    auto* LinkSlot=FragmentCanvas->AddChildToCanvas(Links); LinkSlot->SetSize(Layout.Dimensions); Links->SetVisibility(ESlateVisibility::HitTestInvisible);
    Links->Edges=CelestSkillTree::Connect(Layout,State.IsValid()?State->Skills:TArray<FCelestSkillSummary>());
    for (const auto& Placement:Layout.Nodes) Links->NodePositions.Add(Placement.Number,Placement.Position);
    for (const auto& Placement:Layout.Nodes)
    {
        const auto* Skill=State->Skills.FindByPredicate([&Placement](const auto& S){return S.Number==Placement.Number;});
        if (!Skill) continue;
        auto* Node=CreateWidget<UCelestSkillNodeWidget>(GetOwningPlayer()); Node->TakeWidget(); Node->Configure(*Skill,State->Progress.Level);
        Node->Chosen.AddUObject(this,&UCelestSkillsWidget::ChooseNode); Node->LearnRequested.AddUObject(this,&UCelestSkillsWidget::LearnNode); Node->SetSelected(Skill->Number==SelectedNumber); Nodes.Add(Node);
        auto* NodeSlot=FragmentCanvas->AddChildToCanvas(Node); NodeSlot->SetPosition(Placement.Position); NodeSlot->SetSize({184,120}); NodeSlot->SetZOrder(1);
    }
    }
}
void UCelestSkillsWidget::ChooseNode(int32 Number) { SelectedNumber=Number; RefreshSelection(); }
void UCelestSkillsWidget::Learn()
{
    const auto* Skill=State.IsValid()?State->Skills.FindByPredicate([this](const auto& S){return S.Number==SelectedNumber;}):nullptr;
    if (Skill && (Skill->CanLearn(State->Progress.Level,State->Progress.Skillpoints) && Skill->PrerequisitesMet(State->Skills)))
        if (auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer())) PC->ServerLearnSkill(Skill->Number,Skill->LearnedLevel);
}
void UCelestSkillsWidget::LearnConfirmed(int32 Number,int32 Rank)
{ PendingAnimation=Number; PendingRank=Rank; Refresh(); }
void UCelestSkillsWidget::RefreshSelection()
{
    for (const auto& Node:Nodes) Node->SetSelected(Node->Number==SelectedNumber);
    for (const auto& L:AllLinks) { L->Selected=SelectedNumber; L->InvalidateLayoutAndVolatility(); }
    const auto* Skill=State.IsValid()?State->Skills.FindByPredicate([this](const auto& Value){ return Value.Number==SelectedNumber; }):nullptr;
    if (!Skill) { DetailTitle->SetText(FText::FromString(TEXT("Skill auswählen"))); DetailMeta->SetText(FText::GetEmpty()); DetailDescription->SetText(FText::GetEmpty()); Requirements->SetText(FText::GetEmpty()); LearnButton->SetIsEnabled(false); return; }
    DetailTitle->SetText(FText::FromString(Skill->Name));
    const FString Level=Skill->MinimumCharacterLevel<0?TEXT("offen"):FString::FromInt(Skill->MinimumCharacterLevel);
    DetailMeta->SetText(FText::FromString(FString::Printf(TEXT("%s · Stufe %d / %d"),*Kind(*Skill),Skill->LearnedLevel,Skill->MaximumLevel)));
    const bool LaterPending=Skill->LearnedLevel>=Skill->DefinedLearningRanks && !Skill->bFurtherLevelsDefined && Skill->LearnedLevel<Skill->MaximumLevel;
    FString Conditions=TEXT("Voraussetzungen\n");
    Conditions+=Skill->MinimumCharacterLevel<0?TEXT("Charakterlevel noch offen"):FString::Printf(TEXT("Charakterlevel %s  %s"),*Level,State->Progress.Level>=Skill->MinimumCharacterLevel?TEXT("– erfüllt"):TEXT("– nicht erreicht"));
    for (const auto& R:Skill->Requirements)
    {
        const auto* Required=State->Skills.FindByPredicate([&R](const auto& S){return S.Number==R.Number;});
        const bool Met=Required && Required->LearnedLevel>=Skill->RequiredRank(R);
        Conditions+=FString::Printf(TEXT("\n%s Stufe %d – %s"),Required?*Required->Name:TEXT("Unentdeckte Fähigkeit"),Skill->RequiredRank(R),Met?TEXT("erfüllt"):TEXT("nicht erreicht"));
    }
    if (LaterPending) Conditions+=TEXT("\nLernlevel für weitere Stufen noch offen");
    const int32 NextCost=Skill->NextCost();
    if (Skill->LearnedLevel<Skill->MaximumLevel) Conditions+=NextCost>=0?FString::Printf(TEXT("\n%d Skillpunkte  (%d vorhanden)"),NextCost,State->Progress.Skillpoints):TEXT("\nKosten noch offen");
    Requirements->SetText(FText::FromString(Conditions));
    const bool Maxed=Skill->LearnedLevel>=Skill->MaximumLevel;
    LearnLabel->SetText(FText::FromString(Maxed?TEXT("Vollständig gelernt"):FString::Printf(TEXT("Stufe %d lernen · %s SP"),Skill->LearnedLevel+1,NextCost<0?TEXT("?"):*FString::FromInt(NextCost))));
    LearnButton->SetIsEnabled((Skill->CanLearn(State->Progress.Level,State->Progress.Skillpoints) && Skill->PrerequisitesMet(State->Skills)));
    DetailDescription->SetText(FText::FromString(Skill->Description.IsEmpty()?TEXT("Noch keine Beschreibung vorhanden."):Skill->Description));
}
void UCelestSkillsWidget::Close()
{ if (auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer())) PC->ToggleSkills(); }

void UCelestSkillsWidget::LearnNode(int32 Number) { ChooseNode(Number); Learn(); }
void UCelestSkillsWidget::NativeTick(const FGeometry& Geometry,float Delta)
{
    Super::NativeTick(Geometry,Delta);
    const FVector2D View=Geometry.GetLocalSize(); if (View.X<=0 || View.Y<=0) return;
    const float NotchWidth=710, NotchHeight=244;
    const float NotchLeft=FMath::Max(0.f,float((View.X-NotchWidth)*.5));
    const float NotchRight=FMath::Min(float(View.X),NotchLeft+NotchWidth);
    const float TopHeight=FMath::Max(80.f,float(View.Y)-NotchHeight);
    auto Place=[](UWidget* W,FVector2D P,FVector2D Size)
    { auto* S=Cast<UCanvasPanelSlot>(W->Slot); S->SetPosition(P); S->SetSize(Size); };
    Place(MainBackground,{0,0},{View.X,TopHeight});
    Place(LeftWing,{0,TopHeight},{NotchLeft,View.Y-TopHeight});
    Place(RightWing,{NotchRight,TopHeight},{View.X-NotchRight,View.Y-TopHeight});
    HeaderSlot->SetPosition({24,8}); HeaderSlot->SetSize({View.X-48,36});
    const float Details=FMath::Clamp(float(View.X/3-300),280.f,460.f);
    const float DetailLeft=View.X-Details-16;
    TreeSlot->SetPosition({16,56}); TreeSlot->SetSize({FMath::Max(120.f,DetailLeft-32),FMath::Max(60.f,TopHeight-72)});
    // Three clipped viewports share one pan/zoom state. The lower centre has no widget at all.
    const float TreeWidth=FMath::Max(120.f,DetailLeft-32), UpperHeight=FMath::Max(60.f,TopHeight-72);
    const float LowerY=56+UpperHeight;
    const FVector2D FullView(TreeWidth,UpperHeight);
    PanCanvas->SetFragment({0,0},FullView);
    const float LeftWidth=FMath::Max(0.f,FMath::Min(TreeWidth,NotchLeft-16));
    LowerLeftSlot->SetPosition({16,LowerY}); LowerLeftSlot->SetSize({LeftWidth,FMath::Max(0.f,float(View.Y-LowerY-16))});
    LowerLeftCanvas->SetFragment({0,UpperHeight},FullView);
    const float RightStart=FMath::Max(0.f,NotchRight-16), RightWidth=FMath::Max(0.f,TreeWidth-RightStart);
    LowerRightSlot->SetPosition({16+RightStart,LowerY}); LowerRightSlot->SetSize({RightWidth,FMath::Max(0.f,float(View.Y-LowerY-16))});
    LowerRightCanvas->SetFragment({RightStart,UpperHeight},FullView);
    LowerRightCanvas->SetVisibility(RightWidth>0?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    DetailSlot->SetPosition({DetailLeft,56});
    DetailSlot->SetSize({Details,FMath::Max(60.f,float((DetailLeft>=NotchRight?View.Y:TopHeight)-72))});
}
