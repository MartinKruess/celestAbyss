#include "CelestSkillTreeLinks.h"
#include "CelestUiStyle.h"
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"

namespace
{
class SSkillTreeLinks : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SSkillTreeLinks) {} SLATE_ARGUMENT(TWeakObjectPtr<UCelestSkillTreeLinks>,Owner) SLATE_END_ARGS()
    void Construct(const FArguments& Args) { Owner=Args._Owner; SetVisibility(EVisibility::HitTestInvisible); }
    virtual FVector2D ComputeDesiredSize(float) const override { return Owner.IsValid()?Owner->Dimensions:FVector2D(840,1000); }
    void Preview()
    {
        if (!Owner.IsValid()) return;
        // Coalesce rapid confirmations; finish any celebration that is already playing.
        Celebration.Confirm(Owner->AnimationTarget,FPlatformTime::Seconds());
        if (!bAnimating)
        {
            bAnimating=true;
            RegisterActiveTimer(0.f,FWidgetActiveTimerDelegate::CreateSP(this,&SSkillTreeLinks::Animate));
        }
        Invalidate(EInvalidateWidgetReason::Paint);
    }
    EActiveTimerReturnType Animate(double,float)
    {
        const bool Pending=Celebration.Advance(FPlatformTime::Seconds());
        Invalidate(EInvalidateWidgetReason::Paint);
        if (!Pending) { bAnimating=false; return EActiveTimerReturnType::Stop; }
        return EActiveTimerReturnType::Continue;
    }
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geometry,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool) const override
    {
        if (!Owner.IsValid()) return Layer;
        auto Draw=[&](const TArray<FVector2D>& Points,FLinearColor Color,float Width)
        { FSlateDrawElement::MakeLines(Out,Layer,Geometry.ToPaintGeometry(),Points,ESlateDrawEffect::None,Color*Style.GetColorAndOpacityTint(),true,Width); };
        const double Age=FPlatformTime::Seconds()-Celebration.Started;
        const int32 ActiveTarget=Celebration.ActiveTarget;
        TSet<FString> DrawnSegments; TArray<FVector2D> Junctions;
        for (const auto& Edge:Owner->Edges)
        {
            const FVector2D A=Edge.Start;
            const FVector2D B=Edge.End;
            const TArray<FVector2D> Path=Edge.Route.IsEmpty()?TArray<FVector2D>{A,B}:Edge.Route;
            for (const auto& Junction:Edge.Junctions) Junctions.AddUnique(Junction);
            float Length=0; for (int32 I=1;I<Path.Num();++I) Length+=FVector2D::Distance(Path[I-1],Path[I]);
            auto Along=[&Path,Length](float Fraction)
            {
                float Distance=FMath::Clamp(Fraction,0.f,1.f)*Length;
                for (int32 I=1;I<Path.Num();++I)
                { const float Segment=FVector2D::Distance(Path[I-1],Path[I]); if (Distance<=Segment) return FMath::Lerp(Path[I-1],Path[I],Segment>0?Distance/Segment:0.f); Distance-=Segment; }
                return Path.Last();
            };
            const bool Selected=Edge.Target==Owner->Selected;
            const auto Tint=Selected?CelestUi::Color(TEXT("FFD36A")):CelestUi::Color(TEXT("B89A62"));
            for (int32 I=1;I<Path.Num();++I)
            {
                const FString Segment=FString::Printf(TEXT("%.1f,%.1f/%.1f,%.1f/%d"),Path[I-1].X,Path[I-1].Y,Path[I].X,Path[I].Y,Selected);
                if (DrawnSegments.Contains(Segment)) continue;
                DrawnSegments.Add(Segment);
                Draw({Path[I-1],Path[I]},Tint.CopyWithNewOpacity(Selected?.13f:.045f),9.f);
                Draw({Path[I-1],Path[I]},Tint.CopyWithNewOpacity(Selected?.35f:.12f),4.f);
                Draw({Path[I-1],Path[I]},Tint.CopyWithNewOpacity(Selected?.9f:.55f),1.f);
            }
            const double Travel=Age;
            if (ActiveTarget && Edge.Target==ActiveTarget && Travel>=0 && Travel<1.25)
            {
                const float Head=Travel/1.25;
                for (int32 Trail=9;Trail>=0;--Trail)
                {
                    const float T=Head-Trail*.018f;
                    if (T<0) continue;
                    const auto P=Along(T); const auto Q=Along(FMath::Min(1.f,T+.018f));
                    Draw({P,Q},CelestUi::Color(TEXT("FFCB78")).CopyWithNewOpacity((1.f-Trail/10.f)*.22f),12.f);
                    Draw({P,Q},CelestUi::Color(TEXT("FFF3C6")).CopyWithNewOpacity(1.f-Trail/10.f),2.f);
                }
            }
        }
        for (const auto& Junction:Junctions)
        {
            TArray<FVector2D> Circle;
            for (int32 I=0;I<=12;++I) { const float A=I*2.f*PI/12.f; Circle.Add(Junction+FVector2D(FMath::Cos(A),FMath::Sin(A))*3.f); }
            Draw(Circle,CelestUi::Color(TEXT("E6C184")),3.f);
        }
        const auto* Position=Owner->NodePositions.Find(ActiveTarget);
        if (ActiveTarget && Position && Age>=1.25 && Age<2.75)
        {
            // Clockwise sweep around the icon, followed by its name plate.
            const FVector2D P=*Position;
            const TArray<FVector2D> Corners={P+FVector2D(53,13),P+FVector2D(131,13),P+FVector2D(131,91),P+FVector2D(53,91),P+FVector2D(53,13)};
            const float Head=(Age-1.25)/1.5*4;
            for (int32 Trail=0;Trail<18;++Trail)
            {
                const float T=Head-Trail*.025f; if (T<0) continue;
                const int32 Segment=FMath::Min(3,FMath::FloorToInt(T));
                const auto A=FMath::Lerp(Corners[Segment],Corners[Segment+1],T-Segment);
                const auto B=FMath::Lerp(Corners[Segment],Corners[Segment+1],FMath::Min(1.f,T-Segment+.025f));
                const float Alpha=1.f-Trail/18.f;
                Draw({A,B},CelestUi::Color(TEXT("FFCB78")).CopyWithNewOpacity(Alpha*.25f),14);
                Draw({A,B},CelestUi::Color(TEXT("FFF3C6")).CopyWithNewOpacity(Alpha),3);
            }
        }
        return Layer;
    }
private:
    TWeakObjectPtr<UCelestSkillTreeLinks> Owner;
    FCelestSkillCelebration Celebration;
    bool bAnimating=false;
};
}
TSharedRef<SWidget> UCelestSkillTreeLinks::RebuildWidget()
{ return SNew(SSkillTreeLinks).Owner(this); }
void UCelestSkillTreeLinks::Preview()
{ if (GetCachedWidget().IsValid()) StaticCastSharedPtr<SSkillTreeLinks>(GetCachedWidget())->Preview(); }
