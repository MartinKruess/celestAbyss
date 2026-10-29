#include "CelestBodyBuffVisual.h"
#include "CelestMovementBuffVisual.h"
#include "CelestBodyBuffSeeds.inl"

namespace
{
double Smooth(double A,double B,double T){const double X=FMath::Clamp((T-A)/(B-A),0.,1.);return X*X*(3-2*X);}
double Radius(double Z)
{
    if(Z>=176)return 26*FMath::Sqrt(FMath::Max(0.,1-FMath::Square((Z-176)/24)));
    static constexpr double Heights[]={0,30,65,95,118,142,158,175};
    static constexpr double Radii[]={71,69,58,44,46,47,38,26};
    if(Z<=0)return 71;
    for(int32 I=0;I<7;++I)if(Z>=Heights[I]&&Z<Heights[I+1])return FMath::Lerp(Radii[I],Radii[I+1],Smooth(Heights[I],Heights[I+1],Z));
    return 26;
}
bool In(FName Key,std::initializer_list<const TCHAR*> Names){for(const auto* Name:Names)if(Key==Name)return true;return false;}
}
ECelestBodyBuffStyle CelestBodyVisual::Select(const FCelestSkillSummary& Skill,const FCelestMovementBuffRank& Rank)
{
    if((Skill.Type!=TEXT("buff")&&Skill.Type!=TEXT("selfBuff"))||Skill.Number==188||CelestMovementVisual::Applies(Skill,Rank))return ECelestBodyBuffStyle::None;
    bool Attack=false,Guard=false,PhysicalAttributes=false,BodyAttributes=false,Magic=false;
    for(const auto& B:Rank.Bonuses)if(FMath::IsFinite(B.Amount)&&B.Amount>0)
    {
        Attack|=In(B.Key,{TEXT("physicalAttack"),TEXT("attackSpeed"),TEXT("ambush"),TEXT("accuracy"),TEXT("criticalDamageBonus"),TEXT("critChanceRating"),TEXT("penetration")});
        Guard|=In(B.Key,{TEXT("physicalDefense"),TEXT("block"),TEXT("dodge")});
        PhysicalAttributes|=In(B.Key,{TEXT("strength"),TEXT("dexterity"),TEXT("agility"),TEXT("luck")});
        BodyAttributes|=In(B.Key,{TEXT("vitality"),TEXT("maxHealth"),TEXT("healthRegen")});
        Magic|=In(B.Key,{TEXT("magicalAttack"),TEXT("magicalDefense"),TEXT("intelligence"),TEXT("wisdom"),TEXT("maxMana"),TEXT("manaRegen")});
    }
    for(const auto& D:Rank.DamageBonuses)if(FMath::IsFinite(D.Amount)&&D.Amount>0){Attack|=D.bPhysical;Magic|=D.bMagical;}
    // Explicit physical offence wins on hybrids; physical protection is orange.
    // Pure attribute hybrids with a magical benefit wait for the magic family.
    if(Attack)return ECelestBodyBuffStyle::Attack;
    if(Guard)return ECelestBodyBuffStyle::Guard;
    if(!Magic&&PhysicalAttributes)return ECelestBodyBuffStyle::Attack;
    if(!Magic&&BodyAttributes)return ECelestBodyBuffStyle::Guard;
    return ECelestBodyBuffStyle::None;
}
FLinearColor CelestBodyVisual::Tint(ECelestBodyBuffStyle Style,bool bHalo)
{
    if(Style==ECelestBodyBuffStyle::Guard)return bHalo?FLinearColor(2.2f,.7f,.16f):FLinearColor(3.2f,1.65f,.55f);
    return bHalo?FLinearColor(2.2f,.38f,.20f):FLinearColor(3.2f,.85f,.48f);
}
CelestBodyVisual::FFrame CelestBodyVisual::Sample(double Age)
{
    FFrame F;if(Age<0||Age>=Duration)return F;
    const double Power=Smooth(0,.1,Age)*(1-Smooth(.78,1.2,Age));
    const double Burst=Smooth(.02,.1,Age)*(1-Smooth(.15,.38,Age))*.48;
    if(Burst>.001)F.Glows.Add({FVector(0,8,126),38*FMath::Sqrt(Burst)});
    for(const auto& P:BodyFlames)
    {
        const double R=P.Radius+Age*P.Outward;
        F.Wisps.Add({FVector(FMath::Cos(P.Angle)*R,FMath::Sin(P.Angle)*R*.74,P.Z+Age*P.Rise),P.Width,P.Height,Power*P.Strength});
    }
    for(int32 J=0;J<8;++J)
    {
        const double A=J*UE_DOUBLE_TWO_PI/8+.4,R=13+Age*2;
        F.Wisps.Add({FVector(FMath::Cos(A)*R,FMath::Sin(A)*R*.74,173+Age*12),12,42,Power*.55});
    }
    for(int32 J=0;J<2;++J)
    {
        const double Begin=J==0?.2:.2+(95.-9)/230;
        if(Age<=Begin)continue;
        const double Head=(J==0?9:95)+(Age-Begin)*230,Tail=FMath::Max(J==0?9.:95.,Head-132);
        const double Fade=Smooth(Begin,Begin+.055,Age)*(1-Smooth(1.06,1.2,Age));
        FVector Previous=FVector::ZeroVector;double PreviousAngle=0;
        for(int32 I=0;I<177;++I)
        {
            const double U=I/176.,Z=9+U*187,A=J*2.05+.45-UE_DOUBLE_TWO_PI*(.35*U+1.75*U*U)+(Age-Begin)*1.9;
            const double R=Radius(Z)*(1.01+.025*FMath::Sin(U*17+J));
            const FVector P(FMath::Cos(A)*R,FMath::Sin(A)*R*.74,Z);
            if(I>0)
            {
                const double Mid=(Previous.Z+Z)*.5;
                const double Edge=Smooth(Tail-1,Tail+7,Mid)*(1-Smooth(Head-5,Head+1,Mid));
                const double Gap=1-Smooth(.78,.95,FMath::Abs(FMath::Sin((PreviousAngle+A)*.5+.35)));
                const double Strength=Fade*Edge*Gap*.75;
                if(Strength>.002)F.Beams.Add({Previous,P,(J==0?.17:.13)*FMath::Sqrt(Strength)});
            }
            Previous=P;PreviousAngle=A;
        }
    }
    for(const auto& P:BodySparks)
    {
        if(!(P.Birth<Age&&Age<P.Birth+P.Life))continue;
        const double T=Age-P.Birth,Fade=Smooth(0,.045,T)*(1-Smooth(.48,1,T/P.Life));
        const double Z=P.Z+T*P.Speed,R=Radius(Z)*P.RadiusFraction;
        F.Stars.Add({FVector(FMath::Cos(P.Angle)*R,FMath::Sin(P.Angle)*R*.74,Z),P.Size*FMath::Sqrt(Fade)});
    }
    const double Flash=Smooth(.02,.08,Age)*(1-Smooth(.12,.35,Age))*.5;
    if(Flash>.001)for(int32 J=0;J<3;++J)
    {
        FVector Previous=FVector::ZeroVector;
        for(int32 I=0;I<17;++I)
        {
            const double A=J*UE_DOUBLE_TWO_PI/3+I/16.*.85,R=32+Age*49;
            const FVector P(R*FMath::Cos(A),R*.78*FMath::Sin(A),5+FMath::Sin(A*4)*.6);
            if(I>0){const double Taper=.18+.82*FMath::Pow(FMath::Sin(UE_DOUBLE_PI*(I-.5)/16),.65);F.Beams.Add({Previous,P,.27*Taper*FMath::Sqrt(Flash)});}
            Previous=P;
        }
    }
    return F;
}
