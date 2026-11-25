#include "CelestCharacter.h"
#include "CelestCombatRange.h"
#include "CelestDevMap.h"
#include "CelestTargeting.h"
#include "CelestCompanionActor.h"
#include "CelestSummonProfile.h"
#include "CelestCompanionState.h"
#include "CelestCompanionCare.h"
#include "CelestPetNameWidget.h"
#include "CelestCreature.h"
#include "CelestGameMode.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"

namespace
{
    constexpr int32 Summon=136, Recall=137;
    constexpr int32 PowerOfPet=150, LifeTransfer=250;
#include "CelestCompanionSupportRanks.inl"
    bool IsCastingStationary(const ACelestCharacter& Pawn)
    {
        const auto* Movement=Pawn.GetCharacterMovement();
        return Pawn.GetVelocity().SizeSquared2D()<=25. && !Movement->IsFalling() &&
            Movement->GetCurrentAcceleration().IsNearlyZero();
    }

    TArray<ACelestCompanionActor*> ActivePets(UWorld* World,const AController* Player,bool bIncludeRecalling=false)
    {
        TArray<ACelestCompanionActor*> Result;
        for (TActorIterator<ACelestCompanionActor> It(World); It; ++It)
            if (IsValid(*It) && (It->IsAlive() || (bIncludeRecalling&&It->IsRecalling())) && It->GetOwner()==Player) Result.Add(*It);
        return Result;
    }

    int32 SummonLimit(const ACelestPlayerState& State)
    {
        return State.Character.ClassKey.Equals(TEXT("adventurer"),ESearchCase::IgnoreCase) ? 2 : 1;
    }

    ACelestCompanionActor* SpawnCompanion(ACelestPlayerController* Player,ACelestCharacter* Pawn,
        const FCelestCompanionRecord& Pet,const TArray<ACelestCompanionActor*>& Active,bool bRestoring)
    {
        const int32 Index=Active.ContainsByPredicate([](const auto* Actor){return Actor->UsesFirstSide();}) ? 1 : 0;
        const FVector Origin=Pawn->GetActorLocation();
        const FVector Forward=Pawn->GetActorForwardVector();
        const FVector Side=Pawn->GetActorRightVector()*(Index==0 ? 1. : -1.);
        const FVector Offsets[]={Forward*190.+Side*65.,Side*95.,-Forward*105.+Side*65.,-Side*95.};
        auto* Profile=!bRestoring&&Pet.Variant==TEXT("world-blue-slime")&&Pet.Evolution==0&&Pet.Level<40
            ? LoadObject<UCelestSummonProfile>(nullptr,TEXT("/Game/Creatures/Summoning/DA_BlueSlime_Summon.DA_BlueSlime_Summon")) : nullptr;
        if(Profile&&!Profile->IsUsable())Profile=nullptr;
        const double Size=CelestCompanions::SizeAtLevel(Pet.Level);
        const auto Placement=Profile?Profile->Place(Origin,Forward,Size):FCelestSummonPlacement{};
        auto* World=Pawn->GetWorld();
        FCollisionQueryParams Query;
        Query.AddIgnoredActor(Pawn);
        for (int32 Attempt=0; Attempt<(bRestoring ? UE_ARRAY_COUNT(Offsets) : 1); ++Attempt)
        {
            FVector Spawn=Profile?Placement.Landing:Origin+Offsets[Attempt];
            FHitResult Ground;
            if (World->LineTraceTestByChannel(Origin,Spawn,ECC_WorldStatic,Query)
                || !World->LineTraceSingleByChannel(Ground,Spawn+FVector(0,0,100),Spawn-FVector(0,0,300),ECC_WorldStatic,Query)
                || Ground.ImpactNormal.Z<.65) continue;
            Spawn.Z=Ground.ImpactPoint.Z+21.;
            if(Profile)
            {
                // Validate the hidden spawn space and complete hop, not just its landing.
                FVector Plane=Placement.PortalGround;Plane.Z=Ground.ImpactPoint.Z+1.;
                const FRotator ExitRotation=Placement.ExitDirection.Rotation();
                FVector Previous=Plane+FVector(0,0,31.*Size)+ExitRotation.RotateVector(Profile->Evaluate(0).Offset*Size);
                bool bBlocked=World->OverlapBlockingTestByChannel(Previous,FQuat::Identity,ECC_WorldStatic,
                    FCollisionShape::MakeSphere(30.*Size),Query);
                for(int32 Sample=1;Sample<=8&&!bBlocked;++Sample)
                {
                    const auto Pose=Profile->Evaluate(Profile->LandAt*Sample/8.);
                    const FVector Current=Plane+FVector(0,0,31.*Size)+ExitRotation.RotateVector(Pose.Offset*Size);
                    bBlocked=World->SweepTestByChannel(Previous,Current,FQuat::Identity,ECC_WorldStatic,
                        FCollisionShape::MakeSphere(30.*Size),Query);
                    Previous=Current;
                }
                if(bBlocked)continue;
            }
            if (World->OverlapBlockingTestByChannel(Spawn,FQuat::Identity,ECC_WorldStatic,
                FCollisionShape::MakeSphere(19.),Query)
                || Active.ContainsByPredicate([&](const auto* Actor)
                    {return FVector::DistSquared2D(Spawn,Actor->GetActorLocation())<FMath::Square(65.);})) continue;
            FActorSpawnParameters Params;
            Params.Owner=Player;
            auto* Actor=World->SpawnActor<ACelestCompanionActor>(Spawn,Pawn->GetActorRotation(),Params);
            if (Actor) Actor->Configure(Pet,Pawn,Index);
            return Actor;
        }
        return nullptr;
    }
}

void ACelestCharacter::BuffActiveCompanions(int32 Number,int32 Rank,double Duration)
{
    for (auto* Pet : ActivePets(GetWorld(),GetController())) Pet->ApplySupportBuff(Number,Rank,Duration);
}

void ACelestCharacter::StartCompanionBuff(const FCelestSkillSummary& Skill)
{
    auto* State=GetPlayerState<ACelestPlayerState>();
    auto* PC=Cast<ACelestPlayerController>(GetController());
    const double Now=GetWorld()->GetTimeSeconds();
    if (!State || !PC || !IsCastingStationary(*this) || Skill.LearnedLevel<1 || Skill.LearnedLevel>UE_ARRAY_COUNT(PetBuffRanks) ||
        State->SkillCooldownRemaining(PowerOfPet,Now)>0.) return;
    if (ActivePets(GetWorld(),PC).IsEmpty())
    {
        PC->ClientInventoryNotice(TEXT("Beschwöre zuerst einen Begleiter."));
        return;
    }
    const auto& Rank=PetBuffRanks[Skill.LearnedLevel-1];
    const double Mana=State->EffectiveSkillMana(Rank.Mana,PowerOfPet);
    if (!State->Mana.bReady || State->Mana.Current<Mana) return;
    CancelHealingAura();
    CastingSkill=PowerOfPet;
    CastAction.BuffLevel=Skill.LearnedLevel;
    BeginSkillAction(Rank.CastSeconds);
    GetWorldTimerManager().SetTimer(CastAction.Timer,this,&ACelestCharacter::CompleteSkillCast,Rank.CastSeconds,false);
}

void ACelestCharacter::CompleteCompanionBuff()
{
    auto* State=GetPlayerState<ACelestPlayerState>();
    const auto* Skill=State ? State->Skills.FindByPredicate([](const auto& Entry){return Entry.Number==PowerOfPet;}) : nullptr;
    const int32 Level=CastAction.BuffLevel;
    const double Now=GetWorld()->GetTimeSeconds();
    if (!HasAuthority() || !State || !State->bCharacterLoaded || State->bDead || !Skill || !State->CanUseSkill(*Skill) ||
        Skill->LearnedLevel!=Level || Level<1 || Level>UE_ARRAY_COUNT(PetBuffRanks) || !IsCastingStationary(*this) ||
        State->SkillCooldownRemaining(PowerOfPet,Now)>0. || ActivePets(GetWorld(),GetController()).IsEmpty())
    {
        CancelSkillCast();
        return;
    }
    const auto& Rank=PetBuffRanks[Level-1];
    if (!State->SpendMana(State->EffectiveSkillMana(Rank.Mana,PowerOfPet)))
    {
        CancelSkillCast();
        return;
    }
    BuffActiveCompanions(PowerOfPet,Level,Rank.Duration);
    State->RecordSkillCooldown(PowerOfPet,State->EffectiveSkillCooldown(Rank.Cooldown,PowerOfPet),Now);
    FinishSkillAction();
    State->StatsChanged.Broadcast();
    State->ForceNetUpdate();
}

void ACelestCharacter::ServerCastLifeTransfer_Implementation(int32 Bar,int32 Index,int32 CompanionSlot)
{
    auto* State=GetPlayerState<ACelestPlayerState>();
    auto* PC=Cast<ACelestPlayerController>(GetController());
    if (!HasAuthority() || !PC || !State || !State->bCharacterLoaded || State->bDead || State->Health.Current<=0. ||
        CastingSkill || bDashActive || GetWorldTimerManager().IsTimerActive(ArrowWaveTimer) || !IsCastingStationary(*this)) return;
    const auto* Binding=State->Progress.ToolbarSkills.FindByPredicate([=](const auto& Entry)
        {return Entry.Bar==Bar && Entry.Index==Index && Entry.Number==LifeTransfer;});
    const auto* Skill=Binding ? State->Skills.FindByPredicate([](const auto& Entry){return Entry.Number==LifeTransfer;}) : nullptr;
    if (!Skill || !Skill->bLearnedLevelKnown || Skill->LearnedLevel<1 ||
        Skill->LearnedLevel>UE_ARRAY_COUNT(LifeTransferRanks) || !State->CanUseSkill(*Skill) ||
        State->SkillCooldownRemaining(LifeTransfer,GetWorld()->GetTimeSeconds())>0.) return;
    const auto Active=ActivePets(GetWorld(),PC);
    auto* const* Target=Active.FindByPredicate([=](const auto* Pet){return Pet->GetHudFormationSlot()==CompanionSlot;});
    if (!Target)
    {
        PC->ClientInventoryNotice(TEXT("Wähle einen beschworenen Begleiter für Lebenstransfer."));
        return;
    }
    CancelHealingAura();
    StopAutoAttack();
    CastingSkill=LifeTransfer;
    CastAction.HealingLevel=Skill->LearnedLevel;
    CastAction.SupportTarget=*Target;
    const auto& Rank=LifeTransferRanks[CastAction.HealingLevel-1];
    BeginSkillAction(LifeTransferCastSeconds+LifeTransferPulseCount*Rank.Interval);
    GetWorldTimerManager().SetTimer(CastAction.Timer,this,&ACelestCharacter::PulseLifeTransfer,LifeTransferCastSeconds+Rank.Interval,false);
}

void ACelestCharacter::PulseLifeTransfer()
{
    auto* State=GetPlayerState<ACelestPlayerState>();
    auto* Target=CastAction.SupportTarget.Get();
    const auto* Skill=State ? State->Skills.FindByPredicate([](const auto& Entry){return Entry.Number==LifeTransfer;}) : nullptr;
    const int32 Level=CastAction.HealingLevel;
    if (!HasAuthority() || CastingSkill!=LifeTransfer || !State || !State->bCharacterLoaded || State->bDead ||
        !Skill || Skill->LearnedLevel!=Level || Level<1 || Level>UE_ARRAY_COUNT(LifeTransferRanks) ||
        !State->CanUseSkill(*Skill) || !IsCastingStationary(*this) ||
        bDashActive || !IsValid(Target) || !Target->IsAlive() || Target->GetOwner()!=GetController())
    {
        CancelSkillCast();
        return;
    }
    const auto& Rank=LifeTransferRanks[Level-1];
    if (State->Health.Current<=Rank.HealthCost || !State->Mana.bReady || !State->SpendMana(Rank.ManaCost))
    {
        CancelSkillCast();
        return;
    }
    State->ChangeHealth(-Rank.HealthCost);
    Target->Heal(Rank.Heal);
    if (++CastAction.SupportPulses==1)
    {
        State->RecordSkillCooldown(LifeTransfer,State->EffectiveSkillCooldown(Rank.Cooldown,LifeTransfer),GetWorld()->GetTimeSeconds());
        State->StatsChanged.Broadcast();
        State->ForceNetUpdate();
    }
    if (CastAction.SupportPulses>=LifeTransferPulseCount) FinishSkillAction();
    else GetWorldTimerManager().SetTimer(CastAction.Timer,this,&ACelestCharacter::PulseLifeTransfer,Rank.Interval,false);
}

void CelestCompanions::RestoreSummoned(ACelestPlayerController* Player)
{
    auto* State=Player->GetPlayerState<ACelestPlayerState>();
    auto* Pawn=Cast<ACelestCharacter>(Player->GetPawn());
    if (!Pawn || !Pawn->HasAuthority() || !State || !State->bCharacterLoaded || State->bDead) return;
    auto Active=ActivePets(Pawn->GetWorld(),Player);
    for (int32 Slot=0; Slot<FormationCapacity && Active.Num()<SummonLimit(*State); ++Slot)
    {
        const auto* Pet=State->Progress.Companions.FindByPredicate([Slot](const auto& Entry)
            {return Entry.FormationSlot==Slot && Entry.bSummoned;});
        if (Pet && !Active.ContainsByPredicate([Pet](const auto* Actor){return Actor->PetId==Pet->Id;}))
            if (auto* Actor=SpawnCompanion(Player,Pawn,*Pet,Active,true)) Active.Add(Actor);
    }
}

void CelestCompanions::AwardActiveExperience(UWorld* World,ACelestPlayerController* Player,int64 Award,const ACelestCreature& Creature)
{
    auto* State=Player->GetPlayerState<ACelestPlayerState>();
    const auto* Breed=State ? State->Skills.FindByPredicate([](const auto& Skill){return Skill.Number==138;}) : nullptr;
    if (!State || Award<=0) return;
    for (auto* Actor : ActivePets(World,Player))
    {
        auto* Pet=State->Progress.Companions.FindByPredicate([&](const auto& Entry){return Entry.Id==Actor->PetId;});
        if (!Pet) continue;
        if (Creature.HasCompanionContribution(Actor)) AwardTrustKill(*Pet);
        if (Breed && GrantExperience(*Pet,State->GetStatProfile(),Award,Breed->LearnedLevel))
            Actor->UpdateLevel(Pet->Level);
    }
}

void ACelestPlayerController::ServerFeedCompanion_Implementation(const FString& PetId,const FString& ItemId,int32 Revision)
{
    if(PetId.Len()==32&&ItemId.Len()==32)
        if(auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>())Mode->FeedCompanion(this,PetId,ItemId,Revision);
}

void ACelestGameMode::FeedCompanion(ACelestPlayerController* Player,const FString& PetId,const FString& ItemId,int32 Revision)
{
    auto* State=InteractionPlayer(Player);
    if(!State||Revision!=State->Progress.Inventory.Revision)return;
    auto& Bag=State->Progress.Inventory;
    auto* Pet=State->Progress.Companions.FindByPredicate([&](const auto& Entry){return Entry.Id==PetId;});
    const auto* Item=Bag.Entries.FindByPredicate([&](const auto& Entry){return Entry.InstanceId==ItemId;});
    if(!Pet||!Item)return;
    const auto Active=ActivePets(GetWorld(),Player);
    auto* const* Found=Active.FindByPredicate([&](const auto* Actor){return Actor->PetId==PetId&&Actor->IsAlive();});
    if(!Found)return;
    auto* Actor=*Found;
    const int32 Diet=CelestCompanions::FoodDiet(Item->DefinitionId);
    if(!CelestCompanions::AcceptsFood(Pet->Variant,Item->DefinitionId)||
        (Pet->Variant==TEXT("world-blue-slime")&&Pet->LockedDiet&&Diet!=Pet->LockedDiet))
    {Actor->RejectFeeding();return;}
    Actor->UpdateCareClock();
    auto Updated=*Pet;
    if(!CelestCompanions::FeedFood(Updated,Item->DefinitionId)||!Bag.ConsumeOne(ItemId))return;
    *Pet=MoveTemp(Updated);
    Actor->UpdateLevel(Pet->Level);
    Actor->UpdateCareClock();
    CompleteInventoryMutation(Player);
    Actor->ConfirmFeeding();
}

void ACelestPlayerController::SelectCompanionSlot(int32 Slot)
{
    auto* State=GetPlayerState<ACelestPlayerState>();
    if (!State || !State->bCharacterLoaded || Slot<0 || Slot>=CelestCompanions::FormationCapacity) return;
    CompanionSelection=Slot;
    ServerSelectCompanion(Slot);
    State->StatsChanged.Broadcast();
}

void ACelestPlayerController::OfferCaughtCompanionName(const FString& Id)
{
    if (!HasAuthority()) return;
    const auto* State=GetPlayerState<ACelestPlayerState>();
    const auto* Pet=State ? State->Progress.Companions.FindByPredicate([&](const auto& Entry){return Entry.Id==Id;}) : nullptr;
    if (!Pet) return;
    PendingPetName=Id;
    ClientOfferCompanionName(Id,CelestCompanions::DisplayName(*Pet));
}

void ACelestPlayerController::ClientOfferCompanionName_Implementation(const FString& Id,const FString& Original)
{
    if (!IsLocalController() || !GetLocalPlayer()) return;
    if (PetNameWindow) PetNameWindow->RemoveFromParent();
    PetNameWindow=CreateWidget<UCelestPetNameWidget>(this);
    if (!PetNameWindow) return;
    PetNameWindow->Configure(Id,Original);
    PetNameWindow->AddToViewport(60);
    CancelAttackApproach();
    if (auto* PawnCharacter=Cast<ACelestCharacter>(GetPawn())) PawnCharacter->ServerCancelCombatAction();
    ApplyGameInputMode();
    PetNameWindow->FocusName();
}

void ACelestPlayerController::ServerNameCaughtCompanion_Implementation(const FString& Id,const FString& Name)
{
    if (Id==LastNamedPet && !Id.IsEmpty()) { ClientCompanionNameResult(Id,TEXT("")); return; }
    auto* State=GetPlayerState<ACelestPlayerState>();
    auto* Pet=State ? State->Progress.Companions.FindByPredicate([&](const auto& Entry){return Entry.Id==Id;}) : nullptr;
    if (!State || !State->bCharacterLoaded || Id.IsEmpty() || PendingPetName!=Id || !Pet || !Pet->Name.IsEmpty())
    {
        ClientCompanionNameResult(Id,TEXT("Dieser Begleiter kann gerade keinen Namen erhalten."));
        return;
    }
    if (!CelestCompanions::IsValidName(Name))
    {
        ClientCompanionNameResult(Id,TEXT("Bitte 3–20 Buchstaben, Ziffern, _ oder - eingeben."));
        return;
    }
    Pet->Name=Name;
    PendingPetName.Reset();
    LastNamedPet=Id;
    for (auto* Actor : ActivePets(GetWorld(),this))
        if (Actor->PetId==Id) Actor->UpdateLevel(Pet->Level);
    State->StatsChanged.Broadcast();
    State->ForceNetUpdate();
    if (auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>()) Mode->SaveLifecycle(this);
    ClientCompanionNameResult(Id,TEXT(""));
}

void ACelestPlayerController::ClientCompanionNameResult_Implementation(const FString& Id,const FString& Error)
{
    if (!PetNameWindow || !PetNameWindow->IsForPet(Id)) return;
    if (!Error.IsEmpty()) { PetNameWindow->ShowError(Error); return; }
    PetNameWindow->RemoveFromParent();
    PetNameWindow=nullptr;
    ApplyGameInputMode();
}

void ACelestPlayerController::SetCompanionFocus(int32 Slot)
{
    if (Slot==CompanionFocus) return;
    if (Slot!=INDEX_NONE)
    {
        const auto Active=ActivePets(GetWorld(),this);
        if (!Active.ContainsByPredicate([Slot](const auto* Pet){return Pet->GetHudFormationSlot()==Slot;})) return;
        const bool bWasApproaching=ApproachTarget.IsValid();
        CancelAttackApproach();
        if (auto* PawnCharacter=Cast<ACelestCharacter>(GetPawn()); PawnCharacter && (PawnCharacter->bAutoAttackActive || bWasApproaching))
            PawnCharacter->ServerCancelCombatAction();
    }
    CompanionFocus=Slot;
    if (auto* Enemy=TrainingTarget.Get(); Enemy && Enemy->IsAlive())
        Enemy->SetSelected(CompanionFocus==INDEX_NONE);
    if (auto* State=GetPlayerState<ACelestPlayerState>()) State->StatsChanged.Broadcast();
}

void ACelestPlayerController::CycleCompanionSelection()
{
    if (!IsTrainingInputAllowed()) return;
    const auto Active=ActivePets(GetWorld(),this);
    for (int32 Slot=CompanionFocus+1; Slot<CelestCompanions::FormationCapacity; ++Slot)
    {
        if (Active.ContainsByPredicate([Slot](const auto* Pet){return Pet->GetHudFormationSlot()==Slot;}))
        {
            SetCompanionFocus(Slot);
            return;
        }
    }
    SetCompanionFocus(INDEX_NONE);
}

void ACelestPlayerController::ServerSelectCompanion_Implementation(int32 Slot)
{
    const auto* State=GetPlayerState<ACelestPlayerState>();
    if (State && State->bCharacterLoaded && Slot>=0 && Slot<CelestCompanions::FormationCapacity)
        CompanionSelection=Slot;
}

FString ACelestPlayerController::SelectedCompanionId() const
{
    const auto* State=GetPlayerState<ACelestPlayerState>();
    const auto* Pet=State ? State->Progress.Companions.FindByPredicate([this](const auto& Entry)
        {return Entry.FormationSlot==CompanionSelection;}) : nullptr;
    return Pet ? Pet->Id : FString{};
}

void ACelestPlayerController::RequestMoveCompanion(const FString& Id,int32 FormationSlot,int32 BagSlot)
{
    const auto* State=GetPlayerState<ACelestPlayerState>();
    if (bEnteredGame && State) ServerMoveCompanion(Id,FormationSlot,BagSlot,State->Progress.Inventory.Revision);
}

void ACelestPlayerController::ServerMoveCompanion_Implementation(const FString& Id,int32 FormationSlot,int32 BagSlot,int32 Revision)
{
    if (Id.Len()==32)
        if (auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>()) Mode->MoveCompanion(this,Id,FormationSlot,BagSlot,Revision);
}

void ACelestGameMode::MoveCompanion(ACelestPlayerController* Player,const FString& Id,int32 FormationSlot,int32 BagSlot,int32 Revision)
{
    auto* State=InteractionPlayer(Player);
    if (!State || State->Progress.Inventory.Revision!=Revision) return;
    const auto Active=ActivePets(GetWorld(),Player,true);
    for (const auto* Actor : Active)
    {
        const auto* Pet=State->Progress.Companions.FindByPredicate([&](const auto& Entry){return Entry.Id==Actor->PetId;});
        if (Actor->PetId==Id || (Pet && FormationSlot>=0 && Pet->FormationSlot==FormationSlot))
        {
            Player->ClientInventoryNotice(TEXT("Rufe den Begleiter vor dem Verschieben zurück."));
            return;
        }
    }
    if (CelestCompanions::Move(State->Progress,Id,FormationSlot,BagSlot)) CompleteInventoryMutation(Player);
}

bool ACelestGameMode::CanUseCompanion(ACelestPlayerController* Player,const FString& Id,bool bRecall)
{
    const auto* State=InteractionPlayer(Player);
    if (!State || !Cast<ACelestCharacter>(Player->GetPawn()) || Id.IsEmpty() ||
        !State->Progress.Companions.ContainsByPredicate([&](const auto& Pet){return Pet.Id==Id && Pet.FormationSlot>=0;}))
        return false;
    const auto Active=ActivePets(GetWorld(),Player,true);
    const bool bAlreadyOut=Active.ContainsByPredicate([&](const auto* Pet){return Pet->PetId==Id;});
    if (bRecall) return bAlreadyOut&&!Active.ContainsByPredicate([&](const auto* Pet){return Pet->PetId==Id&&Pet->IsRecalling();});
    return !bAlreadyOut && Active.Num()<SummonLimit(*State);
}

bool ACelestGameMode::UseCompanion(ACelestPlayerController* Player,const FString& Id,bool bRecall,double Mana,double Cooldown)
{
    if (!CanUseCompanion(Player,Id,bRecall)) return false;
    auto* Pawn=CastChecked<ACelestCharacter>(Player->GetPawn());
    auto* State=Player->GetPlayerState<ACelestPlayerState>();
    auto* Pet=State->Progress.Companions.FindByPredicate([&](const auto& Entry){return Entry.Id==Id;});
    const auto Active=ActivePets(GetWorld(),Player,true);
    ACelestCompanionActor* Actor=nullptr;
    if (bRecall) Actor=*Active.FindByPredicate([&](const auto* Pet){return Pet->PetId==Id;});
    else
    {
        Actor=SpawnCompanion(Player,Pawn,*Pet,Active,false);
        if (!Actor)
        {
            Player->ClientInventoryNotice(TEXT("Hier ist kein Platz zum Beschwören."));
            return false;
        }
    }
    if (!State->SpendMana(Mana))
    {
        if (!bRecall) Actor->Destroy();
        return false;
    }
    const bool bAnimatedRecall=bRecall&&Actor->StartPortalRecall();
    const bool bPortalEntry=!bRecall&&Actor->StartPortalSummon(-Pawn->GetActorRightVector());
    const FTransform PortalTransform=bPortalEntry?Actor->PortalSummonTransform():
        FTransform(FRotator(0,Pawn->GetActorRotation().Yaw-90.,0),Actor->GetActorLocation()-FVector(0,0,21));
    if (!bAnimatedRecall) if (auto* Portal=GetWorld()->SpawnActorDeferred<ACelestCompanionPortal>(ACelestCompanionPortal::StaticClass(),PortalTransform))
    {
        Portal->Initialize(bRecall,bPortalEntry?Actor->GetSummonProfile():nullptr,
            bPortalEntry?Actor->GetSummonStartedAt():-1.,Actor->GetSummonSize());
        Portal->FinishSpawning(PortalTransform);
        if(bPortalEntry)Actor->AttachSummonPortal(Portal);
    }
    for (auto& Entry : State->Progress.Companions)
        Entry.bSummoned=Entry.Id==Id ? !bRecall : Active.ContainsByPredicate([&](const auto* Deployed){return Deployed->PetId==Entry.Id&&!Deployed->IsRecalling();});
    if (bRecall&&!bAnimatedRecall) Actor->Destroy();
    State->RecordSkillCooldown(bRecall ? Recall : Summon,Cooldown,GetWorld()->GetTimeSeconds());
    State->StatsChanged.Broadcast();
    State->ForceNetUpdate();
    SaveInventoryChange(Player);
    return true;
}

void ACelestGameMode::RemoveCompanions(ACelestPlayerController* Player)
{
    for (auto* Pet : ActivePets(GetWorld(),Player,true)) Pet->Destroy();
}

void ACelestCharacter::ServerOrderCompanionAttack_Implementation(ACelestCreature* Target)
{
    auto* Player=Cast<ACelestPlayerController>(GetController());
    auto* State=GetPlayerState<ACelestPlayerState>();
    if (!HasAuthority() || !Player || !State || !State->bCharacterLoaded || State->bDead) return;
    if (Target && (!IsValid(Target) || !Target->IsAlive() || Target->GetWorld()!=GetWorld() ||
        State->Health.Current<=0 || !ValidateSkillTarget(Target,CelestTargeting::ReleaseRange))) return;
    int32 OrderedPets=0;
    for (AActor* Owned : Player->Children)
        if (auto* Pet=Cast<ACelestCompanionActor>(Owned); IsValid(Pet) && Pet->IsAlive())
        {
            Pet->SetOrderedTarget(Target);
            ++OrderedPets;
        }
    if (OrderedPets && FParse::Param(FCommandLine::Get(),TEXT("CelestInventoryTestPickups")))
        UE_LOG(LogTemp,Display,TEXT("[CelestPetOrder] target=%s pets=%d"),*GetNameSafe(Target),OrderedPets);
}

void ACelestCharacter::StartCompanionCast(const FCelestSkillSummary& Skill)
{
    auto* State=GetPlayerState<ACelestPlayerState>();
    auto* Player=Cast<ACelestPlayerController>(GetController());
    auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>();
    if (!State || !Player || !Mode) return;
    const bool bRecall=Skill.Number==Recall;
    const FString Id=Player->SelectedCompanionId();
    if (!Mode->CanUseCompanion(Player,Id,bRecall))
    {
        Player->ClientInventoryNotice(bRecall ? TEXT("Der ausgewählte Begleiter ist nicht beschworen.")
            : TEXT("Wähle einen Begleiter in der Formation und prüfe das Beschwörungslimit."));
        return;
    }
    if (!State->CanAffordSkillMana(5.,Skill.Number) || State->SkillCooldownRemaining(Skill.Number,GetWorld()->GetTimeSeconds())>0. ||
        (!bRecall && (GetVelocity().SizeSquared2D()>25. || GetCharacterMovement()->IsFalling()))) return;
    const double Duration=bRecall ? 0. : State->EffectiveSkillCast(1.,Skill.Number);
    CastAction=FCelestCastContext{};
    CastAction.CompanionId=Id;
    CastingSkill=Skill.Number;
    BeginSkillAction(Duration);
    if (Duration<=0.) CompleteCompanionCast();
    else GetWorldTimerManager().SetTimer(CastAction.Timer,this,&ACelestCharacter::CompleteSkillCast,Duration,false);
}

void ACelestCharacter::CompleteCompanionCast()
{
    auto* State=GetPlayerState<ACelestPlayerState>();
    auto* Player=Cast<ACelestPlayerController>(GetController());
    auto* Mode=GetWorld()->GetAuthGameMode<ACelestGameMode>();
    const int32 Number=CastingSkill;
    const auto* Skill=State ? State->Skills.FindByPredicate([Number](const auto& Entry){return Entry.Number==Number;}) : nullptr;
    if (!Skill || Skill->LearnedLevel<1 || !State->CanUseSkill(*Skill) || !Mode ||
        State->SkillCooldownRemaining(Number,GetWorld()->GetTimeSeconds())>0. ||
        (Number==Summon && (GetVelocity().SizeSquared2D()>25. || GetCharacterMovement()->IsFalling())) ||
        !Mode->UseCompanion(Player,CastAction.CompanionId,Number==Recall,State->EffectiveSkillMana(5.,Number),
            State->EffectiveSkillCooldown(5.,Number)))
    {
        CancelSkillCast();
        return;
    }
    FinishSkillAction();
}
