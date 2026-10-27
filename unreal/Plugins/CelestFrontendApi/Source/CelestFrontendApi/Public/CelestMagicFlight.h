#pragma once
#include "CoreMinimal.h"

namespace CelestMagic
{
    constexpr double FlightSpeed=300.;
    inline const TCHAR* AnimationPath(uint8 Variant)
    {
        switch(Variant%3)
        {
        case 1: return TEXT("/Game/Combat/Animations/Wizard/A_Herby_Attack04Anim.A_Herby_Attack04Anim");
        case 2: return TEXT("/Game/Combat/Animations/Wizard/A_Herby_Attack03StartAnim.A_Herby_Attack03StartAnim");
        default: return TEXT("/Game/Combat/Animations/Wizard/A_Herby_Attack01Anim.A_Herby_Attack01Anim");
        }
    }
    // Authored clips run at their original speed. Release follows each hand thrust.
    inline float ReleaseDelay(uint8 Variant)
    { return Variant%3==1?20.f/30.f:Variant%3==2?38.f/30.f:17.f/30.f; }
    inline FName CastingHand(uint8 Variant)
    { return Variant%3==1?FName(TEXT("hand_l")):FName(TEXT("hand_r")); }
    inline FVector PalmOffset(uint8 Variant)
    { return Variant%3==1?FVector(10.38,-9.08,.78):FVector(-10.38,9.09,-.60); }

    // A curved departure followed by a shared, straight approach to the selected
    // surface point. All variants therefore contact the same spot on the target.
    struct FFlightPath
    {
        TArray<FVector> Points;
        TArray<double> Distances;
        double Length=0;
        void Build(FVector Origin,FVector End,FVector Normal,uint8 Variant)
        {
            Points.Reset(); Distances.Reset(); Length=0;
            const double Distance=FVector::Distance(Origin,End);
            if(Normal.IsNearlyZero()) Normal=(Origin-End).GetSafeNormal();
            Normal.Normalize();
            const double ApproachDistance=FMath::Min(60.,Distance*.25);
            const FVector Approach=End+Normal*ApproachDistance;
            FVector Right=FVector::CrossProduct(FVector::UpVector,(End-Origin).GetSafeNormal()).GetSafeNormal();
            if(Right.IsNearlyZero()) Right=FVector::RightVector;
            const FVector Bend=(Variant%3==2?FVector::UpVector:Right*(Variant%3==0?1.:-1.))*FMath::Min(60.,Distance*.12);
            const FVector Control1=Origin+(Approach-Origin)/3.+Bend*2.25;
            const FVector Control2=Approach+Normal*FMath::Min(30.,Distance*.125);
            for(int32 I=0;I<=64;++I)
            {
                const double T=I/64.,S=1.-T;
                const FVector Point=Origin*(S*S*S)+Control1*(3*S*S*T)+Control2*(3*S*T*T)+Approach*(T*T*T);
                if(I) Length+=FVector::Distance(Points.Last(),Point);
                Points.Add(Point); Distances.Add(Length);
            }
            Length+=FVector::Distance(Approach,End); Points.Add(End); Distances.Add(Length);
        }
        FVector AtDistance(double Distance) const
        {
            if(Points.IsEmpty()) return FVector::ZeroVector;
            if(Distance<=0) return Points[0];
            for(int32 I=1;I<Points.Num();++I)
                if(Distance<=Distances[I]) return FMath::Lerp(Points[I-1],Points[I],(Distance-Distances[I-1])/FMath::Max(UE_DOUBLE_SMALL_NUMBER,Distances[I]-Distances[I-1]));
            return Points.Last();
        }
    };
}
