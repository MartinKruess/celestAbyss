#include "CelestPlayerState.h"
#include "Engine/World.h"

bool ACelestPlayerState::IsToggleActive(int32 Number) const
{return ActiveBuffs.ContainsByPredicate([&](const auto& B){return B.Number==Number&&B.Until>GetWorld()->GetTimeSeconds();});}
void ACelestPlayerState::DeactivateToggle(int32 Number)
{if(HasAuthority()&&ActiveBuffs.RemoveAll([=](const auto& B){return B.Number==Number;}))RefreshMovementBuffs();}
bool ACelestPlayerState::ProcessToggleManaDrains()
{
    if(!HasAuthority()||!bCharacterLoaded||bDead)return false;
    TArray<int32> Stop,DisableShieldSupport;bool Changed=false;
    for(const auto& B:ActiveBuffs)if(const auto* S=Skills.FindByPredicate([&](const auto& V){return V.Number==B.Number;}))if(S->MovementBuffRanks.IsValidIndex(B.Level-1))
    {
        const auto& R=S->MovementBuffRanks[B.Level-1];
        if(R.ShieldFraction>0){if(B.Until<=GetWorld()->GetTimeSeconds()||!B.bShieldSupport)continue;const double Cost=Mana.Maximum*R.ShieldManaFraction;if(Mana.Current<Cost)DisableShieldSupport.Add(B.Number);else {Mana.Current-=Cost;Changed=true;}continue;}
        if(!R.bToggle)continue;
        if(Mana.Current<R.ManaDrainPerTick)Stop.Add(B.Number);else {Mana.Current-=R.ManaDrainPerTick;Changed=true;}
    }
    for(auto& B:ActiveBuffs)if(DisableShieldSupport.Contains(B.Number)){B.bShieldSupport=false;Changed=true;}
    for(int32 N:Stop)DeactivateToggle(N);
    return Changed||!Stop.IsEmpty();
}
double ACelestPlayerState::PermafrostCooldownReduction(int32 Number) const
{
    const auto* Target=Skills.FindByPredicate([=](const auto& S){return S.Number==Number;});if(!Target||!Target->bIceAttack)return 0;
    for(const auto& B:ActiveBuffs)if(B.Number==240&&B.Until>GetWorld()->GetTimeSeconds())
        if(const auto* S=Skills.FindByPredicate([](const auto& V){return V.Number==240;}))if(S->MovementBuffRanks.IsValidIndex(B.Level-1))return S->MovementBuffRanks[B.Level-1].IceCooldownReduction;
    return 0;
}
double ACelestPlayerState::PermafrostFreezeChance() const
{
    for(const auto& B:ActiveBuffs)if(B.Number==240&&B.Until>GetWorld()->GetTimeSeconds())
        if(const auto* S=Skills.FindByPredicate([](const auto& V){return V.Number==240;}))if(S->MovementBuffRanks.IsValidIndex(B.Level-1))return S->MovementBuffRanks[B.Level-1].FreezeChanceBonus;
    return 0;
}

double ACelestPlayerState::PermafrostMinimumCooldown() const
{
    for(const auto& B:ActiveBuffs)if(B.Number==240&&B.Until>GetWorld()->GetTimeSeconds())
        if(const auto* S=Skills.FindByPredicate([](const auto& V){return V.Number==240;}))if(S->MovementBuffRanks.IsValidIndex(B.Level-1))return S->MovementBuffRanks[B.Level-1].MinimumIceCooldownSeconds;
    return 0;
}
