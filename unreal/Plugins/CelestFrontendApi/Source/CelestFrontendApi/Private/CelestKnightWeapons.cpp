#include "CelestKnightWeapons.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestKnightPose.h"
#include "CelestDevMapConfig.inl"
#include "Engine/World.h"
#include "CelestRoguePresentation.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Math/RotationMatrix.h"

void UpdateKnightWeapons(ACelestCharacter* Character,const ACelestPlayerState* State)
{
    if(!Character||!State||Character->GetNetMode()==NM_DedicatedServer)return;
    const bool Knight=State->Character.ClassKey.Equals(TEXT("knight"),ESearchCase::IgnoreCase);
    const bool Rogue=CelestRogue::IsClass(State->Character.ClassKey);
    auto* Body=Character->GetMesh();
    if(!Body||!Body->GetSkeletalMeshAsset())return;
    uint8 Pose=FMath::Min<uint8>(Character->BowPresentation,3);
    // Keep equipment in hand for the full authored attack recovery, even after damage.
    if (Rogue)
    {
        Pose = Character->IsWeaponEquipped() ? FMath::Max<uint8>(1, Pose) : 0;
    }
    else if (Knight && Character->bWeaponTransitionInitialized)
    {
        if (Character->IsWeaponEquipped()) Pose = FMath::Max<uint8>(Pose, 2);
        else if (Pose >= 2) Pose = 1;
    }
    else if (const auto* Instance = Body->GetAnimInstance();
             !Rogue && Instance && Instance->IsAnyMontagePlaying())
    {
        Pose = 3;
    }
    for(const bool IsRogue : {false, true})
    for(const TCHAR Side:{TCHAR('r'),TCHAR('l')})
    {
        const FName Name=IsRogue ? (Side=='r' ? TEXT("RogueRightDagger") : TEXT("RogueLeftDagger")) : Side=='r'?TEXT("KnightPrototypeSword"):TEXT("KnightPrototypeShield");
        UStaticMeshComponent* Part=nullptr;
        for(auto* Component:Character->GetComponents())if(Component&&Component->GetFName()==Name)Part=Cast<UStaticMeshComponent>(Component);
        if(IsRogue ? !Rogue : !Knight){if(Part)Part->DestroyComponent();continue;}
        if(!Part)
        {
            const TCHAR* Asset=IsRogue ? CelestRogue::Dagger : Side=='r'?TEXT("/Game/Combat/Weapons/Knight/Prototype/SM_KnightSword.SM_KnightSword"):TEXT("/Game/Combat/Weapons/Knight/Prototype/SM_KnightShield.SM_KnightShield");
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,Asset,nullptr,LOAD_NoWarn);if(!Mesh)continue;
            Part=NewObject<UStaticMeshComponent>(Character,Name);Character->AddInstanceComponent(Part);
            Part->SetStaticMesh(Mesh);Part->SetMobility(EComponentMobility::Movable);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->SetGenerateOverlapEvents(false);Part->SetCanEverAffectNavigation(false);
            Part->RegisterComponent();Part->AttachToComponent(Body,FAttachmentTransformRules::SnapToTargetNotIncludingScale,FName(*FString::Printf(TEXT("hand_%c"),Side)));
        }
        const auto& RogueDock=CelestRogue::Stances[Pose == 1 ? 2 : Pose].Docks[Side=='l' ? 1 : 0];
        const FName Socket=IsRogue ? FName(RogueDock.Socket) : CelestKnightPose::Socket(Pose,Side=='l');
        if(Part->GetAttachSocketName()!=Socket)Part->AttachToComponent(Body,FAttachmentTransformRules::SnapToTargetNotIncludingScale,Socket);
        Part->SetRelativeTransform(IsRogue ? FTransform(RogueDock.Rotation,RogueDock.Position) :
            CelestKnightPose::Dock(Pose,Side=='l'));
        Part->SetVisibility(Body->IsVisible(),true);
    }
}
