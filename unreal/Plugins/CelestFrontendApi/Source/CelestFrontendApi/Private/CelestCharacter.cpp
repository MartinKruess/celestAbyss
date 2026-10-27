#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestTrainingTarget.h"
#include "CelestMagicProjectile.h"
#include "CelestMagicFlight.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "CelestBreathing.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

ACelestCharacter::ACelestCharacter()
{
    PrimaryActorTick.bCanEverTick=true;
    GetMesh()->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    ChargeOrb=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MagicChargeOrb")); ChargeOrb->SetupAttachment(GetMesh(),TEXT("hand_r"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> OrbMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if(OrbMesh.Succeeded()) ChargeOrb->SetStaticMesh(OrbMesh.Object);
    ChargeOrb->SetRelativeLocation(CelestMagic::PalmOffset(0)); ChargeOrb->SetRelativeScale3D(FVector(.16));
    ChargeOrb->SetCollisionEnabled(ECollisionEnabled::NoCollision); ChargeOrb->SetVisibility(false);
}
void ACelestCharacter::BeginPlay()
{
    Super::BeginPlay();
    if(!GetMesh()->GetPostProcessAnimBPClassToBeUsed())
    {
        if(auto* Layer=LoadClass<UAnimInstance>(nullptr,TEXT("/Game/Combat/Animations/ABP_CelestBreathing.ABP_CelestBreathing_C")))
            GetMesh()->SetOverridePostProcessAnimBP(Layer);
    }
    else if(!GetMesh()->GetPostProcessAnimBPClassToBeUsed()->IsChildOf(UCelestBreathingAnimInstance::StaticClass()))
        UE_LOG(LogTemp,Warning,TEXT("[CelestBreathing] Existing post-process graph retained; integrate breathing into that graph for this mesh."));
    if(auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Combat/Materials/M_EnergyOrb.M_EnergyOrb"),nullptr,LOAD_NoWarn)) ChargeOrb->SetMaterial(0,Material);
}
void ACelestCharacter::EndPlay(const EEndPlayReason::Type Reason)
{ GetWorldTimerManager().ClearTimer(ReleaseTimer); GetWorldTimerManager().ClearTimer(ChargeTimer); Super::EndPlay(Reason); }
void ACelestCharacter::HideCharge() { ChargeOrb->SetVisibility(false); }
void ACelestCharacter::CastUnarmedMagic(ACelestTrainingTarget* Target)
{ if(IsLocallyControlled()) ServerCastUnarmedMagic(Target); }
void ACelestCharacter::PreviewWindGesture()
{ if(IsLocallyControlled()) ServerPreviewWindGesture(); }
void ACelestCharacter::ServerPreviewWindGesture_Implementation()
{
    const auto* State=GetPlayerState<ACelestPlayerState>();
    if(!State || !State->bCharacterLoaded || State->Health.Current<=0 || GetWorld()->GetTimeSeconds()<NextMagicAttackTime) return;
    auto* PC=Cast<ACelestPlayerController>(GetController());
    if(GetVelocity().SizeSquared2D()>25 || GetCharacterMovement()->IsFalling())
    { if(PC) PC->ClientInventoryNotice(TEXT("Fuer die Windvorschau bitte kurz stehen bleiben.")); return; }
    auto* Animation=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Combat/Animations/Prototypes/A_WindPalmPush_Draft.A_WindPalmPush_Draft"));
    if(!Animation)
    { if(PC) PC->ClientInventoryNotice(TEXT("Der neue Windentwurf ist nicht installiert.")); return; }
    bWantsToRun=false;
    NextMagicAttackTime=GetWorld()->GetTimeSeconds()+Animation->GetPlayLength();
    MulticastPreviewWindGesture();
}
void ACelestCharacter::MulticastPreviewWindGesture_Implementation()
{
    // Dedicated preview path: no charge orb, release timer, projectile or damage.
    if(auto* Animation=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Combat/Animations/Prototypes/A_WindPalmPush_Draft.A_WindPalmPush_Draft")))
        if(auto* Instance=GetMesh()->GetAnimInstance())
            Instance->PlaySlotAnimationAsDynamicMontage(Animation,TEXT("DefaultSlot"),.02f,.10f);
}
bool ACelestCharacter::ValidateMagicTarget(ACelestTrainingTarget* Target) const
{
    if(!IsValid(Target) || Target->GetWorld()!=GetWorld() || FVector::DistSquared(GetActorLocation(),Target->GetActorLocation())>500.*500.) return false;
    FHitResult Hit; FCollisionQueryParams Query; Query.AddIgnoredActor(this);
    return !GetWorld()->LineTraceSingleByChannel(Hit,GetActorLocation(),Target->GetActorLocation(),ECC_Visibility,Query) || Hit.GetActor()==Target;
}
void ACelestCharacter::ServerCastUnarmedMagic_Implementation(ACelestTrainingTarget* Target)
{
    auto* State=GetPlayerState<ACelestPlayerState>(); auto* PC=Cast<ACelestPlayerController>(GetController());
    if(!State || !State->bCharacterLoaded || State->Health.Current<=0 || !State->Character.ClassKey.Equals(TEXT("herbalist"),ESearchCase::IgnoreCase)) return;
    if(GetWorld()->GetTimeSeconds()<NextMagicAttackTime) return;
    if(!ValidateMagicTarget(Target)) { if(PC) PC->ClientInventoryNotice(TEXT("Magiewurf: Ziel braucht freie Sicht und hoechstens 5 Meter Abstand.")); return; }
    if(GetVelocity().SizeSquared2D()>25 || GetCharacterMovement()->IsFalling()) { if(PC) PC->ClientInventoryNotice(TEXT("Fuer den ersten Wurftest bitte kurz stehen bleiben.")); return; }
    auto* Animation=LoadObject<UAnimSequence>(nullptr,CelestMagic::AnimationPath(NextMagicVariant));
    if(!Animation) { if(PC) PC->ClientInventoryNotice(TEXT("Wurfanimation konnte nicht geladen werden.")); return; }
    CastTarget=Target; bWantsToRun=false;
    NextMagicAttackTime=GetWorld()->GetTimeSeconds()+FMath::Max(Animation->GetPlayLength()+.1,1./FMath::Max(.1,State->Stats.Get(TEXT("attackSpeed"))));
    ActiveMagicVariant=NextMagicVariant;
    MulticastMagicWindup(Target->GetActorLocation(),ActiveMagicVariant);
    GetWorldTimerManager().SetTimer(ReleaseTimer,this,&ACelestCharacter::ReleaseMagicProjectile,CelestMagic::ReleaseDelay(ActiveMagicVariant),false);
    UE_LOG(LogTemp,Display,TEXT("[CelestMagic] windup character=%s variant=%d range=%.2fcm releaseDelay=%.3fs hand=%s"),*State->Character.CharacterName,ActiveMagicVariant,FVector::Distance(GetActorLocation(),Target->GetActorLocation()),CelestMagic::ReleaseDelay(ActiveMagicVariant),*CelestMagic::CastingHand(ActiveMagicVariant).ToString());
}
void ACelestCharacter::MulticastMagicWindup_Implementation(FVector Aim,uint8 Variant)
{
    FRotator Facing=(Aim-GetActorLocation()).Rotation(); Facing.Pitch=0; Facing.Roll=0; SetActorRotation(Facing);
    if(auto* Animation=LoadObject<UAnimSequence>(nullptr,CelestMagic::AnimationPath(Variant)))
        if(auto* Instance=GetMesh()->GetAnimInstance()) Instance->PlaySlotAnimationAsDynamicMontage(Animation,TEXT("DefaultSlot"),.06f,.12f);
    ChargeOrb->AttachToComponent(GetMesh(),FAttachmentTransformRules::SnapToTargetNotIncludingScale,CelestMagic::CastingHand(Variant));
    ChargeOrb->SetRelativeLocation(CelestMagic::PalmOffset(Variant));
    ChargeOrb->SetVisibility(true); GetWorldTimerManager().SetTimer(ChargeTimer,this,&ACelestCharacter::HideCharge,CelestMagic::ReleaseDelay(Variant),false);
}
void ACelestCharacter::ReleaseMagicProjectile()
{
    auto* State=GetPlayerState<ACelestPlayerState>();
    if(!HasAuthority() || !State || State->Health.Current<=0 || !ValidateMagicTarget(CastTarget.Get()) || GetVelocity().SizeSquared2D()>25 || GetCharacterMovement()->IsFalling()) return;
    const double Damage=State->Stats.Get(TEXT("magicalAttack"));
    if(!FMath::IsFinite(Damage) || Damage<=0) return;
    FActorSpawnParameters Params; Params.Owner=this; Params.Instigator=this; Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const FVector Origin=ChargeOrb->GetComponentLocation();
    FVector Aim=CastTarget->GetActorLocation(),SurfaceNormal=FVector::ZeroVector;
    FHitResult Surface; FCollisionQueryParams Query; Query.AddIgnoredActor(this);
    // Choose one surface point from the character centre, independent of the
    // variant's hand position. End half a centimetre inside sphere contact.
    if(GetWorld()->LineTraceSingleByChannel(Surface,GetActorLocation(),Aim,ECC_Visibility,Query) && Surface.GetActor()==CastTarget.Get())
    { SurfaceNormal=Surface.ImpactNormal; Aim=Surface.ImpactPoint+SurfaceNormal*7.5; }
    if(auto* Projectile=GetWorld()->SpawnActor<ACelestMagicProjectile>(Origin,(Aim-Origin).Rotation(),Params))
    {
        Projectile->Launch(Aim,Damage,ActiveMagicVariant,SurfaceNormal);
        NextMagicVariant=(ActiveMagicVariant+1)%3;
    }
}
void ACelestCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{ Super::GetLifetimeReplicatedProps(OutLifetimeProps); DOREPLIFETIME(ACelestCharacter,bWantsToRun); }
void ACelestCharacter::SetRunning(bool Requested)
{
    if(!IsLocallyControlled()) return;
    bWantsToRun=Requested; ServerSetRunning(Requested);
}
void ACelestCharacter::ServerSetRunning_Implementation(bool Requested)
{
    const auto* State=GetPlayerState<ACelestPlayerState>();
    bWantsToRun=Requested && State && State->bCharacterLoaded && State->Health.Current>0 && State->Stamina.Current>0;
    ForceNetUpdate();
}
void ACelestCharacter::Tick(float Seconds)
{
    Super::Tick(Seconds);
    auto* State=GetPlayerState<ACelestPlayerState>(); if(!State || !State->bCharacterLoaded) return;
    auto* Movement=GetCharacterMovement();
    if(HasAuthority() && State->Stamina.Current<=0 && bWantsToRun) { bWantsToRun=false; ForceNetUpdate(); }
    const bool Running=bWantsToRun && State->Stamina.Current>0 && State->Health.Current>0;
    const float SpeedFactor=FMath::Max(.1,State->Stats.Get(TEXT("movementSpeed")));
    Movement->MaxWalkSpeed=(Running?600.f:240.f)*SpeedFactor;
    if(HasAuthority()) State->AdvanceStamina(Seconds,Running && Movement->IsMovingOnGround() && GetVelocity().SizeSquared2D()>1,Movement->IsFalling());
}
bool ACelestCharacter::CanJumpInternal_Implementation() const
{
    const auto* State=GetPlayerState<ACelestPlayerState>();
    return State && State->bCharacterLoaded && State->Health.Current>0 && State->Stamina.bReady && State->Stamina.Current+1e-9>=.05 && Super::CanJumpInternal_Implementation();
}
void ACelestCharacter::OnJumped_Implementation()
{
    if(HasAuthority()) if(auto* State=GetPlayerState<ACelestPlayerState>()) State->SpendJumpStamina();
    Super::OnJumped_Implementation();
}
