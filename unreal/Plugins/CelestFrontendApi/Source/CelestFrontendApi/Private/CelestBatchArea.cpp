#include "CelestBatchArea.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestCombatDamage.h"
#include "CelestCombatHit.h"
#include "CelestCombatRange.h"
#include "CelestPhysicalArea.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Net/UnrealNetwork.h"
namespace
{
 double N(const TSharedPtr<FJsonObject>& P,const TCHAR* K,double Default=0){double V;return P->TryGetNumberField(K,V)?V:Default;}
 bool B(const TSharedPtr<FJsonObject>& P,const TCHAR* K){bool V;return P->TryGetBoolField(K,V)&&V;}
 FString S(const TSharedPtr<FJsonObject>& P,const TCHAR* K){FString V;P->TryGetStringField(K,V);return V;}
 TSharedPtr<FJsonObject> Read(const FString& Text){TSharedPtr<FJsonObject> P;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),P);return P;}
 bool Known(int32 N){for(int32 V:{8,9,31,40,48,56,62,99,106,109,110,112,118,127,180,217,227,235,239,256,258})if(N==V)return true;return false;}
 void Shuffle(TArray<ACelestCreature*>& Targets){for(int32 I=Targets.Num()-1;I>0;--I)Targets.Swap(I,FMath::RandRange(0,I));}
}
bool CelestBatchArea::Validate(const TSharedPtr<FJsonObject>& P,int32 Number)
{
 if(!P.IsValid()||!Known(Number)||N(P,TEXT("version"))!=1||N(P,TEXT("number"))!=Number)return false;
 for(const TCHAR* K:{TEXT("radius"),TEXT("length"),TEXT("width"),TEXT("angle"),TEXT("maxTargets"),TEXT("followSpeed"),TEXT("duration"),TEXT("healFraction"),TEXT("healthFraction"),TEXT("knockback"),TEXT("threat")}){double V;if(!P->TryGetNumberField(K,V)||!FMath::IsFinite(V)||V<0||V>1e9)return false;}
 if(N(P,TEXT("radius"))>5000||N(P,TEXT("length"))>5000||N(P,TEXT("width"))>5000||N(P,TEXT("angle"))>180||N(P,TEXT("maxTargets"))>100||N(P,TEXT("duration"))>120||N(P,TEXT("healthFraction"))>=1||N(P,TEXT("healFraction"))>1||N(P,TEXT("followSpeed"))>2)return false;
 if(S(P,TEXT("shape"))!=TEXT("circle")&&S(P,TEXT("shape"))!=TEXT("rectangle")&&S(P,TEXT("shape"))!=TEXT("cone"))return false;
 if(S(P,TEXT("center"))!=TEXT("caster")&&S(P,TEXT("center"))!=TEXT("selectedTarget")&&S(P,TEXT("center"))!=TEXT("skillCenter"))return false;
 const TArray<TSharedPtr<FJsonValue>>* Phases;if(!P->TryGetArrayField(TEXT("phases"),Phases)||Phases->IsEmpty()||Phases->Num()>64)return false;
 double Previous=-1;for(const auto& V:*Phases){const TSharedPtr<FJsonObject>* Q;if(!V->TryGetObject(Q))return false;for(const TCHAR* K:{TEXT("at"),TEXT("base"),TEXT("multiplier")}){double X;if(!(*Q)->TryGetNumberField(K,X)||!FMath::IsFinite(X)||X<0||X>1e9)return false;}if(N(*Q,TEXT("at"))<Previous||N(*Q,TEXT("at"))>120)return false;Previous=N(*Q,TEXT("at"));bool Flag;if(!(*Q)->TryGetBoolField(TEXT("physical"),Flag)||!(*Q)->TryGetBoolField(TEXT("attack"),Flag))return false;const auto Mode=S(*Q,TEXT("mode"));if(Mode==TEXT("plate")&&Number!=256)return false;if(Mode!=TEXT("area")&&Mode!=TEXT("primary")&&Mode!=TEXT("plate"))return false;}
 const TArray<TSharedPtr<FJsonValue>>* Effects;if(!P->TryGetArrayField(TEXT("effects"),Effects)||Effects->Num()>16)return false;
 for(const auto& V:*Effects){const TSharedPtr<FJsonObject>* E;if(!V->TryGetObject(E))return false;for(const TCHAR* K:{TEXT("value"),TEXT("seconds"),TEXT("stack"),TEXT("cap")}){double X;if(!(*E)->TryGetNumberField(K,X)||!FMath::IsFinite(X)||X<0||X>1e9)return false;}}
 if((Number==109||Number==127||Number==180)&&!B(P,TEXT("resourceGate")))return false;
 if(Number==256){const TSharedPtr<FJsonObject>* SP;if(!P->TryGetObjectField(TEXT("splinters"),SP))return false;for(const TCHAR* K:{TEXT("near"),TEXT("far"),TEXT("depth"),TEXT("max"),TEXT("fraction")}){double V;if(!(*SP)->TryGetNumberField(K,V)||!FMath::IsFinite(V)||V<=0||V>5000)return false;}if(N(*SP,TEXT("fraction"))>1||N(*SP,TEXT("max"))>100)return false;}
 return true;
}
bool CelestBatchArea::Contains(const TSharedPtr<FJsonObject>& P,FVector Center,FVector Forward,FVector Position)
{
 const FVector D=Position-Center;const double X=FVector::DotProduct(D,Forward.GetSafeNormal2D()),Y=FVector::DotProduct(D,FVector::CrossProduct(FVector::UpVector,Forward.GetSafeNormal2D()));
 if(FMath::Abs(D.Z)>250)return false;
 if(S(P,TEXT("shape"))==TEXT("rectangle"))return X>=0&&X<=N(P,TEXT("length"))&&FMath::Abs(Y)<=N(P,TEXT("width"))*.5;
 if(D.SizeSquared2D()>FMath::Square(N(P,TEXT("radius")))||D.SizeSquared2D()<FMath::Square(N(P,TEXT("innerRadius"))))return false;
 return S(P,TEXT("shape"))!=TEXT("cone")||D.IsNearlyZero()||X>=D.Size2D()*FMath::Cos(FMath::DegreesToRadians(N(P,TEXT("angle"))));
}
ACelestBatchArea::ACelestBatchArea(){PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.TickInterval=.05f;SetReplicates(false);PlatformMesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Platform"));RootComponent=PlatformMesh;PlatformMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);PlatformMesh->SetVisibility(false);}
bool ACelestBatchArea::Initialize(ACelestCharacter* C,ACelestCreature* T,int32 Num,const FCelestProjectileRank& R,const TSharedPtr<FJsonObject>& P,double Sacrificed)
{
 if(!HasAuthority()||!IsValid(C)||!CelestBatchArea::Validate(P,Num))return false;auto* State=C->GetPlayerState<ACelestPlayerState>();if(!State)return false;
 Caster=C;Primary=T;Number=Num;Rank=R;Plan=P;SacrificedHealth=Sacrificed;LifeId=State->CombatLifeId;ActionId=State->BeginTargetPassiveAction(Num);StartedAt=GetWorld()->GetTimeSeconds();if(Number==99){State->UnderworldProtectionUntil=StartedAt+3;State->UnderworldProtectionLifeId=State->CombatLifeId;}Forward=C->GetActorForwardVector().GetSafeNormal2D();SetActorLocation(S(P,TEXT("center"))==TEXT("caster")?C->GetActorLocation():T->GetActorLocation());if(Number==258){EffectCenter=GetActorLocation();bPlatform=true;SetReplicates(true);SetReplicateMovement(true);PlatformStart=GetActorLocation()-FVector(0,0,C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+62.5);SetActorLocation(PlatformStart);OnRep_Platform();C->SetBase(PlatformMesh);ForceNetUpdate();}
 Tick(0);return true;
}
void ACelestCharacter::StartBatchArea(const FCelestSkillSummary& Skill,const FCelestProjectileRank& Rank,ACelestCreature* Target)
{
 auto* State=GetPlayerState<ACelestPlayerState>();auto Plan=Read(Rank.AreaExecutionJson);if(!State||!CelestBatchArea::Validate(Plan,Skill.Number))return;
 if(B(Plan,TEXT("resourceGate"))){if(auto* PC=Cast<ACelestPlayerController>(GetController()))PC->ClientInventoryNotice(TEXT("Sonderressource: Anschluss folgt im vereinbarten Ressourcen-Schritt."));return;}
 if(S(Plan,TEXT("center"))!=TEXT("caster")&&!ValidateSkillTarget(Target,1000))return;
 if(Skill.Number==258&&GetMovementBase()&&Cast<ACelestBatchArea>(GetMovementBase()->GetOwner()))return;
 if(GetVelocity().SizeSquared2D()>25||GetCharacterMovement()->IsFalling()||!State->CanPayAttackSkill(Rank.Mana,State->Health.Maximum*N(Plan,TEXT("healthFraction"))))return;
 CancelHealingAura();CancelMeleeAutoAttack();CastingSkill=Skill.Number;CastingRank=Rank;SkillTarget=Target;bWantsToRun=false;BeginSkillAction(Rank.CastSeconds);
 if(Target)MulticastArrowFacing(Target->GetActorLocation());
 if(Rank.CastSeconds<=0)CompleteBatchArea();else GetWorldTimerManager().SetTimer(SkillCastTimer,this,&ACelestCharacter::CompleteBatchArea,Rank.CastSeconds,false);
}
void ACelestCharacter::CompleteBatchArea()
{
 if(bBatchEnergyActive)return;
 const int32 Num=CastingSkill;const auto Rank=CastingRank;auto P=Read(Rank.AreaExecutionJson);auto* State=GetPlayerState<ACelestPlayerState>();auto* Target=SkillTarget.Get();const auto* Skill=State?State->Skills.FindByPredicate([=](const auto& X){return X.Number==Num;}):nullptr;
 if(!Num||!State||!Skill||!State->bCharacterLoaded||State->bDead||State->Health.Current<=0||!State->CanUseSkill(*Skill)||State->SkillCooldownRemaining(Num,GetWorld()->GetTimeSeconds())>0||!CelestBatchArea::Validate(P,Num)||GetVelocity().SizeSquared2D()>25||GetCharacterMovement()->IsFalling()||(S(P,TEXT("center"))!=TEXT("caster")&&!ValidateSkillTarget(Target,1000))){CancelSkillCast();return;}
 const double Sacrifice=State->Health.Maximum*N(P,TEXT("healthFraction"));if(!State->CanPayAttackSkill(Rank.Mana,Sacrifice)){CancelSkillCast();return;}
 FActorSpawnParameters Params;Params.Owner=this;auto* Area=GetWorld()->SpawnActor<ACelestBatchArea>(GetActorLocation(),FRotator::ZeroRotator,Params);if(!Area){CancelSkillCast();return;}
 if(!State->PayAttackSkill(Rank.Mana,Sacrifice)){Area->Destroy();CancelSkillCast();return;}
 const double Now=GetWorld()->GetTimeSeconds();State->SkillCooldowns.RemoveAll([=](const auto& CD){return CD.Number==Num||CD.Until<=Now;});FCelestSkillCooldown CD;CD.Number=Num;CD.Duration=State->EffectiveSkillCooldown(Rank.CooldownSeconds,Num);CD.Until=Now+CD.Duration;State->SkillCooldowns.Add(CD);
 bBatchEnergyActive=Num==99;CastingSkill=bBatchEnergyActive?99:0;SkillTarget.Reset();GetWorldTimerManager().ClearTimer(SkillCastTimer);State->StatsChanged.Broadcast();State->ForceNetUpdate();
 if(!Area->Initialize(this,Target,Num,Rank,P,Sacrifice)){Area->Destroy();return;}State->TriggerOwnAttackPassives();
}
void ACelestBatchArea::Tick(float Delta)
{
 Super::Tick(Delta);if(!Plan.IsValid())return;auto* C=Caster.Get();auto* State=C?C->GetPlayerState<ACelestPlayerState>():nullptr;
 if(!State||!State->bCharacterLoaded||State->CombatLifeId!=LifeId||((State->bDead||State->Health.Current<=0)&&!(Number==99&&PhaseIndex>0))){Destroy();return;}
 const double Age=GetWorld()->GetTimeSeconds()-StartedAt;
 if(bPlatform){const double Rise=125*FMath::Clamp(Age/.85,0.,1.);const FVector DeltaRise(0,0,Rise-LastRise);if(DeltaRise.Z>0){FCollisionQueryParams Query(SCENE_QUERY_STAT(CelestPlatformCeiling),false);Query.AddIgnoredActor(C);Query.AddIgnoredActor(this);FHitResult Hit;const auto* Capsule=C->GetCapsuleComponent();if(!GetWorld()->SweepSingleByChannel(Hit,C->GetActorLocation(),C->GetActorLocation()+DeltaRise,C->GetActorQuat(),ECC_Pawn,FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),Capsule->GetScaledCapsuleHalfHeight()),Query)){SetActorLocation(PlatformStart+FVector(0,0,Rise));LastRise=Rise;}}}

 if(Number==99)SetActorLocation(C->GetActorLocation());
 if(N(Plan,TEXT("followSpeed"))>0&&Primary.IsValid())SetActorLocation(FMath::VInterpConstantTo(GetActorLocation(),Primary->GetActorLocation(),Delta,285*N(Plan,TEXT("followSpeed"))));
 if(Number==118&&Age<N(Plan,TEXT("duration")))for(TActorIterator<ACelestCreature> It(GetWorld());It;++It){const double Dist=FVector::Dist2D(It->GetActorLocation(),GetActorLocation()),Radius=N(Plan,TEXT("pullRadius"));if(Dist<=Radius&&Radius>0){const double Fraction=Dist/Radius;It->ApplyPullStep(GetActorLocation(),285*(Fraction<=.3?1.1:Fraction<=.7?1.:.9)*Delta);}}
 if(Number==40){if(Age<N(Plan,TEXT("duration"))&&CelestBatchArea::Contains(Plan,AreaCenter(),Forward,C->GetActorLocation()))State->AreaMagicalAttackBonuses.Add(this,N(Plan,TEXT("alliedMagicBonus")));else State->AreaMagicalAttackBonuses.Remove(this);}
 const auto& Phases=Plan->GetArrayField(TEXT("phases"));
 while(PhaseIndex<Phases.Num()&&N(Phases[PhaseIndex]->AsObject(),TEXT("at"))<=Age+1e-6){const auto Phase=Phases[PhaseIndex++]->AsObject();Pulse(Phase);}
 // Aura effects are maintained independently of the damage cadence; leaving removes only this application.
 for(TActorIterator<ACelestCreature> It(GetWorld());It;++It){auto* T=*It;if(T->bDead)continue;const bool Inside=CelestBatchArea::Contains(Plan,AreaCenter(),Forward,T->GetActorLocation());
 for(const auto& V:Plan->GetArrayField(TEXT("effects"))){auto E=V->AsObject();if(!B(E,TEXT("aura")))continue;const FName Key(*FString::Printf(TEXT("area-%u-%s"),GetUniqueID(),*S(E,TEXT("key"))));if(Inside&&Age<N(Plan,TEXT("duration"))){FCelestDebuffSpec Spec;Spec.Key=Key;Spec.Kind=*S(E,TEXT("kind"));Spec.Stat=*S(E,TEXT("stat"));Spec.Value=N(E,TEXT("value"));Spec.Seconds=.2;T->ApplyDebuffEffect(Number,State,C->GetController(),Spec);AuraTargets.Add(T);}else{const int32 Removed=T->Debuffs.RemoveAll([&](const auto& D){return D.Source==State&&D.Key==Key;});if(Removed){T->OnRep_Debuffs();T->ForceNetUpdate();}}}}
 if(PhaseIndex>=Phases.Num()&&Age>=FMath::Max(N(Plan,TEXT("duration")),N(Phases.Last()->AsObject(),TEXT("at"))))Destroy();
}
void ACelestBatchArea::Pulse(const TSharedPtr<FJsonObject>& Phase)
{
 auto* C=Caster.Get();auto* State=C?C->GetPlayerState<ACelestPlayerState>():nullptr;if(!State)return;
 TArray<ACelestCreature*> Candidates;const auto Mode=S(Phase,TEXT("mode"));
 if(Mode==TEXT("primary")||Mode==TEXT("plate")){if(Primary.IsValid()&&!Primary->bDead)Candidates.Add(Primary.Get());}
 else for(TActorIterator<ACelestCreature> It(GetWorld());It;++It)if(!It->bDead&&CelestBatchArea::Contains(Plan,AreaCenter(),Forward,It->GetActorLocation()))Candidates.Add(*It);
 FCollisionQueryParams Query(SCENE_QUERY_STAT(CelestBatchArea),false);Query.AddIgnoredActor(C);Query.AddIgnoredActor(this);for(TActorIterator<ACelestCreature> It(GetWorld());It;++It)Query.AddIgnoredActor(*It);for(TActorIterator<ACelestCharacter> It(GetWorld());It;++It)Query.AddIgnoredActor(*It);
 Candidates.RemoveAll([&](ACelestCreature* T){FHitResult Hit;return GetWorld()->LineTraceSingleByChannel(Hit,AreaCenter(),T->GetActorLocation(),ECC_Visibility,Query);});
 if(B(Plan,TEXT("random")))Shuffle(Candidates);int32 Max=int32(N(Plan,TEXT("maxTargets")));if(B(Plan,TEXT("groupTargets")))Max=CelestBatchArea::Contains(Plan,AreaCenter(),Forward,C->GetActorLocation())?1:0;
 if((Max>0||B(Plan,TEXT("groupTargets")))&&Candidates.Num()>Max)Candidates.SetNum(Max);
 const bool Physical=B(Phase,TEXT("physical"));const auto Mods=State->SkillModifiers(Number);double Cost,Multiplier;if(!State->AttackSkillModifier(Cost,Multiplier))return;Multiplier*=State->TargetPassiveSkillMultiplier(Number)*(Physical?Mods.PhysicalMultiplier:Mods.MagicalMultiplier)*N(Phase,TEXT("multiplier"),1);
 const double Base=N(Phase,TEXT("base"))+SacrificedHealth*N(Plan,TEXT("sacrificeMultiplier"));const double Attack=B(Phase,TEXT("attack"))?State->CombatStat(Physical&&!B(Plan,TEXT("attackUsesMagic"))?TEXT("physicalAttack"):TEXT("magicalAttack")):0;
 CelestCombat::FDamageParts Raw;if(!CelestCombat::BuildAttack(Physical?CelestCombat::FDamageParts{Base,0}:CelestCombat::FDamageParts{0,Base},Physical?CelestCombat::FDamageParts{Attack,0}:CelestCombat::FDamageParts{0,Attack},Physical?CelestCombat::FDamageParts{1,0}:CelestCombat::FDamageParts{0,1},Physical?CelestCombat::FDamageParts{State->BuffSkillDamageBonus(Number,true)+Mods.FlatPhysical,0}:CelestCombat::FDamageParts{0,State->BuffSkillDamageBonus(Number,false)+Mods.FlatMagical},Raw))return;Raw.Physical*=Multiplier;Raw.Magical*=Multiplier;
 if(Number==48){if(PhaseIndex==1){SnapshotPhysical=Raw.Physical;SnapshotMagical=Raw.Magical;}else{Raw.Physical=SnapshotPhysical*N(Phase,TEXT("multiplier"),1);Raw.Magical=SnapshotMagical*N(Phase,TEXT("multiplier"),1);}}
 double Actual=0;auto Hit=[&](ACelestCreature* T,double Factor,bool Main){auto Parts=Raw;Parts.Physical*=Factor;Parts.Magical*=Factor;auto Event=CelestCombat::HitEvent(Parts,State->Progress.Level);Event.SkillNumber=Number;Event.HitEffects=Rank.HitEffects;Event.Debuffs=Rank.Debuffs;Event.PassiveSource=State;Event.PassiveActionId=ActionId;const double Damage=T->TakeDamage(float(Parts.Total()),Event,C->GetController(),C);Actual+=Damage;
 if(Main&&N(Plan,TEXT("threat"))>0)T->AddThreat(C->GetController(),N(Plan,TEXT("threat")),false);
 if(Damage<=0)return;const int32 Count=++HitCounts.FindOrAdd(T);if(N(Plan,TEXT("knockback"))>0&&!(Number==258&&PhaseIndex>1))T->ApplyKnockback(AreaCenter(),N(Plan,TEXT("knockback")));
 for(const auto& V:Plan->GetArrayField(TEXT("effects"))){auto E=V->AsObject();if(B(E,TEXT("aura"))||(Number==258&&PhaseIndex>1))continue;FCelestDebuffSpec Spec;Spec.Key=*S(E,TEXT("key"));Spec.Kind=*S(E,TEXT("kind"));Spec.Stat=*S(E,TEXT("stat"));Spec.Value=N(E,TEXT("value"));if(N(E,TEXT("stack"))>0)Spec.Value=FMath::Min(N(E,TEXT("cap")),Spec.Value+(Count-1)*N(E,TEXT("stack")));Spec.Seconds=N(E,TEXT("seconds"));T->ApplyDebuffEffect(Number,State,C->GetController(),Spec);}};
 for(auto* T:Candidates){Hit(T,1,true);if(Mode==TEXT("plate")){const FVector Origin=T->GetActorLocation();const FVector Dir=(Origin-C->GetActorLocation()).GetSafeNormal2D(),Right=FVector::CrossProduct(FVector::UpVector,Dir);TArray<ACelestCreature*> Splinters;for(TActorIterator<ACelestCreature> It(GetWorld());It;++It){auto* Other=*It;if(Other==T||Other->bDead)continue;const FVector D=Other->GetActorLocation()-Origin;const double X=FVector::DotProduct(D,Dir),Y=FMath::Abs(FVector::DotProduct(D,Right));const auto SP=Plan->GetObjectField(TEXT("splinters"));const double Depth=N(SP,TEXT("depth"));if(X<0||X>Depth||FMath::Abs(D.Z)>250)continue;const double Width=FMath::Lerp(N(SP,TEXT("near")),N(SP,TEXT("far")),X/Depth);const double Gap=35+X*.2;if(Y>=Gap&&Y<=Gap+Width){FHitResult Wall;if(!GetWorld()->LineTraceSingleByChannel(Wall,Origin,Other->GetActorLocation(),ECC_Visibility,Query))Splinters.Add(Other);}}Shuffle(Splinters);if(Splinters.Num()>4)Splinters.SetNum(4);for(auto* Other:Splinters)Hit(Other,.1,false);}}
 if(N(Plan,TEXT("healFraction"))>0&&CelestBatchArea::Contains(Plan,AreaCenter(),Forward,C->GetActorLocation()))State->ChangeHealth(Actual*N(Plan,TEXT("healFraction")));
 UE_LOG(LogTemp,Display,TEXT("[CelestBatchArea] skill=%d phase=%d targets=%d actual=%.3f"),Number,PhaseIndex,Candidates.Num(),Actual);
}
void ACelestBatchArea::EndPlay(const EEndPlayReason::Type Reason)
{
 auto* C=Caster.Get();auto* State=C?C->GetPlayerState<ACelestPlayerState>():nullptr;if(State&&Plan.IsValid())for(auto W:AuraTargets)if(auto* T=W.Get())for(const auto& V:Plan->GetArrayField(TEXT("effects"))){const auto E=V->AsObject();if(!B(E,TEXT("aura")))continue;const FName Key(*FString::Printf(TEXT("area-%u-%s"),GetUniqueID(),*S(E,TEXT("key"))));T->Debuffs.RemoveAll([&](const auto& D){return D.Source==State&&D.Key==Key;});T->OnRep_Debuffs();T->ForceNetUpdate();}
 if(State)State->AreaMagicalAttackBonuses.Remove(this);
 if(C&&State&&LifeId==State->CombatLifeId&&Number==99&&C->bBatchEnergyActive){C->bBatchEnergyActive=false;C->CastingSkill=0;C->ForceNetUpdate();}
 if(C&&bPlatform&&C->GetMovementBase()==PlatformMesh)C->SetBase(static_cast<UPrimitiveComponent*>(nullptr));
 Super::EndPlay(Reason);
}

void ACelestBatchArea::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(ACelestBatchArea,bPlatform);}
void ACelestBatchArea::OnRep_Platform()
{
 if(!bPlatform)return;PlatformMesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));PlatformMesh->SetWorldScale3D(FVector(2,2,1.25));PlatformMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));PlatformMesh->SetVisibility(true);
}
