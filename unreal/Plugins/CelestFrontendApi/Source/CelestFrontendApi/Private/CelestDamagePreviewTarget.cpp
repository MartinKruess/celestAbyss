#include "CelestDamagePreviewTarget.h"
#include "CelestDamageNumbers.h"
#include "Components/TextRenderComponent.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

void ACelestDamagePreviewTarget::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(ACelestDamagePreviewTarget,PreviewMode);DOREPLIFETIME(ACelestDamagePreviewTarget,bPeriodicPreview);}
void ACelestDamagePreviewTarget::ConfigureAppearance()
{
    SetActorScale3D(PreviewMode==1?FVector(5,5,6):FVector::OneVector);
    bOverrideDamageAnchor=PreviewMode==1;DamageAnchorOffset=FVector(0,-55,-10);
    if(CreatureLabel)
    {
        CreatureLabel->SetAbsolute(false,false,true);
        CreatureLabel->SetWorldScale3D(FVector::OneVector);
        CreatureLabel->SetRelativeLocation(PreviewMode==1?FVector(0,-55,12):FVector(0,0,110));
        CreatureLabel->SetWorldSize(PreviewMode==2?14:18);
        const FString Name=PreviewMode==1?TEXT("XXL-SCHADENSTEST 5 x 5 x 6 m"):PreviewMode==2?(bPeriodicPreview?TEXT("DOT-ANZEIGETEST / 1 s"):TEXT("FLAECHEN-ANZEIGETEST / 1 s")):TEXT("SCHADENSTEST / EINZELZIEL");
        CreatureLabel->SetText(FText::FromString(Name+TEXT("\nUnzerstoerbares Testziel")));
    }
}
void ACelestDamagePreviewTarget::BeginPlay()
{
    Super::BeginPlay();ConfigureAppearance();
    if(HasAuthority()&&PreviewMode==2)
    {bDamageNumberPreview=true;GetWorldTimerManager().SetTimer(PulseTimer,this,&ACelestDamagePreviewTarget::Pulse,1.f,true);}
}
void ACelestDamagePreviewTarget::Pulse()
{
    if(!HasAuthority()||PreviewMode!=2)return;
    FCelestDamageEvent Event;Event.bPeriodic=bPeriodicPreview;
    TakeDamage(float(80+TargetNumber*3),Event,nullptr,this);
}
void ACelestDamagePreviewTarget::EndPlay(const EEndPlayReason::Type Reason)
{GetWorldTimerManager().ClearTimer(PulseTimer);Super::EndPlay(Reason);}
