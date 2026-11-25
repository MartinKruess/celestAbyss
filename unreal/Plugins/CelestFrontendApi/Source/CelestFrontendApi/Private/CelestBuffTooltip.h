#pragma once

#include "Components/Border.h"
#include "CelestBuffTooltip.generated.h"

class UTextBlock;
class UVerticalBox;
class UWidgetTree;

UCLASS()
class UCelestBuffTooltip : public UBorder
{
    GENERATED_BODY()
public:
    static UCelestBuffTooltip* Attach(UWidgetTree& Tree, UWidget& Icon, int32 SkillNumber);
    static FString FormatRemaining(double Seconds);
    void Update(const FString& Name, const FString& Kind, const FString& Summary,
                double Remaining, const TArray<TPair<FString,FString>>& Values);

private:
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestBuffStripTest;
#endif
    UPROPERTY() TObjectPtr<UTextBlock> Title;
    UPROPERTY() TObjectPtr<UTextBlock> Timer;
    UPROPERTY() TObjectPtr<UTextBlock> Category;
    UPROPERTY() TObjectPtr<UTextBlock> Description;
    UPROPERTY() TObjectPtr<UWidget> Divider;
    UPROPERTY() TObjectPtr<UVerticalBox> Rows;
    TArray<TPair<FString,FString>> DisplayedValues;
};
