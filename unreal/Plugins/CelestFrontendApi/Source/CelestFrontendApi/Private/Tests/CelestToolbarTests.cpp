#include "CelestToolbarWidget.h"
#include "CelestCharacterWidget.h"
#include "CelestCharacterHudLayout.h"
#include "Widgets/Text/STextBlock.h"
#include "CelestSkillCanvas.h"
#include "CelestPlayerState.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/Button.h"
#include "Components/Border.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "WidgetBlueprint.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "InputCoreTypes.h"
#include "Kismet2/KismetEditorUtilities.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestToolbarTest, "Celest.FrontendApi.Toolbar", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCelestToolbarTest::RunTest(const FString&)
{
    auto* BP = Cast<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(UCelestToolbarWidget::StaticClass(),
        GetTransientPackage(), MakeUniqueObjectName(GetTransientPackage(), UWidgetBlueprint::StaticClass(), TEXT("ToolbarFixture")),
        BPTYPE_Normal, UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass()));
    BP->bCanCallInitializedWithoutPlayerContext = true; FKismetEditorUtilities::CompileBlueprint(BP);
    auto* UI = NewObject<UCelestToolbarWidget>(GetTransientPackage(), BP->GeneratedClass); UI->Initialize(); const auto Slate = UI->TakeWidget();
    auto* EdgeToolbar=UI->GetWidgetFromName(TEXT("ToolbarRightEdge"));
    if (!TestNotNull(TEXT("HUD has a right edge toolbar"),EdgeToolbar)) return false;
    auto* EdgeSlot=Cast<UCanvasPanelSlot>(EdgeToolbar->Slot);
    if (!TestNotNull(TEXT("Right toolbar is anchored to the screen"),EdgeSlot)) return false;
    const FAnchors EdgeAnchors=EdgeSlot->GetAnchors();
    TestEqual(TEXT("Right toolbar begins two thirds down"),EdgeAnchors.Minimum,FVector2D(1,2.f/3.f));
    TestEqual(TEXT("Right toolbar reaches the bottom corner"),EdgeAnchors.Maximum,FVector2D(1,1));
    const FMargin EdgeOffsets=EdgeSlot->GetOffsets();
    TestEqual(TEXT("Right toolbar is 45 UI units wide"),EdgeOffsets.Right,45.f);
    TestEqual(TEXT("Right toolbar ends flush with the viewport edge"),EdgeOffsets.Left+EdgeOffsets.Right,0.f);
    auto* CompanionName=Cast<UTextBlock>(UI->GetWidgetFromName(TEXT("HudFormationLabel0")));
    auto* CompanionLevel=Cast<UTextBlock>(UI->GetWidgetFromName(TEXT("HudFormationLevel0")));
    if (!TestNotNull(TEXT("Formation card has a name"),CompanionName)
        || !TestNotNull(TEXT("Formation card has a level"),CompanionLevel)) return false;
    const auto NameSlate=CompanionName->TakeWidget();
    CompanionName->SetText(FText::FromString(TEXT("Wolf")));
    NameSlate->SlatePrepass(1.f);
    const double SingleLineHeight=NameSlate->GetDesiredSize().Y;
    CompanionName->SetText(FText::FromString(TEXT("WWWWWWWWWWWWWWWWWWWW")));
    NameSlate->SlatePrepass(1.f);
    TestTrue(TEXT("Long unbroken names wrap below the portrait"),NameSlate->GetDesiredSize().Y>SingleLineHeight);
    TestEqual(TEXT("Formation level font is size 9"),CompanionLevel->GetFont().Size,9.f);
    const auto* BadgeSlot=Cast<UOverlaySlot>(CompanionLevel->GetParent()->GetParent()->Slot);
    if (TestNotNull(TEXT("Formation level uses the badge overlay"),BadgeSlot))
    {
        TestEqual(TEXT("Badge sits on the right"),BadgeSlot->GetHorizontalAlignment(),HAlign_Right);
        TestEqual(TEXT("Badge sits at the top"),BadgeSlot->GetVerticalAlignment(),VAlign_Top);
    }
    auto* CompanionCard=Cast<UButton>(UI->GetWidgetFromName(TEXT("HudFormationButton0")));
    if (!TestNotNull(TEXT("Formation card is a button"),CompanionCard)) return false;
    const auto CardSlate=CompanionCard->TakeWidget();
    auto DoubleClick=[&](FKey Key)
    {
        const FPointerEvent Event(0,FVector2D::ZeroVector,FVector2D::ZeroVector,TSet<FKey>{Key},Key,0,FModifierKeysState());
        return CardSlate->OnMouseButtonDoubleClick(FGeometry(),Event).IsEventHandled();
    };
    TestTrue(TEXT("Left double click is routed to the formation action"),DoubleClick(EKeys::LeftMouseButton));
    TestFalse(TEXT("Right double click does not open the formation"),DoubleClick(EKeys::RightMouseButton));
    auto* First = Cast<UProgressBar>(UI->GetWidgetFromName(TEXT("ToolbarXP_0")));
    auto* Second = Cast<UProgressBar>(UI->GetWidgetFromName(TEXT("ToolbarXP_1")));
    auto* Last = Cast<UProgressBar>(UI->GetWidgetFromName(TEXT("ToolbarXP_9")));
    auto* Extra = Cast<USizeBox>(UI->GetWidgetFromName(TEXT("CompanionExtraSlot")));
    if (!First || !Second || !Last || !Extra) return false;
    auto* Lock = Cast<UButton>(UI->GetWidgetFromName(TEXT("ToolbarEditingLock")));
    if (!TestNotNull(TEXT("Toolbar has a clickable editing lock"), Lock)) return false;
    TestFalse(TEXT("Toolbar editing is unlocked initially"), UI->IsEditingLocked());
    Lock->OnClicked.Broadcast();
    TestTrue(TEXT("Clicking the lock disables editing"), UI->IsEditingLocked());
    Lock->OnClicked.Broadcast();
    TestFalse(TEXT("Clicking again allows editing"), UI->IsEditingLocked());
    UI->SetEditingLocked(true);
    auto* Mode = Cast<UButton>(UI->GetWidgetFromName(TEXT("ToolbarDockMode")));
    auto* Left = Cast<UBorder>(UI->GetWidgetFromName(TEXT("ToolbarCompanionDock")));
    auto* Right = Cast<UBorder>(UI->GetWidgetFromName(TEXT("ToolbarClassDock")));
    if (!Mode || !Left || !Right) return false;
    TestEqual(TEXT("Default is the two base rows"), UI->GetDockMode(), 0);
    TestFalse(TEXT("Lock disables the mode control"), Mode->GetIsEnabled());
    UI->CycleDockMode(); TestEqual(TEXT("Direct call cannot bypass lock"), UI->GetDockMode(), 0);
    UI->SetEditingLocked(false);
    Mode->OnClicked.Broadcast();
    TestEqual(TEXT("First click shows left"), UI->GetDockMode(), 1);
    TestTrue(TEXT("Left dock visible in mode one"), Left->IsVisible());
    TestEqual(TEXT("Left dock permits slot hit testing"), Left->GetVisibility(), ESlateVisibility::SelfHitTestInvisible);
    TestFalse(TEXT("Right dock hidden in mode one"), Right->IsVisible());
    Mode->OnClicked.Broadcast();
    TestTrue(TEXT("Mode two shows both"), Left->IsVisible() && Right->IsVisible());
    Mode->OnClicked.Broadcast();
    TestFalse(TEXT("Mode three hides left"), Left->IsVisible());
    TestTrue(TEXT("Mode three keeps right"), Right->IsVisible());
    TestEqual(TEXT("Right dock permits slot hit testing"), Right->GetVisibility(), ESlateVisibility::SelfHitTestInvisible);
    UI->SetEditingLocked(true); Mode->OnClicked.Broadcast();
    TestEqual(TEXT("Lock preserves the chosen mode"), UI->GetDockMode(), 3);
    UI->SetEditingLocked(false); Mode->OnClicked.Broadcast();
    TestEqual(TEXT("Fourth click returns to base mode"), UI->GetDockMode(), 0);
    TestFalse(TEXT("Number row rejects items"), UI->CanAssignToBar(ECelestToolbarBar::Skills, ECelestToolbarEntryKind::Item));
    TestTrue(TEXT("Number row accepts skills"), UI->CanAssignToBar(ECelestToolbarBar::Skills, ECelestToolbarEntryKind::Skill));
    TestTrue(TEXT("Function row accepts items"), UI->CanAssignToBar(ECelestToolbarBar::ItemsAndSkills, ECelestToolbarEntryKind::Item));
    TestTrue(TEXT("Function row accepts skills"), UI->CanAssignToBar(ECelestToolbarBar::ItemsAndSkills, ECelestToolbarEntryKind::Skill));
    TestFalse(TEXT("Special dock rejects ordinary skills"), UI->CanAssignToBar(ECelestToolbarBar::LeftSpecialSkills, ECelestToolbarEntryKind::Skill));
    TestTrue(TEXT("Special dock accepts special skills"), UI->CanAssignToBar(ECelestToolbarBar::RightSpecialSkills, ECelestToolbarEntryKind::SpecialSkill));
    UI->SetEditingLocked(true);
    TestFalse(TEXT("Locked bar rejects reassignment"), UI->CanAssignToBar(ECelestToolbarBar::ItemsAndSkills, ECelestToolbarEntryKind::Skill));
    auto* ExpToggle = Cast<UButton>(UI->GetWidgetFromName(TEXT("ToolbarEXPToggle")));
    auto* ExpReadout = Cast<UBorder>(UI->GetWidgetFromName(TEXT("ToolbarXPReadout")));
    if (!ExpToggle || !ExpReadout) return false;
    TestFalse(TEXT("XP is hover-only initially"), UI->IsExperiencePinned());
    TestTrue(TEXT("EXP control stays enabled while locked"), ExpToggle->GetIsEnabled());
    ExpToggle->OnClicked.Broadcast();
    TestTrue(TEXT("EXP pins readout while editing is locked"), UI->IsExperiencePinned() && ExpReadout->IsVisible());
    const auto ExpTooltip = ExpToggle->TakeWidget()->GetToolTip();
    Slate->OnMouseLeave(FPointerEvent());
    TestTrue(TEXT("Hover updates retain the existing tooltip instead of restarting it"), ExpToggle->TakeWidget()->GetToolTip() == ExpTooltip);
    TestTrue(TEXT("Pinned readout survives leaving the toolbar"), ExpReadout->IsVisible());
    UI->SetEditingLocked(false); UI->CycleDockMode(); UI->SetEditingLocked(true);
    TestTrue(TEXT("Lock and layout changes preserve EXP setting"), UI->IsExperiencePinned());
    TestEqual(TEXT("Unloaded progress is empty"), First->GetPercent(), 0.f);
    TestFalse(TEXT("Unloaded class has no guessed fifth pet slot"), Extra->IsVisible());
    auto* World = UWorld::CreateWorld(EWorldType::Game, false);
    auto* State = World->SpawnActor<ACelestPlayerState>();
    State->bCharacterLoaded = true; State->Stats.Revision = 1; State->Stats.NeededExperience = 100; State->Progress.Experience = 15;
    State->Progress.ToolbarSettings.Mode = 3; State->Progress.ToolbarSettings.bIsLocked = true;
    UI->BindState(State);
    TestEqual(TEXT("Admission restores right-only toolbar mode"), UI->GetDockMode(), 3);
    TestTrue(TEXT("Restored right dock visible and left hidden"), Right->IsVisible() && !Left->IsVisible());
    TestTrue(TEXT("State replication does not reset the editing lock"), UI->IsEditingLocked());
    TestEqual(TEXT("15 percent completes the first ten-percent segment"), First->GetPercent(), 1.f);
    TestEqual(TEXT("15 percent fills half the second segment"), Second->GetPercent(), .5f);
    UI->SetEditingLocked(false);
    TestEqual(TEXT("Unlocking never modifies progress"), Second->GetPercent(), .5f);
    State->StatsChanged.Broadcast();
    TestFalse(TEXT("Refreshing character data preserves unlocked state"), UI->IsEditingLocked());
    UI->CycleDockMode();
    State->StatsChanged.Broadcast(); UI->BindState(State);
    TestEqual(TEXT("Stale replicated settings cannot undo local mode changes"), UI->GetDockMode(), 0);
    TestEqual(TEXT("Later segments stay empty"), Last->GetPercent(), 0.f);
    State->Progress.Experience = 5; State->StatsChanged.Broadcast();
    TestTrue(TEXT("Pinned readout receives live replicated progress"), Cast<UTextBlock>(ExpReadout->GetChildAt(0))->GetText().ToString().Contains(TEXT("5.00")));
    UI->SetEditingLocked(true); ExpToggle->OnClicked.Broadcast();
    TestFalse(TEXT("EXP can unpin while locked"), UI->IsExperiencePinned());
    TestFalse(TEXT("Unpinning outside the XP strip hides the readout"), ExpReadout->IsVisible());
    TestEqual(TEXT("Replication event updates XP without polling"), First->GetPercent(), .5f);
    TestEqual(TEXT("Earlier progress clears following segments"), Second->GetPercent(), 0.f);
    State->Progress.Experience = 500; State->StatsChanged.Broadcast();
    TestEqual(TEXT("Progress cannot overflow the last segment"), Last->GetPercent(), 1.f);
    State->Stats.NeededExperience = 0; State->StatsChanged.Broadcast();
    TestEqual(TEXT("Maximum level does not divide by zero"), Last->GetPercent(), 1.f);
    FCelestSkillSummary Skill; Skill.Number = 226; Skill.MinimumCharacterLevel = 42; State->Skills.Add(Skill); State->StatsChanged.Broadcast();
    TestTrue(TEXT("Confirmed companion skill exposes reserved fifth slot"), Extra->IsVisible());
    UI->BindState(nullptr); TestEqual(TEXT("Unbinding clears stale XP"), Last->GetPercent(), 0.f);
    auto* ZoomBP=Cast<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(UCelestSkillCanvas::StaticClass(),GetTransientPackage(),MakeUniqueObjectName(GetTransientPackage(),UWidgetBlueprint::StaticClass(),TEXT("SkillZoomFixture")),BPTYPE_Normal,UWidgetBlueprint::StaticClass(),UWidgetBlueprintGeneratedClass::StaticClass()));
    ZoomBP->bCanCallInitializedWithoutPlayerContext=true; FKismetEditorUtilities::CompileBlueprint(ZoomBP);
    auto* ZoomUI=NewObject<UCelestSkillCanvas>(GetTransientPackage(),ZoomBP->GeneratedClass); ZoomUI->Initialize(); ZoomUI->TakeWidget();
    TestEqual(TEXT("Skill tree starts at 100 percent"),ZoomUI->GetZoom(),1.f);
    ZoomUI->ZoomAt(1,{300,200},{800,600}); TestTrue(TEXT("First wheel step shows 90 percent"),FMath::IsNearlyEqual(ZoomUI->GetZoom(),.9f));
    ZoomUI->ZoomAt(1,{300,200},{800,600}); TestTrue(TEXT("Second wheel step shows 80 percent"),FMath::IsNearlyEqual(ZoomUI->GetZoom(),.8f));
    ZoomUI->ZoomAt(1,{300,200},{800,600}); TestTrue(TEXT("Third wheel step shows 70 percent"),FMath::IsNearlyEqual(ZoomUI->GetZoom(),.7f));
    ZoomUI->ZoomAt(1,{300,200},{800,600}); TestTrue(TEXT("Fourth wheel step shows 60 percent"),FMath::IsNearlyEqual(ZoomUI->GetZoom(),.6f));
    ZoomUI->ZoomAt(1,{300,200},{800,600}); TestTrue(TEXT("Cannot zoom out below 60 percent"),FMath::IsNearlyEqual(ZoomUI->GetZoom(),.6f));
    ZoomUI->ZoomAt(-1,{300,200},{800,600}); TestTrue(TEXT("Zoom can return one step"),FMath::IsNearlyEqual(ZoomUI->GetZoom(),.7f));
    ZoomUI->ZoomAt(-5,{300,200},{800,600}); TestEqual(TEXT("Cannot zoom in beyond original size"),ZoomUI->GetZoom(),1.f);
    ZoomUI->ReleaseSlateResources(true);
    auto* HudBP=Cast<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(UCelestCharacterHUD::StaticClass(),GetTransientPackage(),MakeUniqueObjectName(GetTransientPackage(),UWidgetBlueprint::StaticClass(),TEXT("SavedHudFixture")),BPTYPE_Normal,UWidgetBlueprint::StaticClass(),UWidgetBlueprintGeneratedClass::StaticClass()));
    BuildCelestCharacterHud(HudBP->WidgetTree);
    HudBP->bCanCallInitializedWithoutPlayerContext=true; FKismetEditorUtilities::CompileBlueprint(HudBP);
    auto* Hud=NewObject<UCelestCharacterHUD>(GetTransientPackage(),HudBP->GeneratedClass); Hud->Initialize();
    const auto HudSlate=Hud->TakeWidget(); Hud->BindState(State);
    auto* HpText=Cast<UTextBlock>(Hud->GetWidgetFromName(TEXT("HPText")));
    auto* HpBar=Cast<UProgressBar>(Hud->GetWidgetFromName(TEXT("HPBar")));
    TestNotNull(TEXT("Saved HUD has a live HP label"),HpText);
    TestNotNull(TEXT("Saved HUD has a live HP bar"),HpBar);
    if(HpText && HpBar)
    {
        const auto PaintedText=StaticCastSharedPtr<STextBlock>(HpText->GetCachedWidget());
        State->Health={2376,2376,true}; State->Mana={2083,2083,true}; State->StatsChanged.Broadcast();
        State->Health.Current=1766; State->StatsChanged.Broadcast();
        TestTrue(TEXT("Damage updates the visible HUD bar"),FMath::IsNearlyEqual(HpBar->GetPercent(),1766.f/2376.f));
        TestEqual(TEXT("Damage updates the Slate text"),PaintedText->GetText().ToString(),HpText->GetText().ToString());
        State->Health.Current=2376; State->StatsChanged.Broadcast();
        TestEqual(TEXT("Recovery updates the visible HUD bar"),HpBar->GetPercent(),1.f);
        TestEqual(TEXT("Recovery updates the same Slate label"),PaintedText->GetText().ToString(),HpText->GetText().ToString());
    }
    Hud->BindState(nullptr); Hud->ReleaseSlateResources(true);
    UI->ReleaseSlateResources(true); World->DestroyWorld(false); return true;
}
#endif
