#include "CelestPlayerController.h"
#include "CelestResourceNode.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestTargeting.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

ACelestResourceNode* ACelestPlayerController::FindGatherResource() const
{
    return IsTrainingInputAllowed()?ACelestResourceNode::InView(GetPawn(),GetControlRotation().Vector()):nullptr;
}

void ACelestPlayerController::CancelResourceApproach()
{
    const bool WasActive=bResourceApproachActive;
    bResourceApproachActive=false;ResourceApproachTarget.Reset();ResourceApproachSettled=-1.;
    if(WasActive&&!HasManualMovementInput())if(auto* C=Cast<ACelestCharacter>(GetPawn()))
    {C->ConsumeMovementInputVector();C->GetCharacterMovement()->StopMovementImmediately();}
}

void ACelestPlayerController::QueueResourceApproach(ACelestResourceNode* Resource)
{
    auto* C=Cast<ACelestCharacter>(GetPawn());
    const auto* State=GetPlayerState<ACelestPlayerState>();
    if(!C||!State||!IsTrainingInputAllowed()||HasManualMovementInput()||State->IsStunned()||
        !IsValid(Resource)||!Resource->VisibleWithin(C,ACelestResourceNode::SelectionRange))return;
    if(ResourceApproachTarget.Get()==Resource)return;
    CancelAttackApproach();
    if(C->HasAuthority())C->ServerCancelCombatAction_Implementation();else C->ServerCancelCombatAction();
    C->SetRunning(false);
    ResourceApproachTarget=Resource;
    bResourceApproachActive=true;
    ResourceApproachStarted=ResourceApproachProgress=GetWorld()->GetTimeSeconds();
    ResourceApproachPosition=C->GetActorLocation();
    TickResourceApproach();
}

void ACelestPlayerController::TickResourceApproach()
{
    if(!bResourceApproachActive)return;
    if(!ResourceApproachTarget.IsValid()){CancelResourceApproach();return;}
    auto* C=Cast<ACelestCharacter>(GetPawn());
    auto* Resource=ResourceApproachTarget.Get();
    const auto* State=GetPlayerState<ACelestPlayerState>();
    const double Now=GetWorld()->GetTimeSeconds();
    if(!C||!State||!State->bCharacterLoaded||State->bDead||State->IsStunned()||!IsTrainingInputAllowed()||
        HasManualMovementInput()||!Resource->VisibleWithin(C,ACelestResourceNode::SelectionRange)||
        Now-ResourceApproachStarted>CelestTargeting::MaximumApproachSeconds||C->GetCharacterMovement()->IsFalling())
    {CancelResourceApproach();return;}
    const FVector Delta=Resource->GetActorLocation()-C->GetActorLocation();
    if(Delta.SizeSquared2D()<=FMath::Square(ACelestResourceNode::ArrivalRange))
    {
        C->ConsumeMovementInputVector();C->GetCharacterMovement()->StopMovementImmediately();
        if(ResourceApproachSettled<0.)ResourceApproachSettled=Now;
        if(Now-ResourceApproachSettled<CelestTargeting::SettleSeconds)return;
        const int32 Revision=State->Progress.Inventory.Revision;
        const bool Ready=Resource->CanGather(C);
        CancelResourceApproach();
        if(Ready)
        {
            if(HasAuthority())ServerHarvestResource_Implementation(Resource,Revision);
            else ServerHarvestResource(Resource,Revision);
        }
        return;
    }
    ResourceApproachSettled=-1.;
    if(State->IsRooted()){CancelResourceApproach();return;}
    if(FVector::DistSquared2D(ResourceApproachPosition,C->GetActorLocation())>25.)
    {ResourceApproachPosition=C->GetActorLocation();ResourceApproachProgress=Now;}
    if(Now-ResourceApproachProgress>CelestTargeting::StuckSeconds)
    {CancelResourceApproach();ClientInventoryNotice(TEXT("Sammeln abgebrochen: Weg blockiert."));return;}
    // Approach along the current radial direction. Every side of the node is valid.
    const FVector Direction=Delta.GetSafeNormal2D();
    FCollisionQueryParams Query;Query.AddIgnoredActor(C);Query.AddIgnoredActor(Resource);
    const FVector Ahead=C->GetActorLocation()+Direction*60.;FHitResult Floor;
    if(!GetWorld()->LineTraceSingleByChannel(Floor,Ahead,Ahead-FVector(0,0,250),ECC_Visibility,Query)||Floor.ImpactNormal.Z<.65)
    {CancelResourceApproach();ClientInventoryNotice(TEXT("Sammeln abgebrochen: kein sicherer Boden."));return;}
    C->AddMovementInput(Direction,1.);
}
