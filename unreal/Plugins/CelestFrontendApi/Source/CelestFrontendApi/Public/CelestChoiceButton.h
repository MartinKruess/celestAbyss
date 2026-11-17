#pragma once
#include "CoreMinimal.h"
#include "Components/Button.h"
#include "CelestChoiceButton.generated.h"
DECLARE_MULTICAST_DELEGATE_OneParam(FCelestChoiceClicked, const FString&);

// Reusable keyed selection button for race choices and class cards.
UCLASS()
class CELESTFRONTENDAPI_API UCelestChoiceButton : public UButton
{
    GENERATED_BODY()
public:
    FString ChoiceKey;
    FCelestChoiceClicked ChoiceClicked;
    void InitializeChoice(const FString& Key);
private:
    UFUNCTION() void Clicked();
};
