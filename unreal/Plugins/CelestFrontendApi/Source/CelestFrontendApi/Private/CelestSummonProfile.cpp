#include "CelestSummonProfile.h"

bool UCelestSummonProfile::IsUsable() const
{
    for(float V:{ForwardOffset,RightOffset,OpeningWidth,OpeningHeight,StartBehind,ExitDistance,HopStart,LandAt,HopHeight,HappyStart,HappyEnd,Duration})
        if(!FMath::IsFinite(V)||V<0)return false;
    return OpeningWidth>1&&OpeningHeight>1&&StartBehind>0&&ExitDistance>0&&HopStart>0&&
        LandAt>HopStart&&HappyStart>=LandAt&&HappyEnd>HappyStart&&Duration>HappyEnd;
}

FCelestSummonPlacement UCelestSummonProfile::Place(const FVector& OwnerGround,const FVector& OwnerForward,double Size) const
{
    const FVector Forward=OwnerForward.GetSafeNormal2D();
    const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward);
    FCelestSummonPlacement P;
    P.PortalGround=OwnerGround+Forward*ForwardOffset+Right*RightOffset;
    P.ExitDirection=-Right;
    P.Landing=P.PortalGround+P.ExitDirection*ExitDistance*Size;
    return P;
}

FCelestSummonPose UCelestSummonProfile::Evaluate(double Age) const
{
    FCelestSummonPose P;
    if(!IsUsable()||!FMath::IsFinite(Age)||Age<0||Age>=Duration)return P;
    P.bActive=true;P.bHappy=Age>=HappyStart&&Age<HappyEnd;
    const double Q=FMath::Clamp((Age-HopStart)/(LandAt-HopStart),0.,1.);
    P.Offset=ExitMotion?ExitMotion->GetVectorValue(float(Age)):
        FVector(FMath::Lerp(-double(StartBehind),double(ExitDistance),Q),0,4.*HopHeight*Q*(1.-Q));
    double Z=1.;
    if(Age<HopStart)Z=1.-.22*FMath::Sin(Age/HopStart*PI*.5);
    else if(Age<LandAt)Z=1.-.22*(1.-Q)+.23*FMath::Sin(PI*Q);
    else if(Age<LandAt+.18)Z=1.-.20*FMath::Sin(PI*(Age-LandAt)/.18);
    P.Scale=FVector(1./FMath::Sqrt(Z),1./FMath::Sqrt(Z),Z);
    return P;
}

bool UCelestSummonProfile::InsideOpening(const FVector& Point,const FVector& Center,const FVector& Normal,double Width,double Height)
{
    if(Point.ContainsNaN()||Center.ContainsNaN()||Normal.ContainsNaN()||Width<=0||Height<=0)return false;
    const FVector N=Normal.GetSafeNormal(),Side=FVector::CrossProduct(FVector::UpVector,N).GetSafeNormal();
    if(N.IsNearlyZero()||Side.IsNearlyZero())return false;
    const FVector D=Point-Center;
    return FVector::DotProduct(D,N)>=0 && FMath::Square(2.*FVector::DotProduct(D,Side)/Width)+
        FMath::Square(2.*D.Z/Height)<=1.;
}
