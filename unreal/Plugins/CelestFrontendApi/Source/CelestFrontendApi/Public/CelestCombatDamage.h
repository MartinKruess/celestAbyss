#pragma once
#include "CelestCharacterStats.h"

namespace CelestCombat
{
    inline constexpr double MonsterArmorPerLevel = 25. / 6.;
    enum class EArmorRule : uint8 { None, Player, Monster };
    struct FRatings
    {
        double Accuracy=0,Dodge=0,Block=0,Penetration=0,Crit=0;
        double AdditionalBlock=0,CriticalDamageBonus=.8,BaseHitChance=5./6.;
        bool IsValid() const
        {
            for(double V:{Accuracy,Dodge,Block,Penetration,Crit,AdditionalBlock,CriticalDamageBonus,BaseHitChance})
                if(!FMath::IsFinite(V)||V<0||V>1e12)return false;
            return AdditionalBlock<=1&&BaseHitChance<=1;
        }
    };
    inline FRatings PlayerRatings(const FCelestStatsSnapshot& Stats)
    {
        FRatings R;R.Accuracy=Stats.Get(TEXT("accuracy"));R.Dodge=Stats.Get(TEXT("dodge"));
        R.Block=Stats.Get(TEXT("block"));R.Penetration=Stats.Get(TEXT("penetration"));R.Crit=Stats.Get(TEXT("critChanceRating"));
        R.CriticalDamageBonus=Stats.Get(TEXT("criticalDamageBonus"));
        R.AdditionalBlock=Stats.Get(TEXT("additionalBlockChance"));return R;
    }
    inline double RatingChance(double Rating,double Maximum)
    {const double R=FMath::Clamp(Rating,0.,350.);return Maximum*2.*R/(350.+R);}
    struct FHitRules
    {
        bool bPeriodic=false;
        bool bGuaranteedHit=false;
        bool bGuaranteedCritical=false;
        double BlockableFraction=1;
    };
    struct FHitOutcome
    {
        bool bMissed=false,bBlocked=false,bCritical=false;
        double DamageMultiplier=0;
        bool bDodged=false;
    };
    // Rolls are explicit inputs so boundary cases can be tested without statistical/flaky tests.
    inline bool RollHit(const FRatings& Attacker,const FRatings& Defender,const FHitRules& Rules,
        double HitRoll,double BlockRoll,double CritRoll,FHitOutcome& Out)
    {
        Out={};
        if(!Attacker.IsValid()||!Defender.IsValid()||!FMath::IsFinite(Rules.BlockableFraction)
            ||Rules.BlockableFraction<0||Rules.BlockableFraction>1)return false;
        for(double R:{HitRoll,BlockRoll,CritRoll})if(!FMath::IsFinite(R)||R<0||R>=1)return false;
        if(Rules.bPeriodic){Out.DamageMultiplier=1;return true;}
        const double HitBeforeDodge=Attacker.BaseHitChance+RatingChance(Attacker.Accuracy,.5);
        const double Hit=FMath::Clamp(HitBeforeDodge-RatingChance(Defender.Dodge,.6),0.,1.);
        if(!Rules.bGuaranteedHit&&HitRoll>=Hit)
        {
            Out.bMissed=true;
            Out.bDodged=HitRoll<HitBeforeDodge;
            return true;
        }
        const double Block=FMath::Clamp(RatingChance(Defender.Block,.6)+Defender.AdditionalBlock-RatingChance(Attacker.Penetration,.6),0.,1.);
        Out.bBlocked=Rules.BlockableFraction>0&&BlockRoll<Block;
        Out.DamageMultiplier=Out.bBlocked?1.-Rules.BlockableFraction:1.;
        if(Out.DamageMultiplier<=0)return true;
        Out.bCritical=Rules.bGuaranteedCritical||CritRoll<RatingChance(Attacker.Crit,.8);
        if(Out.bCritical)Out.DamageMultiplier*=1.+Attacker.CriticalDamageBonus;
        return FMath::IsFinite(Out.DamageMultiplier);
    }
    struct FDamageParts
    {
        double Physical=0,Magical=0;
        double Total() const { return Physical+Magical; }
        bool IsValid() const
        {return FMath::IsFinite(Physical)&&FMath::IsFinite(Magical)&&Physical>=0&&Magical>=0&&FMath::IsFinite(Total())&&Total()<=1e12;}
    };
    struct FDefenseProfile
    {
        double Physical=0,Magical=0,Reduction=0;
        EArmorRule Armor=EArmorRule::None;
        bool bImmune=false;
    };
    // No skill IDs or target classes: execution creates one request per actual hit.
    inline bool BuildAttack(const FDamageParts& Base,const FDamageParts& Attack,const FDamageParts& Scaling,
        const FDamageParts& Bonus,FDamageParts& Out)
    {
        Out={};
        if(!Base.IsValid()||!Attack.IsValid()||!Scaling.IsValid()||!Bonus.IsValid())return false;
        FDamageParts Value{Base.Physical+Attack.Physical*Scaling.Physical+Bonus.Physical,
            Base.Magical+Attack.Magical*Scaling.Magical+Bonus.Magical};
        if(!Value.IsValid())return false;
        Out=Value;return true;
    }
    // Same approved curves as services/combatDefense.js. Defense is read at impact.
    inline bool ResolveHit(const FDamageParts& Raw,int32 AttackerLevel,const FDefenseProfile& Target,FDamageParts& Out)
    {
        Out={};
        if(!Raw.IsValid()||AttackerLevel<1||!FMath::IsFinite(Target.Physical)||!FMath::IsFinite(Target.Magical)
            ||Target.Physical<0||Target.Magical<0||Target.Physical>1e12||Target.Magical>1e12
            ||!FMath::IsFinite(Target.Reduction)||Target.Reduction<0||Target.Reduction>1
            ||(Target.Armor!=EArmorRule::None&&Target.Armor!=EArmorRule::Player&&Target.Armor!=EArmorRule::Monster))return false;
        if(Target.bImmune)return true;
        auto Apply=[&](double Amount,double Defense,bool Physical)
        {
            double Reduction=0;
            if(Target.Armor==EArmorRule::Player)
            {const double Divisor=Physical?3.268:3.248;Reduction=Defense>0?FMath::Clamp(1.-.5*AttackerLevel*Divisor/Defense,0.,1.):0.;}
            else if(Target.Armor==EArmorRule::Monster)
            {const double Ratio=Defense/MonsterArmorPerLevel/AttackerLevel;Reduction=FMath::Clamp(Ratio<=1?.1+.2*Ratio:.3+Ratio-1.,.1,1.);}
            return Amount*(1.-Reduction)*(1.-Target.Reduction);
        };
        Out={Apply(Raw.Physical,Target.Physical,true),Apply(Raw.Magical,Target.Magical,false)};
        return Out.IsValid();
    }
    inline bool ResolveAttack(const FDamageParts& Raw,int32 Level,const FRatings& Attacker,const FRatings& Defender,
        const FHitRules& Rules,const FDefenseProfile& Defense,FDamageParts& Out,FHitOutcome& Outcome,
        double HitRoll,double BlockRoll,double CritRoll)
    {
        Out={};Outcome={};
        if(!Raw.IsValid()||!RollHit(Attacker,Defender,Rules,HitRoll,BlockRoll,CritRoll,Outcome))return false;
        const FDamageParts Scaled{Raw.Physical*Outcome.DamageMultiplier,Raw.Magical*Outcome.DamageMultiplier};
        return ResolveHit(Scaled,Level,Defense,Out);
    }
    inline double RandomRoll(){return FMath::Min(double(FMath::FRand()),1.-1e-12);}
    // Keep the approved player curve in sync with services/combatDefense.js.
    // Defense at level * divisor gives 50% reduction; this is not a flat subtraction.
    inline bool CalculatePlayerDamage(double Raw, double Defense, int32 AttackerLevel,
        ECelestDamageType Type, double& OutDamage, double& OutReduction)
    {
        OutDamage=0; OutReduction=0;
        if(!FMath::IsFinite(Raw) || Raw<0 || Raw>1e12 || !FMath::IsFinite(Defense) || Defense<0 || AttackerLevel<1
            || (Type!=ECelestDamageType::Physical && Type!=ECelestDamageType::Magical)) return false;
        FDefenseProfile Target;Target.Armor=EArmorRule::Player;Target.Physical=Defense;Target.Magical=Defense;
        FDamageParts Result;
        if(!ResolveHit(Type==ECelestDamageType::Physical?FDamageParts{1,0}:FDamageParts{0,1},AttackerLevel,Target,Result))return false;
        OutDamage=Raw*Result.Total();
        OutReduction=1.-Result.Total();
        return true;
    }
}
