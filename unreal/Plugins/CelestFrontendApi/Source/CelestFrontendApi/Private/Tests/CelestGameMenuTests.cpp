#if WITH_DEV_AUTOMATION_TESTS
#include "CelestGameMenu.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/ScrollBox.h"
#include "Components/UniformGridPanel.h"
#include "Engine/World.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Layout/ArrangedChildren.h"
#include "Misc/AutomationTest.h"
#include "WidgetBlueprint.h"
#include "Widgets/SWidget.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestGameMenuLayoutTest,"Celest.GameMenu.Layout",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FCelestGameMenuLayoutTest::RunTest(const FString&)
{
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    auto* Blueprint=CastChecked<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(
        UCelestGameMenu::StaticClass(),GetTransientPackage(),
        MakeUniqueObjectName(GetTransientPackage(),UWidgetBlueprint::StaticClass(),TEXT("GameMenuLayoutFixture")),
        BPTYPE_Normal,UWidgetBlueprint::StaticClass(),UWidgetBlueprintGeneratedClass::StaticClass()));
    Blueprint->bCanCallInitializedWithoutPlayerContext=true;
    FKismetEditorUtilities::CompileBlueprint(Blueprint);
    auto* Menu=CreateWidget<UCelestGameMenu>(World,Blueprint->GeneratedClass.Get());
    const auto SlateMenu=Menu->TakeWidget();
    const auto SlatePanel=Menu->Panel->TakeWidget();
    const auto SlateScroll=Menu->MenuScroll->TakeWidget();

    if (TestEqual(TEXT("Three system actions"),Menu->Footer->GetChildrenCount(),3))
    {
        const auto FirstButton=Menu->Footer->GetChildAt(0)->TakeWidget();
        const auto LastButton=Menu->Footer->GetChildAt(2)->TakeWidget();
        auto* Grid=Menu->TileGroups[0].Get();
        const auto SlateGrid=Grid->TakeWidget();
        const auto FirstTile=Grid->GetChildAt(0)->TakeWidget();
        const TSet<TSharedRef<SWidget>> Widgets{SlatePanel,SlateScroll,FirstButton,LastButton,SlateGrid,FirstTile};
        const auto CollectGeometry=[&Widgets](const auto& Visit,const FArrangedWidget& Widget,
            TMap<TSharedRef<SWidget>,FGeometry>& Result) -> void
        {
            if (Widgets.Contains(Widget.Widget)) Result.Add(Widget.Widget,Widget.Geometry);
            if (Result.Num()==Widgets.Num()) return;
            FArrangedChildren Children(EVisibility::Visible);
            Widget.Widget->ArrangeChildren(Widget.Geometry,Children);
            for (int32 Index=0; Index<Children.Num(); ++Index) Visit(Visit,Children[Index],Result);
        };
        const FVector2D ViewportSizes[]={{1920,1080},{2560,720},{480,760},{300,500}};
        for (const FVector2D& Size : ViewportSizes)
        {
            const FString Case=FString::Printf(TEXT("%gx%g"),Size.X,Size.Y);
            const FGeometry Viewport=FGeometry::MakeRoot(Size,FSlateLayoutTransform());
            Menu->NativeTick(Viewport,1.f);
            SlateMenu->SlatePrepass(1.f);

            TMap<TSharedRef<SWidget>,FGeometry> Arranged;
            CollectGeometry(CollectGeometry,FArrangedWidget(SlateMenu,Viewport),Arranged);
            if (!TestEqual(Case+TEXT(" arranges panel, scroll area and footer"),Arranged.Num(),Widgets.Num())) continue;
            const auto Panel=Arranged.FindChecked(SlatePanel).GetRenderBoundingRect();
            const auto Scroll=Arranged.FindChecked(SlateScroll).GetRenderBoundingRect();
            const auto First=Arranged.FindChecked(FirstButton).GetRenderBoundingRect();
            const auto Last=Arranged.FindChecked(LastButton).GetRenderBoundingRect();
            const int32 ExpectedColumns=Size.X>=1920. ? 5 : 2;
            TestEqual(Case+TEXT(" responsive column count"),Menu->TileColumns,ExpectedColumns);
            const double PreviousCellWidth=Arranged.FindChecked(SlateGrid).GetLocalSize().X/FMath::Min(ExpectedColumns,4);
            const double TileWidth=Arranged.FindChecked(FirstTile).GetLocalSize().X;
            TestTrue(Case+TEXT(" tiles are 10 percent narrower than the previous layout"),
                FMath::IsNearlyEqual(TileWidth,(PreviousCellWidth-8.)*.88*.90,2.));

            TestTrue(Case+TEXT(" panel spans the full height"),
                FMath::IsNearlyZero(Panel.Top,.5f) && FMath::IsNearlyEqual(Panel.Bottom,static_cast<float>(Size.Y),.5f));
            TestTrue(Case+TEXT(" panel stays flush right"),
                FMath::IsNearlyEqual(Panel.Right,static_cast<float>(Size.X),.5f));
            TestTrue(Case+TEXT(" scroll area ends above the footer"),Scroll.Bottom<=First.Top);
            TestTrue(Case+TEXT(" system buttons fit on one row"),
                First.Left>=Panel.Left && First.Right<Last.Left && FMath::IsNearlyEqual(First.Top,Last.Top,.5f));
            const float RightMargin=Panel.Right-Last.Right;
            const float BottomMargin=Panel.Bottom-Last.Bottom;
            TestTrue(Case+FString::Printf(TEXT(" system buttons sit at the bottom right (margins: %.2f, %.2f)"),RightMargin,BottomMargin),
                FMath::IsNearlyEqual(RightMargin,12.f,.5f) && FMath::IsNearlyEqual(BottomMargin,6.f,.5f));
        }
    }
    World->DestroyWorld(false);
    return true;
}
#endif
