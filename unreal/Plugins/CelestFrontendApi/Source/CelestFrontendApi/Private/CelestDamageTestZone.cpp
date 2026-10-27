#include "CelestDamageTestZone.h"
#include "CelestPlayerState.h"
#include "CelestCombatDamage.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ACelestDamageTestZone::ACelestDamageTestZone()
{
    bReplicates=true; SetReplicateMovement(true);
    auto* Root=CreateDefaultSubobject<USceneComponent>(TEXT("Root")); SetRootComponent(Root);
    auto* Plate=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plate")); Plate->SetupAttachment(Root);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(Cube.Succeeded()) Plate->SetStaticMesh(Cube.Object);
    Plate->SetRelativeScale3D({3,3,.1}); Plate->SetCollisionProfileName(TEXT("BlockAll"));
    DamageArea=CreateDefaultSubobject<UBoxComponent>(TEXT("DamageArea")); DamageArea->SetupAttachment(Root);
    DamageArea->SetBoxExtent({150,150,100}); DamageArea->SetRelativeLocation({0,0,105});
    DamageArea->SetCollisionEnabled(ECollisionEnabled::QueryOnly); DamageArea->SetCollisionResponseToAllChannels(ECR_Ignore);
    DamageArea->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap); DamageArea->SetGenerateOverlapEvents(true);
    auto* Label=CreateDefaultSubobject<UTextRenderComponent>(TEXT("TestLabel")); Label->SetupAttachment(Root);
    Label->SetRelativeLocation({0,0,140}); Label->SetWorldSize(22); Label->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
    Label->SetTextRenderColor(FColor(255,100,80));
    Label->SetText(FText::FromString(TEXT("RUESTUNGSTEST\n100 physischer Grundschaden / Sekunde\nGegnerlevel = Charakterlevel | -10 Mana")));
}
void ACelestDamageTestZone::BeginPlay()
{ Super::BeginPlay(); if(HasAuthority()) GetWorldTimerManager().SetTimer(PulseTimer,this,&ACelestDamageTestZone::Pulse,1.f,true); }
void ACelestDamageTestZone::EndPlay(const EEndPlayReason::Type Reason)
{ GetWorldTimerManager().ClearTimer(PulseTimer); Super::EndPlay(Reason); }
void ACelestDamageTestZone::Pulse()
{
    if(!HasAuthority()) return;
    TArray<AActor*> Actors; DamageArea->GetOverlappingActors(Actors,ACharacter::StaticClass());
    for(auto* Actor:Actors)
    {
        auto* Character=Cast<ACharacter>(Actor); auto* State=Character?Character->GetPlayerState<ACelestPlayerState>():nullptr;
        if(!State || !State->bCharacterLoaded || State->Health.Current<=0) continue;
        const double BeforeHP=State->Health.Current, BeforeMP=State->Mana.Current;
        const int32 Level=AttackerLevel>0?AttackerLevel:State->Progress.Level;
        const double Defense=State->Stats.Get(DamageType==ECelestDamageType::Physical?TEXT("physicalDefense"):TEXT("magicalDefense"));
        double Expected=0,Reduction=0;
        if(!CelestCombat::CalculatePlayerDamage(HealthDamage,Defense,Level,DamageType,Expected,Reduction)) continue;
        const double Applied=State->ReceiveCombatDamage(HealthDamage,Level,DamageType);
        if(FMath::IsFinite(ManaDrain) && ManaDrain>0) State->SpendMana(FMath::Min(ManaDrain,State->Mana.Current));
        UE_LOG(LogTemp,Display,TEXT("[CelestDamageTest] level=%d type=%s raw=%.4f defense=%.4f reduction=%.4f%% expected=%.4f applied=%.4f HP %.4f -> %.4f; MP %.1f -> %.1f; HP regen paused=%d"),
            Level,DamageType==ECelestDamageType::Physical?TEXT("physical"):TEXT("magical"),HealthDamage,Defense,Reduction*100,Expected,Applied,BeforeHP,State->Health.Current,BeforeMP,State->Mana.Current,State->IsHealthRegenerationPaused());
    }
}
