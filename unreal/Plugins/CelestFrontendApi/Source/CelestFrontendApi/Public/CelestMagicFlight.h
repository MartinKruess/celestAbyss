#pragma once
#include "CoreMinimal.h"
#include "CelestCombatRange.h"

namespace CelestMagic
{
    constexpr double FlightSpeed=1100.;
    constexpr double AttackRange=CelestCombatRange::Magic;
    constexpr double AutoAttacksPerSecond=1.1;
    constexpr double SkillRecoverySeconds=.5;
    constexpr double OrbDiameterCm=6.;
    constexpr double OrbScale=OrbDiameterCm/100.; // Engine sphere has 100cm diameter; material adds its visual rim.
    constexpr double CometHaloDiameterCm=6.5;
    constexpr double CometTailLengthCm=3.;
    constexpr double CometTailOffsetCm=3.5; // Head front +3, tail tip -5: total 8cm.
    constexpr double PursuitRangeMultiplier=1.5;
    // The three animation variants belong to staff auto-attacks. Direct skill
    // flights use the spare value in the existing replicated variant byte.
    constexpr uint8 StraightFlightVariant=3;
    constexpr int32 EnergyStrikeSkill=36;
    constexpr uint8 HealerEnergyStrikeStyle=5;
    constexpr uint8 WaterSphereStyle=6;
    inline bool IsMagicAutoAttackClass(const FString& ClassKey)
    { return ClassKey.Equals(TEXT("herbalist"),ESearchCase::IgnoreCase)||ClassKey.Equals(TEXT("ritualist"),ESearchCase::IgnoreCase)||ClassKey.Equals(TEXT("luminet"),ESearchCase::IgnoreCase)||ClassKey.Equals(TEXT("healer"),ESearchCase::IgnoreCase); }
    // Shared projectile family; explicit class palettes from the user's reference.
    inline uint8 CometStyleForClass(const FString& ClassKey)
    {
        if(ClassKey.Equals(TEXT("ritualist"),ESearchCase::IgnoreCase))return 1;
        if(ClassKey.Equals(TEXT("luminet"),ESearchCase::IgnoreCase))return 2;
        if(ClassKey.Equals(TEXT("healer"),ESearchCase::IgnoreCase))return 3;
        return 0;
    }
    inline uint8 SkillCometStyle(int32 Number,const FString& ClassKey)
    {
        if(Number==232)return 1;
        if(ClassKey.Equals(TEXT("druid"),ESearchCase::IgnoreCase)||ClassKey.Equals(TEXT("Druide"),ESearchCase::IgnoreCase)||
           ClassKey.Equals(TEXT("Alchemist"),ESearchCase::IgnoreCase)||ClassKey.Equals(TEXT("Erzdruide"),ESearchCase::IgnoreCase))
            return Number==EnergyStrikeSkill ? HealerEnergyStrikeStyle : 0;
        if(ClassKey.Equals(TEXT("Healer"),ESearchCase::IgnoreCase)||ClassKey.Equals(TEXT("Priest"),ESearchCase::IgnoreCase))
            return Number==EnergyStrikeSkill ? HealerEnergyStrikeStyle : 3;
        return 2;
    }
    struct FAutoAttackTiming
    {
        bool bEnabled=false;
        double NextStart=0,SkillUntil=0;
        bool CanStart(double Now) const { return Now>=NextStart && Now>=SkillUntil; }
        void Started(double Now,double Interval=1./AutoAttacksPerSecond) { NextStart=Now+Interval; }
        void SkillStarted(double Now,double Duration)
        { SkillUntil=Now+FMath::Max(0.,Duration)+SkillRecoverySeconds; }
    };
    inline const TCHAR* AnimationPath(uint8 Variant)
    {
        switch(Variant%3)
        {
        case 1: return TEXT("/Game/Combat/Animations/Wizard/A_Herby_Attack04Anim.A_Herby_Attack04Anim");
        case 2: return TEXT("/Game/Combat/Animations/Wizard/A_Herby_Attack03StartAnim.A_Herby_Attack03StartAnim");
        default: return TEXT("/Game/Combat/Animations/Wizard/A_Herby_Attack01Anim.A_Herby_Attack01Anim");
        }
    }
    // Release time in source clips; runtime playback scales it with attack cadence.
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
            if(Variant==StraightFlightVariant)
            {
                Points={Origin,End};
                Distances={0.,Distance};
                Length=Distance;
                return;
            }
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
