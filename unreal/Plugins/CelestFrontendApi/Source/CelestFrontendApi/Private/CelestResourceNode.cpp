#include "CelestResourceNode.h"
#include "CelestGameMode.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestInteraction.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ACelestResourceNode::ACelestResourceNode()
{
    bReplicates=true;
    auto* Root=CreateDefaultSubobject<USceneComponent>(TEXT("ResourceRoot"));SetRootComponent(Root);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    for(int32 I=0;I<12;++I)
    {
        auto* Part=CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("ResourcePart%d"),I));
        Part->SetupAttachment(Root);Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->SetCanEverAffectNavigation(false);
        if(Sphere.Succeeded())Part->SetStaticMesh(Sphere.Object);
        Parts.Add(Part);
    }
    Label=CreateDefaultSubobject<UTextRenderComponent>(TEXT("ResourceLabel"));Label->SetupAttachment(Root);
    Label->SetRelativeLocation(FVector(0,0,100));Label->SetWorldSize(18);Label->SetHorizontalAlignment(EHTA_Center);
    Label->SetRelativeRotation(FRotator(0,180,0));
}
FString ACelestResourceNode::ItemKey() const
{ return ResourceKind==0?TEXT("poison-mushroom"):ResourceKind==1?TEXT("iron-ore"):ResourceKind==2?TEXT("healing-herb"):TEXT("berries"); }
void ACelestResourceNode::Configure(int32 Kind)
{if(HasAuthority()&&Kind>=0&&Kind<4){ResourceKind=Kind;RefreshAppearance();ForceNetUpdate();}}
void ACelestResourceNode::BeginPlay(){Super::BeginPlay();RefreshAppearance();}
void ACelestResourceNode::RefreshAppearance()
{
    SetActorHiddenInGame(bDepleted&&ResourceKind!=3);
    Label->SetText(FText::FromString(ResourceKind==0?TEXT("Giftpilze · F"):ResourceKind==1?TEXT("Eisenerz · F"):ResourceKind==2?TEXT("Heilkräuter · F"):bDepleted?TEXT("Beerenstrauch"):TEXT("Beeren · F")));
    for(int32 I=0;I<Parts.Num();++I)
    {
        auto* Part=Parts[I].Get();Part->SetVisibility(true);
        FVector Position,Scale;FRotator Rotation=FRotator::ZeroRotator;
        FLinearColor Color;
        if(ResourceKind==0)
        {
            const int32 Plant=I/2;const bool Cap=I%2==1;
            const double X=(Plant%3-1)*26.,Y=(Plant/3-.5)*30.,Height=Plant%2?25.:34.;
            Position=FVector(X,Y,Cap?Height:Height*.45);Scale=Cap?FVector(.38,.38,.15):FVector(.09,.09,Height/100.);
            Color=Cap?FLinearColor(.42,.06,.4):FLinearColor(.65,.55,.4);
        }
        else if(ResourceKind==1)
        {
            const double Angle=I*2.39996,Radius=I<3?12.:32.;
            Position=FVector(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,15.+(I%3)*7.);
            Scale=FVector(.35+(I%3)*.08,.27,.3);Rotation=FRotator(I*19.,I*37.,I*13.);
            Color=I%3==0?FLinearColor(.45,.22,.09):FLinearColor(.17,.2,.23);
        }
        else
        {
            const double Angle=I*30.;Rotation=FRotator(-25.-(I%3)*12.,Angle,0);
            Position=FRotator(0,Angle,0).RotateVector(FVector(17.,0,18.));
            Scale=FVector(.6,.09,.06);Color=FLinearColor(.08,.38+(I%3)*.08,.12);
            if(ResourceKind==3)
            {
                const double BushAngle=I*2.39996;
                Position=FVector(FMath::Cos(BushAngle)*28.,FMath::Sin(BushAngle)*28.,35.+(I%3)*10.);
                Scale=I<8?FVector(.5,.4,.4):FVector(.09);
                if(I>=8){Color=FLinearColor(.5,.015,.04);Part->SetVisibility(!bDepleted);}
            }
        }
        Part->SetRelativeLocation(Position);Part->SetRelativeRotation(Rotation);Part->SetRelativeScale3D(Scale);
        if(auto* Material=Part->CreateDynamicMaterialInstance(0))Material->SetVectorParameterValue(TEXT("Color"),Color);
    }
}
bool ACelestResourceNode::Claim()
{
    if(!HasAuthority()||!IsAvailable())return false;
    bDepleted=true;RefreshAppearance();ForceNetUpdate();
    GetWorldTimerManager().SetTimer(RespawnTimer,this,&ACelestResourceNode::RespawnResource,30.f,false);
    return true;
}
void ACelestResourceNode::RespawnResource()
{if(HasAuthority()){bDepleted=false;RefreshAppearance();ForceNetUpdate();}}
void ACelestResourceNode::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(ACelestResourceNode,ResourceKind);DOREPLIFETIME(ACelestResourceNode,bDepleted);}

ACelestResourceNode* ACelestResourceNode::NearestAvailable(const APawn* Pawn)
{
    if(!IsValid(Pawn))return nullptr;
    ACelestResourceNode* Best=nullptr;double Distance=220.*220.;
    for(TActorIterator<ACelestResourceNode> It(Pawn->GetWorld());It;++It)
    {
        const double Current=FVector::DistSquared(Pawn->GetActorLocation(),It->GetActorLocation());
        if(It->IsAvailable()&&Current<=Distance&&CelestInteraction::Reachable(Pawn,*It))
        {Best=*It;Distance=Current;}
    }
    return Best;
}

void ACelestPlayerController::ServerHarvestResource_Implementation(ACelestResourceNode* Resource,int32 Revision)
{if(auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>())Mode->HarvestResource(this,Resource,Revision);}
void ACelestGameMode::HarvestResource(ACelestPlayerController* PC,ACelestResourceNode* Resource,int32 Revision)
{
    auto* State=InteractionPlayer(PC);
    if(!State||Revision!=State->Progress.Inventory.Revision||!IsValid(Resource)||!Resource->IsAvailable()||
        !CelestInteraction::Reachable(PC->GetPawn(),Resource))return;
    auto Bag=State->Progress.Inventory;
    if(!Bag.AddItem(Resource->ItemKey(),1)||!Resource->Claim())return;
    State->Progress.Inventory=MoveTemp(Bag);
    CompleteInventoryMutation(PC);
}
