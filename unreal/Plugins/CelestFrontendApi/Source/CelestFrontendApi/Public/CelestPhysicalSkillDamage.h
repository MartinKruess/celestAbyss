#pragma once
#include "CelestPlayerState.h"
#include "CelestSkills.h"
#include "CelestCombatDamage.h"
namespace CelestSkillDamage
{
 inline bool Physical(const ACelestPlayerState* S,const FCelestProjectileRank& Rank,int32 Number,CelestCombat::FDamageParts& Raw)
 {
  if(!S)return false;const auto Mod=S->SkillModifiers(Number);double Cost,Multiplier;
  const bool Mixed=Number==38;
  if(!CelestCombat::BuildAttack({Rank.BaseDamage,Mixed?Rank.MagicalBaseDamage:0},{S->CombatStat(TEXT("physicalAttack")),Mixed?S->CombatStat(TEXT("magicalAttack")):0},{1,Mixed?1.:0.},{S->BuffSkillDamageBonus(Number,true)+Mod.FlatPhysical,Mixed?S->BuffSkillDamageBonus(Number,false)+Mod.FlatMagical:0},Raw)||!S->AttackSkillModifier(Cost,Multiplier))return false;
  Multiplier*=S->TargetPassiveSkillMultiplier(Number);Raw.Physical*=Multiplier*Mod.PhysicalMultiplier;Raw.Magical*=Multiplier*Mod.MagicalMultiplier;return Raw.IsValid()&&Raw.Total()>0;
 }
}
