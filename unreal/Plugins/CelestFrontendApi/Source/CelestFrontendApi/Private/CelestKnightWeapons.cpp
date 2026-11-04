#include "CelestKnightWeapons.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Math/RotationMatrix.h"

void UpdateKnightWeapons(ACelestCharacter* Character,const ACelestPlayerState* State)
{
    if(!Character||!State||Character->GetNetMode()==NM_DedicatedServer)return;
    const bool Knight=State->Character.ClassKey.Equals(TEXT("knight"),ESearchCase::IgnoreCase);
    auto* Body=Character->GetMesh();
    if(!Body||!Body->GetSkeletalMeshAsset())return;
    for(const TCHAR Side:{TCHAR('r'),TCHAR('l')})
    {
        const FName Name=Side=='r'?TEXT("KnightPrototypeSword"):TEXT("KnightPrototypeShield");
        UStaticMeshComponent* Part=nullptr;
        for(auto* Component:Character->GetComponents())if(Component&&Component->GetFName()==Name)Part=Cast<UStaticMeshComponent>(Component);
        if(!Knight){if(Part)Part->DestroyComponent();continue;}
        if(!Part)
        {
            const TCHAR* Asset=Side=='r'?TEXT("/Game/Combat/Weapons/Knight/Prototype/SM_KnightSword.SM_KnightSword"):TEXT("/Game/Combat/Weapons/Knight/Prototype/SM_KnightShield.SM_KnightShield");
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,Asset,nullptr,LOAD_NoWarn);if(!Mesh)continue;
            Part=NewObject<UStaticMeshComponent>(Character,Name);Character->AddInstanceComponent(Part);
            Part->SetStaticMesh(Mesh);Part->SetMobility(EComponentMobility::Movable);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->SetGenerateOverlapEvents(false);Part->SetCanEverAffectNavigation(false);
            Part->RegisterComponent();Part->AttachToComponent(Body,FAttachmentTransformRules::SnapToTargetNotIncludingScale,FName(*FString::Printf(TEXT("hand_%c"),Side)));
        }
        const FTransform Hand=Body->GetSocketTransform(FName(*FString::Printf(TEXT("hand_%c"),Side)),RTS_Component);
        const FVector Index=Body->GetSocketTransform(FName(*FString::Printf(TEXT("index_01_%c"),Side)),RTS_Component).GetLocation();
        const FVector Pinky=Body->GetSocketTransform(FName(*FString::Printf(TEXT("pinky_01_%c"),Side)),RTS_Component).GetLocation();
        const FVector Center=(Index+Pinky)*.5;
        const FVector Up=(Index-Pinky).GetSafeNormal(),Forward=(Center-Hand.GetLocation()).GetSafeNormal();
        if(!Up.IsNearlyZero()&&!Forward.IsNearlyZero())
        {
            const FTransform Dock(FRotationMatrix::MakeFromZY(Up,Forward).ToQuat(),Center-(Center-Hand.GetLocation())*.18);
            Part->SetRelativeTransform(Dock.GetRelativeTransform(Hand));
        }
        Part->SetVisibility(Body->IsVisible(),true);
    }
}
