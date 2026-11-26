#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/IInputProcessor.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Widgets/SViewport.h"

// PIE's editor Escape shortcut runs before gameplay input. Consume it only while
// this game's viewport has focus; editor shortcuts/settings elsewhere are unchanged.
namespace CelestTargeting
{
    class FEscapeInput final : public IInputProcessor
    {
        TWeakObjectPtr<ACelestPlayerController> Controller;
        TFunction<void()> EscapeAction;
        bool bCaptured=false;
    public:
        FEscapeInput(ACelestPlayerController* PC,TFunction<void()> Action):Controller(PC),EscapeAction(MoveTemp(Action)){}
        virtual void Tick(float,FSlateApplication&,TSharedRef<ICursor>) override {}
        virtual bool HandleKeyDownEvent(FSlateApplication&,const FKeyEvent& Event) override
        {
            auto* PC=Controller.Get();
            if(!PC||Event.GetKey()!=EKeys::Escape||Event.IsControlDown()||Event.IsAltDown()||Event.IsShiftDown()||Event.IsCommandDown())return false;
            auto* World=PC->GetWorld();const auto* State=PC->GetPlayerState<ACelestPlayerState>();
            if(!World||World->WorldType!=EWorldType::PIE||!State||!State->bCharacterLoaded)return false;
            auto* Viewport=World->GetGameViewport();const auto Widget=Viewport?Viewport->GetGameViewportWidget():nullptr;
            if(!Widget.IsValid()||(!Widget->HasKeyboardFocus()&&!Widget->HasFocusedDescendants()))return false;
            bCaptured=true;
            if(!Event.IsRepeat())EscapeAction();
            return true;
        }
        virtual bool HandleKeyUpEvent(FSlateApplication&,const FKeyEvent& Event) override
        {
            if(Event.GetKey()!=EKeys::Escape||!bCaptured)return false;
            bCaptured=false;
            return true;
        }
    };
    static TMap<ACelestPlayerController*,TSharedPtr<IInputProcessor>> EscapeInputs;
    void InstallEscapeInput(ACelestPlayerController* PC,TFunction<void()> Action)
    {
        if(!PC||!PC->GetWorld()||PC->GetWorld()->WorldType!=EWorldType::PIE||!FSlateApplication::IsInitialized()||EscapeInputs.Contains(PC))return;
        auto Input=MakeShared<FEscapeInput>(PC,MoveTemp(Action));EscapeInputs.Add(PC,Input);FSlateApplication::Get().RegisterInputPreProcessor(Input,0);
    }
    void RemoveEscapeInput(ACelestPlayerController* PC)
    {
        if(auto* Input=EscapeInputs.Find(PC))if(FSlateApplication::IsInitialized())FSlateApplication::Get().UnregisterInputPreProcessor(*Input);
        EscapeInputs.Remove(PC);
    }
}
