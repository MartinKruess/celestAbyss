#include "CelestCreature.h"
#include "CelestArrowProjectile.h"
#include "Net/UnrealNetwork.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "CelestGameMode.h"
#include "CelestPlayerController.h"
#include "TimerManager.h"

ACelestCreature::ACelestCreature()
{
    bReplicates = true;
    SetCanBeDamaged(true);
    PrimaryActorTick.bCanEverTick = true;
    auto* Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CreatureMesh"));SetRootComponent(Mesh);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(Cube.Succeeded())Mesh->SetStaticMesh(Cube.Object);
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    CreatureLabel=CreateDefaultSubobject<UTextRenderComponent>(TEXT("CreatureLabel"));CreatureLabel->SetupAttachment(Mesh);
    CreatureLabel->SetRelativeLocation({0,0,110});CreatureLabel->SetWorldSize(18);CreatureLabel->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
}
bool ACelestCreature::InitializeCreature(int32 InLevel, double InMaximumHealth, int64 InGold, int64 InExperience)
{
    if (!HasAuthority() || bDead || InLevel < 1 || !FMath::IsFinite(InMaximumHealth)
        || InMaximumHealth <= 0 || InMaximumHealth > 1e12 || InGold < 0 || InExperience < 0
        || InGold > 9007199254740991LL || InExperience > 9007199254740991LL) return false;
    Level = InLevel; MaxHealth = InMaximumHealth; Health = InMaximumHealth;
    GoldReward = InGold; ExperienceReward = InExperience;
    RefreshCreature();ForceNetUpdate();
    return true;
}
float ACelestCreature::TakeDamage(float Damage, const FDamageEvent&, AController* EventInstigator, AActor* Causer)
{
    if (!HasAuthority() || !IsAlive() || !FMath::IsFinite(Damage) || Damage <= 0 || Damage > 1e12f) return 0;
    const double Applied = FMath::Min(Health, static_cast<double>(Damage));
    Health -= Applied;
    if (Health <= 0)
    {
        // Fence death before invoking variant/reward code, including reentrant damage callbacks.
        Health = 0; bDead = true; SetCanBeDamaged(false);
        Defeated(EventInstigator, Causer);
        bSelected=false;
        if(bRespawnEnabled)
        {
            const float Delay=FMath::IsFinite(RespawnSeconds)?FMath::Max(1.f,RespawnSeconds):30.f;
            const float Corpse=FMath::IsFinite(CorpseSeconds)?FMath::Clamp(CorpseSeconds,0.f,Delay):5.f;
            if(Corpse<=0)DespawnCorpse();
            else GetWorldTimerManager().SetTimer(CorpseTimer,this,&ACelestCreature::DespawnCorpse,Corpse,false);
            GetWorldTimerManager().SetTimer(RespawnTimer,this,&ACelestCreature::RespawnCreature,Delay,false);
        }
    }
    RefreshCreature();ForceNetUpdate();
    return static_cast<float>(Applied);
}
void ACelestCreature::Defeated(AController* EventInstigator, AActor*)
{
    if(auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>())Mode->RewardCreature(Cast<ACelestPlayerController>(EventInstigator),this);
    SetActorEnableCollision(false);
}
void ACelestCreature::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACelestCreature, Health);
    DOREPLIFETIME(ACelestCreature, bDead);
    DOREPLIFETIME(ACelestCreature,bCorpseHidden);
    DOREPLIFETIME(ACelestCreature, MaxHealth);
    DOREPLIFETIME(ACelestCreature, Level);
    DOREPLIFETIME(ACelestCreature, TargetNumber);
}
void ACelestCreature::SetSelected(bool Value){bSelected=Value;RefreshCreature();}
void ACelestCreature::SetTargetNumber(int32 Number){if(HasAuthority()){TargetNumber=Number;RefreshCreature();ForceNetUpdate();}}
void ACelestCreature::RefreshCreature()
{
    SetActorEnableCollision(!bDead);
    SetActorHiddenInGame(bCorpseHidden);
    if(CreatureLabel)
    {CreatureLabel->SetText(FText::FromString(FString::Printf(TEXT("%sTestkreatur %d · Level %d\n%.0f / %.0f HP%s"),bSelected?TEXT("> "):TEXT(""),TargetNumber,Level,Health,MaxHealth,bDead?TEXT(" · tot"):TEXT(""))));CreatureLabel->SetTextRenderColor(bDead?FColor::Silver:FColor(230,140,90));}
    Changed.Broadcast();
}
void ACelestCreature::Tick(float Seconds)
{
    Super::Tick(Seconds);if(GetNetMode()==NM_DedicatedServer)return;
    if(auto* PC=UGameplayStatics::GetPlayerController(this,0))
    {FVector Camera;FRotator Rotation;PC->GetPlayerViewPoint(Camera,Rotation);CreatureLabel->SetWorldRotation((Camera-CreatureLabel->GetComponentLocation()).Rotation());}
    if(bSelected&&!bDead)DrawDebugCircle(GetWorld(),GetActorLocation()-FVector(0,0,45),75,32,FColor::Yellow,false,-1,0,2,FVector(1,0,0),FVector(0,1,0),false);
}
void ACelestCreature::BeginPlay(){Super::BeginPlay();HomeTransform=GetActorTransform();RefreshCreature();if(GetNetMode()==NM_DedicatedServer)SetActorTickEnabled(false);}
void ACelestCreature::RespawnCreature()
{
    if(!HasAuthority()||!bDead||!bRespawnEnabled)return;
    RemoveEmbeddedArrows();
    GetWorldTimerManager().ClearTimer(CorpseTimer);GetWorldTimerManager().ClearTimer(RespawnTimer);
    SetActorTransform(HomeTransform,false,nullptr,ETeleportType::TeleportPhysics);
    Health=MaxHealth;bDead=false;bCorpseHidden=false;bSelected=false;SetCanBeDamaged(true);RefreshCreature();ForceNetUpdate();
}
void ACelestCreature::EndPlay(const EEndPlayReason::Type Reason)
{RemoveEmbeddedArrows();GetWorldTimerManager().ClearTimer(CorpseTimer);GetWorldTimerManager().ClearTimer(RespawnTimer);Super::EndPlay(Reason);}
void ACelestCreature::RemoveEmbeddedArrows()
{
    if(!HasAuthority())return;
    TArray<AActor*> Attached;GetAttachedActors(Attached,true,true);
    for(auto* Actor:Attached)if(auto* Arrow=Cast<ACelestArrowProjectile>(Actor))Arrow->Destroy();
}
void ACelestCreature::DespawnCorpse()
{
    if(!HasAuthority()||!bDead)return;
    RemoveEmbeddedArrows();bCorpseHidden=true;RefreshCreature();ForceNetUpdate();
}
