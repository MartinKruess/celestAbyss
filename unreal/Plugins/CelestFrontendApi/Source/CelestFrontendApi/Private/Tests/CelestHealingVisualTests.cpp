#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestHealingVisual.h"
#include "CelestPlayerController.h"
#include "CelestCharacter.h"
#include "Engine/World.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestHealingVisualTest,"Celest.Healing.Visuals",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestHealingVisualTest::RunTest(const FString&)
{
    TestEqual(TEXT("Short healing fades away by 0.8 seconds"),CelestHealingVisual::Strength(.8,false),0.);
    TestTrue(TEXT("Short healing has a visible peak"),CelestHealingVisual::Strength(.15,false)>.9);
    for(double T:{3.,6.,9.,12.,15.})TestTrue(TEXT("Recovery pulse peaks on actual healing ticks"),CelestHealingVisual::Strength(T,true)>.99);
    TestTrue(TEXT("Recovery brightens gradually before each tick"),CelestHealingVisual::Strength(2.5,true)>.1&&CelestHealingVisual::Strength(2.5,true)<.9);
    for(double T:{1.5,4.5,7.5,10.5,13.5})
    {const double S=CelestHealingVisual::Strength(T,true);TestTrue(TEXT("Recovery retains a faint minimum between pulses"),S>0&&S<.1);}
    TestEqual(TEXT("Recovery disappears after last tick fade"),CelestHealingVisual::Strength(15.81,true),0.);
    auto Base=CelestHealingVisual::CrossTint(0),Divine=CelestHealingVisual::CrossTint(1),Kiss=CelestHealingVisual::CrossTint(2);
    TestTrue(TEXT("Divine crosses shimmer white-green; Aurora crosses gold-white"),Base.R<Divine.R&&Divine.G>Divine.R&&Kiss.R>Kiss.G&&Kiss.G>Kiss.B);
    TestEqual(TEXT("Divine mist keeps the normal green"),CelestHealingVisual::Tint(0),CelestHealingVisual::Tint(1));
    TestEqual(TEXT("Healing selects green effect"),CelestHealingVisual::StyleForSkill(64),0);
    TestEqual(TEXT("Divine healing selects white-green glimmer"),CelestHealingVisual::StyleForSkill(78),1);
    TestEqual(TEXT("Aurora Kiss selects gold-white effect"),CelestHealingVisual::StyleForSkill(58),2);
    TestEqual(TEXT("Recovery selects its continuous halo effect"),CelestHealingVisual::StyleForSkill(124),3);
    TestEqual(TEXT("Mist starts before crosses"),CelestHealingVisual::Envelope(.15,0,2),0.);
    TestTrue(TEXT("Mist is already visible immediately after release"),CelestHealingVisual::Envelope(.02,0,0)>0);
    TestEqual(TEXT("Normal mist expires by 0.8"),CelestHealingVisual::Envelope(.8,0,0),0.);
    TestTrue(TEXT("Crosses outlive mist"),CelestHealingVisual::Envelope(.9,0,2)>0);
    TestEqual(TEXT("Normal crosses expire by 1.2"),CelestHealingVisual::Envelope(1.2,0,2),0.);
    TestTrue(TEXT("Aurora mist lasts 0.2 seconds longer"),CelestHealingVisual::Envelope(.9,2,0)>0);
    TestTrue(TEXT("Aurora crosses last 0.2 seconds longer"),CelestHealingVisual::Envelope(1.3,2,2)>0);
    auto* W=UWorld::CreateWorld(EWorldType::Game,false);auto* PC=W->SpawnActor<ACelestPlayerController>();auto* C=W->SpawnActor<ACelestCharacter>();
    auto* V=W->SpawnActor<ACelestHealingVisual>();V->StartForOwner(C,2,PC);
    TestTrue(TEXT("Recipient effect is replicated only to its owner"),V->GetIsReplicated()&&V->bOnlyRelevantToOwner&&V->GetOwner()==PC);
    TestTrue(TEXT("Recipient effect has bounded lifetime"),V->GetLifeSpan()>1.4&&V->GetLifeSpan()<2);
    auto* Recovery=W->SpawnActor<ACelestHealingVisual>();Recovery->StartForOwner(C,3,PC,6);
    TestTrue(TEXT("Recovery lifetime follows rank duration with final pulse tail"),Recovery->GetLifeSpan()>6.6&&Recovery->GetLifeSpan()<7);
    W->DestroyWorld(false);
    return true;
}
#endif
