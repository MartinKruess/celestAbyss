#include "CelestTrainingTarget.h"
#include "CelestCharacter.h"
#include "CelestArrowProjectile.h"
#include "CelestCombatHit.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "DrawDebugHelpers.h"
#include "CelestDamagePreviewTarget.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "GameFramework/GameStateBase.h"

ACelestTrainingTarget::ACelestTrainingTarget()
{
    Health=MaximumHealth;MaxHealth=MaximumHealth;
    if(auto* Root=GetRootComponent())Root->SetMobility(EComponentMobility::Movable);
    Label=CreatureLabel;RefreshAppearance();
}
void ACelestTrainingTarget::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACelestTrainingTarget,Hits);
    DOREPLIFETIME(ACelestTrainingTarget,bDpsTarget);
    DOREPLIFETIME(ACelestTrainingTarget,bProjectileMovementTest);
    DOREPLIFETIME(ACelestTrainingTarget,bProjectileSideStep);
    DOREPLIFETIME(ACelestTrainingTarget,MovementTestStage);
}
void ACelestTrainingTarget::ConfigureProjectileMovementTest(bool bSideStep)
{
    if(!HasAuthority())return;
    bProjectileMovementTest=true;bProjectileSideStep=bSideStep;MovementTestStage=1;
    TestHome=GetActorLocation();MovementTestElapsed=0;
    if(auto* Root=GetRootComponent())Root->SetMobility(EComponentMobility::Movable);
    SetReplicateMovement(true);SetNetUpdateFrequency(60);SetActorTickEnabled(true);
    RefreshAppearance();ForceNetUpdate();
}
void ACelestTrainingTarget::OnProjectileLaunchedFrom(const FVector& ShooterLocation)
{
    if(!HasAuthority()||!bProjectileMovementTest||MovementTestStage!=1||ShooterLocation.ContainsNaN())return;
    FVector Direction=(GetActorLocation()-ShooterLocation).GetSafeNormal2D();
    if(Direction.IsNearlyZero())return;
    if(bProjectileSideStep)Direction=FVector::CrossProduct(FVector::UpVector,Direction).GetSafeNormal();
    TestStart=GetActorLocation();TestEnd=TestStart+Direction*200.;MovementTestElapsed=0;MovementTestStage=2;
    RefreshAppearance();ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("[CelestMovingTarget] target=%d mode=%s start=%s end=%s distance=200cm duration=0.5s"),TargetNumber,bProjectileSideStep?TEXT("side"):TEXT("retreat"),*TestStart.ToString(),*TestEnd.ToString());
}
void ACelestTrainingTarget::AdvanceMovementTest(float Seconds)
{
    if(!HasAuthority()||!bProjectileMovementTest||MovementTestStage<2||!FMath::IsFinite(Seconds)||Seconds<=0)return;
    MovementTestElapsed+=Seconds*GetMovementMultiplier();
    if(MovementTestStage==3)
    {
        if(MovementTestElapsed<2.)return;
        TestStart=GetActorLocation();TestEnd=TestHome;MovementTestElapsed=0;MovementTestStage=4;
        RefreshAppearance();ForceNetUpdate();return;
    }
    const double Alpha=FMath::Clamp(MovementTestElapsed/.5,0.,1.);
    // This is a scripted hit-test fixture, not creature locomotion. A movement
    // sweep can stop immediately on the floor at its starting contact. Move the
    // fixture directly; its blocking collision still receives projectile sweeps.
    SetActorLocation(FMath::Lerp(TestStart,TestEnd,Alpha),false);
    if(Alpha>=1.)
    {
        MovementTestStage=MovementTestStage==2?3:1;MovementTestElapsed=0;
        UE_LOG(LogTemp,Display,TEXT("[CelestMovingTarget] target=%d phase=%s position=%s"),TargetNumber,MovementTestStage==1?TEXT("ready"):TEXT("retreated"),*GetActorLocation().ToString());
        RefreshAppearance();ForceNetUpdate();
    }
}
void ACelestTrainingTarget::SetTargetNumber(int32 Number)
{ if(HasAuthority()) { TargetNumber=Number; RefreshAppearance(); ForceNetUpdate(); } }
void ACelestTrainingTarget::SetSelected(bool Value) { bSelected=Value; RefreshAppearance(); }
void ACelestTrainingTarget::ConfigureDpsTarget()
{if(HasAuthority()){bDpsTarget=true;bProjectileMovementTest=false;Health=MaximumHealth;RefreshAppearance();ForceNetUpdate();}}
float ACelestTrainingTarget::TakeDamage(float Damage, FDamageEvent const& Event, AController* EventInstigator, AActor* Causer)
{
    if(!HasAuthority() || !FMath::IsFinite(Damage) || Damage<=0 || Damage>1e12f) return 0;
    if(!Event.IsOfType(FCelestDamageEvent::ClassID)||!static_cast<const FCelestDamageEvent&>(Event).bReplay)ProcessReplayMarks();
    CelestCombat::FHitOutcome Outcome;
    FCelestDamageEvent Prepared;const FDamageEvent* Effective=&Event;
    if(Event.IsOfType(FCelestDamageEvent::ClassID)){Prepared=static_cast<const FCelestDamageEvent&>(Event);Effective=&Prepared;if(Prepared.bHasDamageParts&&(!Prepared.Parts.IsValid()||!FMath::IsNearlyEqual(Prepared.Parts.Total(),double(Damage),FMath::Max(1e-3,FMath::Abs(double(Damage))*1e-6))))return 0;if(auto* S=Prepared.PassiveSource.Get())S->PrepareTargetPassiveHit(Prepared.PassiveActionId,this,Prepared);}
    const double Resolved=ResolveIncomingDamage(Prepared.bHasDamageParts?Prepared.Parts.Total():Damage,*Effective,EventInstigator,&Outcome);
    if(Prepared.ResolvedOutcome)*Prepared.ResolvedOutcome=Outcome;
    // The character enforces the default exclusion. Only the explicit local
    // Dedicated development flag permits souls for end-to-end VFX testing.
    if(Prepared.SkillNumber==186&&!bDamageImmune&&!Outcome.bMissed&&(Resolved>0||Outcome.bBlocked))
        if(auto* Arrow=Cast<ACelestArrowProjectile>(Causer);Arrow&&Arrow->SourceSkillNumber==186)
            if(auto* C=Cast<ACelestCharacter>(Arrow->GetInstigator()))C->ConfirmSoulHit(this,Arrow->SoulSession,false,Arrow->GetActorLocation());
    if(Resolved<=0)
    {
        ReportMiss(Outcome,Prepared.SkillNumber,EventInstigator);
        return 0;
    }
    // Health is a replicated targeting fixture; reaching zero does not destroy it.
    const double Before=Health;
    Health=FMath::Clamp(Health-Resolved,0.,MaximumHealth);
    if(Before>Health)AddThreat(EventInstigator,Before-Health);
    CollectReplayDamage(Before-Health,*Effective,EventInstigator);
    ApplyHitHealing(Before-Health,*Effective,EventInstigator);
    if(Before>Health)StartReplayMark(*Effective,EventInstigator);
    Hits.Count=FMath::Min(Hits.Count+1,1000000000); Hits.LastDamage=Resolved; Hits.TotalDamage+=Resolved;
    ReportDamageNumber(Resolved,*Effective,EventInstigator,Outcome.bCritical);
    ApplyLandedDebuffs(*Effective,EventInstigator,Causer);
    if(!Prepared.bPeriodic&&!Prepared.bReplay)if(auto* S=Prepared.PassiveSource.Get())S->OnTargetPassiveHit(Prepared.PassiveActionId,this,EventInstigator,Prepared.SkillNumber);
    if(bDpsTarget)if(auto* PC=Cast<ACelestPlayerController>(EventInstigator))
    {
        for(auto It=PlayerMeters.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();
        auto& Meter=PlayerMeters.FindOrAdd(PC);Meter.Add(GetWorld()->GetTimeSeconds(),Resolved);
        PC->ClientTrainingMeter(this,Meter.Total,Meter.Started,Meter.Last);
    }
    RefreshAppearance(); ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("[CelestTraining] target=%d hit=%d damage=%.2f total=%.2f"),TargetNumber,Hits.Count,Hits.LastDamage,Hits.TotalDamage);
    return float(Resolved);
}
void ACelestTrainingTarget::RefreshAppearance()
{
    if(!Label) return;
    if(auto* Preview=Cast<ACelestDamagePreviewTarget>(this)){Preview->ConfigureAppearance();Changed.Broadcast();return;}
    if(bDpsTarget)
    {
        // Fixture identity is already replicated. The block needs no additional
        // execution/replication field just to present the same two-metre cube.
        if(TargetNumber==40 && !GetActorScale3D().Equals(FVector(2))) SetActorScale3D(FVector(2));
        const FString Title=TargetNumber==40?TEXT("SCHADENSBLOCK"):
            TargetNumber>=30&&TargetNumber<=35?FString::Printf(TEXT("AOE-TRAININGSZIEL %d"),TargetNumber-29):TEXT("DPS-TRAININGSZIEL");
        const auto* PC=Cast<ACelestPlayerController>(UGameplayStatics::GetPlayerController(this,0));
        const FText Text=FText::FromString(Title+TEXT(" · UNZERSTOERBAR\n")+(PC?PC->TrainingMeterText(this):FCelestDpsMeter().Text(0)));
        if(!Label->Text.EqualTo(Text)){Label->SetText(Text);Changed.Broadcast();}
        Label->SetTextRenderColor(FColor(235,220,160));return;
    }
    const FString TestInfo=bProjectileMovementTest?FString::Printf(TEXT("\nProjektiltest: 2 m %s | %s"),bProjectileSideStep?TEXT("seitlich"):TEXT("rueckwaerts"),MovementTestStage==1?TEXT("bereit"):MovementTestStage==2?TEXT("weicht aus"):MovementTestStage==3?TEXT("wartet"):TEXT("setzt zurueck")):FString();
    Label->SetText(FText::FromString(FString::Printf(TEXT("%sTRAININGSZIEL %d - UNZERSTOERBAR\nTreffer: %d | Letzter Schaden: %.0f\nGesamtschaden: %.0f\nT: Einzel | G: Flaeche (3,5 m)%s"),bSelected?TEXT("> "):TEXT(""),TargetNumber,Hits.Count,Hits.LastDamage,Hits.TotalDamage,*TestInfo)));
    Label->SetTextRenderColor(bSelected?FColor(255,210,100):FColor(100,220,255));
    Changed.Broadcast();
}
void ACelestTrainingTarget::Tick(float Seconds)
{
    Super::Tick(Seconds);
    AdvanceMovementTest(Seconds);
    if(GetNetMode()==NM_DedicatedServer) return;
    if(bDpsTarget)RefreshAppearance();
    if(bSelected)
    {
        const FBox Bounds=GetComponentsBoundingBox();
        DrawDebugCircle(GetWorld(),FVector(GetActorLocation().X,GetActorLocation().Y,Bounds.Min.Z+3),85,48,FColor(255,210,100),false,-1,0,2,FVector(1,0,0),FVector(0,1,0),false);
    }
    if(auto* PC=UGameplayStatics::GetPlayerController(this,0))
    {
        FVector Camera; FRotator Rotation; PC->GetPlayerViewPoint(Camera,Rotation);
        Label->SetWorldRotation((Camera-Label->GetComponentLocation()).Rotation());
    }
}
void ACelestTrainingTarget::BeginPlay()
{ Super::BeginPlay(); if(GetNetMode()==NM_DedicatedServer) SetActorTickEnabled(bProjectileMovementTest); }

void ACelestPlayerController::ClientTrainingMeter_Implementation(ACelestTrainingTarget* Target,double Total,double Started,double Last)
{
    if(!IsValid(Target)||!FMath::IsFinite(Total)||Total<0||!FMath::IsFinite(Started)||!FMath::IsFinite(Last)||Last<Started)return;
    for(auto It=TrainingMeters.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();
    auto& Meter=TrainingMeters.FindOrAdd(Target);Meter.Total=Total;Meter.Started=Started;Meter.Last=Last;
}
FString ACelestPlayerController::TrainingMeterText(ACelestTrainingTarget* Target) const
{
    const double Now=GetWorld()->GetGameState()?GetWorld()->GetGameState()->GetServerWorldTimeSeconds():GetWorld()->GetTimeSeconds();
    const auto* Meter=TrainingMeters.Find(Target);return Meter?Meter->Text(Now):FCelestDpsMeter().Text(Now);
}
