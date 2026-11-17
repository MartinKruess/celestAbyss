#pragma once
#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Components/Button.h"
#include "CelestToolbarLockIcon.generated.h"

UCLASS()
class CELESTFRONTENDAPI_API UCelestToolbarLockButton : public UButton
{
    GENERATED_BODY()
public:
    UCelestToolbarLockButton() { InitIsFocusable(false); }
};

// Resolution-independent line icon; no font glyph or runtime image import required.
UCLASS()
class CELESTFRONTENDAPI_API UCelestToolbarLockIcon : public UWidget
{
    GENERATED_BODY()
public:
    bool bLocked = true;
protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
};

UCLASS()
class CELESTFRONTENDAPI_API UCelestToolbarDockIcon : public UWidget
{
    GENERATED_BODY()
public:
    int32 Mode = 0;
protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
};
