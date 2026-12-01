#include "CelestPlayerState.h"
#include "CelestClassIdentity.h"
#include "CelestCooldownPersistence.h"
#include "CelestLevelUpVisual.h"
#include "GameFramework/PlayerController.h"
#include "CelestStamina.h"
#include "CelestCombatDamage.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "CelestCharacter.h"
#include "CelestPlayerController.h"
#include "CelestGameMode.h"
void ACelestPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACelestPlayerState, Character);
    DOREPLIFETIME(ACelestPlayerState,bDead);
    DOREPLIFETIME_CONDITION(ACelestPlayerState,DeathScreenAt,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ACelestPlayerState,DeathExperienceLost,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ACelestPlayerState, Progress, COND_OwnerOnly);
    DOREPLIFETIME(ACelestPlayerState, bCharacterLoaded);
    DOREPLIFETIME_CONDITION(ACelestPlayerState, Stats, COND_OwnerOnly);
    DOREPLIFETIME(ACelestPlayerState, Health);
    DOREPLIFETIME_CONDITION(ACelestPlayerState, Mana, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ACelestPlayerState, Stamina, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ACelestPlayerState, Skills, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ACelestPlayerState, SkillCooldowns, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ACelestPlayerState, LightSwordBuffUntil, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ACelestPlayerState, ActiveBuffs, COND_OwnerOnly);
    DOREPLIFETIME(ACelestPlayerState, Debuffs);
    DOREPLIFETIME(ACelestPlayerState,StealthActiveUntil);
    DOREPLIFETIME(ACelestPlayerState,StealthFullAt);
    DOREPLIFETIME(ACelestPlayerState,StealthRevealEnd);
    DOREPLIFETIME(ACelestPlayerState,StealthWarmup);
    DOREPLIFETIME(ACelestPlayerState, MovementBuffPoints);
    DOREPLIFETIME(ACelestPlayerState, MovementBuffFraction);
    DOREPLIFETIME_CONDITION(ACelestPlayerState, bSkillsLoaded, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ACelestPlayerState, SkillCatalogCount, COND_OwnerOnly);
}
void ACelestPlayerState::OnStatsChanged() { StatsChanged.Broadcast(); }
void ACelestPlayerState::Load(const FCelestAdmission& Admission)
{
    LightSwordFieldEnds.Reset();
    LightSwordBuffUntil = 0.;
    ++CombatLifeId;
    if (!HasAuthority()) return;
    GetWorldTimerManager().ClearTimer(StealthTimer);bStealthWasHidden=false;StealthActiveUntil=StealthFullAt=StealthRevealEnd=StealthWarmup=0;
    ClearDebuffs();
    UnbrokenCooldownUntil=GetWorld()->GetTimeSeconds()+Admission.State.UnbrokenCooldownRemaining;
    Character = Admission.Character; Progress = Admission.State; Profile = Admission.StatProfile;
    for (auto& Pet : Progress.Companions)
        Pet.ExperienceToNext=Profile.ExperienceToNext.FindRef(Pet.Level);
    Progress.HighestLevel=FMath::Max(Progress.HighestLevel,Progress.Level);
    Progress.HighestLevel=FMath::Max(Progress.HighestLevel,Progress.CompletedSkillQuests.Contains(TEXT("specialization"))?40:Progress.CompletedSkillQuests.Contains(TEXT("foundation"))?10:1);
    Character.ClassKey=CelestClasses::LineageKey(Character.ClassKey);
    Character.bAdvancedClass=CelestClasses::IsAdvanced(Progress.HighestLevel,Progress.CompletedSkillQuests);
    bDead=Progress.bDead||(Progress.bHasVitals&&Progress.CurrentHealth<=0);
    Progress.bDead=bDead;DeathScreenAt=0;DeathExperienceLost=0;
    ActiveBuffs.Reset();MovementBuffPoints=0;MovementBuffFraction=0;GetWorldTimerManager().ClearTimer(BuffExpiryTimer);
    SyncLightmageWardVisuals();
    GetWorldTimerManager().ClearTimer(PassiveDrainTimer);PassiveDrainRank=0;NextPassiveDrainAt=0;
    TargetPassiveActions.Reset();ElementalAttackCount=0;
    Sources.Empty(); SourceKinds.Empty(); Health = {}; Mana = {}; Stamina = {}; StaminaRecoveryDelay=0; SkillCooldowns.Reset();
    GetWorldTimerManager().ClearTimer(HealthRecoveryTimer); bHealthRegenerationPaused=false;
    SkillCooldowns=CelestCooldowns::Restore(Admission.State.SavedSkillCooldowns,GetWorld()->GetTimeSeconds(),CelestCooldowns::UtcSeconds());
    BaseSkillCatalog=Admission.Skills;BonusSkillCatalog=Admission.BonusSkills;
    Skills.Empty(); PendingSkills=Admission.Skills; RevealSkills(); bSkillsLoaded = true;
    bCharacterLoaded = true;
    // Build the complete available stat sources before clamping persisted vitals.
    // Refreshing passives during play still preserves current values and never heals.
    if (!RefreshLearnedStats()) { Deactivate(); return; }
    if(!bDead)for(const auto& B:Admission.State.ActiveBuffs)if(B.Number!=157)ActivateMovementBuff(B.Number,B.Level,B.RemainingSeconds,true,&B);
    Health = CelestStats::ClampVital(Progress.bHasVitals ? Progress.CurrentHealth : Health.Maximum, Health.Maximum);
    if(bDead)Health.Current=0;
    Mana = CelestStats::ClampVital(Progress.bHasVitals ? Progress.CurrentMana : Mana.Maximum, Mana.Maximum);
    SetPlayerName(Character.CharacterName); OnStatsChanged(); ForceNetUpdate();
    GetWorldTimerManager().ClearTimer(RegenerationTimer);
    if (Profile.RegenerationIntervalSeconds>0)
        GetWorldTimerManager().SetTimer(RegenerationTimer,this,&ACelestPlayerState::RegenerateVitals,Profile.RegenerationIntervalSeconds,true);
}
void ACelestPlayerState::EndPlay(const EEndPlayReason::Type Reason)
{ GetWorldTimerManager().ClearTimer(StealthTimer);GetWorldTimerManager().ClearTimer(PassiveDrainTimer); GetWorldTimerManager().ClearTimer(DebuffTimer); GetWorldTimerManager().ClearTimer(BuffExpiryTimer); GetWorldTimerManager().ClearTimer(RegenerationTimer); GetWorldTimerManager().ClearTimer(HealthRecoveryTimer); Super::EndPlay(Reason); }
void ACelestPlayerState::Deactivate()
{
    LightSwordFieldEnds.Reset();
    LightSwordBuffUntil = 0.;
    ++CombatLifeId;
    if (!HasAuthority()) return;
    GetWorldTimerManager().ClearTimer(StealthTimer);bStealthWasHidden=false;StealthActiveUntil=StealthFullAt=StealthRevealEnd=StealthWarmup=0;
    ClearDebuffs();
    bCharacterLoaded=false; SkillCooldowns.Reset();
    TargetPassiveActions.Reset();ElementalAttackCount=0;
    GetWorldTimerManager().ClearTimer(PassiveDrainTimer);PassiveDrainRank=0;NextPassiveDrainAt=0;
    ActiveBuffs.Reset();MovementBuffPoints=0;MovementBuffFraction=0;GetWorldTimerManager().ClearTimer(BuffExpiryTimer);
    SyncLightmageWardVisuals();
    GetWorldTimerManager().ClearTimer(RegenerationTimer); GetWorldTimerManager().ClearTimer(HealthRecoveryTimer);
    ForceNetUpdate();
}
void ACelestPlayerState::ResumeHealthRegeneration() { bHealthRegenerationPaused=false; }
bool ACelestPlayerState::RefreshLearnedStats()
{
    if (!HasAuthority() || !bCharacterLoaded) return false;
    ApplyForgottenSpellSelection();
    RefreshModifiedSkillNames();
    TArray<FCelestStatBonus> Bonuses;
    for (const auto& Skill:Skills) if (Skill.Type==TEXT("passive") && Skill.bLearnedLevelKnown && Skill.LearnedLevel>0)
        for (const auto& Column:Skill.PassiveStats) if (Column.Values.IsValidIndex(Skill.LearnedLevel-1))
        { FCelestStatBonus B; B.Key=Column.Key; B.Amount=Column.Values[Skill.LearnedLevel-1]; B.bFraction=Column.bFraction; B.SourceAttribute=Column.SourceAttribute; Bonuses.Add(B); }
    Sources.Add(TEXT("learned.passives"),MoveTemp(Bonuses)); SourceKinds.Add(TEXT("learned.passives"),ECelestBonusSource::Passive);
    return Recalculate()&&RefreshPermanentPassives();
}
void ACelestPlayerState::RegenerateVitals()
{
    if (!HasAuthority() || !bCharacterLoaded || !Health.bReady || !Mana.bReady || Health.Current<=0) return;
    const double HP=bHealthRegenerationPaused?Health.Current:FMath::Min(Health.Maximum,Health.Current+FMath::Max(0.,Stats.Get(TEXT("healthRegen"))));
    const double MP=FMath::Min(Mana.Maximum,Mana.Current+FMath::Max(0.,Stats.Get(TEXT("manaRegen"))));
    const double BeforeHP=Health.Current,BeforeMP=Mana.Current;
    Health.Current=HP;Mana.Current=MP;const bool ToggleChanged=ProcessToggleManaDrains();
    if(HP==BeforeHP&&Mana.Current==BeforeMP&&!ToggleChanged)return;
    OnStatsChanged();ForceNetUpdate();
}
bool ACelestPlayerState::Recalculate()
{
    FCelestStatsSnapshot New;
    if (!CelestStats::Calculate(Profile, Progress.Level, Sources, New)) return false;
    New.Revision = Stats.Revision + 1; Stats = MoveTemp(New);
    Health = CelestStats::ClampVital(Health.bReady ? Health.Current : Stats.Get(TEXT("maxHealth")), Stats.Get(TEXT("maxHealth")));
    Mana = CelestStats::ClampVital(Mana.bReady ? Mana.Current : Stats.Get(TEXT("maxMana")), Stats.Get(TEXT("maxMana")));
    const double MaximumStamina=FMath::Max(.01,Stats.Get(TEXT("maxStamina")));
    Stamina=CelestStats::ClampVital(Stamina.bReady?Stamina.Current:MaximumStamina,MaximumStamina);
    OnStatsChanged(); ForceNetUpdate(); return true;
}
bool ACelestPlayerState::SpendJumpStamina()
{
    if(!HasAuthority() || !bCharacterLoaded || Health.Current<=0 || !Stamina.bReady) return false;
    FCelestStaminaPool Pool{Stamina.Current,Stamina.Maximum,StaminaRecoveryDelay};
    if(!Pool.Jump()) return false;
    Stamina.Current=Pool.Current; StaminaRecoveryDelay=Pool.RecoveryDelay; OnStatsChanged(); ForceNetUpdate(); return true;
}
void ACelestPlayerState::AdvanceStamina(double Seconds,bool Running,bool Airborne)
{
    if(!HasAuthority() || !bCharacterLoaded || Health.Current<=0 || !Stamina.bReady) return;
    FCelestStaminaPool Pool{Stamina.Current,Stamina.Maximum,StaminaRecoveryDelay};
    Pool.Advance(Seconds,Running,Airborne); StaminaRecoveryDelay=Pool.RecoveryDelay;
    if(FMath::IsNearlyEqual(Stamina.Current,Pool.Current,1e-9)) return;
    Stamina.Current=Pool.Current; StaminaNotifySeconds+=Seconds;
    if(StaminaNotifySeconds>=.1) { StaminaNotifySeconds=0; OnStatsChanged(); ForceNetUpdate(); }
}
FCelestPlayState ACelestPlayerState::Snapshot() const
{
    // A save exactly at phase expiry must not omit the buff while retaining a living character.
    if(HasAuthority()&&!bDead&&ActiveBuffs.ContainsByPredicate([this](const auto& B){return B.Number==177&&B.Until<=GetWorld()->GetTimeSeconds();}))const_cast<ACelestPlayerState*>(this)->RefreshMovementBuffs();
    auto Result = Progress; Result.bHasVitals = Health.bReady && Mana.bReady;
    Result.ActiveBuffs.Reset();
    const double Now=GetWorld()->GetTimeSeconds();
    Result.SavedSkillCooldowns=CelestCooldowns::Save(SkillCooldowns,Now,CelestCooldowns::UtcSeconds());
    Result.UnbrokenCooldownRemaining=FMath::Max(0.,UnbrokenCooldownUntil-Now);
    for(const auto& B:ActiveBuffs)if(B.Until>Now&&B.Number!=157)
    {auto Saved=B;if(B.Number==188){Saved.StealthDelayRemaining=FMath::Max(0.,B.StealthReadyAt-Now);Saved.StealthRevealRemaining=FMath::Min(B.Until-Now,FMath::Max(0.,B.StealthRevealUntil-Now));}Saved.RemainingSeconds=(B.Number==240||B.Number==158)?0:FMath::Min(86400.,B.Until-Now);Saved.Until=0;Result.ActiveBuffs.Add(Saved);}
    Result.CurrentHealth = Health.Current; Result.CurrentMana = Mana.Current; return Result;
}
void ACelestPlayerState::SetLightSwordBuffEnd(FName Source, double Until)
{
    if (Until > 0.) LightSwordFieldEnds.Add(Source, Until);
    else LightSwordFieldEnds.Remove(Source);
    double Latest = 0.;
    for (const auto& Entry : LightSwordFieldEnds)
        Latest = FMath::Max(Latest, Entry.Value);
    if (LightSwordBuffUntil != Latest)
    {
        LightSwordBuffUntil = Latest;
        OnStatsChanged();
        ForceNetUpdate();
    }
}

bool ACelestPlayerState::SetStatSource(FName ID, ECelestBonusSource Kind, const TArray<FCelestStatBonus>& Bonuses)
{
    if (!HasAuthority() || !bCharacterLoaded || ID.IsNone() || Bonuses.Num() > 64 || (!Sources.Contains(ID) && Sources.Num() >= 256)) return false;
    auto Proposed = Sources; Proposed.Add(ID, Bonuses);
    FCelestStatsSnapshot Test; if (!CelestStats::Calculate(Profile, Progress.Level, Proposed, Test)) return false;
    Sources = MoveTemp(Proposed); SourceKinds.Add(ID, Kind); return Recalculate();
}
void ACelestPlayerState::RemoveStatSource(FName ID)
{ if (HasAuthority() && Sources.Remove(ID)) { SourceKinds.Remove(ID); Recalculate(); } }
double ACelestPlayerState::ReceiveCombatHit(const CelestCombat::FDamageParts& Raw,int32 AttackerLevel,
    const CelestCombat::FRatings& Attacker,const CelestCombat::FHitRules& Rules,int32 SkillNumber,
    const TArray<FCelestDebuffSpec>& Effects,AActor* Source,AController* SourceController,FName DamageSchool)
{
    if(!HasAuthority()||!bCharacterLoaded||!Health.bReady||Health.Current<=0)return 0;
    CelestCombat::FDefenseProfile Defense;Defense.Armor=CelestCombat::EArmorRule::Player;
    Defense.Physical=CombatStat(TEXT("physicalDefense"));Defense.Magical=CombatStat(TEXT("magicalDefense"));
    Defense.Reduction=FMath::Clamp(CelestDebuffs::Reduction(Debuffs,TEXT("damageReduction"),GetWorld()->GetTimeSeconds())+IncomingBuffDamageReduction(),0.,1.);
    CelestCombat::FDamageParts Result;CelestCombat::FHitOutcome Outcome;
    auto Incoming=Raw;
    const double SchoolMultiplier=1.-SchoolDamageReduction(DamageSchool);Incoming.Physical*=SchoolMultiplier;Incoming.Magical*=SchoolMultiplier;
    const double Now = GetWorld()->GetTimeSeconds();
    if (Incoming.Magical > 0. && ActiveBuffs.ContainsByPredicate([Now](const auto& Buff)
        { return Buff.Number == 228 && Buff.Until > Now; }))
        Incoming.Magical *= .80;
    if(DamageSchool==TEXT("light"))Incoming.Magical*=1.+CelestDebuffs::Reduction(Debuffs,TEXT("lightVulnerability"),CelestDebuffs::Now(this));
    if(!CelestCombat::ResolveAttack(Incoming,AttackerLevel,Attacker,CelestCombat::PlayerRatings(Stats),Rules,Defense,Result,Outcome,
        CelestCombat::RandomRoll(),CelestCombat::RandomRoll(),CelestCombat::RandomRoll()))return 0;
    if(!Outcome.bMissed&&Raw.Total()>0)BreakStealth();
    if(Result.Total()<=0)return 0;
    const double Damage=AbsorbShieldDamage(Result.Total());const double Applied=FMath::Min(Health.Current,Damage);ChangeHealth(-Damage,Outcome.bCritical);
    if(Applied>0&&!bDead&&Outcome.bCritical)TriggerReceivedCriticalPassives(CelestCombat::RandomRoll());
    if(!bDead&&Source&&Applied>0)CelestDebuffs::ApplyHitEffects(this,Source,SourceController,SkillNumber,Effects);
    return Applied;
}
double ACelestPlayerState::ReceiveCombatDamage(double RawDamage,int32 AttackerLevel,ECelestDamageType DamageType)
{
    if(DamageType!=ECelestDamageType::Physical&&DamageType!=ECelestDamageType::Magical)return 0;
    CelestCombat::FRatings Attacker;Attacker.BaseHitChance=.90;
    return ReceiveCombatHit(DamageType==ECelestDamageType::Physical?CelestCombat::FDamageParts{RawDamage,0}:CelestCombat::FDamageParts{0,RawDamage},AttackerLevel,Attacker);
}
void ACelestPlayerState::ChangeHealth(double Amount,bool bCritical)
{
    if (!HasAuthority() || !bCharacterLoaded || !FMath::IsFinite(Amount) || FMath::Abs(Amount) > 1e12) return;
    if(Amount<0 && Health.Current>0)
    {
        BreakStealth();
        bHealthRegenerationPaused=true;
        GetWorldTimerManager().SetTimer(HealthRecoveryTimer,this,&ACelestPlayerState::ResumeHealthRegeneration,3.f,false);
    }
    if(bDead)return;
    const double BeforeDamage=Health.Current;
    Health = CelestStats::ClampVital(Health.Current + Amount, Health.Maximum);
    if(Health.Current<BeforeDamage)
        if(auto* PC=Cast<ACelestPlayerController>(GetOwner()))
            if(APawn* DamagePawn=PC->GetPawn())PC->ClientDamageNumber(DamagePawn,DamagePawn->GetActorLocation()+FVector(0,0,80),BeforeDamage-Health.Current,false,true,bCritical);
    if(Health.Current>BeforeDamage)
        if(auto* PC=Cast<ACelestPlayerController>(GetOwner()))
            if(APawn* HealingPawn=PC->GetPawn())PC->ClientDamageNumber(HealingPawn,HealingPawn->GetActorLocation()+FVector(0,0,80),Health.Current-BeforeDamage,false,false,false,true);
    if(Health.Current<=0&&!TryBeginLastStand())EnterDeath();
    OnStatsChanged(); ForceNetUpdate();
}
bool ACelestPlayerState::SpendMana(double Amount)
{
    if (!HasAuthority() || !bCharacterLoaded || !FMath::IsFinite(Amount) || Amount < 0 || Amount > Mana.Current) return false;
    Mana.Current -= Amount; OnStatsChanged(); ForceNetUpdate(); return true;
}
void ACelestPlayerState::RestoreMana(double Amount)
{
    if (!HasAuthority() || !bCharacterLoaded || !FMath::IsFinite(Amount) || Amount < 0 || Amount > 1e12) return;
    Mana = CelestStats::ClampVital(Mana.Current + Amount, Mana.Maximum); OnStatsChanged(); ForceNetUpdate();
}
FString ACelestPlayerState::CharacterDataReport() const
{
    FString Report = FString::Printf(TEXT("Character data: %s | Level %d | Stats ready=%d | Skills loaded=%d count=%d\n"), *Character.CharacterName, Progress.Level, Stats.Revision > 0, bSkillsLoaded, Skills.Num());
    for (const auto& V : Stats.Values) Report += FString::Printf(TEXT("STAT %s = %.4f [%s]\n"), *V.Key.ToString(), V.Value, V.bKnown ? TEXT("known") : TEXT("base pending; added value"));
    Report += FString::Printf(TEXT("HP %.2f/%.2f | Mana %.2f/%.2f\n"), Health.Current, Health.Maximum, Mana.Current, Mana.Maximum);
    for (const auto& S : Skills) Report += FString::Printf(TEXT("SKILL #%d %s | %s | minCharacterLevel=%d | maxRank=%d | firstSP=%d | learned=%s\n"), S.Number, *S.Name, *S.Type, S.MinimumCharacterLevel, S.MaximumLevel, S.FirstPointCost, S.bLearnedLevelKnown ? *FString::FromInt(S.LearnedLevel) : TEXT("unknown"));
    return Report;
}

bool ACelestPlayerState::GrantExperience(int64 Amount)
{
    if (!HasAuthority() || !bCharacterLoaded || bDead) return false;
    const int32 PreviousLevel=Progress.Level;
    int32 Level=Progress.Level; int64 Xp=Progress.Experience;
    if (!CelestStats::AddExperience(Profile,Amount,Level,Xp)) return false;
    FCelestStatsSnapshot Check;
    if (!CelestStats::Calculate(Profile,Level,Sources,Check)) return false;
    int64 Points=Progress.Skillpoints;
    for(int32 Reached=FMath::Max(Progress.Level,Progress.HighestLevel)+1;Reached<=Level;++Reached)
    { if(const auto* Award=Profile.SkillPointsOnReach.Find(Reached))Points+=*Award; }
    if(Points>MAX_int32) return false;
    Progress.Level=Level; Progress.Experience=Xp; Character.Level=Level;
    Progress.HighestLevel=FMath::Max(Progress.HighestLevel,Level);
    Progress.Skillpoints=static_cast<int32>(Points);
    RevealSkills();
    const bool bCalculated=Recalculate();
    if(bCalculated && CelestLevelUp::ShouldCelebrate(PreviousLevel,Level))
        if(auto* Viewer=Cast<APlayerController>(GetOwner()))
            if(APawn* Recipient=Viewer->GetPawn())
                if(auto* Visual=GetWorld()->SpawnActor<ACelestLevelUpVisual>())
                    Visual->StartForOwner(Recipient,Level,Viewer);
    return bCalculated;
}

void ACelestPlayerState::RevealSkills()
{
    for (const auto& Skill:PendingSkills)
        if (Skill.LearnedLevel>0 || (Skill.DiscoveryLevel>=1 && FMath::Max(Progress.Level,Progress.HighestLevel)>=Skill.DiscoveryLevel)) Skills.Add(Skill);
    PendingSkills.RemoveAll([this](const auto& S){return Skills.ContainsByPredicate([&S](const auto& V){return V.Number==S.Number;});});
    Skills.Sort([](const auto& A,const auto& B){return A.Number<B.Number;});
    SkillCatalogCount=Skills.Num();
}

int32 ACelestPlayerState::CompleteTestSkillQuests()
{
    if (!HasAuthority() || !bCharacterLoaded || Health.Current<=0) return 0;
    int32 Added=0;
    for (const auto& Quest:TArray<TPair<int32,FString>>{{10,TEXT("foundation")},{40,TEXT("specialization")}})
        if (Progress.Level>=Quest.Key && !Progress.CompletedSkillQuests.Contains(Quest.Value))
        { Progress.CompletedSkillQuests.Add(Quest.Value);++Added; }
    if (!Added) return 0;
    Progress.HighestLevel=FMath::Max(Progress.HighestLevel,Progress.Level);
    Character.bAdvancedClass=CelestClasses::IsAdvanced(Progress.HighestLevel,Progress.CompletedSkillQuests);
    // Match discoveredSkill in services/skillTree.js. Quest completion reveals
    // definitions, never grants learned ranks, prerequisites or skill points.
    const bool Foundation=Progress.CompletedSkillQuests.Contains(TEXT("foundation"));
    const bool Specialization=Progress.CompletedSkillQuests.Contains(TEXT("specialization"));
    for (auto& S:PendingSkills)
    {
        if (S.MinimumCharacterLevel<1) continue;
        if (Foundation && S.MinimumCharacterLevel<40) S.DiscoveryLevel=1;
        else if (Foundation && Specialization) S.DiscoveryLevel=S.MinimumCharacterLevel;
    }
    RevealSkills();OnStatsChanged();ForceNetUpdate();return Added;
}
