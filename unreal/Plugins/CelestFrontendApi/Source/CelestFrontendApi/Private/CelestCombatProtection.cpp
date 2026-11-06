#include "CelestPlayerState.h"
#include "Engine/World.h"

bool ACelestPlayerState::ShouldResistStatus(FName Status,double Roll) const
{
    if(Status.IsNone()||!FMath::IsFinite(Roll)||Roll<0||Roll>=1)return false;
    double Chance=0;const double Now=GetWorld()->GetTimeSeconds();
    for(const auto& S:Skills)
    {
        if(S.Type==TEXT("passive")&&S.bLearnedLevelKnown&&S.LearnedLevel>0&&S.ProtectionRanks.IsValidIndex(S.LearnedLevel-1)&&Status==TEXT("curse"))Chance+=S.ProtectionRanks[S.LearnedLevel-1].CurseResistance;
        if(Status==TEXT("poison"))for(const auto& B:ActiveBuffs)if(B.Number==S.Number&&B.Until>Now)if(const auto* D=BuffDefinition(B))if(D->MovementBuffRanks.IsValidIndex(B.Level-1))Chance+=D->MovementBuffRanks[B.Level-1].PoisonResistance;
    }
    return Roll<FMath::Clamp(Chance,0.,1.);
}
double ACelestPlayerState::SchoolDamageReduction(FName School) const
{
    double Amount=0;
    for(const auto& S:Skills)if(S.Type==TEXT("passive")&&S.bLearnedLevelKnown&&S.LearnedLevel>0&&S.ProtectionRanks.IsValidIndex(S.LearnedLevel-1))
    {const auto& R=S.ProtectionRanks[S.LearnedLevel-1];if(School==TEXT("poison"))Amount+=R.PoisonDamageReduction;if(School==TEXT("darkness"))Amount+=R.DarknessDamageReduction;}
    return FMath::Clamp(Amount,0.,1.);
}
