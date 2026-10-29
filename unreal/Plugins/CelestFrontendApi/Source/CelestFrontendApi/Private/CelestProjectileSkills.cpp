#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestTrainingTarget.h"
#include "CelestMagicProjectile.h"
#include "CelestArrowProjectile.h"
#include "CelestCombatRange.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"

bool ACelestCharacter::ValidateSkillTarget(ACelestCreature* Target) const
{
    const auto* S=GetPlayerState<ACelestPlayerState>();
    return IsValid(Target)&&!Target->bDead&&CelestCombatRange::VisibleWithin(const_cast<ACelestCharacter*>(this),Target,S?CelestCombatRange::ForClass(S->Character.ClassKey):CelestCombatRange::Magic);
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
    if(!Skill->MovementBuffRanks.IsEmpty()){StartMovementBuffCast(*Skill);return;}
    if(!Skill->BuffUnavailableReason.IsEmpty()){Notice(*Skill->BuffUnavailableReason);return;}
    if(CelestArrow::IsClass(State->Character.ClassKey)&&CelestArrow::IsSkill(Skill->Number)){StartArrowSkillCast(*Skill,Target);return;}
    if((Skill->Number!=36 && Skill->Number!=232) || !Skill->ProjectileRanks.IsValidIndex(Skill->LearnedLevel-1))
    {Notice(TEXT("Dieser Skill hat noch keine Spielausfuehrung."));return;}
    const double Now=GetWorld()->GetTimeSeconds();
    if(State->SkillCooldownRemaining(Skill->Number,Now)>0)
    {Notice(TEXT("Skill ist noch in der Abklingzeit."));return;}
    if(!ValidateSkillTarget(Target)){Notice(TEXT("Skill: lebendes Ziel, freie Sicht und hoechstens 10 Meter Abstand erforderlich."));return;}
    if(GetVelocity().SizeSquared2D()>25 || GetCharacterMovement()->IsFalling())
    {Notice(TEXT("Zum Zaubern bitte stehen bleiben."));return;}
    const auto Rank=Skill->ProjectileRanks[Skill->LearnedLevel-1];
    if(!State->Mana.bReady || State->Mana.Current+1e-9<Rank.Mana){Notice(TEXT("Nicht genug Mana."));return;}
    // No payment or cooldown yet. The server revalidates on successful release.
    CastingSkill=Skill->Number;CastingRank=Rank;SkillTarget=Target;bWantsToRun=false;
    BeginSkillAction(Rank.CastSeconds);
    MulticastSkillWindup(Target->GetActorLocation(),float(Rank.CastSeconds));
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
    if(!CastingSkill)return;
    if(CelestArrow::IsSkill(CastingSkill))MulticastArrowCharge(0,false);
    GetWorldTimerManager().ClearTimer(SkillCastTimer);CastingSkill=0;CastingBuffLevel=0;SkillTarget.Reset();
    AutoAttack.SkillUntil=GetWorld()->GetTimeSeconds()+CelestMagic::SkillRecoverySeconds;
    MulticastCancelMagicWindup();
}
void ACelestCharacter::CompleteSkillCast()
{
    if(CastingBuffLevel>0){CompleteMovementBuffCast();return;}
    if(auto* S=GetPlayerState<ACelestPlayerState>())if(CelestArrow::IsClass(S->Character.ClassKey)&&CelestArrow::IsSkill(CastingSkill)){CompleteArrowSkillCast();return;}
    const int32 Number=CastingSkill;const auto Rank=CastingRank;auto* Target=SkillTarget.Get();
    auto* State=GetPlayerState<ACelestPlayerState>();
    const auto* Skill=State?State->Skills.FindByPredicate([=](const auto& S){return S.Number==Number;}):nullptr;
    if(!Number || !State || !State->bCharacterLoaded || State->Health.Current<=0 || !Skill || Skill->LearnedLevel<1
        || !ValidateSkillTarget(Target) || GetVelocity().SizeSquared2D()>25 || GetCharacterMovement()->IsFalling())
    {CancelSkillCast();return;}
    if(!State->Mana.bReady || State->Mana.Current+1e-9<Rank.Mana)
    {if(auto* PC=Cast<ACelestPlayerController>(GetController()))PC->ClientInventoryNotice(TEXT("Zauber abgebrochen: nicht genug Mana."));CancelSkillCast();return;}
    const double Damage=Rank.BaseDamage+State->Stats.Get(TEXT("magicalAttack"))+State->BuffSkillDamageBonus(Number,false);
    if(!FMath::IsFinite(Damage)||Damage<=0){CancelSkillCast();return;}
    const FVector Origin=GetMesh()->DoesSocketExist(TEXT("hand_r"))?GetMesh()->GetSocketLocation(TEXT("hand_r")):GetActorLocation()+FVector(0,0,30);
    FVector Aim=Target->GetActorLocation();CelestCombatRange::FacingSurface(Target,Origin,Aim);
    FActorSpawnParameters Params;Params.Owner=this;Params.Instigator=this;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Projectile=GetWorld()->SpawnActor<ACelestSkillProjectile>(Origin,(Aim-Origin).Rotation(),Params);
    if(!Projectile){CancelSkillCast();return;}
    if(!State->SpendMana(Rank.Mana)){Projectile->Destroy();CancelSkillCast();return;}
    const double Now=GetWorld()->GetTimeSeconds();
    State->SkillCooldowns.RemoveAll([=](const auto& C){return C.Number==Number || C.Until<=Now;});
    FCelestSkillCooldown Cooldown;Cooldown.Number=Number;Cooldown.Duration=Rank.CooldownSeconds;Cooldown.Until=Now+Rank.CooldownSeconds;
    State->SkillCooldowns.Add(Cooldown);State->StatsChanged.Broadcast();State->ForceNetUpdate();
    CastingSkill=0;SkillTarget.Reset();GetWorldTimerManager().ClearTimer(SkillCastTimer);
    const uint8 Style=CelestMagic::SkillCometStyle(Number,State->Character.ClassKey);
    Projectile->LaunchHoming(Aim,Target,Damage,CelestMagic::AttackRange,0,FVector::ZeroVector,Style);
    if(auto* Training=Cast<ACelestTrainingTarget>(Target))Training->OnProjectileLaunchedFrom(GetActorLocation());
    UE_LOG(LogTemp,Display,TEXT("[CelestSkill] released nr=%d damage=%.3f mana=%.3f cooldown=%.3f cast=%.3f"),Number,Damage,Rank.Mana,Rank.CooldownSeconds,Rank.CastSeconds);
}
