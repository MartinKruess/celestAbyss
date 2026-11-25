#include "CelestCreature.h"
#include "CelestDevMap.h"
#include "CelestCompanionActor.h"
#include "CelestDevMonster.h"
#include "CelestCombatHit.h"
#include "CelestArrowProjectile.h"
#include "Net/UnrealNetwork.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "CelestGameMode.h"
#include "CelestPlayerController.h"
#include "TimerManager.h"
#include "CelestDamageNumbers.h"
#include "CelestPlayerState.h"
#include "CelestCharacter.h"

ACelestCreature::ACelestCreature()
{
    bReplicates = true;SetReplicateMovement(true);
    SetCanBeDamaged(true);
    PrimaryActorTick.bCanEverTick = true;
    auto* Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CreatureMesh"));SetRootComponent(Mesh);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(Cube.Succeeded())Mesh->SetStaticMesh(Cube.Object);
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));Mesh->SetMobility(EComponentMobility::Movable);
    // A blocking creature stops ground travel instead of becoming a step or a walkable floor.
    Mesh->CanCharacterStepUpOn = ECB_No;
    Mesh->SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Unwalkable, 0.f));
    CreatureLabel=CreateDefaultSubobject<UTextRenderComponent>(TEXT("CreatureLabel"));CreatureLabel->SetupAttachment(Mesh);
    CreatureLabel->SetRelativeLocation({0,0,110});CreatureLabel->SetWorldSize(18);CreatureLabel->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
}
bool ACelestCreature::InitializeCreature(int32 InLevel, double InMaximumHealth, int64 InGold, int64 InExperience)
{
    if (!HasAuthority() || bDead || InLevel < 1 || !FMath::IsFinite(InMaximumHealth)
        || InMaximumHealth <= 0 || InMaximumHealth > 1e12 || InGold < 0 || InExperience < 0
        || InGold > 9007199254740991LL || InExperience > 9007199254740991LL) return false;
    Level = InLevel; MaxHealth = InMaximumHealth; Health = InMaximumHealth;
    GoldReward = InGold; ExperienceReward = InExperience;
    RefreshCreature();ForceNetUpdate();
    return true;
}
float ACelestCreature::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer)
{
    if (CelestDevMap::IsInTown(this) || CelestDevMap::IsInTown(EventInstigator ? EventInstigator->GetPawn() : nullptr))
        return 0;
    if (!HasAuthority() || !IsAlive() || !FMath::IsFinite(Damage) || Damage <= 0 || Damage > 1e12f) return 0;
    if(!Event.IsOfType(FCelestDamageEvent::ClassID)||!static_cast<const FCelestDamageEvent&>(Event).bReplay)ProcessReplayMarks();
    if(!IsAlive())return 0;
    CelestCombat::FHitOutcome Outcome;
    FCelestDamageEvent Prepared;const FDamageEvent* Effective=&Event;
    if(Event.IsOfType(FCelestDamageEvent::ClassID))
    {
        Prepared=static_cast<const FCelestDamageEvent&>(Event);Effective=&Prepared;
        if(Prepared.bHasDamageParts&&(!Prepared.Parts.IsValid()||!FMath::IsNearlyEqual(Prepared.Parts.Total(),double(Damage),FMath::Max(1e-3,FMath::Abs(double(Damage))*1e-6))))return 0;
        if(auto* S=Prepared.PassiveSource.Get())S->PrepareTargetPassiveHit(Prepared.PassiveActionId,this,Prepared);
    }
    const double Resolved=ResolveIncomingDamage(Prepared.bHasDamageParts?Prepared.Parts.Total():Damage,*Effective,EventInstigator,&Outcome);
    if(Prepared.ResolvedOutcome)*Prepared.ResolvedOutcome=Outcome;
    if(Prepared.SkillNumber==186&&!bDamageImmune&&!Outcome.bMissed&&(Resolved>0||Outcome.bBlocked))
        if(auto* Arrow=Cast<ACelestArrowProjectile>(Causer);Arrow&&Arrow->SourceSkillNumber==186)
            if(auto* C=Cast<ACelestCharacter>(Arrow->GetInstigator()))C->ConfirmSoulHit(this,Arrow->SoulSession,false,Arrow->GetActorLocation());
    const bool bCompanionAttack=Cast<ACelestCompanionActor>(Causer)!=nullptr;
    if (bCompanionAttack && !bDamageImmune && Outcome.DamageMultiplier>0)
        CompanionContributors.Add(Causer);
    if(Resolved<=0)
    {
        ReportMiss(Outcome,Prepared.SkillNumber,EventInstigator);
        return 0;
    }
    const double Applied = FMath::Min(Health,Resolved);
    Health -= Applied;
    if (!bCompanionAttack && Health>0 && !Prepared.bPeriodic && !Prepared.bReplay)
    {
        if (auto* Player=Cast<ACelestPlayerController>(EventInstigator); IsValid(Player))
            for (AActor* OwnedActor : Player->Children)
                if (auto* Pet=Cast<ACelestCompanionActor>(OwnedActor); IsValid(Pet) && Pet->IsAlive())
                    Pet->AssistAgainst(this);
    }
    auto* Monster=Cast<ACelestDevMonster>(this);
    if(Health>0 && (!bCompanionAttack || !Monster || !Monster->RegisterCompanionHit(Cast<ACelestCompanionActor>(Causer))))
        AddThreat(EventInstigator,Applied);
    CollectReplayDamage(Applied,*Effective,EventInstigator);
    ApplyHitHealing(Applied,*Effective,EventInstigator);
    ReportDamageNumber(Applied,*Effective,EventInstigator,Outcome.bCritical);
    if (Health <= 0)
    {
        // Fence death before invoking variant/reward code, including reentrant damage callbacks.
        Health = 0; bDead = true;CancelKnockback(); ClearThreat(); SetCanBeDamaged(false);
        Defeated(EventInstigator, Causer);
        CompanionContributors.Reset();
        bSelected=false;
        if(bRespawnEnabled)
        {
            const float Delay=FMath::IsFinite(RespawnSeconds)?FMath::Max(1.f,RespawnSeconds):30.f;
            const float Corpse=FMath::IsFinite(CorpseSeconds)?FMath::Clamp(CorpseSeconds,0.f,Delay):5.f;
            if(Corpse<=0)DespawnCorpse();
            else GetWorldTimerManager().SetTimer(CorpseTimer,this,&ACelestCreature::DespawnCorpse,Corpse,false);
            GetWorldTimerManager().SetTimer(RespawnTimer,this,&ACelestCreature::RespawnCreature,Delay,false);
        }
    }
    if(IsAlive()){ApplyLandedDebuffs(*Effective,EventInstigator,Causer);StartReplayMark(*Effective,EventInstigator);}
    if(!Prepared.bPeriodic&&!Prepared.bReplay)if(auto* S=Prepared.PassiveSource.Get())S->OnTargetPassiveHit(Prepared.PassiveActionId,this,EventInstigator,Prepared.SkillNumber);
    RefreshCreature();ForceNetUpdate();
    return static_cast<float>(Applied);
}
bool ACelestCreature::HasCompanionContribution(const AActor* Companion) const
{
    for (const auto& Contributor : CompanionContributors)
        if (Contributor.Get()==Companion) return true;
    return false;
}

void ACelestCreature::ApplyHitHealing(double ActualHealthDamage,const FDamageEvent& Event,AController* SourceController)
{
    if(!HasAuthority()||!FMath::IsFinite(ActualHealthDamage)||ActualHealthDamage<=0||!SourceController||!Event.IsOfType(FCelestDamageEvent::ClassID))return;
    const auto& Hit=static_cast<const FCelestDamageEvent&>(Event);
    if(!Hit.HitEffects.IsValid()||Hit.bPeriodic||(Hit.HitEffects.HealDamageFraction<=0&&Hit.HitEffects.HealFlat<=0))return;
    if(auto* S=SourceController->GetPlayerState<ACelestPlayerState>())
        if(S->bCharacterLoaded&&!S->bDead&&S->Health.Current>0)S->ChangeHealth(Hit.HitEffects.HealFlat+ActualHealthDamage*Hit.HitEffects.HealDamageFraction);
}
CelestCombat::FRatings ACelestCreature::GetCombatRatings() const
{
    CelestCombat::FRatings R;R.BaseHitChance=bBoss?.95:.90;
    double AccuracyLoss=0;TMap<int32,double> AccuracyBySkill;for(const auto& D:Debuffs)if(D.Until>CelestDebuffs::Now(this)&&D.Kind==TEXT("flatStat")&&D.Stat==TEXT("accuracy"))AccuracyBySkill.FindOrAdd(D.Number)=FMath::Max(AccuracyBySkill.FindRef(D.Number),D.Value);for(const auto& P:AccuracyBySkill)AccuracyLoss+=P.Value;
    R.Accuracy=FMath::Max(0.,Accuracy-AccuracyLoss);R.Dodge=Dodge;R.Block=Block;R.Penetration=Penetration;
    R.Crit=CritChanceRating;R.CriticalDamageBonus=CriticalDamageBonus;R.AdditionalBlock=AdditionalBlockChance;return R;
}
double ACelestCreature::AttackPlayer(ACelestPlayerState* Target,const CelestCombat::FDamageParts& Damage,const CelestCombat::FHitRules& Rules,int32 SkillNumber,const TArray<FCelestDebuffSpec>& Effects,FName DamageSchool)
{
    if(Target&&Target->IsStealthed())return 0;
    if(!HasAuthority()||!IsAlive()||IsStunned()||GetAttackSpeedMultiplier()<=0||!IsValid(Target))return 0;
    const double Now=GetWorld()->GetTimeSeconds();
    const CelestCombat::FDamageParts Weakened{Damage.Physical*(1.-CelestDebuffs::Reduction(Debuffs,TEXT("physicalAttack"),Now)),Damage.Magical*(1.-CelestDebuffs::Reduction(Debuffs,TEXT("magicalAttack"),Now))};
    if(CelestDebuffs::Control(Debuffs,TEXT("taunt"),GetWorld()->GetTimeSeconds())){auto* Forced=HighestThreatTarget();if(SkillNumber!=0||!Forced||Forced->GetPlayerState<ACelestPlayerState>()!=Target)return 0;}
    return Target->ReceiveCombatHit(Weakened,Level,GetCombatRatings(),Rules,SkillNumber,Effects,this,nullptr,DamageSchool);
}
double ACelestCreature::ResolveIncomingDamage(double Damage,const FDamageEvent& Event,AController* EventInstigator,CelestCombat::FHitOutcome* OutOutcome) const
{
    if(!HasAuthority()||!FMath::IsFinite(Damage)||Damage<=0||Damage>1e12)return 0;
    CelestCombat::FDamageParts Raw{Damage,0};int32 AttackerLevel=1;
    CelestCombat::FRatings Attacker;CelestCombat::FHitRules Rules;bool bRollCombat=false;
    if(const auto* PC=Cast<ACelestPlayerController>(EventInstigator))
        if(const auto* State=PC->GetPlayerState<ACelestPlayerState>())
        {AttackerLevel=State->Progress.Level;Attacker=CelestCombat::PlayerRatings(State->Stats);bRollCombat=State->bCharacterLoaded;}
    if(Event.IsOfType(FCelestDamageEvent::ClassID))
    {
        const auto& Hit=static_cast<const FCelestDamageEvent&>(Event);
        Rules.bPeriodic=Hit.bPeriodic;Rules.BlockableFraction=Hit.BlockableFraction;
        Rules.bGuaranteedCritical=Hit.bGuaranteedCritical||Hit.HitEffects.bGuaranteedCritical;Rules.bGuaranteedHit=Hit.HitEffects.bGuaranteedHit;
        if(!Hit.HitEffects.IsValid())return 0;
        if(Hit.bHasAttackerRatings){Attacker=Hit.AttackerRatings;bRollCombat=true;}
        if(Hit.bHasDamageParts)
        {
            if(!Hit.Parts.IsValid()||!FMath::IsNearlyEqual(Hit.Parts.Total(),Damage,FMath::Max(1e-3,FMath::Abs(Damage)*1e-6)))return 0;
            Raw=Hit.Parts;AttackerLevel=Hit.AttackerLevel;
        }
    }
    if(Event.IsOfType(FCelestDamageEvent::ClassID))
    {
        const auto& Hit=static_cast<const FCelestDamageEvent&>(Event);
        Attacker=CelestCombat::HitRatings(Attacker,Hit.HitEffects);
        bool Eligible=false;for(FName T:Hit.HitEffects.CreatureTypes)if(CreatureTypes.Contains(T))Eligible=true;
        if(Eligible)Raw.Magical+=Hit.HitEffects.CreatureBonusBase*Hit.HitEffects.CreatureBonusFraction;
        if(Hit.HitEffects.DamageSchool==TEXT("electric"))Raw.Magical*=1.+CelestDebuffs::Reduction(Debuffs,TEXT("electricVulnerability"),CelestDebuffs::Now(this));
        if(Hit.HitEffects.DamageSchool==TEXT("light"))Raw.Magical*=1.+CelestDebuffs::Reduction(Debuffs,TEXT("lightVulnerability"),CelestDebuffs::Now(this));
    }
    CelestCombat::FDefenseProfile Profile;
    const double Now=GetWorld()->GetTimeSeconds();
    Profile.Physical=PhysicalDefense*(1.-CelestDebuffs::Reduction(Debuffs,TEXT("physicalDefense"),Now));
    Profile.Magical=MagicalDefense*(1.-CelestDebuffs::Reduction(Debuffs,TEXT("magicalDefense"),Now));
    Profile.Reduction=1.-(1.-DamageReduction)*(1.-CelestDebuffs::Reduction(Debuffs,TEXT("damageReduction"),Now));
    Profile.bImmune=bDamageImmune;Profile.Armor=bUseMonsterArmor?CelestCombat::EArmorRule::Monster:CelestCombat::EArmorRule::None;
    if(Event.IsOfType(FCelestDamageEvent::ClassID))
    {
        const auto& Hit=static_cast<const FCelestDamageEvent&>(Event);
        if(Hit.bReplay)return Raw.IsValid()?Raw.Total():0;
        Profile.Physical*=1.-Hit.HitEffects.ArmorIgnoreFraction;Profile.Magical*=1.-Hit.HitEffects.ArmorIgnoreFraction;
        if(Hit.HitEffects.ArmorIgnoreFraction>=1)Profile.Armor=CelestCombat::EArmorRule::None;
    }
    CelestCombat::FDamageParts Result;
    if(bRollCombat)
    {
        CelestCombat::FHitOutcome Outcome;
        if(!CelestCombat::ResolveAttack(Raw,AttackerLevel,Attacker,GetCombatRatings(),Rules,Profile,Result,Outcome,
            CelestCombat::RandomRoll(),CelestCombat::RandomRoll(),CelestCombat::RandomRoll()))return 0;
        if(OutOutcome)*OutOutcome=Outcome;
        return Result.Total();
    }
    return CelestCombat::ResolveHit(Raw,AttackerLevel,Profile,Result)?Result.Total():0;
}
FVector ACelestCreature::GetDamageNumberAnchor() const
{
    if(bOverrideDamageAnchor)return GetActorTransform().TransformPosition(DamageAnchorOffset);
    const auto* Mesh=Cast<UStaticMeshComponent>(GetRootComponent());
    return Mesh?FVector(Mesh->Bounds.Origin.X,Mesh->Bounds.Origin.Y,Mesh->Bounds.Origin.Z+Mesh->Bounds.BoxExtent.Z+25):GetActorLocation()+FVector(0,0,100);
}
void ACelestCreature::ReportMiss(const CelestCombat::FHitOutcome& Outcome,int32 SkillNumber,AController* EventInstigator)
{
    if(!HasAuthority()||!Outcome.bMissed)return;
    if(auto* AttackerPC=Cast<ACelestPlayerController>(EventInstigator))
    {
        const auto Feedback=Outcome.bDodged?ECelestDamageFeedback::Dodged:ECelestDamageFeedback::Missed;
        AttackerPC->ClientDamageNumber(this,GetDamageNumberAnchor(),0,false,false,false,false,Feedback);
        UE_LOG(LogTemp,Display,TEXT("[CelestCombat] skill=%d target=%d actor=%s outcome=%s"),
               SkillNumber,TargetNumber,*GetName(),Outcome.bDodged?TEXT("dodged"):TEXT("missed"));
    }
}
void ACelestCreature::ReportDamageNumber(double Applied,const FDamageEvent& Event,AController* EventInstigator,bool bCritical)
{
    if(!HasAuthority()||!FMath::IsFinite(Applied)||Applied<=0)return;
    if(auto* AttackerPC=Cast<ACelestPlayerController>(EventInstigator))
        AttackerPC->ClientDamageNumber(this,GetDamageNumberAnchor(),Applied,CelestDamageNumbers::Periodic(Event),false,bCritical);
    else if(bDamageNumberPreview)
        for(auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
            if(auto* PC=Cast<ACelestPlayerController>(It->Get()))
            {
                const auto* State=PC->GetPlayerState<ACelestPlayerState>();
                if(State&&State->bCharacterLoaded&&PC->GetPawn()&&FVector::DistSquared(PC->GetPawn()->GetActorLocation(),GetActorLocation())<=FMath::Square(2500.))
                    PC->ClientDamageNumber(this,GetDamageNumberAnchor(),Applied,CelestDamageNumbers::Periodic(Event),false,bCritical);
            }
}
void ACelestCreature::Defeated(AController* EventInstigator, AActor*)
{
    if(auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>())Mode->RewardCreature(Cast<ACelestPlayerController>(EventInstigator),this);
    SetActorEnableCollision(false);
}
void ACelestCreature::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACelestCreature, Health);
    DOREPLIFETIME(ACelestCreature, bDead);
    DOREPLIFETIME(ACelestCreature,bCorpseHidden);
    DOREPLIFETIME(ACelestCreature, MaxHealth);
    DOREPLIFETIME(ACelestCreature, Level);
    DOREPLIFETIME(ACelestCreature, TargetNumber);
    DOREPLIFETIME(ACelestCreature, Debuffs);
}
void ACelestCreature::SetSelected(bool Value){bSelected=Value;RefreshCreature();}
void ACelestCreature::SetTargetNumber(int32 Number){if(HasAuthority()){TargetNumber=Number;RefreshCreature();ForceNetUpdate();}}
void ACelestCreature::RefreshCreature()
{
    SetActorEnableCollision(!bDead);
    SetActorHiddenInGame(bCorpseHidden);
    if(CreatureLabel)
    {CreatureLabel->SetText(FText::FromString(FString::Printf(TEXT("%sTestkreatur %d Â· Level %d\n%.0f / %.0f HP%s"),bSelected?TEXT("> "):TEXT(""),TargetNumber,Level,Health,MaxHealth,bDead?TEXT(" Â· tot"):TEXT(""))));CreatureLabel->SetTextRenderColor(bDead?FColor::Silver:FColor(230,140,90));}
    Changed.Broadcast();
}
void ACelestCreature::Tick(float Seconds)
{
    Super::Tick(Seconds);if(GetNetMode()==NM_DedicatedServer)return;
    if(auto* PC=UGameplayStatics::GetPlayerController(this,0))
    {FVector Camera;FRotator Rotation;PC->GetPlayerViewPoint(Camera,Rotation);CreatureLabel->SetWorldRotation((Camera-CreatureLabel->GetComponentLocation()).Rotation());}
    if(bSelected&&!bDead)DrawDebugCircle(GetWorld(),GetActorLocation()-FVector(0,0,45),75,32,FColor::Yellow,false,-1,0,2,FVector(1,0,0),FVector(0,1,0),false);
}
void ACelestCreature::BeginPlay(){Super::BeginPlay();HomeTransform=GetActorTransform();RefreshCreature();if(GetNetMode()==NM_DedicatedServer)SetActorTickEnabled(false);else if(!Debuffs.IsEmpty())OnRep_Debuffs();}
void ACelestCreature::RespawnCreature()
{
    if(!HasAuthority()||!bDead||!bRespawnEnabled)return;
    RemoveEmbeddedArrows();
    CompanionContributors.Reset();
    GetWorldTimerManager().ClearTimer(CorpseTimer);GetWorldTimerManager().ClearTimer(RespawnTimer);
    SetActorTransform(HomeTransform,false,nullptr,ETeleportType::TeleportPhysics);
    CancelKnockback();ClearThreat();Health=MaxHealth;bDead=false;bCorpseHidden=false;bSelected=false;SetCanBeDamaged(true);RefreshCreature();ForceNetUpdate();
    ReplayMarks.Reset();GetWorldTimerManager().ClearTimer(ReplayTimer);
    Debuffs.Reset();GetWorldTimerManager().ClearTimer(DebuffTimer);OnRep_Debuffs();
}
void ACelestCreature::EndPlay(const EEndPlayReason::Type Reason)
{CancelKnockback();ReplayMarks.Reset();GetWorldTimerManager().ClearTimer(ReplayTimer);RemoveEmbeddedArrows();GetWorldTimerManager().ClearTimer(DebuffTimer);GetWorldTimerManager().ClearTimer(CorpseTimer);GetWorldTimerManager().ClearTimer(RespawnTimer);Super::EndPlay(Reason);}
void ACelestCreature::RemoveEmbeddedArrows()
{
    if(!HasAuthority())return;
    TArray<AActor*> Attached;GetAttachedActors(Attached,true,true);
    for(auto* Actor:Attached)if(auto* Arrow=Cast<ACelestArrowProjectile>(Actor))Arrow->Destroy();
}
void ACelestCreature::DespawnCorpse()
{
    if(!HasAuthority()||!bDead)return;
    RemoveEmbeddedArrows();bCorpseHidden=true;RefreshCreature();ForceNetUpdate();
}

void ACelestCreature::ApplyLandedDebuffs(const FDamageEvent& Event,AController* EventInstigator,AActor* Causer)
{
    if(!HasAuthority()||bDead||!Event.IsOfType(FCelestDamageEvent::ClassID))return;
    const auto& E=static_cast<const FCelestDamageEvent&>(Event);
    AActor* Source=EventInstigator?EventInstigator->GetPlayerState<ACelestPlayerState>():nullptr;
    if(E.PassiveSource.IsValid())Source=E.PassiveSource.Get();
    if(!Source)Source=Causer;
    if(!E.bPeriodic||E.PassiveActionId>0)
    {
        CelestDebuffs::ApplyHitEffects(this,Source,EventInstigator,E.SkillNumber,E.Debuffs);
        // A disconnected projectile remains a valid source until impact; its
        // level must survive after that temporary actor is destroyed as well.
        if(E.bHasAttackerRatings&&!EventInstigator&&Source==Causer)
            for(auto& D:Debuffs)if(D.SourceActor==Source)D.SourceLevel=E.AttackerLevel;
    }
}
