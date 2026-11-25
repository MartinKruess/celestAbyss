#include "CelestHealingVisual.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameStateBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"

namespace
{
    double Smooth(double A,double B,double T){const double X=FMath::Clamp((T-A)/(B-A),0.,1.);return X*X*(3-2*X);}
    double Burst(double T){return Smooth(-.9,-.1,T)*(1-Smooth(.2,1.1,T));}
    double Clock(const UWorld* W){const auto* G=W->GetGameState();return G?G->GetServerWorldTimeSeconds():W->GetTimeSeconds();}
}
int32 CelestHealingVisual::StyleForSkill(int32 Number)
{
    if(Number==64||Number==41||Number==71)return 0;
    if(Number==78)return 1;
    if(Number==58)return 2;
    if(Number==124)return 3;
    return INDEX_NONE; // Aura and resurrection retain separate designs.
}
double CelestHealingVisual::Strength(double Age,bool bRecovery,double Duration)
{
    if(!FMath::IsFinite(Age)||Age<0||Age>Duration+.8)return 0;
    if(!bRecovery)return Smooth(0,.10,Age)*(1-Smooth(.55,.80,Age));
    double Pulse=0;for(double At=3;At<=Duration+.001;At+=3)Pulse=FMath::Max(Pulse,Burst(Age-At));
    return (.055+.945*Pulse)*Smooth(0,.3,Age)*(1-Smooth(Duration+.2,Duration+.8,Age));
}
double CelestHealingVisual::Envelope(double Age,int32 Style,int32 Layer)
{
    if(!FMath::IsFinite(Age)||Age<0)return 0;
    const double Extra=Style==2?.2:0;
    if(Layer==2)return Smooth(.32,.48,Age)*(1-Smooth(.85+Extra,1.20+Extra,Age));
    if(Layer==1)return Smooth(0,.10,Age)*(1-Smooth(.60+Extra,.90+Extra,Age));
    return Smooth(0,.10,Age)*(1-Smooth(.55+Extra,.80+Extra,Age));
}
FLinearColor CelestHealingVisual::Tint(int32 Style)
{return Style==2?FLinearColor(.84f,1.f,.83f):FLinearColor(.28f,1.f,.18f);}
FLinearColor CelestHealingVisual::CrossTint(int32 Style)
{
    if(Style==1)return FLinearColor(.70f,1.f,.60f);
    if(Style==2)return FLinearColor(1.f,.87f,.57f);
    return Tint(0);
}
ACelestHealingVisual::ACelestHealingVisual()
{
    PrimaryActorTick.bCanEverTick=true;bReplicates=true;bOnlyRelevantToOwner=true;SetActorEnableCollision(false);
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("HealingRecipientEffect")));
    Veil=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Veil"));
    Glow=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Glow"));
    Spark=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Spark"));
    Symbol=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Symbol"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Fog(TEXT("/Game/Combat/Healing/Drafts/M_HealingFog_Draft.M_HealingFog_Draft"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Cross(TEXT("/Game/Combat/Healing/Drafts/M_HealingCross_Draft.M_HealingCross_Draft"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Star(TEXT("/Game/Combat/Healing/Drafts/M_HealingSpark.M_HealingSpark"));
    for(auto* C:{Veil.Get(),Glow.Get(),Spark.Get(),Symbol.Get()})
    {
        C->SetupAttachment(RootComponent);C->SetMobility(EComponentMobility::Movable);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCastShadow(false);C->SetCanEverAffectNavigation(false);C->SetReceivesDecals(false);
        if(Plane.Succeeded())C->SetStaticMesh(Plane.Object);
        if((C==Veil||C==Glow)&&Fog.Succeeded())C->SetMaterial(0,Fog.Object);
        if(C==Spark&&Star.Succeeded())C->SetMaterial(0,Star.Object);
        if(C==Symbol&&Cross.Succeeded())C->SetMaterial(0,Cross.Object);
    }
}
void ACelestHealingVisual::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(ACelestHealingVisual,ReplicatedStart);}
void ACelestHealingVisual::StartForOwner(AActor* Recipient,int32 InStyle,APlayerController* Viewer,double InDuration)
{
    if(!HasAuthority()||!IsValid(Recipient)||!IsValid(Viewer)||InStyle<0||InStyle>3||!FMath::IsFinite(InDuration)||InDuration<=0||InDuration>60){Destroy();return;}
    SetOwner(Viewer);ReplicatedStart.Recipient=Recipient;ReplicatedStart.Style=InStyle;ReplicatedStart.StartedAt=Clock(GetWorld());
    ReplicatedStart.Duration=InDuration;
    SetLifeSpan(InStyle==3?InDuration+.85:InStyle==2?1.65:1.45);ForceNetUpdate();
    if(GetNetMode()!=NM_DedicatedServer)OnRep_Start();
}
void ACelestHealingVisual::OnRep_Start()
{
    if(!IsValid(ReplicatedStart.Recipient)||ReplicatedStart.Style<0||ReplicatedStart.Style>3)return;
    Start(ReplicatedStart.Recipient,ReplicatedStart.Style,ReplicatedStart.Duration);
    Age=FMath::Max(0.,Clock(GetWorld())-ReplicatedStart.StartedAt);Render();
}
void ACelestHealingVisual::Start(AActor* Recipient,int32 InStyle,double InDuration)
{
    if(bStarted||!IsValid(Recipient)||GetNetMode()==NM_DedicatedServer||InStyle<0||InStyle>3||!FMath::IsFinite(InDuration)||InDuration<=0||InDuration>60)return;
    bStarted=true;Target=Recipient;Style=InStyle;Duration=Style==3?InDuration:Style==2?1.4:1.2;
    if(Style==3)
    {
        Veil->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
        Veil->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Combat/SelfBuffs/Drafts/M_SelfBuffBeam.M_SelfBuffBeam")));
        Spark->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Combat/Healing/Drafts/M_HealingFog_Draft.M_HealingFog_Draft")));
    }
    for(auto* C:{Veil.Get(),Glow.Get(),Spark.Get(),Symbol.Get()})
    {
        TArray<FTransform> Empty;Empty.Init(FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector),C==Veil?64:C==Glow?4:C==Spark?128:12);
        C->AddInstances(Empty,false,false,false);
    }
    VeilMaterial=Veil->CreateDynamicMaterialInstance(0);GlowMaterial=Glow->CreateDynamicMaterialInstance(0);
    SparkMaterial=Spark->CreateDynamicMaterialInstance(0);SymbolMaterial=Symbol->CreateDynamicMaterialInstance(0);Render();
}
void ACelestHealingVisual::StartAssimilation(AActor* Recipient)
{
    bAssimilation=true;
    Start(Recipient,0);
}
void ACelestHealingVisual::PreviewAt(double Seconds,FVector Camera){bPreview=true;PreviewCamera=Camera;Age=Seconds;Render();}
void ACelestHealingVisual::Tick(float Seconds)
{
    Super::Tick(Seconds);if(!bStarted||bPreview)return;
    if(!Target.IsValid()||Target->IsActorBeingDestroyed()||Age>Duration+(Style==3?.8:0)){Destroy();return;}
    const double Delta=FMath::Max(0.f,Seconds);
    const double FullSpeed=bAssimilation?FMath::Min(Delta,FMath::Max(0.,.25-Age)):Delta;
    Age+=FullSpeed+(Delta-FullSpeed)*(.95/1.4);Render();
}
void ACelestHealingVisual::RenderRecovery(FVector Origin,double Scale,FVector Camera)
{
    auto* Recipient=Target.Get();if(!Recipient||Scale<=0)return;
    FVector Head(0,0,170);
    if(auto* Mesh=Recipient->FindComponentByClass<USkeletalMeshComponent>())
        if(Mesh->DoesSocketExist(TEXT("head")))Head=(Mesh->GetSocketLocation(TEXT("head"))-Origin)/Scale;
    double Crown=Head.Z+17; // Current mannequin estimate, not a universal rig rule.
    TArray<UPrimitiveComponent*> Parts;Recipient->GetComponents(Parts);
    for(auto* Part:Parts)
    {
        const FString Name=Part->GetName().ToLower();
        if(Name.Contains(TEXT("helmet"))||Name.Contains(TEXT("headgear"))||Name.Contains(TEXT("headarmor"))||Name.Contains(TEXT("helm_")))
            Crown=FMath::Max(Crown,(Part->Bounds.Origin.Z+Part->Bounds.BoxExtent.Z-Origin.Z)/Scale);
    }
    const FVector Ring(Head.X,Head.Y,Crown+8.6);
    const FVector View=(Camera-Origin).GetSafeNormal2D(),Right(View.Y,-View.X,0),Back=-Recipient->GetActorForwardVector().GetSafeNormal2D();
    int32 Index=INDEX_NONE;double Local=0;
    for(int32 I=0;I<FMath::FloorToInt(Duration/3);++I)
        if(Age>=(I+1)*3-.4&&Age<(I+1)*3+.6){Index=I;Local=Age-((I+1)*3-.4);break;}
    const double Halo=Smooth(0,.15,Age)*(1-Smooth(Duration,Duration+.2,Age));
    const double Event=Index==INDEX_NONE?0:Smooth(.20,.26,Local)*(1-Smooth(.60,.80,Local));
    const double Rain=Index==INDEX_NONE?0:Smooth(0,.08,Local)*(1-Smooth(.88,1,Local));
    for(auto* M:{VeilMaterial.Get(),GlowMaterial.Get(),SparkMaterial.Get(),SymbolMaterial.Get()})if(M)
    {
        M->SetVectorParameterValue(TEXT("Tint"),FLinearColor(M==VeilMaterial?.70f:.64f,2.f,.44f));
        const double Fade=M==VeilMaterial?Halo*.7:M==SymbolMaterial?Event*.85:Rain*.65;
        M->SetScalarParameterValue(TEXT("Fade"),Fade);M->SetScalarParameterValue(TEXT("Opacity"),Fade);
    }
    TArray<FTransform> Veils,Glows,Sparks,Symbols;
    auto Card=[&](TArray<FTransform>& Out,FVector P,double Size)
    {P=Origin+P*Scale;const FVector N=Camera-P;Out.Emplace(FRotationMatrix::MakeFromZX(N,FVector(-N.Y,N.X,0)).ToQuat(),P,FVector(Size*Scale/100,Size*Scale/100,1));};
    for(int32 J=0;J<64;++J)
    {
        const double A=J*2*UE_PI/64,B=(J+1)*2*UE_PI/64;
        const FVector P=Origin+(Ring+FVector(FMath::Cos(A)*14,FMath::Sin(A)*14,0))*Scale;
        const FVector Q=Origin+(Ring+FVector(FMath::Cos(B)*14,FMath::Sin(B)*14,0))*Scale,D=Q-P;
        Veils.Emplace(FRotationMatrix::MakeFromZ(D).ToQuat(),(P+Q)*.5,FVector(.012*Scale,.012*Scale,D.Size()/100*1.04));
    }
    if(Index!=INDEX_NONE)
    {
        int32 Serial=0;const int32 Counts[]={12,10,8,6,4};
        for(int32 Layer=0;Layer<5;++Layer)for(int32 K=0;K<Counts[Layer];++K)
        {
            const int32 J=Serial++;
            auto Hash=[&](double Seed){const double V=FMath::Sin((J+1)*Seed+Index*7.13)*43758.5453;return V-FMath::FloorToDouble(V);};
            const double ParticleAge=Local-(Layer*.075+Hash(12.9898)*.075),Life=.55+(K%3)*.025;
            if(ParticleAge<0||ParticleAge>Life)continue;
            const double U=ParticleAge/Life,A=Hash(78.233)*2*UE_PI;
            const double Z=FMath::Min(Ring.Z-(.8+Layer*22+(Hash(39.346)-.5)*21),Ring.Z-.8)-(4+K%3)*Smooth(0,1,U);
            const double R=10+Hash(25.719)*17+FMath::Sin(U*UE_PI+J)*1.2;
            const double Visibility=Smooth(0,.20,U)*(1-Smooth(.55,1,U)),Size=(2.6+(K%4)*.35)*FMath::Sqrt(Visibility);
            const FVector Rear=Back*(J%5==0?9+Hash(53.17)*9:0);
            Card(Sparks,FVector(Ring.X+FMath::Cos(A)*R,Ring.Y+FMath::Sin(A)*R,Z)+Rear,Size);
        }
        const double Side=Index%2==0?-1:1;
        Card(Symbols,Right*(Side*43)+View*12+FVector(0,0,100+Local*8),15);
        Card(Symbols,Right*(-Side*37)+View*12+FVector(0,0,166+Local*8),13);
    }
    auto Submit=[](UInstancedStaticMeshComponent* C,TArray<FTransform>& Values,int32 Capacity)
    {while(Values.Num()<Capacity)Values.Emplace(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector);C->BatchUpdateInstancesTransforms(0,Values,true,true,true);};
    Submit(Veil,Veils,64);Submit(Glow,Glows,4);Submit(Spark,Sparks,128);Submit(Symbol,Symbols,12);
}
void ACelestHealingVisual::Render()
{
    auto* Recipient=Target.Get();if(!Recipient)return;
    FVector Origin=Recipient->GetActorLocation();
    if(auto* Character=Cast<ACharacter>(Recipient))Origin.Z-=Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    SetActorLocation(Origin);const double Scale=Recipient->GetActorScale3D().GetAbsMax();
    if(Style==3)
    {
        FVector Camera=bPreview?PreviewCamera:Origin+FVector(300,-200,160);
        if(!bPreview)if(const auto* PC=GetWorld()->GetFirstPlayerController())if(PC->PlayerCameraManager)Camera=PC->PlayerCameraManager->GetCameraLocation();
        RenderRecovery(Origin,Scale,Camera);return;
    }
    for(auto* M:{VeilMaterial.Get(),GlowMaterial.Get(),SparkMaterial.Get(),SymbolMaterial.Get()})if(M)
    {
        FLinearColor Color=CelestHealingVisual::Tint(Style);
        if(M==SymbolMaterial)Color=CelestHealingVisual::CrossTint(Style);
        if(M==SparkMaterial&&Style==1)Color=FLinearColor(.78f,1.f,.70f);
        if(M==SparkMaterial&&Style==2)Color=FLinearColor(.96f,1.f,.92f);
        if(bAssimilation)
            Color=M==SymbolMaterial?FLinearColor(.40f,1.04f,1.95f):FLinearColor(.10f,.53f,1.8f);
        else Color*=1.8f;
        M->SetVectorParameterValue(TEXT("Tint"),Color);
        const int32 Layer=M==SymbolMaterial?2:M==SparkMaterial?1:0;
        const double Fade=(Style==3?CelestHealingVisual::Strength(Age,true,Duration):CelestHealingVisual::Envelope(Age,Style,Layer))*(M==VeilMaterial?.055:M==GlowMaterial?.09:M==SparkMaterial?.8:.85);
        M->SetScalarParameterValue(TEXT("Fade"),Fade);M->SetScalarParameterValue(TEXT("Opacity"),Fade);
    }
    FVector Camera=bPreview?PreviewCamera:Origin+FVector(300,-200,160);
    if(!bPreview)if(const auto* PC=GetWorld()->GetFirstPlayerController())if(PC->PlayerCameraManager)Camera=PC->PlayerCameraManager->GetCameraLocation();
    const FVector ToCamera=(Camera-Origin).GetSafeNormal2D();TArray<FTransform> Veils,Glows,Sparks,Symbols;
    auto Card=[&](TArray<FTransform>& Out,FVector P,double W,double H)
    {P=Origin+P*Scale;const FVector N=Camera-P;Out.Emplace(FRotationMatrix::MakeFromZX(N,FVector(-N.Y,N.X,0)).ToQuat(),P,FVector(W*Scale/100,H*Scale/100,1));};
    for(int32 I=0;I<64;++I)
    {
        const double A=I*2.399963+FMath::Sin(Age*.25+I)*.10,R=23+(I%7)*4,U=FMath::Fmod(I*.171+Age*.12,1.);
        const double Size=(14+(I%5)*3)*FMath::Pow(FMath::Sin(UE_PI*U),.5);
        Card(Veils,FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,12+U*188),Size,Size*(.85+(I%3)*.15));
    }
    for(int32 I=0;I<3;++I)Card(Glows,ToCamera*16+FVector(0,0,88+I*20),47-I*6,47-I*6);
    for(int32 I=0;I<(Style==2?120:96);++I)
    {
        const double A=I*2.399963+FMath::Sin(Age*.6+I)*.08,R=26+(I%6)*5,U=FMath::Fmod(I*.119+Age*.19,1.);
        const double Size=(.7+(I%4)*.24)*FMath::Pow(FMath::Sin(UE_PI*U),.5);
        Card(Sparks,FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,8+U*208),Size,Size);
    }
    for(int32 I=0;I<7;++I)
    {
        const double A=I*2.399963,U=FMath::Fmod(I/7.+Age*.24,1.),R=38+(I%3)*5;
        const double Size=(11+(I%3)*3)*FMath::Pow(FMath::Sin(UE_PI*U),.35);
        Card(Symbols,FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,16+U*204),Size,Size);
    }
    auto Submit=[](UInstancedStaticMeshComponent* C,TArray<FTransform>& Values,int32 Capacity)
    {while(Values.Num()<Capacity)Values.Emplace(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector);C->BatchUpdateInstancesTransforms(0,Values,true,true,true);};
    Submit(Veil,Veils,64);Submit(Glow,Glows,4);Submit(Spark,Sparks,128);Submit(Symbol,Symbols,12);
}
