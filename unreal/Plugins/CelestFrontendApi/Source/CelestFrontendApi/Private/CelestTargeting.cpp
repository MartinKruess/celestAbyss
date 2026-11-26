#include "CelestTargeting.h"
#include "CelestRoguePresentation.h"
#include "CelestDevMap.h"
#include "CelestPlayerController.h"
#include "CelestCombatRange.h"
#include "CelestCharacter.h"
#include "CelestSpatialTargets.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestGameMenu.h"
#include "CelestCharacterWidget.h"
#include "CelestSkillsWidget.h"
#include "CelestInventoryWidget.h"
#include "CelestStorageWidget.h"
#include "CelestQuantityWidget.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"

void ACelestPlayerController::GatherTrainingTargets(TArray<ACelestCreature*>& Out) const
{
    Out.Reset();if(!GetPawn())return;
    FVector View;FRotator Facing;GetPlayerViewPoint(View,Facing);
    int32 Width=0,Height=0;GetViewportSize(Width,Height);
    struct FCandidate{ACelestCreature* Target;double Center,Distance;};TArray<FCandidate> Found;
    for(auto* Target:CelestSpatialTargets::Gather(GetWorld(),GetPawn()->GetActorLocation(),CelestTargeting::AcquireRange))
    {
        FVector Surface;
        if(Target->bDead||!CelestCombatRange::FacingSurface(Target,GetPawn()->GetActorLocation(),Surface)
            ||!CelestCombatRange::VisibleWithin(GetPawn(),Target,CelestTargeting::AcquireRange)
            ||FVector::DotProduct((Surface-View).GetSafeNormal(),Facing.Vector())<=0)continue;
        FVector2D Screen;if(!ProjectWorldLocationToScreen(Surface,Screen)||!CelestTargeting::InsideViewport(Screen,Width,Height))continue;
        FHitResult Hit;FCollisionQueryParams Query;Query.AddIgnoredActor(GetPawn());
        if(GetWorld()->LineTraceSingleByChannel(Hit,View,Surface,ECC_Visibility,Query)&&Hit.GetActor()!=Target)continue;
        Found.Add({Target,CelestTargeting::CenterScore(Screen,Width,Height),FVector::DistSquared(GetPawn()->GetActorLocation(),Surface)});
    }
    Found.Sort([](const FCandidate& A,const FCandidate& B)
    {
        if(A.Center!=B.Center)return A.Center<B.Center;
        if(A.Distance!=B.Distance)return A.Distance<B.Distance;
        return A.Target->GetUniqueID()<B.Target->GetUniqueID();
    });
    for(const auto& C:Found)Out.Add(C.Target);
}

bool ACelestPlayerController::HasManualMovementInput() const
{
    for(const FKey Key:{EKeys::W,EKeys::A,EKeys::S,EKeys::D,EKeys::Up,EKeys::Down,EKeys::Left,EKeys::Right,EKeys::SpaceBar})
        if(IsInputKeyDown(Key))return true;
    return FMath::Abs(GetInputAnalogKeyState(EKeys::Gamepad_LeftX))>.15||FMath::Abs(GetInputAnalogKeyState(EKeys::Gamepad_LeftY))>.15;
}
void ACelestPlayerController::CancelAttackApproach()
{
    CancelResourceApproach();
    const bool WasActive=ApproachRange>0;
    ApproachTarget.Reset();ApproachRange=0;ApproachBar=ApproachIndex=-1;ApproachNumber=0;bApproachAuto=false;ApproachSettled=-1;
    if(WasActive&&!HasManualMovementInput())if(auto* C=Cast<ACelestCharacter>(GetPawn()))
    {C->ConsumeMovementInputVector();C->GetCharacterMovement()->StopMovementImmediately();}
}
void ACelestPlayerController::QueueAttackApproach(ACelestCreature* Target,double Range,int32 Bar,int32 Index,int32 Number,bool bAuto)
{
    if (CelestDevMap::IsInTown(GetPawn()) || CelestDevMap::IsInTown(Target))
    {
        CancelAttackApproach();
        ClientInventoryNotice(TEXT("Angriffe sind in der Stadt gesperrt."));
        return;
    }
    if(!IsValid(Target)||Target->bDead||!FMath::IsFinite(Range)||Range<=0||HasManualMovementInput()
        ||!CelestCombatRange::VisibleWithin(GetPawn(),Target,CelestTargeting::ReleaseRange))
    {CancelAttackApproach();ClientInventoryNotice(TEXT("Angriff: bitte anhalten; Ziel muss sichtbar und innerhalb von 20 Metern sein."));return;}
    CancelAttackApproach();
    if(auto* C=Cast<ACelestCharacter>(GetPawn()))
    {if(C->HasAuthority())C->ServerCancelCombatAction_Implementation();else C->ServerCancelCombatAction();C->SetRunning(false); C->ServerOrderCompanionAttack(Target);}
    ApproachTarget=Target;ApproachRange=Range;ApproachBar=Bar;ApproachIndex=Index;ApproachNumber=Number;bApproachAuto=bAuto;
    ApproachStarted=ApproachProgress=GetWorld()->GetTimeSeconds();ApproachPosition=GetPawn()->GetActorLocation();
}
void ACelestPlayerController::TickAttackApproach()
{
    if(ApproachRange<=0)return;
    auto* C=Cast<ACelestCharacter>(GetPawn());auto* Target=ApproachTarget.Get();const auto* S=GetPlayerState<ACelestPlayerState>();
    const double Now=GetWorld()->GetTimeSeconds();
    if(!C||!S||!S->bCharacterLoaded||S->Health.Current<=0||S->IsRooted()||!IsTrainingInputAllowed()||HasManualMovementInput()
        ||!IsValid(Target)||Target->bDead||CelestDevMap::IsInTown(C)||CelestDevMap::IsInTown(Target)||Target!=TrainingTarget.Get()||Now-ApproachStarted>CelestTargeting::MaximumApproachSeconds
        ||!CelestCombatRange::VisibleWithin(C,Target,CelestTargeting::ReleaseRange)||C->GetCharacterMovement()->IsFalling())
    {CancelAttackApproach();return;}
    if (bApproachAuto && C->IsWaitingForAdventurerWeaponDraw())
    {
        ApproachProgress = Now;
        return;
    }
    if(!bApproachAuto)
    {
        const auto* Binding=S->Progress.ToolbarSkills.FindByPredicate([&](const auto& B){return B.Bar==ApproachBar&&B.Index==ApproachIndex&&B.Number==ApproachNumber;});
        const auto* Skill=S->Skills.FindByPredicate([&](const auto& V){return V.Number==ApproachNumber;});
        const double ServerNow=GetWorld()->GetGameState()?GetWorld()->GetGameState()->GetServerWorldTimeSeconds():Now;
        if(!Binding||!Skill||!Skill->bLearnedLevelKnown||Skill->LearnedLevel<1||!Skill->ProjectileRanks.IsValidIndex(Skill->LearnedLevel-1)
            ||S->SkillCooldownRemaining(ApproachNumber,ServerNow)>0||!S->CanAffordSkillMana(Skill->ProjectileRanks[Skill->LearnedLevel-1].Mana,ApproachNumber))
        {CancelAttackApproach();return;}
    }
    FVector Surface;if(!CelestCombatRange::FacingSurface(Target,C->GetActorLocation(),Surface)){CancelAttackApproach();return;}
    const bool bDaggerMelee=ApproachRange<=CelestMeleeAuto::Range && CelestRogue::IsClass(S->Character.ClassKey);
    const double ArrivalMargin=bDaggerMelee ? 10. : CelestTargeting::ArrivalMargin;
    const double DistanceToStop=FVector::Dist(C->GetActorLocation(),Surface)-FMath::Max(1.,ApproachRange-ArrivalMargin);
    if(DistanceToStop<=0.)
    {
        // Let CharacterMovement simulate the same braking on the client and the Dedicated.
        C->ConsumeMovementInputVector();
        if (C->GetVelocity().SizeSquared2D()>25) { ApproachSettled=-1; return; }
        if(ApproachSettled<0)ApproachSettled=Now;
        if(Now-ApproachSettled<CelestTargeting::SettleSeconds)return;
        if (!C->HasAuthority()) C->GetCharacterMovement()->FlushServerMoves();
        const int32 Bar=ApproachBar,Index=ApproachIndex;const bool Auto=bApproachAuto;
        UE_LOG(LogTemp,Display,TEXT("[CelestApproach] arrived skill=%d bar=%d index=%d auto=%d"),ApproachNumber,Bar,Index,Auto);
        CancelAttackApproach();
        if(C->HasAuthority())
        {if(Auto)C->ServerToggleAutoAttack_Implementation(Target);else C->ServerCastToolbarSkill_Implementation(Bar,Index,Target);}
        else if(Auto)C->ServerToggleAutoAttack(Target);else C->ServerCastToolbarSkill(Bar,Index,Target);
        return;
    }
    ApproachSettled=-1;
    if(FVector::DistSquared(ApproachPosition,C->GetActorLocation())>25)
    {ApproachPosition=C->GetActorLocation();ApproachProgress=Now;}
    if(Now-ApproachProgress>CelestTargeting::StuckSeconds)
    {CancelAttackApproach();ClientInventoryNotice(TEXT("Hinlaufen abgebrochen: Weg blockiert."));return;}
    const FVector Direction=(Surface-C->GetActorLocation()).GetSafeNormal2D();
    // Do not walk blindly over ledges. CharacterMovement handles slopes and collision.
    FHitResult Floor;FCollisionQueryParams Query;Query.AddIgnoredActor(C);Query.AddIgnoredActor(Target);
    const FVector Ahead=C->GetActorLocation()+Direction*60;
    if(!GetWorld()->LineTraceSingleByChannel(Floor,Ahead,Ahead-FVector(0,0,250),ECC_Visibility,Query))
    {CancelAttackApproach();ClientInventoryNotice(TEXT("Hinlaufen abgebrochen: kein sicherer Boden."));return;}
    // Ease into dagger range using normal replicated movement. At full walking
    // speed the final braking distance can consume most of the standing gap.
    float InputScale=1.f;
    if (bDaggerMelee)
    {
        const double DesiredSpeed=FMath::Max(12.,DistanceToStop*4.);
        InputScale=FMath::Min(1.,DesiredSpeed/FMath::Max(1.f,C->GetCharacterMovement()->MaxWalkSpeed));
    }
    C->AddMovementInput(Direction,InputScale);
}

void ACelestPlayerController::EscapeCombat()
{
    UE_LOG(LogTemp,Display,TEXT("[CelestTarget] escape"));
    if(bResourceApproachActive){CancelResourceApproach();return;}
    if(QuantityWindow){CloseQuantity();return;}
    if(GameMenu&&GameMenu->IsInViewport()){ToggleMenu();return;}
    if(SkillsWindow&&SkillsWindow->IsInViewport()){ToggleSkills();return;}
    if(CharacterWindow&&CharacterWindow->IsInViewport()){ToggleCharacterStats();return;}
    if(StorageWindow&&StorageWindow->IsInViewport()){CloseStorage();return;}
    if(IsMerchantOpen()){CloseMerchant();return;}
    if(InventoryWindow&&InventoryWindow->IsInViewport())
    {
        if(InventoryWindow->IsStandaloneCompanionFormation()) CloseCompanionFormation();
        else ToggleInventory();
        return;
    }
    if(CompanionFocus!=INDEX_NONE){SetCompanionFocus(INDEX_NONE);return;}
    if(auto* C=Cast<ACelestCharacter>(GetPawn()))
    {
        if(!C->bCombatActionActive)bAwaitingCombatCancel=false;
        if(ApproachRange>0||(C->bCombatActionActive&&!bAwaitingCombatCancel))
        {CancelAttackApproach();if(C->HasAuthority())C->ServerCancelCombatAction_Implementation();else C->ServerCancelCombatAction();bAwaitingCombatCancel=true;return;}
    }
    if (TrainingTarget.IsValid())
    {
        SetTrainingTarget(nullptr);
        return;
    }
    ToggleMenu();
}
