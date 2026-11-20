#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestRoguePresentation.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestRoguePresentationTest, "Celest.Skills.RoguePresentation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCelestRoguePresentationTest::RunTest(const FString&)
{
    auto* Mesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
    if (!TestNotNull(TEXT("Gameplay mesh"), Mesh)) return false;
    for (int32 Number : {17, 20, 27, 65, 70, 90, 92, 115, 126})
    {
        auto* Clip = LoadObject<UAnimSequence>(nullptr, CelestRogue::SkillClip(Number));
        if (!TestNotNull(FString::Printf(TEXT("Selected skill %d is installed"), Number), Clip)) continue;
        TestTrue(TEXT("Selected animation uses the gameplay skeleton"), Clip->GetSkeleton() == Mesh->GetSkeleton());
        TestTrue(TEXT("Gameplay action is nonempty"), Clip->GetPlayLength() > .1f);
        if (Number != 27 && Number != 126)
            TestFalse(TEXT("Runtime clip is independent of the review map"), Clip->GetPathName().Contains(TEXT("/Previews/")));
    }
    TestFalse(TEXT("No invented shadow-trap assignment"), CelestRogue::SkillClip(91) != nullptr);
    TestFalse(TEXT("No invented storm-blade assignment"), CelestRogue::SkillClip(111) != nullptr);
    TestFalse(TEXT("Tornado does not play during unpaid preparation"), CelestRogue::ShouldStartSkillClip(65, false, false));
    TestTrue(TEXT("Tornado starts with its paid execution"), CelestRogue::ShouldStartSkillClip(65, true, false));
    TestFalse(TEXT("Shadow charge does not play before movement"), CelestRogue::ShouldStartSkillClip(90, false, false));
    TestTrue(TEXT("Shadow charge starts once authorized"), CelestRogue::ShouldStartSkillClip(90, false, true));

    return true;
}
#endif
