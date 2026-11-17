#include "CelestLevelUpVisual.h"
#include "CelestUiStyle.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameStateBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Widgets/Images/SImage.h"
#include "Styling/SlateBrush.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Text/STextBlock.h"
#include "Engine/FontFace.h"
#include "Fonts/CompositeFont.h"

namespace
{
    double Smooth(double A,double B,double T){double X=FMath::Clamp((T-A)/(B-A),0.,1.);return X*X*(3-2*X);}
    double Clock(const UWorld* W){const auto* G=W->GetGameState();return G?G->GetServerWorldTimeSeconds():W->GetTimeSeconds();}
    constexpr int32 Capacities[]={1,300,1100,120,18,1,1};
}
ACelestLevelUpVisual::ACelestLevelUpVisual()
{
    PrimaryActorTick.bCanEverTick=true;bReplicates=true;bOnlyRelevantToOwner=true;SetActorEnableCollision(false);
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("LevelUp")));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
    const TCHAR* Names[]={TEXT("Circle"),TEXT("Spark"),TEXT("Ribbon"),TEXT("Mist"),TEXT("GroundMist"),TEXT("Ornaments"),TEXT("OrnamentsHalo")};
    const TCHAR* Paths[]={
        TEXT("/Game/Combat/LevelUp/Drafts/M_LevelUpReferenceCircle"),
        TEXT("/Game/Combat/Healing/Drafts/M_HealingSpark"),
        TEXT("/Game/Combat/LevelUp/Drafts/M_LevelUpRibbon"),
        TEXT("/Game/Combat/Healing/Drafts/M_HealingFog_Draft"),
        TEXT("/Game/Combat/Healing/Drafts/M_HealingFog_Draft"),
        TEXT("/Game/Combat/LevelUp/Runtime/M_LevelUpOrnaments"),
        TEXT("/Game/Combat/LevelUp/Runtime/M_LevelUpOrnamentsHalo")};
    for(int32 I=0;I<7;++I)
    {
        auto* C=CreateDefaultSubobject<UInstancedStaticMeshComponent>(Names[I]);VisualLayers.Add(C);
        C->SetupAttachment(RootComponent);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCastShadow(false);C->SetCanEverAffectNavigation(false);C->SetReceivesDecals(false);
        if(Plane.Succeeded())C->SetStaticMesh(Plane.Object);
        ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(Paths[I]);
        if(Material.Succeeded())C->SetMaterial(0,Material.Object);
    }
    Heading=CreateDefaultSubobject<UWidgetComponent>(TEXT("DynamicLevel"));Heading->SetupAttachment(RootComponent);
    Heading->SetCollisionEnabled(ECollisionEnabled::NoCollision);Heading->SetCastShadow(false);
    Heading->SetVisibility(false); // World text is retained only for isolated editor previews.
    Heading->SetWidgetSpace(EWidgetSpace::World);Heading->SetDrawSize(FVector2D(1536,768));
    Heading->SetTickWhenOffscreen(true);Heading->SetBlendMode(EWidgetBlendMode::Transparent);
    Heading->SetPivot(FVector2D(.5,.5));Heading->SetTwoSided(true);Heading->SetTintColorAndOpacity(FLinearColor(1,.9625,.8875,1));
    static ConstructorHelpers::FObjectFinder<UFontFace> FontFace(TEXT("/Game/UI/Fonts/CinzelSemibold.CinzelSemibold"));
    if(FontFace.Succeeded())HeadingFace=FontFace.Object;
    static ConstructorHelpers::FObjectFinder<UTexture2D> Ornaments(TEXT("/Game/Combat/LevelUp/Runtime/T_LevelUpOrnaments.T_LevelUpOrnaments"));
    static ConstructorHelpers::FObjectFinder<UTexture2D> Halo(TEXT("/Game/Combat/LevelUp/Runtime/T_LevelUpOrnamentsHalo.T_LevelUpOrnamentsHalo"));
    if(Ornaments.Succeeded())OrnamentTexture=Ornaments.Object;
    if(Halo.Succeeded())OrnamentHaloTexture=Halo.Object;
}
void ACelestLevelUpVisual::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(ACelestLevelUpVisual,StartData);}
void ACelestLevelUpVisual::StartForOwner(AActor* Recipient,int32 Level,APlayerController* Viewer)
{
    if(!HasAuthority()||!IsValid(Recipient)||!IsValid(Viewer)||Level<15||Level>200){Destroy();return;}
    SetOwner(Viewer);SetActorLocation(Recipient->GetActorLocation());StartData.Recipient=Recipient;
    StartData.Level=Level;StartData.StartedAt=Clock(GetWorld());SetLifeSpan(4.9);ForceNetUpdate();
    if(GetNetMode()!=NM_DedicatedServer)OnRep_Start();
}
void ACelestLevelUpVisual::OnRep_Start()
{
    if(bStarted||!IsValid(StartData.Recipient)||StartData.Level<15||StartData.Level>200||GetNetMode()==NM_DedicatedServer)return;
    bStarted=true;
    for(int32 I=0;I<VisualLayers.Num();++I)
    {
        TArray<FTransform> Empty;Empty.Init(FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector),Capacities[I]);
        VisualLayers[I]->AddInstances(Empty,false,false,false);Materials.Add(VisualLayers[I]->CreateDynamicMaterialInstance(0));
    }
    // Text is real Cinzel SemiBold; the preview's baked example number is never used.
    TSharedRef<SConstraintCanvas> Canvas=SNew(SConstraintCanvas);
    TSharedPtr<FCompositeFont> Font=MakeShared<FCompositeFont>();
    if(HeadingFace){FTypefaceEntry Entry(TEXT("Default"));Entry.Font=FFontData(HeadingFace);Font->DefaultTypeface.Fonts.Add(Entry);}
    auto AddText=[&](const FString& Text,int32 Size,double Y)
    {
        Canvas->AddSlot().Offset(FMargin(768,Y,1100,180)).Alignment(FVector2D(.5,0))
        [SNew(STextBlock).Text(FText::FromString(Text)).Font(HeadingFace?FSlateFontInfo(Font,Size,TEXT("Default")):CelestUi::EventFont(Size))
            .Justification(ETextJustify::Center).ColorAndOpacity(FLinearColor(1,.9625,.8875,1))];
    };
    AddText(TEXT("LEVEL UP"),99,140);AddText(FString::FromInt(StartData.Level),107,345);
    HeadingContent=Canvas;HeadingContent->SetRenderOpacity(0);
    if(auto* PC=Cast<APlayerController>(GetOwner());PC&&PC->IsLocalController())
    {
        auto* Player=PC->GetLocalPlayer();auto* Viewport=GetWorld()->GetGameViewport();
        if(Player&&Viewport)
        {
            // Same ornament masks and exact canvas coordinates as the accepted world heading.
            auto AddOrnament=[&](UTexture2D* Texture,TSharedPtr<FSlateBrush>& Brush,float Alpha)
            {
                if(!Texture)return;
                Brush=MakeShared<FSlateBrush>();Brush->SetResourceObject(Texture);
                Brush->ImageSize=FVector2D(1536,768);Brush->DrawAs=ESlateBrushDrawType::Image;
                Canvas->AddSlot().ZOrder(-1).Alignment(FVector2D::ZeroVector).Offset(FMargin(0,0,1536,768))
                    [SNew(SImage).Image(Brush.Get()).ColorAndOpacity(FLinearColor(1.f,.9625f,.8875f,Alpha))];
            };
            AddOrnament(OrnamentHaloTexture,OrnamentHaloBrush,.35f);
            AddOrnament(OrnamentTexture,OrnamentBrush,1.f);
            TSharedRef<SConstraintCanvas> Screen=SNew(SConstraintCanvas).Visibility(EVisibility::HitTestInvisible);
            Screen->AddSlot().Anchors(FAnchors(.5f,.28f)).Alignment(FVector2D(.5,.5)).Offset(FMargin(0,0,500,250))
                [SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                    [SNew(SBox).WidthOverride(1536).HeightOverride(768)[Canvas]]];
            HeadingViewport=Screen;TextViewport=Viewport;TextPlayer=Player;
            Viewport->AddViewportWidgetForPlayer(Player,Screen,40);
        }
    }
    if(GetWorld()->WorldType==EWorldType::Editor||GetWorld()->WorldType==EWorldType::EditorPreview)
    {Heading->SetSlateWidget(Canvas);Heading->SetVisibility(true);}
    Render();
}
void ACelestLevelUpVisual::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if(bPreview)return;
    if(!bStarted){if(GetNetMode()!=NM_DedicatedServer)OnRep_Start();return;}
    if(!IsValid(StartData.Recipient)){Destroy();return;}
    Age=FMath::Max(0.,Clock(GetWorld())-StartData.StartedAt);
    if(Age>=4.75){Destroy();return;}Render();
}
void ACelestLevelUpVisual::EndPlay(const EEndPlayReason::Type Reason)
{
    if(HeadingViewport.IsValid()&&TextViewport.IsValid()&&TextPlayer.IsValid())
        TextViewport->RemoveViewportWidgetForPlayer(TextPlayer.Get(),HeadingViewport.ToSharedRef());
    HeadingViewport.Reset();HeadingContent.Reset();OrnamentBrush.Reset();OrnamentHaloBrush.Reset();
    Super::EndPlay(Reason);
}
void ACelestLevelUpVisual::PreviewAt(double Seconds,FVector Camera)
{
    bPreview=true;PreviewCamera=Camera;Age=Seconds;Heading->SetEditTimeUsable(true);Render();
    Heading->RequestRedraw();Heading->TickComponent(1.f/60,LEVELTICK_All,nullptr);
}
void ACelestLevelUpVisual::Render()
{
    auto* Target=StartData.Recipient.Get();if(!Target)return;
    FVector Origin=Target->GetActorLocation();
    if(const auto* Character=Cast<ACharacter>(Target))Origin.Z-=Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    FVector Camera=Origin+FVector(300,-200,160);
    if(const auto* PC=Cast<APlayerController>(GetOwner()))if(PC->PlayerCameraManager)Camera=PC->PlayerCameraManager->GetCameraLocation();
    if(bPreview)Camera=PreviewCamera;
    const double T=Age,Env=Smooth(0,.16,T)*(1-Smooth(1.95,2.35,T));
    const double HeadEnv=Smooth(1.05,1.36,T)*(1-Smooth(3.35,3.75,T)),Lights=1-Smooth(1.72,2.22,T);
    for(int32 I=0;I<Materials.Num();++I)if(auto* M=Materials[I].Get())
    {
        const double Intensity=I==0?1.5:I==3?3.5:I==4?2.:I==5?1.8:I==6?2.:5.;
        const double Fade=(I>=5&&HeadingViewport.IsValid())?0.:I==0?Env*.9:I==3?Env*Lights*.17:I==4?Env*.10:I==5?HeadEnv:I==6?HeadEnv*.35:Env*.85*Lights;
        M->SetVectorParameterValue(TEXT("Tint"),FLinearColor(Intensity,Intensity*.9625,Intensity*.8875,1));
        M->SetScalarParameterValue(TEXT("Fade"),Fade);M->SetScalarParameterValue(TEXT("Opacity"),Fade);
    }
    TArray<FTransform> B[7];
    auto Card=[&](int32 Layer,FVector P,double W,double H=0)
    {
        FVector Pos=Origin+P,N=Camera-Pos;
        B[Layer].Add(FTransform(FRotationMatrix::MakeFromZX(N,FVector(N.Y,-N.X,0)).ToQuat(),Pos,FVector(W/100,(H>0?H:W)/100,1)));
    };
    auto Line=[&](FVector P,FVector Q,double Width)
    {
        FVector V=Q-P,Mid=Origin+(P+Q)*.5;if(V.Size()<.001)return;
        B[2].Add(FTransform(FRotationMatrix::MakeFromZX(Camera-Mid,V).ToQuat(),Mid,FVector(V.Size()/100*1.005,Width/100,1)));
    };
    B[0].Add(FTransform(FQuat::Identity,Origin+FVector(0,0,1.5),FVector(2.45,2.45,1)));
    for(int32 I=0;I<2;++I)
    {
        double Progress=FMath::Clamp((T-.12-I*.20)/1.65,0.,1.);
        auto Path=[&](double U,double Offset=0.)
        {
            double Spread=Smooth(0,.10,U)*FMath::Clamp((Progress-U)/.3,0.,1.);
            double A=U*2*PI*1.18+I*PI+Offset*Spread;
            double R=98.21533203125+(69-98.21533203125)*Smooth(0,.35,U)+7*FMath::Sin(U*PI);
            return FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,1.5+U*193.5);
        };
        for(int32 Strand=0;Strand<4;++Strand)
        {
            double Start=FMath::Max(0.,Progress-.66);FVector Last=Path(Start,(Strand-1.5)*.035);
            for(int32 J=1;J<=120;++J){FVector P=Path(Start+(Progress-Start)*J/120,(Strand-1.5)*.035);Line(Last,P,Strand?.65:1.1);Last=P;}
        }
        if(T>.12+I*.20&&T<2.22)
        {
            FVector Pos=Path(Progress);Card(1,Pos,15);Card(3,Pos,22);
            FVector Axis=(Camera-Origin).GetSafeNormal(),Right=FVector(Axis.Y,-Axis.X,0).GetSafeNormal(),Up=FVector::CrossProduct(Axis,Right).GetSafeNormal();
            for(int32 J=0;J<16;++J)
            {double A=J*2*PI/16,C=(J+1)*2*PI/16;Line(Pos+Right*(FMath::Cos(A)*4)+Up*(FMath::Sin(A)*4),Pos+Right*(FMath::Cos(C)*4)+Up*(FMath::Sin(C)*4),.18);}
        }
        for(int32 J=0;J<17;++J)
        {double U=FMath::Max(0.,Progress-.66)+FMath::Min(Progress,.66)*J/16,Size=8*FMath::Sqrt(FMath::Sin(PI*(J+1)/19));Card(3,Path(U),Size,Size*1.7);}
    }
    double Growth=Smooth(.35,1.55,T);
    for(int32 J=0;J<48;++J)
    {
        double A=J*2.399963,R=38+(J%9)*7;FVector Bottom(FMath::Cos(A)*R,FMath::Sin(A)*R,3);
        Line(Bottom,Bottom+FVector(0,0,(24+(J%11)*12)*Growth),.35);
        for(int32 K=0;K<3;++K)
        {double U=FMath::Fmod(J*.173+K*.31+T*.28,1.)*Growth,Brightness=FMath::Max(0.,FMath::Sin(T*8+J*2.1+K));Card(1,Bottom+FVector(0,0,(24+(J%11)*12)*U),(1.2+Brightness*2.8)*Growth);}
        R=J%3==0?110:J%3==1?63:24+(J%7)*10;double U=FMath::Fmod(J*.137+T*.55,1.);
        Card(1,FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,2+U*(9+J%5*3)),(.7+(J%4)*.35)*FMath::Square(FMath::Sin(PI*U))*Growth);
    }
    FVector View=(Camera-Origin).GetSafeNormal(),Head=FVector(0,0,239)+View*8;
    Card(5,Head,245,122.5);Card(6,Head,245,122.5);
    Heading->SetWorldLocation(Origin+Head+View*.1);Heading->SetWorldRotation((Camera-Heading->GetComponentLocation()).Rotation());
    Heading->SetWorldScale3D(FVector(245./1536));if(HeadingContent)HeadingContent->SetRenderOpacity(bPreview?HeadEnv:Smooth(1.05,1.36,T)*(1-Smooth(4.05,4.75,T)));
    for(int32 J=0;J<18;++J)
    {double A=J*2.399963+T*.10,R=30+(J%5)*17;B[4].Add(FTransform(FQuat::Identity,Origin+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,3+(J%3)*1.4),FVector(.70,.45,1)));}
    for(int32 I=0;I<7;++I)
    {
        check(B[I].Num()<=Capacities[I]);
        while(B[I].Num()<Capacities[I])B[I].Add(FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector));
        VisualLayers[I]->BatchUpdateInstancesTransforms(0,B[I],true,true,true);
    }
}
