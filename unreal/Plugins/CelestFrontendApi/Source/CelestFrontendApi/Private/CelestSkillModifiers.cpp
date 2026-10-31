#include "CelestSkillModifiers.h"
#include "CelestPlayerState.h"

FCelestSkillModifiers CelestSkillModifiers::Calculate(int32 Number,const TArray<FCelestSkillSummary>& Skills)
{
    FCelestSkillModifiers Out;if(Number<=0)return Out;
    for(const auto& S:Skills)if(S.Type==TEXT("passive")&&S.bLearnedLevelKnown&&S.LearnedLevel>0&&S.TargetedModifierRanks.IsValidIndex(S.LearnedLevel-1))
        for(const auto& E:S.TargetedModifierRanks[S.LearnedLevel-1].Effects)if(E.SkillNumber==0||E.SkillNumber==Number)
        {
            if(E.Kind==TEXT("damageFraction")){if(E.bPhysical)Out.PhysicalMultiplier*=1.+E.Value;if(E.bMagical)Out.MagicalMultiplier*=1.+E.Value;}
            if(E.Kind==TEXT("damageFlat")){if(E.bPhysical)Out.FlatPhysical+=E.Value;if(E.bMagical)Out.FlatMagical+=E.Value;}
            if(E.Kind==TEXT("manaFraction"))Out.ManaMultiplier*=1.-E.Value;
            if(E.Kind==TEXT("cooldownSeconds"))Out.CooldownSeconds+=E.Value;
            if(E.Kind==TEXT("castSeconds"))Out.CastSeconds+=E.Value;
        }
    return Out;
}
FCelestSkillModifiers ACelestPlayerState::SkillModifiers(int32 Number) const
{return CelestSkillModifiers::Calculate(Number,Skills);}
double ACelestPlayerState::EffectiveSkillMana(double BaseMana,int32 Number) const
{return BaseMana*SkillModifiers(Number).ManaMultiplier;}
double ACelestPlayerState::EffectiveSkillCast(double BaseSeconds,int32 Number) const
{return FMath::Max(0.,BaseSeconds-SkillModifiers(Number).CastSeconds);}
void ACelestPlayerState::RefreshModifiedSkillNames()
{
    for(auto& S:Skills){if(S.CatalogName.IsEmpty())S.CatalogName=S.Name;S.Name=S.CatalogName;}
    for(const auto& Passive:Skills)if(Passive.Type==TEXT("passive")&&Passive.bLearnedLevelKnown&&Passive.LearnedLevel>0&&Passive.TargetedModifierRanks.IsValidIndex(Passive.LearnedLevel-1))
        for(const auto& E:Passive.TargetedModifierRanks[Passive.LearnedLevel-1].Effects)if(!E.ReplacementName.IsEmpty())
            if(auto* Target=Skills.FindByPredicate([&](const auto& S){return S.Number==E.SkillNumber;}))Target->Name=E.ReplacementName;
}
