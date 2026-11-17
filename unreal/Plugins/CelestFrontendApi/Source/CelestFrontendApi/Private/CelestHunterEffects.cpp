#include "CelestSpatialTargets.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestArrowProjectile.h"
#include "CelestArrowSkillVisual.h"
#include "CelestCombatRange.h"
#include "EngineUtils.h"

TArray<ACelestCreature*> ACelestCharacter::ArrowCandidates(ACelestCreature* Main,double Radius) const
{
    TArray<ACelestCreature*> Result;
    auto Eligible=[&](ACelestCreature* T){return IsValid(T)&&!T->bDead&&ValidateSkillTarget(T);};
    if(Eligible(Main))Result.Add(Main);
    if(Radius<=0)return Result;
    const FVector Center=IsValid(Main)&&!Main->bDead?Main->GetActorLocation():ArrowAreaCenter;
    TArray<ACelestCreature*> Others;
    for(auto* Target:CelestSpatialTargets::Gather(GetWorld(),Center,Radius,CelestCombatRange::ForClass(GetPlayerState<ACelestPlayerState>()->Character.ClassKey)+FMath::Abs(Center.Z-GetActorLocation().Z)))
        if(Target!=Main&&Eligible(Target)&&FVector::DistSquared2D(Center,Target->GetActorLocation())<=FMath::Square(Radius))Others.Add(Target);
    Others.Sort([&](const ACelestCreature& A,const ACelestCreature& B)
    {const double DA=FVector::DistSquared2D(Center,A.GetActorLocation()),DB=FVector::DistSquared2D(Center,B.GetActorLocation());return DA!=DB?DA<DB:A.GetUniqueID()<B.GetUniqueID();});
    Result.Append(Others);return Result;
}
TArray<ACelestArrowProjectile*> ACelestCharacter::SpawnArrowWave(ACelestCreature* Main,int32 Count,double Damage,int32 Number,const FCelestArrowEffects& Effects,uint64 PassiveActionId)
{
    TArray<ACelestArrowProjectile*> Result;
    if(!HasAuthority()||Count<1||Count>5||!Effects.IsValid())return Result;
    if(IsValid(Main)&&!Main->bDead)ArrowAreaCenter=Main->GetActorLocation();
    const auto Targets=ArrowCandidates(Main,Effects.AreaRadiusCentimeters);if(Targets.IsEmpty())return Result;
    for(int32 I=0;I<Count;++I)
    {
        auto* T=Targets[ArrowDistributionCursor%Targets.Num()];++ArrowDistributionCursor;
        if(auto* A=SpawnArrow(T,Damage,Number==51,CelestArrowStyle::ForSkill(Number)))
        {A->Effects=Effects;A->SourceSkillNumber=Number;
            if(const auto* S=GetPlayerState<ACelestPlayerState>())
                if(const auto* Skill=S->Skills.FindByPredicate([=](const auto& V){return V.Number==Number;}))
                    if(Skill->ProjectileRanks.IsValidIndex(Skill->LearnedLevel-1))A->DebuffEffects=Skill->ProjectileRanks[Skill->LearnedLevel-1].Debuffs;
            A->PassiveSource=GetPlayerState<ACelestPlayerState>();A->PassiveActionId=PassiveActionId;
            Result.Add(A);}
    }
    return Result;
}
void ACelestCharacter::OnSuccessfulArrow(ACelestCreature* Target,const FCelestArrowEffects& Effects,int32 Number,bool Basic,bool Triggered)
{
    auto* State=GetPlayerState<ACelestPlayerState>();
    if(!HasAuthority()||!State||!State->bCharacterLoaded||State->Health.Current<=0||!IsValid(Target)||!Effects.IsValid()||Triggered)return;
    if(Effects.Heal>0)State->ChangeHealth(Effects.Heal); // Support never inherits the hit's critical multiplier.
    const auto* Definition=State->Skills.FindByPredicate([=](const auto& V){return V.Number==Number;});
    const bool Generic=Definition&&Definition->ProjectileRanks.IsValidIndex(Definition->LearnedLevel-1)&&!Definition->ProjectileRanks[Definition->LearnedLevel-1].Debuffs.IsEmpty();
    if(!Target->bDead&&!Generic)
    {
        if(Effects.StunSeconds>0&&CelestCombat::RandomRoll()<Effects.StunChance)Target->ApplyDebuff(Number,GetController(),Effects.StunSeconds,0,0,0,true);
        if(Effects.SlowSeconds>0&&(Effects.AttackSlowFraction>0||Effects.MovementSlowFraction>0))
            Target->ApplyDebuff(Number,GetController(),Effects.SlowSeconds,0,Effects.AttackSlowFraction,Effects.MovementSlowFraction);
    }
    const double Now=GetWorld()->GetTimeSeconds();
    auto ActiveRank=[&](int32 Nr)->const FCelestMovementBuffRank*
    {
        const auto* B=State->ActiveBuffs.FindByPredicate([&](const auto& V){return V.Number==Nr&&V.Until>Now;});
        const auto* S=B?State->BuffDefinition(*B):nullptr;
        return S&&S->MovementBuffRanks.IsValidIndex(B->Level-1)?&S->MovementBuffRanks[B->Level-1]:nullptr;
    };
    if(const auto* R=ActiveRank(152))
        if(!Target->bDead&&R->ArrowEffects.PoisonDamage>0&&CelestCombat::RandomRoll()<R->ArrowEffects.PoisonChance)
            Target->ApplyDebuff(152,GetController(),R->ArrowEffects.PoisonSeconds,R->ArrowEffects.PoisonDamage);
    if(!Basic||!ValidateSkillTarget(Target))return;
    const auto* R=ActiveRank(157);if(!R||R->ArrowEffects.AncestorCount<=0||R->ArrowEffects.AncestorDamage<=0)return;
    const FVector Forward=(Target->GetActorLocation()-GetActorLocation()).GetSafeNormal2D();const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward);
    for(int32 I=0;I<R->ArrowEffects.AncestorCount;++I)
    {
        const FVector Origin=GetActorLocation()-Forward*100+Right*(I==0?-95:95)+FVector(0,0,45);
        FActorSpawnParameters P;P.Owner=this;P.Instigator=this;P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        if(auto* A=GetWorld()->SpawnActor<ACelestArrowProjectile>(Origin,(Target->GetActorLocation()-Origin).Rotation(),P))
        {
            A->bTriggeredArrow=true;A->bVanishOnHit=true;A->SourceSkillNumber=157;
            A->SetActorScale3D(FVector(1.2));A->Launch(Target,R->ArrowEffects.AncestorDamage,++ArrowShotSequence,false,CelestArrowStyle::Ancestor);
        }
    }
}
