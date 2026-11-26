#include "CelestSkillTooltipWidget.h"
#include "CelestSkillIcons.h"
#include "CelestUiStyle.h"
#include "CelestPassiveMechanics.h"
#include "CelestPlayerState.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Engine/Texture2D.h"

void UCelestSkillTooltipWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    BuildContent();
}
TSharedRef<SWidget> UCelestSkillTooltipWidget::RebuildWidget()
{
    BuildContent();
    return Super::RebuildWidget();
}
void UCelestSkillTooltipWidget::BuildContent()
{
    if (Content) return;
    Size=WidgetTree->ConstructWidget<USizeBox>(); WidgetTree->RootWidget=Size;
    auto* Border=WidgetTree->ConstructWidget<UBorder>();
    Border->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("0B1826")),8,CelestUi::Color(TEXT("344D60"))));
    Border->SetPadding(FMargin(16)); Size->AddChild(Border);
    auto* Scroll=WidgetTree->ConstructWidget<UScrollBox>(); Border->AddChild(Scroll);
    Content=WidgetTree->ConstructWidget<UVerticalBox>(); Scroll->AddChild(Content);
}
void UCelestSkillTooltipWidget::Text(const FString& Value,int32 FontSize,bool bHeading)
{
    auto* Label=WidgetTree->ConstructWidget<UTextBlock>();
    Label->SetText(FText::FromString(Value)); Label->SetFont(CelestUi::CompactFont(FontSize,bHeading));
    Label->SetColorAndOpacity(bHeading?CelestUi::Stamina():CelestUi::Ink()); Label->SetAutoWrapText(true);
    Content->AddChildToVerticalBox(Label)->SetPadding(FMargin(0,0,0,10)); Rendered+=Value+TEXT("\n");
}
void UCelestSkillTooltipWidget::Row(const FString& Label,const FString& Value,FLinearColor Color)
{
    auto* Line=WidgetTree->ConstructWidget<UHorizontalBox>();
    Content->AddChildToVerticalBox(Line)->SetPadding(FMargin(0,3,0,5));
    auto Make=[&](const FString& String,FLinearColor Tint,ETextJustify::Type Justify,float Weight)
    {
        auto* T=WidgetTree->ConstructWidget<UTextBlock>(); T->SetText(FText::FromString(String));
        T->SetFont(CelestUi::CompactFont(13)); T->SetColorAndOpacity(Tint); T->SetAutoWrapText(true); T->SetJustification(Justify);
        auto* Slot=Line->AddChildToHorizontalBox(T); FSlateChildSize Fill(ESlateSizeRule::Fill); Fill.Value=Weight; Slot->SetSize(Fill);
        Slot->SetPadding(FMargin(Justify==ETextJustify::Right?8:0,0,0,0));
    };
    Make(Label,CelestUi::Muted(),ETextJustify::Left,.56f); Make(Value,Color,ETextJustify::Right,.44f);
    Rendered+=Label+TEXT(": ")+Value+TEXT("\n");
}
void UCelestSkillTooltipWidget::Section(const FString& Label)
{
    auto* Rule=WidgetTree->ConstructWidget<UBorder>(); Rule->SetBrushColor(CelestUi::Color(TEXT("344D60")));
    auto* Height=WidgetTree->ConstructWidget<USizeBox>(); Height->SetHeightOverride(1); Rule->AddChild(Height);
    Content->AddChildToVerticalBox(Rule)->SetPadding(FMargin(0,12,0,16)); Text(Label,14,true);
}
void UCelestSkillTooltipWidget::Requirement(const FString& Label,bool bMet)
{ Row((bMet?TEXT("✓ "):TEXT("✗ "))+Label,bMet?TEXT("Erfüllt"):TEXT("Nicht erfüllt"),bMet?CelestUi::Accent():CelestUi::Error()); }
void UCelestSkillTooltipWidget::SetDetailArtworkWidth(float Width)
{
    DetailArtworkWidth=Width;
    if (!ArtworkSize || FMath::IsNearlyEqual(ArtworkSize->GetWidthOverride(),Width)) return;
    ArtworkSize->SetWidthOverride(Width);
    ArtworkSize->SetHeightOverride(Width/ArtworkAspectRatio);
}

void UCelestSkillTooltipWidget::Configure(const FCelestSkillSummary& Skill,int32 CharacterLevel,int32 Points,const TArray<FCelestSkillSummary>& Catalog,bool bFloating)
{
    if (!Content) TakeWidget();
    uint32 Hash=HashCombine(GetTypeHash(Skill.Number),GetTypeHash(Skill.LearnedLevel));
    Hash=HashCombine(Hash,GetTypeHash(CharacterLevel)); Hash=HashCombine(Hash,GetTypeHash(Points));
    Hash=HashCombine(Hash,GetTypeHash(Skill.Description)); Hash=HashCombine(Hash,GetTypeHash(Skill.MaximumLevel));
    Hash=HashCombine(Hash,GetTypeHash(Skill.MinimumCharacterLevel)); Hash=HashCombine(Hash,GetTypeHash(Skill.TooltipCategory));
    Hash=HashCombine(Hash,GetTypeHash(Skill.NextCost())); Hash=HashCombine(Hash,GetTypeHash(bFloating));
    for (const auto& S:Catalog) Hash=HashCombine(Hash,GetTypeHash(S.LearnedLevel));
    Hash=HashCombine(Hash,GetTypeHash(Skill.bFractionalPrerequisites));
    for (const auto& R:Skill.Requirements) { Hash=HashCombine(Hash,GetTypeHash(R.Number)); Hash=HashCombine(Hash,GetTypeHash(Skill.RequiredRank(R,Catalog))); }
    const int32 Rank=FMath::Max(1,Skill.LearnedLevel), Next=Skill.LearnedLevel+1;
    double BaseCooldown=-1;
    if(Skill.ProjectileRanks.IsValidIndex(Rank-1))BaseCooldown=Skill.ProjectileRanks[Rank-1].CooldownSeconds;
    else if(Skill.HealingRanks.IsValidIndex(Rank-1))BaseCooldown=Skill.HealingRanks[Rank-1].CooldownSeconds;
    else if(Skill.MovementBuffRanks.IsValidIndex(Rank-1))BaseCooldown=Skill.MovementBuffRanks[Rank-1].CooldownSeconds;
    else if(Skill.DashRanks.IsValidIndex(Rank-1))BaseCooldown=Skill.DashRanks[Rank-1].CooldownSeconds;
    FCelestSkillModifiers Modifiers;
    Modifiers.ManaMultiplier=Skill.DisplayManaMultiplier;
    Modifiers.CooldownSeconds=Skill.DisplayCooldownReduction;
    Modifiers.CastSeconds=Skill.DisplayCastReduction;
    double EffectiveCooldown=BaseCooldown>=0?CelestPassiveMechanics::Cooldown(FMath::Max(0.,BaseCooldown-Modifiers.CooldownSeconds),Catalog):-1;
    if(BaseCooldown>=0)if(auto* Owner=GetOwningPlayer())if(auto* State=Owner->GetPlayerState<ACelestPlayerState>())EffectiveCooldown=State->EffectiveSkillCooldown(BaseCooldown,Skill.Number);
    double BaseMana=-1,BaseCast=-1;
    if(Skill.ProjectileRanks.IsValidIndex(Rank-1)){BaseMana=Skill.ProjectileRanks[Rank-1].Mana;BaseCast=Skill.ProjectileRanks[Rank-1].CastSeconds;}
    else if(Skill.HealingRanks.IsValidIndex(Rank-1)){BaseMana=Skill.HealingRanks[Rank-1].Mana;BaseCast=Skill.HealingRanks[Rank-1].CastSeconds;}
    else if(Skill.MovementBuffRanks.IsValidIndex(Rank-1)){BaseMana=Skill.MovementBuffRanks[Rank-1].Mana;BaseCast=Skill.MovementBuffRanks[Rank-1].CastSeconds;}
    double DashCost=-1;
    if(Skill.DashRanks.IsValidIndex(Rank-1))if(auto* Owner=GetOwningPlayer())if(auto* State=Owner->GetPlayerState<ACelestPlayerState>())if(State->bCharacterLoaded&&State->Stamina.bReady)DashCost=State->EffectiveDashStaminaCost(Skill.DashRanks[Rank-1].StaminaFraction);
    Hash=HashCombine(Hash,GetTypeHash(DashCost));
    Hash=HashCombine(Hash,GetTypeHash(EffectiveCooldown));
    for (const auto& C:Skill.TooltipRows)
    {
        Hash=HashCombine(Hash,GetTypeHash(C.Label));
        if (C.Values.IsValidIndex(Rank-1)) Hash=HashCombine(Hash,GetTypeHash(C.Values[Rank-1]));
        if (C.Values.IsValidIndex(Next-1)) Hash=HashCombine(Hash,GetTypeHash(C.Values[Next-1]));
    }
    if (bConfigured && Hash==LastHash) return; LastHash=Hash; bConfigured=true;
    if (bFloating) { Size->SetWidthOverride(400); Size->SetMaxDesiredHeight(620); }
    else { Size->ClearWidthOverride(); Size->ClearMaxDesiredHeight(); }
    Content->ClearChildren(); Rendered.Reset();
    ArtworkSize=nullptr;
    Text(Skill.Name,18,true);
    if (!bFloating)
    {
        if (auto* Texture=CelestSkillIcon(Skill.Number); Texture && Texture->GetSizeX()>0 && Texture->GetSizeY()>0)
        {
            ArtworkAspectRatio=float(Texture->GetSizeX())/Texture->GetSizeY();
            ArtworkSize=WidgetTree->ConstructWidget<USizeBox>();
            auto* Artwork=WidgetTree->ConstructWidget<UImage>();
            Artwork->SetBrushFromTexture(Texture);
            ArtworkSize->AddChild(Artwork);
            auto* ArtworkSlot=Content->AddChildToVerticalBox(ArtworkSize);
            ArtworkSlot->SetHorizontalAlignment(HAlign_Center);
            ArtworkSlot->SetPadding(FMargin(0,0,0,12));
            SetDetailArtworkWidth(DetailArtworkWidth);
        }
    }
    Row(Skill.TooltipCategory.IsEmpty()?TEXT("Fähigkeit"):Skill.TooltipCategory,FString::Printf(TEXT("Stufe %d / %d"),Skill.LearnedLevel,Skill.MaximumLevel),CelestUi::Stamina());
    Section(TEXT("Beschreibung")); Text(Skill.Description);
    Section(Skill.LearnedLevel==0?TEXT("Vorschau auf Stufe 1"):TEXT("Aktuelle Skillwerte"));
    if (Skill.LearnedLevel==0) Text(TEXT("Noch nicht erlernt."));
    for (const auto& C:Skill.TooltipRows) if (C.Values.IsValidIndex(Rank-1) && C.Values[Rank-1]!=TEXT("—"))
        Row(C.Key==TEXT("cooldown")&&EffectiveCooldown>=0&&EffectiveCooldown<BaseCooldown?TEXT("Basisabklingzeit"):C.Label,C.Values[Rank-1],C.Key.StartsWith(TEXT("cost."))?CelestUi::Color(TEXT("8BC9F0")):CelestUi::Ink());
    if(DashCost>=0)Row(TEXT("Ausdauerkosten aktuell"),FString::Printf(TEXT("%s Punkte"),*FString::SanitizeFloat(DashCost*100)),CelestUi::Accent());
    if(BaseMana>=0&&Modifiers.ManaMultiplier<1)Row(TEXT("Manakosten mit Passiven"),FString::SanitizeFloat(BaseMana*Modifiers.ManaMultiplier),CelestUi::Accent());
    if(BaseCast>=0&&Modifiers.CastSeconds>0)Row(TEXT("Castzeit mit Passiven"),FString::Printf(TEXT("%s s"),*FString::SanitizeFloat(FMath::Max(0.,BaseCast-Modifiers.CastSeconds))),CelestUi::Accent());
    if(EffectiveCooldown>=0&&EffectiveCooldown<BaseCooldown)
        Row(TEXT("Abklingzeit mit Passiven"),FString::Printf(TEXT("%s s"),*FString::SanitizeFloat(EffectiveCooldown)),CelestUi::Accent());
    const bool bMax=Skill.LearnedLevel>=Skill.MaximumLevel;
    if (bMax) { Section(TEXT("✓ Maximale Skillstufe erreicht")); }
    else if (Skill.LearnedLevel>0)
    {
        Section(FString::Printf(TEXT("Nächste Stufe (%d)"),Next)); bool bAny=false;
        for (const auto& C:Skill.TooltipRows) if (C.Values.IsValidIndex(Next-1) && C.Values.IsValidIndex(Rank-1) && C.Values[Next-1]!=C.Values[Rank-1])
        { Row(C.Label,C.Values[Rank-1]+TEXT(" → ")+C.Values[Next-1],CelestUi::Accent()); bAny=true; }
        if (!bAny) Text(TEXT("Die angezeigten Werte bleiben unverändert."));
    }
    if (!bMax)
    {
        Section(FString::Printf(TEXT("Voraussetzungen für Stufe %d"),Next));
        Requirement(Skill.MinimumCharacterLevel>0?FString::Printf(TEXT("Charakterlevel %d"),Skill.MinimumCharacterLevel):TEXT("Charakterlevel nicht verfügbar"),Skill.MinimumCharacterLevel>0 && CharacterLevel>=Skill.MinimumCharacterLevel);
        for (const auto& R:Skill.Requirements)
        {
            const auto* Parent=Catalog.FindByPredicate([&R](const auto& S){return S.Number==R.Number;});
            const int32 Required=Skill.RequiredRank(R,Catalog);
            Requirement(Parent?FString::Printf(TEXT("%s Stufe %d"),*Parent->Name,Required):TEXT("Vorgänger noch nicht verfügbar"),Parent && Parent->bLearnedLevelKnown && Parent->LearnedLevel>=Required);
        }
        const int32 Cost=Skill.NextCost();
        Requirement(Cost>=0?FString::Printf(TEXT("%d Skillpunkte"),Cost):TEXT("Skillpunktkosten nicht verfügbar"),Cost>=0 && Points>=Cost);
    }
}
