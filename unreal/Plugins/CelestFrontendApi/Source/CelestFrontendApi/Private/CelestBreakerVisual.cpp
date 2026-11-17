#include "CelestBreakerVisual.h"
#include "CelestBreakerGlassData.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "TimerManager.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
struct FPiece
{
    TWeakObjectPtr<UStaticMeshComponent> Mesh;
    TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Materials;
    double Y=0,Z=0,Seed=0,Scale=1;
};
struct FGlass
{
    TWeakObjectPtr<AActor> Caster,Actor;
    TWeakObjectPtr<UWorld> World;
    TArray<FPiece> Pieces;
    FTimerHandle Timer;
    bool Blue=false;
    int32 Stage=0;
    double Born=0,HitAt=0;
};
TMap<TWeakObjectPtr<AActor>,TSharedPtr<FGlass>> Active;
void Update(const TSharedPtr<FGlass>& S)
{
    auto* W=S->World.Get();auto* Actor=S->Actor.Get();
    if(!W)return;
    const double Now=W->GetTimeSeconds(),Elapsed=Now-S->Born,HitAge=Now-S->HitAt;
    const bool End=!Actor||!S->Caster.IsValid()||Elapsed>5.||(!S->Stage&&Elapsed>2.5)
        ||(S->Stage&&(S->Blue?HitAge>.43+1.15:S->Stage==3&&HitAge>1.25));
    if(End)
    {
        W->GetTimerManager().ClearTimer(S->Timer);
        if(Actor)Actor->Destroy();
        Active.Remove(S->Caster);return;
    }
    const int32 Phase=S->Blue&&S->Stage?(HitAge<.18?1:HitAge<.43?2:3):S->Stage;
    const double Pulse=S->Stage?FMath::Exp(-HitAge*22.):0;
    for(const auto& P:S->Pieces)
    {
        auto* C=P.Mesh.Get();if(!C)continue;
        const double BreakDelay=S->Blue?.43+P.Seed*.045:(P.Z<-43?.02:.09+P.Seed*.06);
        const double Age=FMath::Max(0.,HitAge-BreakDelay);
        const bool Broken=Phase==3&&HitAge>=BreakDelay;
        double Opacity=FMath::Min(1.,Elapsed/.18)*(Broken?FMath::Max(0.,1.-Age/1.05):1.);
        if(P.Scale<1&&!Broken)Opacity=0;
        C->SetVisibility(Opacity>.001);
        for(const auto& Weak:P.Materials)if(auto* M=Weak.Get())
        {
            M->SetScalarParameterValue(TEXT("DamageStage"),Phase);
            M->SetScalarParameterValue(TEXT("HitAge"),S->Stage?HitAge:0);
            M->SetScalarParameterValue(TEXT("Crack"),Phase==3?1:0);
            M->SetScalarParameterValue(TEXT("Pulse"),Pulse);
            M->SetScalarParameterValue(TEXT("Opacity"),Opacity);
        }
        if(!Broken)continue;
        const double Distance=(1.-FMath::Exp(-Age*2.1))/2.1;
        const double Radial=FMath::Max(16.,FMath::Sqrt(P.Y*P.Y+FMath::Square(P.Z+(S->Blue?0:43))));
        const double Speed=S->Blue?55+P.Seed*65:150+P.Seed*180;
        const double X=Distance*(S->Blue?18+P.Seed*40:70+P.Seed*180);
        const double DY=Distance*(P.Y/Radial*Speed+FMath::Sin(P.Seed*31)*(S->Blue?18:42));
        const double DZ=S->Blue?Distance*(-45-P.Seed*55)-90*Age*Age:
            Distance*(P.Z<-43?-(100+P.Seed*110):(P.Z+43)/Radial*Speed*.45+25)-12*Age*Age;
        C->SetRelativeLocation(FVector(X,P.Y+DY,P.Z+DZ));
        C->SetRelativeRotation(FRotator(Age*(P.Seed-.5)*290,Age*(P.Seed-.3)*210,Age*(P.Seed-.6)*380));
        C->SetRelativeScale3D(FVector(P.Scale,P.Scale*FMath::Max(.85,1-Age*.08),P.Scale*FMath::Max(.85,1-Age*.08)));
    }
}
}
void CelestBreakerVisual::Cancel(AActor* Caster)
{
    auto* Found=Active.Find(Caster);if(!Found)return;
    const auto S=*Found;
    if(auto* W=S->World.Get())W->GetTimerManager().ClearTimer(S->Timer);
    if(auto* A=S->Actor.Get())A->Destroy();Active.Remove(Caster);
}
void CelestBreakerVisual::Preload(AActor* Caster)
{
    if(!IsValid(Caster)||Caster->GetNetMode()==NM_DedicatedServer)return;
    static TArray<TStrongObjectPtr<UStaticMesh>> Cached;
    if(!Cached.IsEmpty())return;
    for(const auto& Row:BreakerGlassPieces)
    {
        const FString Folder=Row.Blue?TEXT("/Game/Combat/VFX/ArmorBreak/BlueV8"):TEXT("/Game/Combat/VFX/ArmorBreak/GlassV7");
        if(auto* Mesh=LoadObject<UStaticMesh>(nullptr,*(Folder+TEXT("/")+Row.Name)))Cached.Add(TStrongObjectPtr<UStaticMesh>(Mesh));
    }
}
void CelestBreakerVisual::Start(AActor* Caster,const FVector& Target,bool Blue)
{
    if(!IsValid(Caster)||!Caster->GetWorld()||Caster->GetNetMode()==NM_DedicatedServer)return;
    Preload(Caster);Cancel(Caster);
    auto* W=Caster->GetWorld();FActorSpawnParameters Params;Params.Owner=Caster;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const FVector Normal=(Caster->GetActorLocation()-Target).GetSafeNormal2D();
    if(Normal.IsNearlyZero())return;
    FVector Center=Target+Normal*55;Center.Z=FMath::Max(Target.Z,Caster->GetActorLocation().Z)+10;
    auto* A=W->SpawnActor<AActor>(Center,Normal.Rotation(),Params);if(!A)return;
    auto* Root=NewObject<USceneComponent>(A);A->SetRootComponent(Root);Root->RegisterComponent();
    // Root replacement must not lose the spawn transform.
    A->SetActorLocationAndRotation(Center,Normal.Rotation());
    A->Tags.Add(TEXT("CelestBreakerVisual"));A->SetReplicates(false);A->SetActorEnableCollision(false);A->SetLifeSpan(5.1f);
    auto S=MakeShared<FGlass>();S->Caster=Caster;S->Actor=A;S->World=W;S->Blue=Blue;S->Born=W->GetTimeSeconds();
    const FString Folder=Blue?TEXT("/Game/Combat/VFX/ArmorBreak/BlueV8"):TEXT("/Game/Combat/VFX/ArmorBreak/GlassV7");
    auto Add=[&](const FBreakerGlassPiece& Row,double Scale,double Y,double Z)
    {
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*(Folder+TEXT("/")+Row.Name));if(!Mesh)return;
        auto* C=NewObject<UStaticMeshComponent>(A);C->SetupAttachment(Root);C->SetStaticMesh(Mesh);
        C->SetMobility(EComponentMobility::Movable);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->RegisterComponent();
        C->SetRelativeLocation(FVector(0,Y,Z));C->SetRelativeScale3D(FVector(Scale));
        FPiece P;P.Mesh=C;P.Y=Y;P.Z=Z;P.Seed=Row.Seed;P.Scale=Scale;
        for(int32 Slot=0;Slot<C->GetNumMaterials();++Slot)if(auto* M=C->CreateDynamicMaterialInstance(Slot))
        {M->SetVectorParameterValue(TEXT("Tint"),Blue?FLinearColor(.015f,.24f,1):FLinearColor(1,.035f,.015f));M->SetScalarParameterValue(TEXT("RuneSet"),Blue?1:0);P.Materials.Add(M);}
        S->Pieces.Add(MoveTemp(P));
    };
    TArray<FBreakerGlassPiece> Rows;
    for(const auto& Row:BreakerGlassPieces)if(Row.Blue==Blue){Rows.Add(Row);Add(Row,1,Row.Y,Row.Z);}
    for(int32 I=0;I<18&&Rows.Num();++I)
    {const auto& R=Rows[(I*7)%Rows.Num()];Add(R,.10+R.Seed*.13,FMath::Sin(I*2.4)*18,Blue?FMath::Cos(I*1.7)*28:-43+FMath::Cos(I*1.7)*15);}
    if(S->Pieces.IsEmpty()){A->Destroy();return;}
    Active.Add(Caster,S);Update(S);
    W->GetTimerManager().SetTimer(S->Timer,FTimerDelegate::CreateLambda([S](){Update(S);}),1.f/60.f,true);
    UE_LOG(LogTemp,Display,TEXT("[CelestBreakerVFX] start skill=%d pieces=%d target=%s normal=%s"),Blue?55:19,S->Pieces.Num(),*Target.ToString(),*Normal.ToString());
}
void CelestBreakerVisual::Contact(AActor* Caster,int32 Stage)
{
    auto* Found=Active.Find(Caster);if(!Found)return;
    auto S=*Found;if(Stage<=S->Stage)return;
    if(auto* W=S->World.Get()){S->Stage=Stage;S->HitAt=W->GetTimeSeconds();Update(S);}
    UE_LOG(LogTemp,Display,TEXT("[CelestBreakerVFX] confirmed stage=%d blue=%d"),Stage,S->Blue);
}
