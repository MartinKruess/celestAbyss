#include "CelestAncestorVisual.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"

ACelestAncestorVisual::ACelestAncestorVisual()
{
    PrimaryActorTick.bCanEverTick=true;bReplicates=true;bNetUseOwnerRelevancy=true;SetActorEnableCollision(false);
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("AncestorRoot")));
    Left=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("LeftAncestor"));Right=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("RightAncestor"));
    for(auto* Mesh:{Left.Get(),Right.Get()})
    {Mesh->SetupAttachment(RootComponent);Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetCastShadow(false);Mesh->SetCanEverAffectNavigation(false);}
}
void ACelestAncestorVisual::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(ACelestAncestorVisual,Source);}
void ACelestAncestorVisual::Start(ACelestCharacter* Character,double Seconds)
{
    if(!HasAuthority()||!IsValid(Character)||Seconds<=0){Destroy();return;}
    Source=Character;SetLifeSpan(Seconds);OnRep_Source();ForceNetUpdate();
}
void ACelestAncestorVisual::OnRep_Source()
{
    if(!IsValid(Source)||!Source->GetMesh()->GetSkeletalMeshAsset()||GetNetMode()==NM_DedicatedServer)return;
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Combat/Materials/M_HunterAstralPrototype.M_HunterAstralPrototype"),nullptr,LOAD_NoWarn);
    if(!Material)return; // Never show opaque duplicate characters while an asset is unavailable.
    for(auto* Mesh:{Left.Get(),Right.Get()})
    {
        Mesh->SetSkeletalMeshAsset(Source->GetMesh()->GetSkeletalMeshAsset());Mesh->SetLeaderPoseComponent(Source->GetMesh());
        for(int32 I=0;I<Mesh->GetNumMaterials();++I)Mesh->SetMaterial(I,Material);
    }
    bConfigured=true;
}
void ACelestAncestorVisual::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if(!IsValid(Source))return;
    const auto* State=Source->GetPlayerState<ACelestPlayerState>();
    if(HasAuthority()&&(!State||!State->bCharacterLoaded||State->Health.Current<=0
        ||!State->ActiveBuffs.ContainsByPredicate([&](const auto& B){return B.Number==157&&B.Until>GetWorld()->GetTimeSeconds();})))
    {Destroy();return;}
    if(GetNetMode()==NM_DedicatedServer)return;
    if(!bConfigured)OnRep_Source();
    const auto Base=Source->GetMesh()->GetComponentTransform();
    const FVector Offset=-Source->GetActorForwardVector()*100;
    int32 I=0;
    for(auto* Mesh:{Left.Get(),Right.Get()})
    {
        FTransform T=Base;T.SetScale3D(Base.GetScale3D()*1.12);
        T.SetLocation(Base.GetLocation()+Offset+Source->GetActorRightVector()*(I++==0?-95:95));Mesh->SetWorldTransform(T);
    }
}
