#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestTrainingTarget.h"
#include "CelestMagicProjectile.h"
#include "CelestArrowProjectile.h"
#include "CelestCombatRange.h"
#include "CelestCombatDamage.h"
#include "CelestCombatHit.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"

bool ACelestCharacter::ValidateSkillTarget(ACelestCreature* Target,double Range) const
{
    const auto* S=GetPlayerState<ACelestPlayerState>();
    return IsValid(Target)&&!Target->bDead&&CelestCombatRange::VisibleWithin(const_cast<ACelestCharacter*>(this),Target,Range>0?Range:S?CelestCombatRange::ForClass(S->Character.ClassKey):CelestCombatRange::Magic);
}
void ACelestCharacter::ServerCastToolbarSkill_Implementation(int32 Bar,int32 Index,ACelestCreature* Target)
{
    auto* State=GetPlayerState<ACelestPlayerState>();
    auto* PC=Cast<ACelestPlayerController>(GetController());
    if(!HasAuthority() || !State || !State->bCharacterLoaded || State->Health.Current<=0 || CastingSkill!=0||GetWorldTimerManager().IsTimerActive(ArrowWaveTimer))return;
    const auto* Binding=State->Progress.ToolbarSkills.FindByPredicate([=](const auto& B){return B.Bar==Bar && B.Index==Index;});
    if(!Binding)return;
    const auto* Skill=State->Skills.FindByPredicate([&](const auto& S){return S.Number==Binding->Number;});
    auto Notice=[&](const TCHAR* Message){if(PC)PC->ClientInventoryNotice(Message);};
    if(!Skill || !Skill->bLearnedLevelKnown || Skill->LearnedLevel<1)return;
    if(!State->CanUseSkill(*Skill)){Notice(TEXT("Durch Debuff gerade nicht einsetzbar."));return;}
    if(!Skill->HealingRanks.IsEmpty()){StartHealingCast(*Skill);return;}
    if(!Skill->MovementBuffRanks.IsEmpty()){StartMovementBuffCast(*Skill,Target);return;}
    if(!Skill->BuffUnavailableReason.IsEmpty()){Notice(*Skill->BuffUnavailableReason);return;}
    if(CelestArrow::IsClass(State->Character.ClassKey)&&CelestArrow::IsSkill(Skill->Number)){StartArrowSkillCast(*Skill,Target);return;}
    if(!Skill->ProjectileRanks.IsValidIndex(Skill->LearnedLevel-1))
    {Notice(TEXT("Dieser Skill hat noch keine Spielausfuehrung."));return;}
    const auto Rank=Skill->ProjectileRanks[Skill->LearnedLevel-1];
    const double Now=GetWorld()->GetTimeSeconds();
    if(State->SkillCooldownRemaining(Skill->Number,Now)>0)
    {Notice(TEXT("Skill ist noch in der Abklingzeit."));return;}
    if(!ValidateSkillTarget(Target,Rank.RangeCentimeters)){Notice(Rank.bPhysicalDirect?TEXT("Nahkampfangriff: lebendes Ziel, freie Sicht und hoechstens 2 Meter bis zur Zieloberflaeche erforderlich."):TEXT("Skill: lebendes Ziel, freie Sicht und hoechstens 10 Meter Abstand erforderlich."));return;}
    if(GetVelocity().SizeSquared2D()>25 || GetCharacterMovement()->IsFalling())
    {Notice(TEXT("Zum Zaubern bitte stehen bleiben."));return;}
    if(!State->Mana.bReady || State->Mana.Current+1e-9<Rank.Mana){Notice(TEXT("Nicht genug Mana."));return;}
    if(Rank.bPhysicalDirect&&(Skill->Number==19||Skill->Number==55||Skill->Number==94||Skill->Number==23||Skill->Number==95))
    {StartShieldSkillCast(*Skill,Rank,Target);return;}
    // No payment or cooldown yet. The server revalidates on successful release.
    CancelHealingAura();
    CastingSkill=Skill->Number;CastingRank=Rank;SkillTarget=Target;bWantsToRun=false;
    BeginSkillAction(Rank.CastSeconds);
    if(Rank.bPhysicalDirect)MulticastArrowFacing(Target->GetActorLocation());
    else MulticastSkillWindup(Target->GetActorLocation(),float(Rank.CastSeconds));
    if(Rank.CastSeconds<=0)CompleteSkillCast();
    else GetWorldTimerManager().SetTimer(SkillCastTimer,this,&ACelestCharacter::CompleteSkillCast,Rank.CastSeconds,false);
}
void ACelestCharacter::MulticastSkillWindup_Implementation(FVector Aim,float CastSeconds)
{
    FRotator Facing=(Aim-GetActorLocation()).Rotation();Facing.Pitch=0;Facing.Roll=0;SetActorRotation(Facing);
    // Reuse the approved orb gesture without editing its asset. Frame 39 releases.
    if(auto* Animation=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Combat/Animations/Prototypes/A_OrbPalmDrive_Draft.A_OrbPalmDrive_Draft")))
        if(auto* Instance=GetMesh()->GetAnimInstance())
            AttackMontage=Instance->PlaySlotAnimationAsDynamicMontage(Animation,TEXT("DefaultSlot"),.01f,.06f,.65f/FMath::Max(.01f,CastSeconds));
}
void ACelestCharacter::CancelSkillCast()
{
    ResetShieldSkill();
    if(!CastingSkill)return;
    if(CelestArrow::IsSkill(CastingSkill))MulticastArrowCharge(0,false);
    GetWorldTimerManager().ClearTimer(SkillCastTimer);CastingSkill=0;CastingBuffLevel=0;CastingHealingLevel=0;SkillTarget.Reset();
    AutoAttack.SkillUntil=GetWorld()->GetTimeSeconds()+CelestMagic::SkillRecoverySeconds;
    MulticastCancelMagicWindup();
}
void ACelestCharacter::CompleteSkillCast()
{
    if(CastingHealingLevel>0){CompleteHealingCast();return;}
    if(CastingBuffLevel>0){CompleteMovementBuffCast();return;}
    if(auto* S=GetPlayerState<ACelestPlayerState>())if(CelestArrow::IsClass(S->Character.ClassKey)&&CelestArrow::IsSkill(CastingSkill)){CompleteArrowSkillCast();return;}
    const int32 Number=CastingSkill;const auto Rank=CastingRank;auto* Target=SkillTarget.Get();
    auto* State=GetPlayerState<ACelestPlayerState>();
    const auto* Skill=State?State->Skills.FindByPredicate([=](const auto& S){return S.Number==Number;}):nullptr;
    if(!Number || !State || !State->bCharacterLoaded || State->Health.Current<=0 || !Skill || Skill->LearnedLevel<1
        || !State->CanUseSkill(*Skill)|| !ValidateSkillTarget(Target,Rank.RangeCentimeters) || GetVelocity().SizeSquared2D()>25 || GetCharacterMovement()->IsFalling())
    {CancelSkillCast();return;}
    if(!State->Mana.bReady || State->Mana.Current+1e-9<Rank.Mana)
    {if(auto* PC=Cast<ACelestPlayerController>(GetController()))PC->ClientInventoryNotice(TEXT("Zauber abgebrochen: nicht genug Mana."));CancelSkillCast();return;}
    CelestCombat::FDamageParts Raw;
    const bool Physical=Rank.bPhysicalDirect;
    const double Attack=State->CombatStat(Physical?TEXT("physicalAttack"):TEXT("magicalAttack"));
    const double Bonus=State->BuffSkillDamageBonus(Number,Physical);
    if(!CelestCombat::BuildAttack(Physical?CelestCombat::FDamageParts{Rank.BaseDamage,0}:CelestCombat::FDamageParts{0,Rank.BaseDamage},
        Physical?CelestCombat::FDamageParts{Attack,0}:CelestCombat::FDamageParts{0,Attack},
        Physical?CelestCombat::FDamageParts{1,0}:CelestCombat::FDamageParts{0,1},
        Physical?CelestCombat::FDamageParts{Bonus,0}:CelestCombat::FDamageParts{0,Bonus},Raw))
    {CancelSkillCast();return;}
    const double Damage=Raw.Total();
    if(!FMath::IsFinite(Damage)||Damage<=0){CancelSkillCast();return;}
    const FVector Origin=GetMesh()->DoesSocketExist(TEXT("hand_r"))?GetMesh()->GetSocketLocation(TEXT("hand_r")):GetActorLocation()+FVector(0,0,30);
    FVector Aim=Target->GetActorLocation();CelestCombatRange::FacingSurface(Target,Origin,Aim);
    FActorSpawnParameters Params;Params.Owner=this;Params.Instigator=this;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Projectile=Physical?nullptr:GetWorld()->SpawnActor<ACelestSkillProjectile>(Origin,(Aim-Origin).Rotation(),Params);
    if(!Physical&&!Projectile){CancelSkillCast();return;}
    if(!State->SpendMana(Rank.Mana)){if(Projectile)Projectile->Destroy();CancelSkillCast();return;}
    const double Now=GetWorld()->GetTimeSeconds();
    State->SkillCooldowns.RemoveAll([=](const auto& C){return C.Number==Number || C.Until<=Now;});
    FCelestSkillCooldown Cooldown;Cooldown.Number=Number;Cooldown.Duration=Rank.CooldownSeconds;Cooldown.Until=Now+Rank.CooldownSeconds;
    State->SkillCooldowns.Add(Cooldown);State->StatsChanged.Broadcast();State->ForceNetUpdate();
    CastingSkill=0;SkillTarget.Reset();GetWorldTimerManager().ClearTimer(SkillCastTimer);
    if(Physical)
    {
        auto Event=CelestCombat::HitEvent(Raw,State->Progress.Level);Event.SkillNumber=Number;Event.Debuffs=Rank.Debuffs;
        Target->TakeDamage(float(Damage),Event,GetController(),this);
        UE_LOG(LogTemp,Display,TEXT("[CelestSkill] direct physical nr=%d damage=%.3f mana=%.3f range=%.0fcm"),Number,Damage,Rank.Mana,Rank.RangeCentimeters);
        return;
    }
    const uint8 Style=CelestMagic::SkillCometStyle(Number,State->Character.ClassKey);
    Projectile->SourceSkillNumber=Number;Projectile->DebuffEffects=Rank.Debuffs;
    Projectile->LaunchHoming(Aim,Target,Damage,CelestMagic::AttackRange,0,FVector::ZeroVector,Style);
    if(auto* Training=Cast<ACelestTrainingTarget>(Target))Training->OnProjectileLaunchedFrom(GetActorLocation());
    UE_LOG(LogTemp,Display,TEXT("[CelestSkill] released nr=%d damage=%.3f mana=%.3f cooldown=%.3f cast=%.3f"),Number,Damage,Rank.Mana,Rank.CooldownSeconds,Rank.CastSeconds);
}
