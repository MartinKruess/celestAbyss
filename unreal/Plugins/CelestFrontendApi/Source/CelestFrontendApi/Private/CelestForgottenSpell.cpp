#include "CelestPlayerState.h"
bool ACelestPlayerState::SelectForgottenSpellTarget(int32 Number)
{
 if(!HasAuthority()||!bCharacterLoaded||bDead||Character.ClassKey!=TEXT("druid"))return false;
 const auto* Source=Skills.FindByPredicate([](const auto& S){return S.Number==222&&S.LearnedLevel>0;});
 const auto* Target=Skills.FindByPredicate([=](const auto& S){return S.Number==Number&&S.LearnedLevel>0&&S.bCanReceiveLevelBonus;});
 if(!Source||!Target||Number==222)return false;
 const int32 Previous=Progress.ForgottenSpellTarget;Progress.ForgottenSpellTarget=Number;if(!RefreshLearnedStats()){Progress.ForgottenSpellTarget=Previous;RefreshLearnedStats();return false;}RefreshMovementBuffs();OnStatsChanged();ForceNetUpdate();return true;
}
void ACelestPlayerState::ApplyForgottenSpellSelection()
{
 const bool Enabled=Skills.ContainsByPredicate([](const auto& S){return S.Number==222&&S.LearnedLevel>0;});
 for(auto& S:Skills)
 {
  const bool Bonus=Enabled&&S.Number==Progress.ForgottenSpellTarget&&S.Number!=222&&S.LearnedLevel>0;
  if(!Bonus&&!S.bHasLevelBonus)continue;
  const auto& Catalog=Bonus?BonusSkillCatalog:BaseSkillCatalog;
  if(const auto* Definition=Catalog.FindByPredicate([&](const auto& V){return V.Number==S.Number;}))
  {const int32 Purchased=S.LearnedLevel;const bool Known=S.bLearnedLevelKnown,Eligible=S.bCanReceiveLevelBonus;S=*Definition;S.LearnedLevel=Purchased;S.bLearnedLevelKnown=Known;S.bHasLevelBonus=Bonus;S.bCanReceiveLevelBonus=Eligible;}
 }
}
