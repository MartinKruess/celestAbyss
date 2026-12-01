#include "CelestPlayerState.h"
#include "CelestCharacter.h"
#include "CelestPlayerController.h"
#include "CelestGameMode.h"
#include "Engine/World.h"
#include "TimerManager.h"

void ACelestPlayerState::EnterDeath()
{
    if(!HasAuthority()||!bCharacterLoaded||bDead||Health.Current>0)return;
    // Fence before callbacks, saving or recalculation. Rejoining never calls this.
    ++CombatLifeId;bDead=true;Progress.bDead=true;Health.Current=0;ClearDebuffs();
    TargetPassiveActions.Reset();ElementalAttackCount=0;
    GetWorldTimerManager().ClearTimer(PassiveDrainTimer);PassiveDrainRank=0;NextPassiveDrainAt=0;
    Progress.HighestLevel=FMath::Max(Progress.HighestLevel,Progress.Level);
    int64 Needed=Profile.ExperienceToNext.FindRef(Progress.Level);
    if(Needed<=0&&Progress.Level==Profile.MaximumLevel)Needed=Profile.ExperienceToNext.FindRef(Progress.Level-1);
    if(Needed<=0)Needed=Profile.NeededExperience;
    const int64 Penalty=FMath::Max<int64>(0,Needed/200); // Exact 0.5%, whole XP rounded down.
    int64 Remaining=Penalty,Xp=Progress.Experience;int32 Level=Progress.Level;
    while(Remaining>Xp&&Level>Profile.BaseLevel)
    {
        const int64 Previous=Profile.ExperienceToNext.FindRef(Level-1);
        if(Previous<=0)break;
        Remaining-=Xp;--Level;Xp=Previous;
    }
    DeathExperienceLost=Penalty-FMath::Max<int64>(0,Remaining-Xp);
    Progress.Experience=FMath::Max<int64>(0,Xp-Remaining);Progress.Level=Level;Character.Level=Level;
    ActiveBuffs.Reset();Progress.ActiveBuffs.Reset();MovementBuffPoints=0;MovementBuffFraction=0;
    SyncLightmageWardVisuals();
    GetWorldTimerManager().ClearTimer(BuffExpiryTimer);Sources.Remove(TEXT("active.buffs"));SourceKinds.Remove(TEXT("active.buffs"));
    GetWorldTimerManager().ClearTimer(HealthRecoveryTimer);bHealthRegenerationPaused=false;
    Recalculate();Health.Current=0;
    DeathScreenAt=GetWorld()->GetTimeSeconds()+1.4+.5;
    if(auto* Pawn=Cast<ACelestCharacter>(GetPawn()))Pawn->ApplyDeathState();
    OnStatsChanged();ForceNetUpdate();
    if(auto* PC=Cast<ACelestPlayerController>(GetOwner()))
        if(auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>())Mode->SaveLifecycle(PC);
}
bool ACelestPlayerState::ReviveAtCheckpoint()
{
    if(!HasAuthority()||!bCharacterLoaded||!bDead||GetWorld()->GetTimeSeconds()<DeathScreenAt)return false;
    bDead=false;Progress.bDead=false;DeathScreenAt=0;DeathExperienceLost=0;
    RefreshPermanentPassives();
    Health.Current=Health.Maximum;Stamina.Current=Stamina.Maximum;StaminaRecoveryDelay=0;
    bHealthRegenerationPaused=false;GetWorldTimerManager().ClearTimer(HealthRecoveryTimer);
    if(auto* Pawn=Cast<ACelestCharacter>(GetPawn()))Pawn->ApplyDeathState();
    OnStatsChanged();ForceNetUpdate();return true;
}
