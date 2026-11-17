#include "CelestChoiceButton.h"
void UCelestChoiceButton::InitializeChoice(const FString& Key)
{ ChoiceKey = Key; OnClicked.AddUniqueDynamic(this, &UCelestChoiceButton::Clicked); }
void UCelestChoiceButton::Clicked() { if (GetIsEnabled()) ChoiceClicked.Broadcast(ChoiceKey); }
