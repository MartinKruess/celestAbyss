#include "CelestPlayerState.h"
#include "CelestCharacter.h"
#include "CelestCombatHit.h"
#include "Engine/World.h"
#include "TimerManager.h"

double ACelestPlayerState::CombatStat(FName Key) const
{const double Now=CelestDebuffs::Now(this);const double Protection=UnderworldProtectionLifeId==CombatLifeId&&!bDead&&UnderworldProtectionUntil>Now&&(Key==TEXT("physicalDefense")||Key==TEXT("magicalDefense"))?100:0;double AreaBonus=0;if(Key==TEXT("magicalAttack"))for(const auto& P:AreaMagicalAttackBonuses)if(P.Key.IsValid())AreaBonus=FMath::Max(AreaBonus,P.Value);return (Stats.Get(Key)+Protection+AreaBonus)*(1.-CelestDebuffs::Reduction(Debuffs,Key,Now));}
bool ACelestPlayerState::IsStunned() const
{return CelestDebuffs::Stunned(Debuffs,CelestDebuffs::Now(this));}
bool ACelestPlayerState::IsRooted() const
{return IsStunned()||CelestDebuffs::Control(Debuffs,TEXT("root"),CelestDebuffs::Now(this));}
bool ACelestPlayerState::IsSilenced() const
{return CelestDebuffs::Control(Debuffs,TEXT("spellSuppression"),CelestDebuffs::Now(this));}
double ACelestPlayerState::DebuffMovementMultiplier() const
{return IsRooted()?0:1.-CelestDebuffs::Reduction(Debuffs,TEXT("movementSpeed"),CelestDebuffs::Now(this));}
double ACelestPlayerState::DebuffAttackMultiplier() const
{return IsStunned()?0:1.-CelestDebuffs::Reduction(Debuffs,TEXT("attackSpeed"),CelestDebuffs::Now(this));}
bool ACelestPlayerState::CanUseSkill(const FCelestSkillSummary& Skill) const
{
    if(IsStunned()||CelestDebuffs::Control(Debuffs,TEXT("taunt"),CelestDebuffs::Now(this)))return false;
    if(!IsSilenced())return true;
    return !Skill.bMagicalAction&&(Skill.ProjectileRanks.IsEmpty()||Skill.ProjectileRanks[0].bPhysicalDirect||!Skill.ProjectileRanks[0].ArrowWaves.IsEmpty());
}
bool ACelestPlayerState::ApplyDebuffEffect(int32 Number,AActor* Source,AController* SourceController,const FCelestDebuffSpec& Spec)
{
    if(!HasAuthority()||!bCharacterLoaded||bDead||Health.Current<=0||!IsValid(Source)||Source->GetWorld()!=GetWorld()
        ||!Spec.IsValid()||CelestCombat::RandomRoll()>=Spec.Chance)return false;
    if(!Spec.Status.IsNone()&&ShouldResistStatus(Spec.Status,CelestCombat::RandomRoll()))return false;
    if(!CelestDebuffs::Apply(Debuffs,Number,Source,SourceController,Spec,CelestDebuffs::Now(this)))return false;
    BreakStealth();
    if(!GetWorldTimerManager().IsTimerActive(DebuffTimer))GetWorldTimerManager().SetTimer(DebuffTimer,this,&ACelestPlayerState::ProcessDebuffs,.05f,true);
    if(auto* C=Cast<ACelestCharacter>(GetPawn()))C->EnforceDebuffControls();
    OnStatsChanged();ForceNetUpdate();return true;
}
void ACelestPlayerState::ProcessDebuffs()
{
    if(!HasAuthority())return;
    if(!bCharacterLoaded||bDead||Health.Current<=0){ClearDebuffs();return;}
    const double Now=CelestDebuffs::Now(this);
    CelestDebuffs::TrimDependentEffects(Debuffs);
    for(int32 I=0;I<Debuffs.Num();++I)
    {
        int32 CatchUp=0;
        while(Debuffs.IsValidIndex(I)&&Debuffs[I].DamagePerTick>0&&Debuffs[I].NextTick<=Now+1e-6&&Debuffs[I].NextTick<=Debuffs[I].Until+1e-6&&CatchUp++<64)
        {
            const auto D=Debuffs[I];Debuffs[I].NextTick+=D.Interval;
            if(D.SourceActor&&(!D.Source||D.Source->bCharacterLoaded))
            {
                CelestCombat::FHitRules Rules;Rules.bPeriodic=true;
                ReceiveCombatHit({0,D.DamagePerTick+(D.Source?D.Source->RandomSkillDamageBonus():0)},D.SourceLevel,{},Rules,D.Number,{},D.SourceActor,D.Instigator.Get(),D.DamageSchool);
                if(bDead)return;
            }
        }
    }
    if(Debuffs.RemoveAll([=](const auto& D){return D.Until<=Now+1e-6;})){OnStatsChanged();ForceNetUpdate();}
    if(Debuffs.IsEmpty())GetWorldTimerManager().ClearTimer(DebuffTimer);
}
void ACelestPlayerState::ClearDebuffs()
{Debuffs.Reset();GetWorldTimerManager().ClearTimer(DebuffTimer);OnStatsChanged();ForceNetUpdate();}

AActor* ACelestPlayerState::ForcedAttackTarget() const
{
 const double Now=GetWorld()->GetTimeSeconds();const FCelestCreatureDebuff* Last=nullptr;
 for(const auto& D:Debuffs)if(D.Kind==TEXT("taunt")&&D.Until>Now&&D.SourceActor&&(!Last||D.Until>=Last->Until))
 {if(D.Source&&(!D.Source->bCharacterLoaded||D.Source->bDead||D.Source->Health.Current<=0))continue;Last=&D;}
 if(!Last)return nullptr;if(Last->Source)return Last->Source->GetPawn();return Last->SourceActor;
}
