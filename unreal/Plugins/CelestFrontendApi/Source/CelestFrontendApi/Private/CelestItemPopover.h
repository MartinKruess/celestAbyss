#pragma once
#include "CoreMinimal.h"
class IMenu;
class SWidget;

TSharedPtr<IMenu> OpenCelestItemPopover(const TSharedRef<SWidget>& Parent,const TSharedRef<SWidget>& Content,const FVector2D& ScreenPosition);
