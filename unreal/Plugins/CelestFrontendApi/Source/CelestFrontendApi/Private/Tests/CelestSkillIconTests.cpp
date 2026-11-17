#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestSkillIcons.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestSkillIconTest,"Celest.SkillIcons.AssignedAssets",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestSkillIconTest::RunTest(const FString&)
{
    int32 Count=0;
    for (int32 Number=1;Number<=263;++Number)
    {
        const TCHAR* Expected=CelestAssignedSkillIconPath(Number);
        if (!Expected) continue;
        ++Count;
        auto* Icon=CelestSkillIcon(Number);
        if (!TestNotNull(FString::Printf(TEXT("Assigned skill %d loads its icon"),Number),Icon)) continue;
        TestEqual(FString::Printf(TEXT("Skill %d uses its assigned asset rather than fallback"),Number),Icon->GetPathName(),FString(Expected));
        TestTrue(TEXT("UI texture group"),Icon->LODGroup==TEXTUREGROUP_UI);
    }
    TestTrue(TEXT("Selected mapping is populated"),Count>0);
    const TCHAR* References[]={
#include "CelestSkillIconReferences.inl"
    };
    for(const TCHAR* Path:References)
    {
        auto* Texture=LoadObject<UTexture2D>(nullptr,Path,nullptr,LOAD_NoWarn);
        TestNotNull(FString::Printf(TEXT("Retained reference loads: %s"),Path),Texture);
    }
    TestNull(TEXT("Unknown skill has no assigned texture path"),CelestAssignedSkillIconPath(999999));
    return true;
}
#endif
