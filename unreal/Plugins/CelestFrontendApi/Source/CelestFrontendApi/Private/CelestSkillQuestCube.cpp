#include "CelestSkillQuestCube.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"

ACelestSkillQuestCube::ACelestSkillQuestCube()
{
    bReplicates=true;
    auto* Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("QuestCube"));SetRootComponent(Mesh);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(Cube.Succeeded())Mesh->SetStaticMesh(Cube.Object);
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    auto* Label=CreateDefaultSubobject<UTextRenderComponent>(TEXT("QuestLabel"));Label->SetupAttachment(Mesh);
    Label->SetRelativeLocation({-60,0,110});Label->SetWorldSize(23);
    Label->SetText(FText::FromString(TEXT("TEST: Skill-Quests · F\nAb Level 10 / 40 abschliessen")));
    Label->SetTextRenderColor(FColor(120,255,160));
}
