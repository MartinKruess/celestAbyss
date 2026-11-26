#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestSkills.h"
#include "CelestSkillTooltipWidget.generated.h"

// Shared by hover cards and the selected-skill detail panel. Values come from
// the server's rank columns; the widget never evaluates combat formulas.
UCLASS()
class CELESTFRONTENDAPI_API UCelestSkillTooltipWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    void Configure(const FCelestSkillSummary& Skill,int32 CharacterLevel,int32 Points,const TArray<FCelestSkillSummary>& Catalog,bool bFloating=true);
    void SetDetailArtworkWidth(float Width);
    FString PlainText() const { return Rendered; }
protected:
    virtual void NativeOnInitialized() override;
    virtual TSharedRef<SWidget> RebuildWidget() override;
private:
    UPROPERTY(Transient) TObjectPtr<class UVerticalBox> Content;
    UPROPERTY(Transient) TObjectPtr<class USizeBox> Size;
    UPROPERTY(Transient) TObjectPtr<class USizeBox> ArtworkSize;
    float DetailArtworkWidth=0.f;
    float ArtworkAspectRatio=1.f;
    uint32 LastHash=0;
    bool bConfigured=false;
    FString Rendered;
    void BuildContent();
    void Text(const FString& Value,int32 FontSize=13,bool bHeading=false);
    void Row(const FString& Label,const FString& Value,FLinearColor Color);
    void Section(const FString& Label);
    void Requirement(const FString& Label,bool bMet);
};
