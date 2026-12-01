#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "CelestMovementBuffVisual.h"
#include "CelestHealerIceVisual.h"
#include "CelestHealingVisual.h"
#include "CelestBodyBuffVisual.h"
#include "CelestDruidSkillVisual.h"
#include "CelestDruidPresentation.h"
#include "CelestAncestorVisual.h"
#include "CelestCreature.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimMontage.h"

namespace
{
bool HasLightmageAura(const ACelestPlayerState& State)
{
    return State.Character.ClassKey == TEXT("luminet") || State.Character.ClassKey == TEXT("lightmage");
}

void AppendBuffBonuses(const FCelestActiveBuff& B,const FCelestMovementBuffRank& R,TArray<FCelestStatBonus>& Out)
{
    Out.Append(R.Bonuses);
    if(B.ExchangedVitality>0)
    {
        FCelestStatBonus Strength;Strength.Key=TEXT("strength");Strength.Amount=B.ExchangedVitality;Out.Add(Strength);
        FCelestStatBonus Vitality;Vitality.Key=TEXT("vitality");Vitality.Amount=-B.ExchangedVitality;Out.Add(Vitality);
    }
}
}
const FCelestSkillSummary* ACelestPlayerState::BuffDefinition(const FCelestActiveBuff& Buff) const
{
    const auto& Catalog=Buff.bLevelBonus?BonusSkillCatalog:BaseSkillCatalog;
    if(const auto* Definition=Catalog.FindByPredicate([&](const auto& S){return S.Number==Buff.Number;}))return Definition;
    return Skills.FindByPredicate([&](const auto& S){return S.Number==Buff.Number&&S.bHasLevelBonus==Buff.bLevelBonus;});
}
bool ACelestPlayerState::ActivateMovementBuff(int32 Number,int32 Level,double DurationSeconds,bool bApply,const FCelestActiveBuff* Restored)
{
    if(!HasAuthority()||!bCharacterLoaded||!FMath::IsFinite(DurationSeconds)||DurationSeconds<0||DurationSeconds>86400)return false;
    const auto* S=Skills.FindByPredicate([=](const auto& V){return V.Number==Number;});
    if(!S||!S->bLearnedLevelKnown||S->LearnedLevel<Level||Level<1||!S->MovementBuffRanks.IsValidIndex(Level-1))return false;
    const auto* ActivationDefinition=Restored?BuffDefinition(*Restored):S;
    if(!ActivationDefinition||!ActivationDefinition->MovementBuffRanks.IsValidIndex(Level-1))return false;
    const auto& R=ActivationDefinition->MovementBuffRanks[Level-1];
    if((R.bToggle?DurationSeconds!=0:DurationSeconds<=0))return false;
    if(!FMath::IsFinite(R.MovementPoints)||R.MovementPoints<0||DurationSeconds>R.DurationSeconds+(Restored?Restored->StealthDelayRemaining:0))return false;
    const double Now=GetWorld()->GetTimeSeconds();
    auto ProposedBuffs=ActiveBuffs;ProposedBuffs.RemoveAll([=](const auto& B){return B.Number==Number||B.Until<=Now;});
    if(ProposedBuffs.Num()>=64)return false;
    FCelestActiveBuff B;B.Number=Number;B.Level=Level;B.bLevelBonus=Restored?Restored->bLevelBonus:S->bHasLevelBonus;B.Until=R.bToggle?MAX_dbl:Now+DurationSeconds;
    if(R.bStealth){B.StealthReadyAt=Now+(Restored?Restored->StealthDelayRemaining:R.StealthDelaySeconds);B.StealthRevealUntil=Restored?Now+Restored->StealthRevealRemaining:0;if(!Restored)B.Until+=R.StealthDelaySeconds;}
    if(R.ShieldFraction>0){B.ShieldRemaining=Restored?FMath::Min(Restored->ShieldRemaining,Health.Maximum*R.ShieldFraction):Health.Maximum*R.ShieldFraction;B.bShieldSupport=Restored?Restored->bShieldSupport:true;}
    if(R.RandomDamageMaximum>0)B.RolledDamage=Restored?Restored->RolledDamage:bApply?FMath::RandRange(R.RandomDamageMinimum,R.RandomDamageMaximum):R.RandomDamageMinimum;
    if(R.VitalityExchangeFraction>0)
    {
        double Vitality=Stats.Get(TEXT("vitality"));
        if(const auto* Previous=ActiveBuffs.FindByPredicate([=](const auto& V){return V.Number==Number&&V.Until>Now;}))Vitality+=Previous->ExchangedVitality;
        B.ExchangedVitality=Restored?Restored->ExchangedVitality:Vitality*R.VitalityExchangeFraction;
    }
    if(!FMath::IsFinite(B.RolledDamage)||B.RolledDamage<R.RandomDamageMinimum||B.RolledDamage>R.RandomDamageMaximum||B.RolledDamage!=FMath::FloorToDouble(B.RolledDamage)
        ||!FMath::IsFinite(B.ExchangedVitality)||B.ExchangedVitality<0||B.ExchangedVitality>1e9)return false;
    ProposedBuffs.Add(B);
    TArray<FCelestStatBonus> Bonuses;
    for(const auto& Buff:ProposedBuffs)
        if(const auto* Definition=BuffDefinition(Buff))
            if(Definition->MovementBuffRanks.IsValidIndex(Buff.Level-1))AppendBuffBonuses(Buff,Definition->MovementBuffRanks[Buff.Level-1],Bonuses);
    auto ProposedSources=Sources;ProposedSources.Add(TEXT("active.buffs"),Bonuses);
    FCelestStatsSnapshot Check;if(!CelestStats::Calculate(Profile,Progress.Level,ProposedSources,Check))return false;
    if(!bApply)return true;
    ActiveBuffs=MoveTemp(ProposedBuffs);
    if (!Restored && (Number == 165 || Number == 228))
        SyncLightmageWardVisuals(Number);
    RefreshMovementBuffs();if(R.bStealth){GetWorldTimerManager().SetTimer(StealthTimer,this,&ACelestPlayerState::ProcessStealth,.025f,true);ProcessStealth();}return true;
}

void ACelestPlayerState::SyncLightmageWardVisuals(int32 FreshSkill)
{
    if (!HasAuthority() || !GetWorld())
        return;
    auto* Pawn = bCharacterLoaded && !bDead ? GetPawn() : nullptr;
    const double Now = GetWorld()->GetTimeSeconds();
    const auto Sync = [&](int32 Skill, EDruidLook Look, bool bApplies, TWeakObjectPtr<ACelestDruidPresentation>& Visual)
    {
        const auto* Buff = Pawn && bApplies ? ActiveBuffs.FindByPredicate([=](const auto& Entry)
            { return Entry.Number == Skill && Entry.Until > Now; }) : nullptr;
        if (auto* Current = Visual.Get(); Current && (!Buff || Current->GetOwner() != Pawn || Skill == FreshSkill))
        {
            Current->Destroy();
            Visual.Reset();
        }
        if (Buff && !Visual.IsValid())
            Visual = ACelestDruidPresentation::Show(*GetWorld(), Look, Pawn->GetActorLocation(), Buff->Until - Now,
                                                   Pawn, Skill == FreshSkill ? 1. : 0.);
    };
    Sync(165, EDruidLook::AuraSuppression, HasLightmageAura(*this), AuraSuppressionVisual);
    Sync(228, EDruidLook::SanctifiedBarrier, true, SanctifiedBarrierVisual);
}

void ACelestPlayerState::RefreshMovementBuffs()
{
    if(!HasAuthority())return;
    const double Now=GetWorld()->GetTimeSeconds();double Next=86400.;MovementBuffPoints=0;MovementBuffFraction=0;
    const bool LastStandEnded=ActiveBuffs.ContainsByPredicate([=](const auto& B){return B.Number==177&&B.Until<=Now;});
    ActiveBuffs.RemoveAll([=](const auto& B){return B.Until<=Now;});
    SyncLightmageWardVisuals();
    TArray<FCelestStatBonus> Bonuses;
    for(const auto& B:ActiveBuffs)
    {
        const auto* S=BuffDefinition(B);
        if(S&&S->MovementBuffRanks.IsValidIndex(B.Level-1))
        {
            const auto& R=S->MovementBuffRanks[B.Level-1];if(R.bStealth&&B.StealthReadyAt>Now)continue;MovementBuffPoints+=R.MovementPoints;MovementBuffFraction+=R.MovementFraction;AppendBuffBonuses(B,R,Bonuses);
        }
        Next=FMath::Min(Next,B.Until-Now);
    }
    Sources.Add(TEXT("active.buffs"),MoveTemp(Bonuses));SourceKinds.Add(TEXT("active.buffs"),ECelestBonusSource::Buff);
    if(bCharacterLoaded)Recalculate();
    if(LastStandEnded&&!bDead){Health.Current=0;EnterDeath();return;}
    GetWorldTimerManager().ClearTimer(BuffExpiryTimer);
    if(!ActiveBuffs.IsEmpty())GetWorldTimerManager().SetTimer(BuffExpiryTimer,this,&ACelestPlayerState::RefreshMovementBuffs,FMath::Max(.001,Next),false);
    UpdateStealthPresentation();StatsChanged.Broadcast();ForceNetUpdate();
}

double ACelestPlayerState::RandomSkillDamageBonus() const
{
    double Amount=0;const double Now=GetWorld()->GetTimeSeconds();
    for(const auto& B:ActiveBuffs)if(B.Until>Now)Amount+=B.RolledDamage;
    return Amount;
}
double ACelestPlayerState::BuffSkillDamageBonus(int32 Number,bool bPhysical) const
{
    double Amount=0;const double Now=GetWorld()->GetTimeSeconds();
    if(!bPhysical)Amount+=RandomSkillDamageBonus();
    for(const auto& B:ActiveBuffs)if(B.Until>Now)
        if(const auto* S=BuffDefinition(B))
            if(S->MovementBuffRanks.IsValidIndex(B.Level-1))
                for(const auto& D:S->MovementBuffRanks[B.Level-1].DamageBonuses)
                    if((bPhysical?D.bPhysical:D.bMagical)&&(D.SkillNumbers.IsEmpty()||D.SkillNumbers.Contains(Number)))Amount+=D.Amount;
    return Amount;
}

void ACelestCharacter::StartMovementBuffCast(const FCelestSkillSummary& Skill,ACelestCreature* Target)
{
    auto* S=GetPlayerState<ACelestPlayerState>();auto* PC=Cast<ACelestPlayerController>(GetController());
    if(!S||!S->CanUseSkill(Skill)||!Skill.MovementBuffRanks.IsValidIndex(Skill.LearnedLevel-1))return;
    auto Notice=[&](const TCHAR* M){if(PC)PC->ClientInventoryNotice(M);};
    auto Rank=Skill.MovementBuffRanks[Skill.LearnedLevel-1];
    if(Rank.bToggle&&S->IsToggleActive(Skill.Number)){CancelHealingAura();S->DeactivateToggle(Skill.Number);return;}
    if(S->SkillCooldownRemaining(Skill.Number,GetWorld()->GetTimeSeconds())>0){Notice(TEXT("Skill ist noch in der Abklingzeit."));return;}
    if(GetVelocity().SizeSquared2D()>25||GetCharacterMovement()->IsFalling()){Notice(TEXT("Zum Wirken bitte stehen bleiben."));return;}
    Rank.Mana=S->EffectiveSkillMana(Rank.Mana,Skill.Number);
    if(!S->Mana.bReady||S->Mana.Current+1e-9<Rank.Mana){Notice(TEXT("Nicht genug Mana."));return;}
    CancelHealingAura();
    if(Rank.bStealth){StopAutoAttack();CancelMeleeAutoAttack();}
    CastAction.AttackRank=FCelestProjectileRank{};
    CastAction.HealingLevel=0;
    CastingSkill=Skill.Number;CastAction.BuffLevel=Skill.LearnedLevel;CastAction.Target.Reset();bWantsToRun=false;
    BeginSkillAction(Rank.CastSeconds);
    if (Rank.CastSeconds > 0. && (Skill.Number == 228 || (Skill.Number == 165 && HasLightmageAura(*S))))
    {
        const auto Look = Skill.Number == 228 ? EDruidLook::SanctifiedBarrierGather : EDruidLook::AuraSuppressionGather;
        DruidGathering = ACelestDruidPresentation::Show(*GetWorld(), Look, GetActorLocation(), Rank.CastSeconds, this);
    }
    if(Rank.CastSeconds<=0)CompleteSkillCast();
    else GetWorldTimerManager().SetTimer(CastAction.Timer,this,&ACelestCharacter::CompleteSkillCast,Rank.CastSeconds,false);
}

void ACelestCharacter::CompleteMovementBuffCast()
{
    auto* S=GetPlayerState<ACelestPlayerState>();auto* PC=Cast<ACelestPlayerController>(GetController());const int32 Number=CastingSkill;
    const auto* Skill=S?S->Skills.FindByPredicate([=](const auto& V){return V.Number==Number;}):nullptr;
    if(!HasAuthority()||!S||!S->bCharacterLoaded||S->Health.Current<=0||!Skill||!Skill->bLearnedLevelKnown
        ||!S->CanUseSkill(*Skill)||Skill->LearnedLevel!=CastAction.BuffLevel||!Skill->MovementBuffRanks.IsValidIndex(CastAction.BuffLevel-1)
        ||GetVelocity().SizeSquared2D()>25||GetCharacterMovement()->IsFalling()
        ||S->SkillCooldownRemaining(Number,GetWorld()->GetTimeSeconds())>0){CancelSkillCast();return;}
    auto R=Skill->MovementBuffRanks[CastAction.BuffLevel-1];R.Mana=S->EffectiveSkillMana(R.Mana,Number);
    if(!R.ArrowEffects.IsValid()){CancelSkillCast();return;}
    const bool bMovementVisual=CelestMovementVisual::Applies(*Skill,R);
    const auto BodyStyle=CelestBodyVisual::Select(*Skill,R);
    for(double V:{R.MovementPoints,R.MovementFraction,R.Mana,R.CastSeconds,R.CooldownSeconds,R.DurationSeconds})
        if(!FMath::IsFinite(V)||V<0||V>1e9){CancelSkillCast();return;}
    if((R.bToggle?R.DurationSeconds!=0:R.DurationSeconds<=0)||R.DurationSeconds>86400||!S->ActivateMovementBuff(Number,CastAction.BuffLevel,R.DurationSeconds,false)){CancelSkillCast();return;}
    if(!S->Mana.bReady||S->Mana.Current+1e-9<R.Mana)
    {if(PC)PC->ClientInventoryNotice(TEXT("Buff abgebrochen: nicht genug Mana."));CancelSkillCast();return;}
    if(!S->SpendMana(R.Mana)){CancelSkillCast();return;}
    const bool bActivated = S->ActivateMovementBuff(Number,CastAction.BuffLevel,R.DurationSeconds);
    if(Number==75) BuffActiveCompanions(Number,CastAction.BuffLevel,R.DurationSeconds);
    if(R.ArrowEffects.AncestorCount>0)
    {
        AncestorTarget.Reset();
        if(IsValid(AncestorVisual))AncestorVisual->Destroy();
        FActorSpawnParameters P;P.Owner=this;P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        AncestorVisual=GetWorld()->SpawnActor<ACelestAncestorVisual>(GetActorLocation(),GetActorRotation(),P);
        if(AncestorVisual)AncestorVisual->Start(this,R.DurationSeconds);
    }
    if(Number==CelestDruidVisual::WaterPower && bActivated)
        MulticastBodyBuffActivated(uint8(ECelestBodyBuffStyle::WaterPower));
    else if(Number==194 && bActivated)
        ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::Elements, GetActorLocation(), 2.19, this);
    else if(Number==74 && bActivated)
        ACelestDruidPresentation::Show(*GetWorld(), EDruidLook::FaithWings, GetActorLocation(), 1.55, this);
    else if(Number==240)MulticastBodyBuffActivated(uint8(ECelestBodyBuffStyle::Permafrost));
    else if(Number==242)MulticastBodyBuffActivated(uint8(ECelestBodyBuffStyle::Assimilation));
    else if(bMovementVisual)MulticastMovementBuffActivated();
    else if(BodyStyle!=ECelestBodyBuffStyle::None)MulticastBodyBuffActivated(uint8(BodyStyle));
    const double Now=GetWorld()->GetTimeSeconds();
    S->RecordSkillCooldown(Number,S->EffectiveSkillCooldown(R.CooldownSeconds,Number),Now);
    FinishSkillAction();
    S->StatsChanged.Broadcast();S->ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("[CelestBuff] nr=%d rank=%d mana=%g duration=%g"),Number,Skill->LearnedLevel,R.Mana,R.DurationSeconds);
}

void ACelestCharacter::MulticastMovementBuffActivated_Implementation()
{
    UE_LOG(LogTemp,Display,TEXT("[CelestBuffVisual] activation netmode=%d"),int32(GetNetMode()));
    if(GetNetMode()==NM_DedicatedServer)return;
    if(auto* Visual=GetWorld()->SpawnActor<ACelestMovementBuffVisual>())Visual->Start(this);
    // Reuse the approved clip at half a second, without adding a gameplay lock.
    if(auto* Animation=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Combat/Animations/Prototypes/A_SelfBuffGather_Draft.A_SelfBuffGather_Draft"),nullptr,LOAD_NoWarn))
        SelfBuffMontage = PlayCombatMontage(Animation, .03f, .08f, 2.f);
}

void ACelestCharacter::MulticastBodyBuffActivated_Implementation(uint8 Style)
{
    if(GetNetMode()==NM_DedicatedServer)return;
    if(Style==uint8(ECelestBodyBuffStyle::WaterPower))
    {
        ACelestDruidSkillVisual::WaterOn(*this);
        return;
    }
    if(Style==uint8(ECelestBodyBuffStyle::Assimilation))
    {
        if(auto* Visual=GetWorld()->SpawnActor<ACelestHealingVisual>())Visual->StartAssimilation(this);
        return;
    }
    if(Style==uint8(ECelestBodyBuffStyle::Permafrost))
    {
        if(auto* Visual=GetWorld()->SpawnActor<ACelestHealerIceVisual>())Visual->StartPermafrost(this);
        return;
    }
    if(Style<uint8(ECelestBodyBuffStyle::Attack)||Style>uint8(ECelestBodyBuffStyle::Guard))return;
    if(auto* Visual=GetWorld()->SpawnActor<ACelestBodyBuffVisual>())Visual->Start(this,ECelestBodyBuffStyle(Style));
    if(auto* Animation=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Combat/Animations/Prototypes/A_PhysicalBuffBrace_Draft.A_PhysicalBuffBrace_Draft"),nullptr,LOAD_NoWarn))
        SelfBuffMontage = PlayCombatMontage(Animation, .03f, .08f, 1.8f);
}
