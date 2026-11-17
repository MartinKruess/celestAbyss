#include "CelestMovementBuffVisual.h"
#include "CelestMovementBuffSeeds.inl"

namespace
{
double Smooth(double A,double B,double T)
{const double X=FMath::Clamp((T-A)/(B-A),0.,1.);return X*X*(3-2*X);}
double Gap(double A){return 1-Smooth(.81,.965,FMath::Abs(FMath::Sin(A)));}
FVector Path(int32 Region,int32 Band,double A,double Age)
{
    double R,Z;
    if(Region==0){R=39+Band*2;Z=102+Band*3+2.2*FMath::Sin(A+Band);}
    else if(Region==1){R=48+Band;Z=33+Band*2+3*FMath::Sin(A-.3)+3*FMath::Max(0.,-FMath::Sin(A));}
    else
    {
        const double Phase=Band*UE_DOUBLE_TWO_PI/3,Blend=Smooth(.2,.52,Age);
        R=48+2*FMath::Sin(A*2+Phase+Age*1.2)*Blend;
        Z=9+(Band-1)*3*(1-Blend)+4*FMath::Sin(A*2+Phase+Age*1.2)*Blend+4*FMath::Max(0.,-FMath::Sin(A));
    }
    return FVector(R*FMath::Cos(A),R*.76*FMath::Sin(A),Z);
}
}
CelestMovementVisual::FFrame CelestMovementVisual::Sample(double Age)
{
    FFrame Frame;if(Age<0||Age>=Duration)return Frame;
    Frame.Beams.Reserve(BeamCapacity);Frame.Glows.Reserve(21);Frame.Motes.Reserve(CardCapacity);
    for(int32 Region=0;Region<3;++Region)
    {
        const double Begin=Region==0?0:.2,End=Region==0?.8:.9;
        const double Fade=Smooth(Begin,Begin+.2,Age)*(1-Smooth(End-.15,End,Age));
        if(Fade<=.001)continue;
        for(int32 Band=0;Band<(Region==2?3:2);++Band)
        {
            const double Widths[]={.40,.62,.30};
            const double BaseWidth=Region<2?(Band==0?.25:.66):Widths[Band];
            const double Spin=Age*(Region==0?3.6:-3.)+Band*1.7;
            for(int32 I=0;I<64;++I)
            {
                const double A=I*UE_DOUBLE_TWO_PI/64,B=(I+1)*UE_DOUBLE_TWO_PI/64;
                const double Cut=Region>0?Gap((A+B)*.5):1;
                const double Hot=FMath::Pow(.5+.5*FMath::Cos(A-Spin),14.);
                const double Sheen=FMath::Pow(.5+.5*FMath::Sin(A*3-Spin*1.4),4.);
                const double Strength=Fade*Cut*(.30+.60*Hot+.10*Sheen);
                if(Strength<.002)continue;
                Frame.Beams.Add({Path(Region,Band,A,Age),Path(Region,Band,B,Age),BaseWidth*(1+.6*Hot)*FMath::Sqrt(Strength)});
            }
            for(int32 J=0;J<3;++J)
            {
                const double A=Spin+J*UE_DOUBLE_TWO_PI/3,Cut=Region>0?Gap(A):1;
                const double Strength=Fade*Cut*.7;
                if(Strength>.001)Frame.Glows.Add({Path(Region,Band,A,Age),(Region<2?11.:9.)*FMath::Sqrt(Strength)});
            }
        }
    }
    for(const auto& P:MovementSeeds)
    {
        if(!(P.Birth<Age&&Age<P.Birth+P.Life))continue;
        const double T=Age-P.Birth,U=T/P.Life,A=P.Angle+T*.12,Z=P.BaseZ+T*P.Speed;
        const double Limit=201-61*FMath::Pow(FMath::Min(1.,P.Radius/44.),1.6);
        const double Spatial=P.bUpper?1-Smooth(Limit-5,Limit+1.5,Z):1;
        const double Fade=Smooth(0,.07,T)*(1-Smooth(.6,1,U))*Spatial;
        if(Fade>.001)Frame.Motes.Add({FVector(P.Radius*FMath::Cos(A),P.Radius*.76*FMath::Sin(A),Z),P.Size*FMath::Sqrt(Fade)});
    }
    return Frame;
}
