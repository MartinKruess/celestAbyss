#include "CelestBoundTether.h"
#include "CelestCreature.h"
#include "CelestPlayerState.h"
#include "CelestCombatHit.h"
#include "GameFramework/Controller.h"
#include "Engine/World.h"
#include "TimerManager.h"

bool ACelestCreature::ApplyDebuff(int32 Number,AController* Source,double Seconds,double TickDamage,double AttackSlow,double MovementSlow,bool Stun)
{
    auto* State=Source?Source->GetPlayerState<ACelestPlayerState>():nullptr;
    if(!HasAuthority()||bDead||!State||!State->bCharacterLoaded||Number<1||Debuffs.Num()>64)return false;
    for(double V:{Seconds,TickDamage,AttackSlow,MovementSlow})if(!FMath::IsFinite(V)||V<0||V>1e9)return false;
    if(Seconds<=0||Seconds>86400||AttackSlow>1||MovementSlow>1)return false;
    FCelestDebuffSpec Spec;Spec.Key=TEXT("legacy");Spec.Kind=TickDamage>0?TEXT("dot"):Stun?TEXT("stun"):TEXT("stat");
    if(Number==152){Spec.DamageSchool=TEXT("poison");Spec.Status=TEXT("poison");}
    Spec.Stat=TEXT("attackSpeed");Spec.Value=TickDamage>0?TickDamage:AttackSlow;Spec.Seconds=Seconds;
    if(!ApplyDebuffEffect(Number,State,Source,Spec))return false;
    auto* D=Debuffs.FindByPredicate([&](const auto& V){return V.Number==Number&&V.Key==Spec.Key&&V.Source==State;});
    D->AttackSlow=AttackSlow;D->MovementSlow=MovementSlow;D->bStun=Stun;ForceNetUpdate();return true;
}
bool ACelestCreature::ApplyDebuffEffect(int32 Number,AActor* Source,AController* SourceController,const FCelestDebuffSpec& Spec)
{
    if(bBoss&&(Spec.Kind==TEXT("freeze")||Spec.Kind==TEXT("stun")||Spec.Kind==TEXT("dazed")||Spec.Kind==TEXT("paralysis")))return false;
    if(!HasAuthority()||bDead||!IsValid(Source)||Source->GetWorld()!=GetWorld()||!Spec.IsValid()||CelestCombat::RandomRoll()>=Spec.Chance)return false;
    if(!CelestDebuffs::Apply(Debuffs,Number,Source,SourceController,Spec,CelestDebuffs::Now(this)))return false;
    if(!GetWorldTimerManager().IsTimerActive(DebuffTimer))GetWorldTimerManager().SetTimer(DebuffTimer,this,&ACelestCreature::ProcessDebuffs,.05f,true);
    OnRep_Debuffs();ForceNetUpdate();return true;
}
void ACelestCreature::ProcessDebuffs()
{
    if(!HasAuthority())return;
    if(bDead){Debuffs.Reset();GetWorldTimerManager().ClearTimer(DebuffTimer);OnRep_Debuffs();ForceNetUpdate();return;}
    const double Now=CelestDebuffs::Now(this);
    CelestDebuffs::TrimDependentEffects(Debuffs);
    for(int32 I=0;I<Debuffs.Num();++I)
    {
        // Advance before TakeDamage: a lethal tick may clear the array reentrantly.
        int32 CatchUp=0;
        while(Debuffs.IsValidIndex(I)&&Debuffs[I].DamagePerTick>0&&Debuffs[I].NextTick<=Now+1e-6&&Debuffs[I].NextTick<=Debuffs[I].Until+1e-6&&CatchUp++<64)
        {
            const auto D=Debuffs[I];Debuffs[I].NextTick+=D.Interval;
            if(D.SourceActor&&(!D.Source||D.Source->bCharacterLoaded))
            {
                auto Event=CelestCombat::HitEvent({0,D.DamagePerTick+(D.Source?D.Source->RandomSkillDamageBonus():0)},D.SourceLevel,true);
                Event.HitEffects.DamageSchool=D.DamageSchool;
                TakeDamage(float(Event.Parts.Total()),Event,D.Instigator.Get(),D.SourceActor);
                if(bDead)return;
            }
        }
    }
    const int32 Removed=Debuffs.RemoveAll([=](const auto& D){return D.Until<=Now+1e-6;});
    if(Removed){OnRep_Debuffs();ForceNetUpdate();}
    if(Debuffs.IsEmpty())GetWorldTimerManager().ClearTimer(DebuffTimer);
}
void ACelestCreature::OnRep_Debuffs(){Changed.Broadcast();}
bool ACelestCreature::IsStunned() const
{return CelestDebuffs::Stunned(Debuffs,CelestDebuffs::Now(this));}
double ACelestCreature::GetMovementMultiplier() const
{const double Now=CelestDebuffs::Now(this);double Slow=CelestDebuffs::Reduction(Debuffs,TEXT("movementSpeed"),Now);for(const auto& T:BoundTethers)if(T.IsValid())Slow=FMath::Max(Slow,T->MovementSlow());return IsStunned()||CelestDebuffs::Control(Debuffs,TEXT("root"),Now)?0:1.-Slow;}
double ACelestCreature::GetAttackSpeedMultiplier() const
{return IsStunned()?0:1.-CelestDebuffs::Reduction(Debuffs,TEXT("attackSpeed"),CelestDebuffs::Now(this));}
