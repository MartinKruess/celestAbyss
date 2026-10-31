#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestCombatHit.h"
#include "Engine/World.h"

namespace
{
bool ProcRank(const ACelestPlayerState* S,int32 Number,FCelestTargetProcRank& Out)
{
    const auto* Skill=S->Skills.FindByPredicate([=](const auto& V){return V.Number==Number;});
    if(!Skill||Skill->Type!=TEXT("passive")||!Skill->bLearnedLevelKnown||Skill->LearnedLevel<1||!Skill->TargetProcRanks.IsValidIndex(Skill->LearnedLevel-1))return false;
    Out=Skill->TargetProcRanks[Skill->LearnedLevel-1];return true;
}
}
uint64 ACelestPlayerState::BeginTargetPassiveAction(int32 Number)
{
    if(!HasAuthority()||!bCharacterLoaded||bDead||Health.Current<=0)return 0;
    OnOwnAttackCommitted(Number);
    FTargetPassiveAction A;A.SkillNumber=Number;A.Created=GetWorld()->GetTimeSeconds();
    if(const auto* Skill=Skills.FindByPredicate([=](const auto& V){return V.Number==Number;})){A.bIce=Skill->bIceAttack;A.bElectric=Skill->bElectricAttack;}
    A.BasicDamageMultiplier=Number==0?BasicAttackDamageMultiplier():1;
    A.ExtraFreezeChance=A.bIce?PermafrostFreezeChance():0;
    if(const auto* D=Skills.FindByPredicate([=](const auto& V){return V.Number==Number;}))
        if(D->ProjectileRanks.IsValidIndex(D->LearnedLevel-1)&&D->ProjectileRanks[D->LearnedLevel-1].bStatusOnly)A.bCanTriggerSuccessfulProc=false;
    const auto* Passion=Skills.FindByPredicate([](const auto& V){return V.Number==257;});
    const bool HasSuccessfulProc=Passion&&Passion->bLearnedLevelKnown&&Passion->LearnedLevel>0&&Passion->SuccessfulAttackRanks.IsValidIndex(Passion->LearnedLevel-1)&&A.bCanTriggerSuccessfulProc;
    if(Number==0)for(const auto& B:ActiveBuffs)if(B.Number==257&&B.Until>A.Created&&Passion&&Passion->MovementBuffRanks.IsValidIndex(B.Level-1))
    {A.BasicMagicDamage=Passion->MovementBuffRanks[B.Level-1].SuccessfulBasicMagicDamage;A.BasicManaGain=Passion->MovementBuffRanks[B.Level-1].SuccessfulBasicManaGain;}
    const bool Elemental=ProcRank(this,32,A.Elemental),Frost=A.bIce&&ProcRank(this,54,A.Frostburn),Electric=A.bElectric&&ProcRank(this,84,A.Paralysis);
    if(!Elemental&&!Frost&&!Electric&&A.ExtraFreezeChance<=0&&!HasSuccessfulProc&&A.BasicMagicDamage<=0&&A.BasicManaGain<=0&&A.BasicDamageMultiplier==1)return 0;
    if(Elemental){ElementalAttackCount=(ElementalAttackCount+1)%FMath::Max(1,A.Elemental.EveryAttackActions);A.bElementalEligible=ElementalAttackCount==0&&SkillCooldownRemaining(32,A.Created)<=0;}
    A.bParalysisEligible=Electric&&SkillCooldownRemaining(84,A.Created)<=0;
    for(auto It=TargetPassiveActions.CreateIterator();It;++It)if(It.Value().Created<A.Created-120)It.RemoveCurrent();
    if(TargetPassiveActions.Num()>=128){uint64 Oldest=0;double Time=MAX_dbl;for(const auto& P:TargetPassiveActions)if(P.Value.Created<Time){Time=P.Value.Created;Oldest=P.Key;}TargetPassiveActions.Remove(Oldest);}
    if(++NextTargetPassiveActionId==0)++NextTargetPassiveActionId;
    TargetPassiveActions.Add(NextTargetPassiveActionId,MoveTemp(A));return NextTargetPassiveActionId;
}
double ACelestPlayerState::TargetPassiveSkillMultiplier(int32 Number) const
{
    const auto* Skill=Skills.FindByPredicate([=](const auto& V){return V.Number==Number;});FCelestTargetProcRank R;
    return Skill&&Skill->bIceAttack&&ProcRank(this,54,R)?1.+R.IceDamageFraction:1.;
}
void ACelestPlayerState::PrepareTargetPassiveHit(uint64 Id,ACelestCreature* Target,FCelestDamageEvent& Event)
{
    if(!HasAuthority()||!bCharacterLoaded||bDead||!IsValid(Target)||Target->GetWorld()!=GetWorld())return;
    const auto* A=TargetPassiveActions.Find(Id);
    if(!A||A->SkillNumber!=Event.SkillNumber||Event.bPeriodic||Event.bReplay)return;
    if(A->SkillNumber==0&&!Event.bActionBonusPrepared&&Event.bHasDamageParts)
    {Event.Parts.Physical*=A->BasicDamageMultiplier;Event.Parts.Magical*=A->BasicDamageMultiplier;if(!A->bBasicBonusDelivered)Event.Parts.Magical+=A->BasicMagicDamage;Event.bActionBonusPrepared=true;}
    if(!A->bIce||Target->bBoss||A->LandedTargets.Contains(Target))return;
    auto* Freeze=Event.Debuffs.FindByPredicate([](const auto& E){return E.Kind==TEXT("freeze");});
    if(A->Frostburn.Chance<=0&&(!Freeze||A->ExtraFreezeChance<=0))return;
    if(Event.Debuffs.Num()+(Freeze?1:2)>16)return;
    if(!Freeze){FCelestDebuffSpec E;E.Key=TEXT("frostburn-freeze");E.Kind=TEXT("freeze");E.Value=1;E.Seconds=A->Frostburn.DurationSeconds;E.Chance=0;E.SourceSkillOverride=54;Event.Debuffs.Add(E);Freeze=&Event.Debuffs.Last();}
    Freeze->Chance=FMath::Min(1.,Freeze->Chance+A->Frostburn.Chance+A->ExtraFreezeChance);
    if(Freeze->Group.IsNone())Freeze->Group=Freeze->Key;
    if(A->Frostburn.Chance<=0)return;
    FCelestDebuffSpec Dot;Dot.DamageSchool=TEXT("ice");Dot.Key=TEXT("frostburn-periodic-damage");Dot.Kind=TEXT("dot");Dot.Group=Freeze->Key;Dot.SourceSkillOverride=54;
    Dot.Value=A->Frostburn.TickDamage;Dot.Seconds=FMath::Min(A->Frostburn.DurationSeconds,Freeze->Seconds);Dot.Interval=A->Frostburn.TickSeconds;Dot.FirstTick=Dot.Interval;
    Event.Debuffs.Add(Dot);
}
void ACelestPlayerState::OnTargetPassiveHit(uint64 Id,ACelestCreature* Target,AController* Controller,int32 Number)
{
    if(!HasAuthority()||!bCharacterLoaded||bDead||!IsValid(Target)||Target->GetWorld()!=GetWorld())return;
    auto* A=TargetPassiveActions.Find(Id);if(!A||A->SkillNumber!=Number||A->LandedTargets.Contains(Target)||A->LandedTargets.Num()>=128)return;
    A->LandedTargets.Add(Target);const double Now=GetWorld()->GetTimeSeconds();
    if(Number==0&&!A->bBasicBonusDelivered){A->bBasicBonusDelivered=true;if(A->BasicManaGain>0)RestoreMana(A->BasicManaGain);}
    if(!A->bSuccessfulProcChecked&&A->bCanTriggerSuccessfulProc)
    {
        A->bSuccessfulProcChecked=true;
        const auto* P=Skills.FindByPredicate([](const auto& V){return V.Number==257;});
        if(P&&P->bLearnedLevelKnown&&P->LearnedLevel>0&&P->SuccessfulAttackRanks.IsValidIndex(P->LearnedLevel-1)&&P->MovementBuffRanks.IsValidIndex(P->LearnedLevel-1)&&SkillCooldownRemaining(257,Now)<=0&&!IsToggleActive(257))
        {
            const auto R=P->SuccessfulAttackRanks[P->LearnedLevel-1];const auto B=P->MovementBuffRanks[P->LearnedLevel-1];
            if(Mana.bReady&&Mana.Maximum>0&&Mana.Current<Mana.Maximum*R.ManaBelowFraction&&CelestCombat::RandomRoll()<R.Chance&&ActivateMovementBuff(257,P->LearnedLevel,B.DurationSeconds))
            {FCelestSkillCooldown CD;CD.Number=257;CD.Duration=EffectiveSkillCooldown(B.CooldownSeconds,257);CD.Until=Now+CD.Duration;SkillCooldowns.RemoveAll([=](const auto& C){return C.Number==257||C.Until<=Now;});SkillCooldowns.Add(CD);}
        }
    }
    auto StartCooldown=[&](int32 N,double Seconds){SkillCooldowns.RemoveAll([=](const auto& C){return C.Number==N||C.Until<=Now;});FCelestSkillCooldown C;C.Number=N;C.Duration=EffectiveSkillCooldown(Seconds);C.Until=Now+C.Duration;SkillCooldowns.Add(C);};
    if(A->bElementalEligible&&!A->bElementalRolled)
    {
        A->bElementalRolled=true;
        if(SkillCooldownRemaining(32,Now)<=0&&CelestCombat::RandomRoll()<A->Elemental.Chance)
        {
            const auto* Definition=Skills.FindByPredicate([](const auto& S){return S.Number==32;});
            if(Definition&&ActivateMovementBuff(32,Definition->LearnedLevel,A->Elemental.DurationSeconds))
            {A->bElementalSuccess=true;StartCooldown(32,A->Elemental.CooldownSeconds);}
        }
    }
    if(A->bElementalSuccess&&Target->IsAlive())
    {FCelestDebuffSpec E;E.Key=TEXT("enemy-magic-defense");E.Kind=TEXT("stat");E.Stat=TEXT("magicalDefense");E.Value=A->Elemental.DefenseReduction;E.Seconds=A->Elemental.DurationSeconds;Target->ApplyDebuffEffect(32,this,Controller,E);}
    if(A->bParalysisEligible&&Target->IsAlive()&&!Target->bBoss&&(A->bParalysisTriggered||SkillCooldownRemaining(84,Now)<=0)&&CelestCombat::RandomRoll()<A->Paralysis.Chance)
    {
        FCelestDebuffSpec E;E.Key=TEXT("electric-paralysis");E.Kind=TEXT("paralysis");E.Value=1;E.Seconds=A->Paralysis.DurationSeconds;
        if(Target->ApplyDebuffEffect(84,this,Controller,E)&&!A->bParalysisTriggered){A->bParalysisTriggered=true;StartCooldown(84,A->Paralysis.CooldownSeconds);}
    }
    OnStatsChanged();ForceNetUpdate();
}
