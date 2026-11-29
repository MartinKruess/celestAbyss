#include "CelestCooldownPersistence.h"
#include "CelestClassIdentity.h"
#include "CelestArrowProjectile.h"
#include "CelestBatchArea.h"
#include "CelestPlayTypes.h"
#include "CelestCompanionState.h"
#include "CelestCompanionCare.h"
#include "CelestInventoryProtocol.h"
#include "CelestFrontendProtocol.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonWriter.h"
#include "Policies/CondensedJsonPrintPolicy.h"

namespace
{
    bool ArrowEffects(const TSharedPtr<FJsonObject>& Rank,FCelestArrowEffects& Out)
    {
        if(!Rank->HasField(TEXT("arrowEffects")))return true;
        const TSharedPtr<FJsonObject>* E;if(!Rank->TryGetObjectField(TEXT("arrowEffects"),E)||!(*E)->TryGetBoolField(TEXT("guaranteedCritical"),Out.bGuaranteedCritical))return false;
        struct FField{const TCHAR* Key;double* Value;};
        const FField Fields[]={{TEXT("heal"),&Out.Heal},{TEXT("stunChance"),&Out.StunChance},{TEXT("stunSeconds"),&Out.StunSeconds},
            {TEXT("attackSlowFraction"),&Out.AttackSlowFraction},{TEXT("movementSlowFraction"),&Out.MovementSlowFraction},{TEXT("slowSeconds"),&Out.SlowSeconds},
            {TEXT("areaRadiusCentimeters"),&Out.AreaRadiusCentimeters},{TEXT("poisonDamage"),&Out.PoisonDamage},{TEXT("poisonChance"),&Out.PoisonChance},
            {TEXT("poisonSeconds"),&Out.PoisonSeconds},{TEXT("ancestorDamage"),&Out.AncestorDamage}};
        for(const auto& F:Fields)if(!(*E)->TryGetNumberField(F.Key,*F.Value))return false;
        double Count;if(!(*E)->TryGetNumberField(TEXT("ancestorCount"),Count)||!FMath::IsFinite(Count)||Count<0||Count>2||Count!=FMath::FloorToDouble(Count))return false;
        Out.AncestorCount=int32(Count);return Out.IsValid();
    }
    bool DebuffEffects(const TSharedPtr<FJsonObject>& Rank,TArray<FCelestDebuffSpec>& Out)
    {
        if(!Rank->HasField(TEXT("debuffs")))return true;
        const TArray<TSharedPtr<FJsonValue>>* Values;
        if(!Rank->TryGetArrayField(TEXT("debuffs"),Values)||Values->Num()>16)return false;
        TSet<FName> Keys;
        for(const auto& V:*Values)
        {
            const TSharedPtr<FJsonObject>* O;FCelestDebuffSpec E;FString Key,Kind,Stat,Group;
            if(!V->TryGetObject(O)||!(*O)->TryGetStringField(TEXT("key"),Key)||!(*O)->TryGetStringField(TEXT("kind"),Kind)
                ||!(*O)->TryGetStringField(TEXT("stat"),Stat)||!(*O)->TryGetStringField(TEXT("group"),Group)
                ||Key.Len()>96||Group.Len()>96||!(*O)->TryGetNumberField(TEXT("value"),E.Value)
                ||!(*O)->TryGetNumberField(TEXT("seconds"),E.Seconds)||!(*O)->TryGetNumberField(TEXT("chance"),E.Chance)
                ||!(*O)->TryGetNumberField(TEXT("interval"),E.Interval)||!(*O)->TryGetNumberField(TEXT("firstTick"),E.FirstTick))return false;
            FString Status,School;
            if((*O)->HasField(TEXT("status"))&&!(*O)->TryGetStringField(TEXT("status"),Status))return false;
            if((*O)->HasField(TEXT("damageSchool"))&&!(*O)->TryGetStringField(TEXT("damageSchool"),School))return false;
            E.Status=FName(*Status);E.DamageSchool=FName(*School);
            E.Key=FName(*Key);E.Kind=FName(*Kind);E.Stat=FName(*Stat);E.Group=FName(*Group);
            if(!E.IsValid()||Keys.Contains(E.Key))return false;
            Keys.Add(E.Key);Out.Add(E);
        }
        for(const auto& E:Out)if(E.Group!=E.Key&&!Keys.Contains(E.Group))return false;
        return true;
    }
    bool Integer(const TSharedPtr<FJsonObject>& Object, const TCHAR* Name, double Min, double Max, double& Out)
    {
        return Object->TryGetNumberField(Name, Out) && FMath::IsFinite(Out) && Out >= Min && Out <= Max && FMath::FloorToDouble(Out) == Out;
    }
}
bool CelestPlayProtocol::ParseAdmission(const FString& Json, FCelestAdmission& Out)
{
    TSharedPtr<FJsonObject> Root;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root) return false;
    const TSharedPtr<FJsonObject>* Character;
    FCelestAdmission Parsed;
    double Sequence, Level, Xp, Points, Moral;
    if (!Root->TryGetStringField(TEXT("playSessionId"), Parsed.PlaySessionId) || Parsed.PlaySessionId.Len() != 43
        || !Integer(Root, TEXT("sequence"), 0, 0, Sequence) || !Root->TryGetObjectField(TEXT("character"), Character)) return false;
    for (TCHAR C : Parsed.PlaySessionId) if (!(C >= 'A' && C <= 'Z') && !(C >= 'a' && C <= 'z') && !(C >= '0' && C <= '9') && C != '_' && C != '-') return false;
    FString CharacterJson;
    FJsonSerializer::Serialize(Character->ToSharedRef(), TJsonWriterFactory<>::Create(&CharacterJson));
    FCelestFrontendResult Summary;
    if (!CelestFrontendProtocol::ParseCharacters(ECelestFrontendOperation::GetCharacter, CharacterJson, Summary)
        || !Integer(*Character, TEXT("level"), 1, MAX_int32, Level)
        || !Integer(*Character, TEXT("experience"), 0, 9007199254740991.0, Xp)
        || !Integer(*Character, TEXT("skillpoints"), 0, MAX_int32, Points)
        || !Integer(*Character, TEXT("moral"), MIN_int32, MAX_int32, Moral)) return false;
    Parsed.Character = Summary.Characters[0];
    Parsed.Character.ClassKey = CelestClasses::LineageKey(Parsed.Character.ClassKey);
    Parsed.State.Level = static_cast<int32>(Level); Parsed.State.Experience = static_cast<int64>(Xp);
    Parsed.State.Skillpoints = static_cast<int32>(Points); Parsed.State.Moral = static_cast<int32>(Moral);
    Parsed.State.HighestLevel=Parsed.State.Level;
    if((*Character)->HasField(TEXT("highestLevel")))
    {double Highest;if(!Integer(*Character,TEXT("highestLevel"),Level,MAX_int32,Highest))return false;Parsed.State.HighestLevel=int32(Highest);}
    if((*Character)->HasField(TEXT("isDead"))&&!(*Character)->TryGetBoolField(TEXT("isDead"),Parsed.State.bDead))return false;
    if((*Character)->HasField(TEXT("respawnPoint")))
    {
        const TArray<TSharedPtr<FJsonValue>>* Point;
        if(!(*Character)->TryGetArrayField(TEXT("respawnPoint"),Point)||Point->Num()!=3)return false;
        double V[3];for(int32 I=0;I<3;++I)if(!(*Point)[I]->TryGetNumber(V[I])||!FMath::IsFinite(V[I])||FMath::Abs(V[I])>1e8)return false;
        Parsed.State.RespawnPoint=FVector(V[0],V[1],V[2]);Parsed.State.bHasRespawnPoint=true;
    }
    if ((*Character)->HasField(TEXT("completedSkillQuests")))
    {
        const TArray<TSharedPtr<FJsonValue>>* Quests;
        if (!(*Character)->TryGetArrayField(TEXT("completedSkillQuests"),Quests) || Quests->Num()>2) return false;
        for (const auto& Q:*Quests)
        {
            FString Key;
            if (!Q->TryGetString(Key) || (Key!=TEXT("foundation") && Key!=TEXT("specialization")) || Parsed.State.CompletedSkillQuests.Contains(Key)) return false;
            Parsed.State.CompletedSkillQuests.Add(Key);
        }
    }
    if(!CelestInventoryProtocol::Parse(Root,*Character,Parsed.State.Inventory))return false;
    if ((*Character)->HasField(TEXT("hudProfile")))
    {
        const TSharedPtr<FJsonObject> *Hud, *Fast, *Toolbar;
        double Mode;
        if (!(*Character)->TryGetObjectField(TEXT("hudProfile"), Hud)
            || !(*Hud)->TryGetObjectField(TEXT("fastSettings"), Fast)
            || !(*Fast)->TryGetObjectField(TEXT("toolbar"), Toolbar)
            || !Integer(*Toolbar, TEXT("mode"), 0, 3, Mode)
            || !(*Toolbar)->TryGetBoolField(TEXT("isLocked"), Parsed.State.ToolbarSettings.bIsLocked)) return false;
        Parsed.State.ToolbarSettings.Mode = static_cast<int32>(Mode);
    }
    const TSharedPtr<FJsonObject>* Profile;
    if (!Root->TryGetObjectField(TEXT("statProfile"), Profile) || !CelestStats::Parse(*Profile, Parsed.StatProfile)
        || Parsed.State.Level > Parsed.StatProfile.MaximumLevel) return false;
    const bool HasHP = (*Character)->HasField(TEXT("currentHealth")), HasMP = (*Character)->HasField(TEXT("currentMana"));
    if (HasHP != HasMP) return false;
    if (HasHP)
    {
        if (!(*Character)->TryGetNumberField(TEXT("currentHealth"), Parsed.State.CurrentHealth)
            || !(*Character)->TryGetNumberField(TEXT("currentMana"), Parsed.State.CurrentMana)
            || !FMath::IsFinite(Parsed.State.CurrentHealth) || !FMath::IsFinite(Parsed.State.CurrentMana)
            || Parsed.State.CurrentHealth < 0 || Parsed.State.CurrentMana < 0
            || Parsed.State.CurrentHealth > 1e12 || Parsed.State.CurrentMana > 1e12) return false;
        Parsed.State.bHasVitals = true;
    }
    FString Position; TArray<FString> Coordinates;
    const TArray<TSharedPtr<FJsonValue>>* Catalog;
    if (!Root->TryGetArrayField(TEXT("skillCatalog"), Catalog) || Catalog->Num() > 512) return false;
    TSet<int32> SkillNumbers;
    for (const auto& Value : *Catalog)
    {
        const TSharedPtr<FJsonObject>* S; FCelestSkillSummary Skill; double Nr, Max, Min, Cost, Learned;
        if (!Value->TryGetObject(S) || !Integer(*S, TEXT("number"), 1, MAX_int32, Nr)
            || SkillNumbers.Contains(static_cast<int32>(Nr))
            || !Integer(*S, TEXT("maximumLevel"), 1, MAX_int32, Max)
            || !Integer(*S, TEXT("minimumCharacterLevel"), -1, MAX_int32, Min)
            || !Integer(*S, TEXT("firstPointCost"), -1, MAX_int32, Cost)
            || !Integer(*S, TEXT("learnedLevel"), 0, Max, Learned)
            || !(*S)->TryGetStringField(TEXT("name"), Skill.Name) || Skill.Name.IsEmpty() || Skill.Name.Len() > 256
            || !(*S)->TryGetStringField(TEXT("type"), Skill.Type) || Skill.Type.Len() > 32
            || !(*S)->TryGetStringField(TEXT("description"), Skill.Description) || Skill.Description.Len() > 2048
            || !(*S)->TryGetBoolField(TEXT("learnedLevelKnown"), Skill.bLearnedLevelKnown)) return false;
        Skill.Number = static_cast<int32>(Nr); Skill.MaximumLevel = static_cast<int32>(Max);
        Skill.MinimumCharacterLevel = static_cast<int32>(Min); Skill.FirstPointCost = static_cast<int32>(Cost); Skill.LearnedLevel = static_cast<int32>(Learned);
        if((*S)->HasField(TEXT("targetPassiveSchools")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Schools;
            if(!(*S)->TryGetArrayField(TEXT("targetPassiveSchools"),Schools)||Schools->Num()>2)return false;
            for(const auto& V:*Schools){FString Key;if(!V->TryGetString(Key))return false;
                if(Key==TEXT("ice")&&!Skill.bIceAttack)Skill.bIceAttack=true;else if(Key==TEXT("electric")&&!Skill.bElectricAttack)Skill.bElectricAttack=true;else return false;}
        }
        if((*S)->HasField(TEXT("targetProcRanks")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Ranks;
            const bool Supported=Skill.Type==TEXT("passive")&&(Skill.Number==32||Skill.Number==54||Skill.Number==84);
            if(!(*S)->TryGetArrayField(TEXT("targetProcRanks"),Ranks)||Ranks->Num()>1000||(!Ranks->IsEmpty()&&(!Supported||Ranks->Num()!=Skill.MaximumLevel)))return false;
            for(const auto& V:*Ranks)
            {
                const TSharedPtr<FJsonObject>* R;FCelestTargetProcRank Rank;double Every;
                if(!V->TryGetObject(R)||!(*R)->TryGetNumberField(TEXT("chance"),Rank.Chance)||!(*R)->TryGetNumberField(TEXT("durationSeconds"),Rank.DurationSeconds)
                    ||!(*R)->TryGetNumberField(TEXT("cooldownSeconds"),Rank.CooldownSeconds)||!(*R)->TryGetNumberField(TEXT("selfIntelligence"),Rank.SelfIntelligence)
                    ||!(*R)->TryGetNumberField(TEXT("defenseReduction"),Rank.DefenseReduction)||!Integer(*R,TEXT("everyAttackActions"),1,1000,Every)
                    ||!(*R)->TryGetNumberField(TEXT("tickDamage"),Rank.TickDamage)||!(*R)->TryGetNumberField(TEXT("tickSeconds"),Rank.TickSeconds)
                    ||!(*R)->TryGetNumberField(TEXT("iceDamageFraction"),Rank.IceDamageFraction))return false;
                for(double N:{Rank.Chance,Rank.DurationSeconds,Rank.CooldownSeconds,Rank.SelfIntelligence,Rank.DefenseReduction,Rank.TickDamage,Rank.TickSeconds,Rank.IceDamageFraction})if(!FMath::IsFinite(N)||N<0||N>1e9)return false;
                if(Skill.Number==54)
                {
                    // Older admissions used the same duration for freeze and its damage.
                    Rank.TickDurationSeconds=Rank.DurationSeconds;
                    if((*R)->HasField(TEXT("tickDurationSeconds"))&&!(*R)->TryGetNumberField(TEXT("tickDurationSeconds"),Rank.TickDurationSeconds))return false;
                    if(!FMath::IsFinite(Rank.TickDurationSeconds)||Rank.TickDurationSeconds>86400||
                        Rank.TickSeconds<=0||Rank.TickSeconds>Rank.TickDurationSeconds)return false;
                }
                if(Rank.Chance>1||Rank.DefenseReduction>1||Rank.IceDamageFraction>1||Rank.DurationSeconds<=0||Rank.DurationSeconds>86400||Rank.CooldownSeconds>86400)return false;
                Rank.EveryAttackActions=int32(Every);Skill.TargetProcRanks.Add(Rank);
            }
        }
        if((*S)->HasField(TEXT("attackTriggerRanks")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Ranks;
            const bool Supported=Skill.Type==TEXT("passive")&&(Skill.Number==6||Skill.Number==42||Skill.Number==114||Skill.Number==176||Skill.Number==247||Skill.Number==257||Skill.Number==177);
            if(!(*S)->TryGetArrayField(TEXT("attackTriggerRanks"),Ranks)||Ranks->Num()>1000||(!Ranks->IsEmpty()&&(!Supported||Ranks->Num()!=Skill.MaximumLevel)))return false;
            for(const auto& V:*Ranks)
            {
                const TSharedPtr<FJsonObject>* R;const TArray<TSharedPtr<FJsonValue>>* Thresholds;FCelestAttackTriggerRank Rank;
                if(!V->TryGetObject(R)||!(*R)->TryGetNumberField(TEXT("chance"),Rank.Chance)||!FMath::IsFinite(Rank.Chance)||Rank.Chance<0||Rank.Chance>1
                    ||!(*R)->TryGetArrayField(TEXT("healthThresholds"),Thresholds)||Thresholds->Num()>8)return false;
                for(const auto& Item:*Thresholds){const TSharedPtr<FJsonObject>* H;double Below,Chance;
                    if(!Item->TryGetObject(H)||!(*H)->TryGetNumberField(TEXT("belowFraction"),Below)||!(*H)->TryGetNumberField(TEXT("chance"),Chance)
                        ||!FMath::IsFinite(Below)||Below<=0||Below>1||!FMath::IsFinite(Chance)||Chance<0||Chance>1||Rank.HealthThresholds.Contains(Below))return false;
                    Rank.HealthThresholds.Add(Below);Rank.HealthChances.Add(Chance);
                }
                Skill.AttackTriggerRanks.Add(Rank);
            }
        }
        if((*S)->HasField(TEXT("passiveCooldownReductions")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Ranks;
            if(!(*S)->TryGetArrayField(TEXT("passiveCooldownReductions"),Ranks)||Ranks->Num()>1000
                ||(!Ranks->IsEmpty()&&(Skill.Number!=123||Skill.Type!=TEXT("passive")||Ranks->Num()!=Skill.MaximumLevel)))return false;
            for(const auto& V:*Ranks){double N;if(!V->TryGetNumber(N)||!FMath::IsFinite(N)||N<0||N>86400)return false;Skill.PassiveCooldownReductions.Add(N);}
        }
        if((*S)->HasField(TEXT("passiveHealthDrainRanks")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Ranks;
            if(!(*S)->TryGetArrayField(TEXT("passiveHealthDrainRanks"),Ranks)||Ranks->Num()>1000
                ||(!Ranks->IsEmpty()&&(Skill.Number!=214||Skill.Type!=TEXT("passive")||Ranks->Num()!=Skill.MaximumLevel)))return false;
            for(const auto& V:*Ranks)
            {
                const TSharedPtr<FJsonObject>* R;FCelestPassiveHealthDrainRank Rank;
                if(!V->TryGetObject(R)||!(*R)->TryGetNumberField(TEXT("magicalAttack"),Rank.MagicalAttack)
                    ||!(*R)->TryGetNumberField(TEXT("health"),Rank.Health)||!(*R)->TryGetNumberField(TEXT("intervalSeconds"),Rank.IntervalSeconds))return false;
                for(double N:{Rank.MagicalAttack,Rank.Health,Rank.IntervalSeconds})if(!FMath::IsFinite(N)||N<=0||N>1e9)return false;
                if(Rank.IntervalSeconds>86400)return false;Skill.PassiveHealthDrainRanks.Add(Rank);
            }
        }
        if((*S)->HasField(TEXT("attackSacrificeRanks")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Ranks;
            if(!(*S)->TryGetArrayField(TEXT("attackSacrificeRanks"),Ranks)||Ranks->Num()>1000
                ||(!Ranks->IsEmpty()&&(Skill.Number!=83||Skill.Type!=TEXT("passive")||Ranks->Num()!=Skill.MaximumLevel)))return false;
            for(const auto& V:*Ranks)
            {
                const TSharedPtr<FJsonObject>* R;double HP,Damage;
                if(!V->TryGetObject(R)||!(*R)->TryGetNumberField(TEXT("healthFraction"),HP)||!(*R)->TryGetNumberField(TEXT("damageFraction"),Damage)
                    ||!FMath::IsFinite(HP)||HP<0||HP>=1||!FMath::IsFinite(Damage)||Damage<0||Damage>10)return false;
                Skill.SacrificeHealthFractions.Add(HP);Skill.SacrificeDamageFractions.Add(Damage);
            }
        }
        if((*S)->HasField(TEXT("buffUnavailableReason"))&&(!(*S)->TryGetStringField(TEXT("buffUnavailableReason"),Skill.BuffUnavailableReason)||Skill.BuffUnavailableReason.Len()>512))return false;
        if((*S)->HasField(TEXT("dashRanks")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Ranks;if(!(*S)->TryGetArrayField(TEXT("dashRanks"),Ranks)||(!Ranks->IsEmpty()&&((Skill.Number!=21&&Skill.Number!=14)||Skill.Type!=TEXT("movement")||Ranks->Num()!=Skill.MaximumLevel)))return false;
            for(const auto& V:*Ranks){const TSharedPtr<FJsonObject>* R;FCelestDashRank D;if(!V->TryGetObject(R)||!(*R)->TryGetNumberField(TEXT("distanceCentimeters"),D.DistanceCentimeters)||!(*R)->TryGetNumberField(TEXT("durationSeconds"),D.DurationSeconds)||!(*R)->TryGetNumberField(TEXT("cooldownSeconds"),D.CooldownSeconds)||!(*R)->TryGetNumberField(TEXT("staminaFraction"),D.StaminaFraction))return false;
            for(double N:{D.DistanceCentimeters,D.DurationSeconds,D.CooldownSeconds,D.StaminaFraction})if(!FMath::IsFinite(N)||N<0)return false;
            if(D.DistanceCentimeters<=0||D.DistanceCentimeters>5000||D.DurationSeconds<=0||D.DurationSeconds>60||D.CooldownSeconds>86400||D.StaminaFraction>1)return false;Skill.DashRanks.Add(D);}
        }
        if ((*S)->HasField(TEXT("healingRanks")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Ranks;
            if(!(*S)->TryGetArrayField(TEXT("healingRanks"),Ranks)||Ranks->Num()>1000||(!Ranks->IsEmpty()&&(Skill.Type!=TEXT("skill")||Ranks->Num()!=Skill.MaximumLevel)))return false;
            for(const auto& V:*Ranks)
            {
                const TSharedPtr<FJsonObject>* R;FCelestHealingRank Rank;
                if(!V->TryGetObject(R)||!(*R)->TryGetNumberField(TEXT("mana"),Rank.Mana)||!(*R)->TryGetNumberField(TEXT("castSeconds"),Rank.CastSeconds)||!(*R)->TryGetNumberField(TEXT("cooldownSeconds"),Rank.CooldownSeconds)||!(*R)->TryGetBoolField(TEXT("aura"),Rank.bAura))return false;
                for(double N:{Rank.Mana,Rank.CastSeconds,Rank.CooldownSeconds})if(!FMath::IsFinite(N)||N<0||N>1e9)return false;
                const TArray<TSharedPtr<FJsonValue>>* Pulses;
                if(!(*R)->TryGetArrayField(TEXT("pulses"),Pulses)||Pulses->IsEmpty()||Pulses->Num()>32)return false;
                double Last=-1;
                for(const auto& P:*Pulses)
                {
                    const TSharedPtr<FJsonObject>* E;FCelestHealPulse Pulse;
                    if(!P->TryGetObject(E)||!(*E)->TryGetNumberField(TEXT("delay"),Pulse.Delay)||!(*E)->TryGetNumberField(TEXT("flat"),Pulse.Flat)||!(*E)->TryGetNumberField(TEXT("fraction"),Pulse.Fraction))return false;
                    for(double N:{Pulse.Delay,Pulse.Flat,Pulse.Fraction})if(!FMath::IsFinite(N)||N<0||N>1e9)return false;
                    if(Pulse.Delay>60||Pulse.Delay<Last||Pulse.Fraction>1)return false;
                    Last=Pulse.Delay;Rank.Pulses.Add(Pulse);
                }
                Skill.HealingRanks.Add(Rank);
            }
        }
        if ((*S)->HasField(TEXT("movementBuffRanks")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Ranks;
            const bool Automatic=Skill.Type==TEXT("passive")&&(Skill.Number==6||Skill.Number==32||Skill.Number==42||Skill.Number==114||Skill.Number==176||Skill.Number==247||Skill.Number==257||Skill.Number==177);
            if(!(*S)->TryGetArrayField(TEXT("movementBuffRanks"),Ranks)||Ranks->Num()>1000||(Ranks->Num()!=0&&((Skill.Type!=TEXT("buff")&&Skill.Type!=TEXT("selfBuff")&&Skill.Number!=228&&!Automatic)||Ranks->Num()!=Skill.MaximumLevel)))return false;
            for(const auto& V:*Ranks)
            {
                const TSharedPtr<FJsonObject>* R;FCelestMovementBuffRank Rank;
                if(!V->TryGetObject(R)||!(*R)->TryGetNumberField(TEXT("movementPoints"),Rank.MovementPoints)
                    ||!(*R)->TryGetNumberField(TEXT("mana"),Rank.Mana)||!(*R)->TryGetNumberField(TEXT("castSeconds"),Rank.CastSeconds)
                    ||!(*R)->TryGetNumberField(TEXT("cooldownSeconds"),Rank.CooldownSeconds)||!(*R)->TryGetNumberField(TEXT("durationSeconds"),Rank.DurationSeconds))return false;
                if((*R)->HasField(TEXT("movementFraction"))&&!(*R)->TryGetNumberField(TEXT("movementFraction"),Rank.MovementFraction))return false;
                if((*R)->HasField(TEXT("stealth"))&&(!(*R)->TryGetBoolField(TEXT("stealth"),Rank.bStealth)||!Rank.bStealth||Skill.Number!=188||!(*R)->TryGetNumberField(TEXT("stealthDelaySeconds"),Rank.StealthDelaySeconds)||!FMath::IsFinite(Rank.StealthDelaySeconds)||Rank.StealthDelaySeconds<0||Rank.StealthDelaySeconds>10))return false;
                if((*R)->HasField(TEXT("dashStaminaReduction"))&&(!(*R)->TryGetNumberField(TEXT("dashStaminaReduction"),Rank.DashStaminaReduction)||!FMath::IsFinite(Rank.DashStaminaReduction)||Rank.DashStaminaReduction<0||Rank.DashStaminaReduction>1))return false;
                struct FRemainingField{const TCHAR* Key;double* Value;double Max;};
                for(const auto& Field:{FRemainingField{TEXT("shieldFraction"),&Rank.ShieldFraction,1},FRemainingField{TEXT("shieldManaFraction"),&Rank.ShieldManaFraction,1},FRemainingField{TEXT("basicAttackMultiplier"),&Rank.BasicAttackMultiplier,100},FRemainingField{TEXT("threatMultiplier"),&Rank.ThreatMultiplier,100},FRemainingField{TEXT("reprieveHealthFraction"),&Rank.ReprieveHealthFraction,1}})
                    if((*R)->HasField(Field.Key)&&(!(*R)->TryGetNumberField(Field.Key,*Field.Value)||!FMath::IsFinite(*Field.Value)||*Field.Value<0||*Field.Value>Field.Max))return false;
                if((*R)->HasField(TEXT("successfulBasicMagicDamage")))
                {
                    if(!(*R)->TryGetNumberField(TEXT("successfulBasicMagicDamage"),Rank.SuccessfulBasicMagicDamage)||!(*R)->TryGetNumberField(TEXT("successfulBasicManaGain"),Rank.SuccessfulBasicManaGain))return false;
                    for(double N:{Rank.SuccessfulBasicMagicDamage,Rank.SuccessfulBasicManaGain})if(!FMath::IsFinite(N)||N<0||N>1e9)return false;
                }
                if((*R)->HasField(TEXT("basicAttackManaGain")))
                {
                    const TArray<TSharedPtr<FJsonValue>>* Numbers;
                    if(!(*R)->TryGetNumberField(TEXT("basicAttackManaGain"),Rank.BasicAttackManaGain)||!FMath::IsFinite(Rank.BasicAttackManaGain)||Rank.BasicAttackManaGain<0||Rank.BasicAttackManaGain>1e9||!(*R)->TryGetArrayField(TEXT("requiredActiveSkills"),Numbers)||Numbers->Num()>16)return false;
                    for(const auto& N:*Numbers){double RequiredNumber;if(!N->TryGetNumber(RequiredNumber)||!FMath::IsFinite(RequiredNumber)||RequiredNumber<1||RequiredNumber>263||RequiredNumber!=FMath::FloorToDouble(RequiredNumber))return false;Rank.RequiredActiveSkills.Add(int32(RequiredNumber));}
                }
                if((*R)->HasField(TEXT("poisonResistance"))&&(!(*R)->TryGetNumberField(TEXT("poisonResistance"),Rank.PoisonResistance)||!FMath::IsFinite(Rank.PoisonResistance)||Rank.PoisonResistance<0||Rank.PoisonResistance>1))return false;
                if((*R)->HasField(TEXT("randomDamageMinimum")))
                {
                    double Minimum,Maximum;
                    if(!Integer(*R,TEXT("randomDamageMinimum"),0,1e9,Minimum)||!Integer(*R,TEXT("randomDamageMaximum"),Minimum,1e9,Maximum))return false;
                    Rank.RandomDamageMinimum=int32(Minimum);Rank.RandomDamageMaximum=int32(Maximum);
                }
                if((*R)->HasField(TEXT("vitalityExchangeFraction"))&&(!(*R)->TryGetNumberField(TEXT("vitalityExchangeFraction"),Rank.VitalityExchangeFraction)||!FMath::IsFinite(Rank.VitalityExchangeFraction)||Rank.VitalityExchangeFraction<0||Rank.VitalityExchangeFraction>1))return false;
                if((*R)->HasField(TEXT("incomingDamageReduction"))&&(!(*R)->TryGetNumberField(TEXT("incomingDamageReduction"),Rank.IncomingDamageReduction)
                    ||!FMath::IsFinite(Rank.IncomingDamageReduction)||Rank.IncomingDamageReduction<0||Rank.IncomingDamageReduction>1))return false;
                for(double N:{Rank.MovementPoints,Rank.MovementFraction,Rank.Mana,Rank.CastSeconds,Rank.CooldownSeconds,Rank.DurationSeconds})if(!FMath::IsFinite(N)||N<0||N>1e9)return false;
                if((*R)->HasField(TEXT("toggle")))
                {
                    if(!(*R)->TryGetBoolField(TEXT("toggle"),Rank.bToggle)||!Rank.bToggle||(Skill.Number!=240&&Skill.Number!=158)
                        ||!(*R)->TryGetNumberField(TEXT("minimumIceCooldownSeconds"),Rank.MinimumIceCooldownSeconds)||!(*R)->TryGetNumberField(TEXT("manaDrainPerTick"),Rank.ManaDrainPerTick)||!(*R)->TryGetNumberField(TEXT("iceCooldownReduction"),Rank.IceCooldownReduction)||!(*R)->TryGetNumberField(TEXT("freezeChanceBonus"),Rank.FreezeChanceBonus))return false;
                    for(double N:{Rank.MinimumIceCooldownSeconds,Rank.ManaDrainPerTick,Rank.IceCooldownReduction,Rank.FreezeChanceBonus})if(!FMath::IsFinite(N)||N<0||N>1e9)return false;
                    if(Rank.FreezeChanceBonus>1)return false;
                    if((*R)->HasField(TEXT("freezeDurationBonus"))&&!(*R)->TryGetNumberField(TEXT("freezeDurationBonus"),Rank.FreezeDurationBonus))return false;
                    if(!FMath::IsFinite(Rank.FreezeDurationBonus)||Rank.FreezeDurationBonus<0||Rank.FreezeDurationBonus>86400)return false;
                }
                if((Rank.bToggle?Rank.DurationSeconds!=0:Rank.DurationSeconds<=0)||Rank.DurationSeconds>86400)return false;
                if((*R)->HasField(TEXT("bonuses")))
                {
                    const TArray<TSharedPtr<FJsonValue>>* Bonuses;
                    if(!(*R)->TryGetArrayField(TEXT("bonuses"),Bonuses)||Bonuses->Num()>64)return false;
                    for(const auto& Item:*Bonuses)
                    {
                        const TSharedPtr<FJsonObject>* J;FString Key,Source;FCelestStatBonus Bonus;
                        if(!Item->TryGetObject(J)||!(*J)->TryGetStringField(TEXT("key"),Key)||!(*J)->TryGetStringField(TEXT("sourceAttribute"),Source)||!Source.IsEmpty()
                            ||!(*J)->TryGetNumberField(TEXT("amount"),Bonus.Amount)||!FMath::IsFinite(Bonus.Amount)||FMath::Abs(Bonus.Amount)>1e9
                            ||!(*J)->TryGetBoolField(TEXT("fraction"),Bonus.bFraction)
                            ||!Parsed.StatProfile.Base.ContainsByPredicate([&](const auto& V){return V.Key==FName(*Key);}))return false;
                        Bonus.Key=FName(*Key);Rank.Bonuses.Add(Bonus);
                    }
                }
                if((*R)->HasField(TEXT("damageBonuses")))
                {
                    const TArray<TSharedPtr<FJsonValue>>* Bonuses;
                    if(!(*R)->TryGetArrayField(TEXT("damageBonuses"),Bonuses)||Bonuses->Num()>32)return false;
                    for(const auto& Item:*Bonuses)
                    {
                        const TSharedPtr<FJsonObject>* J;const TArray<TSharedPtr<FJsonValue>>* Numbers;FCelestBuffDamageBonus Bonus;
                        if(!Item->TryGetObject(J)||!(*J)->TryGetNumberField(TEXT("amount"),Bonus.Amount)||!FMath::IsFinite(Bonus.Amount)||Bonus.Amount<0||Bonus.Amount>1e9
                            ||!(*J)->TryGetBoolField(TEXT("physical"),Bonus.bPhysical)||!(*J)->TryGetBoolField(TEXT("magical"),Bonus.bMagical)||(!Bonus.bPhysical&&!Bonus.bMagical)
                            ||!(*J)->TryGetArrayField(TEXT("skillNumbers"),Numbers)||Numbers->Num()>64)return false;
                        for(const auto& N:*Numbers){double NumberValue;if(!N->TryGetNumber(NumberValue)||!FMath::IsFinite(NumberValue)||NumberValue<1||NumberValue>263||FMath::FloorToDouble(NumberValue)!=NumberValue||Bonus.SkillNumbers.Contains(int32(NumberValue)))return false;Bonus.SkillNumbers.Add(int32(NumberValue));}
                        Rank.DamageBonuses.Add(Bonus);
                    }
                }
                if(!ArrowEffects(*R,Rank.ArrowEffects))return false;
                Skill.MovementBuffRanks.Add(Rank);
            }
        }
        if(!Skill.AttackTriggerRanks.IsEmpty()&&Skill.MovementBuffRanks.Num()!=Skill.MaximumLevel)return false;
        if(Skill.Number==32&&!Skill.TargetProcRanks.IsEmpty()&&Skill.MovementBuffRanks.Num()!=Skill.MaximumLevel)return false;
        if((*S)->HasField(TEXT("magicalAction"))&&!(*S)->TryGetBoolField(TEXT("magicalAction"),Skill.bMagicalAction))return false;
        if((*S)->HasField(TEXT("successfulAttackRanks")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Ranks;if(!(*S)->TryGetArrayField(TEXT("successfulAttackRanks"),Ranks)||(Ranks->Num()!=0&&(Skill.Type!=TEXT("passive")||Ranks->Num()!=Skill.MaximumLevel)))return false;
            for(const auto& V:*Ranks){const TSharedPtr<FJsonObject>* R;FCelestSuccessfulAttackRank P;if(!V->TryGetObject(R)||!(*R)->TryGetNumberField(TEXT("chance"),P.Chance)||!FMath::IsFinite(P.Chance)||P.Chance<0||P.Chance>1||!(*R)->TryGetNumberField(TEXT("manaBelowFraction"),P.ManaBelowFraction)||!FMath::IsFinite(P.ManaBelowFraction)||P.ManaBelowFraction<0||P.ManaBelowFraction>1)return false;Skill.SuccessfulAttackRanks.Add(P);}
        }
        if((*S)->HasField(TEXT("reactiveCritRanks")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Ranks;if(!(*S)->TryGetArrayField(TEXT("reactiveCritRanks"),Ranks)||(Ranks->Num()!=0&&(Skill.Type!=TEXT("passive")||Ranks->Num()!=Skill.MaximumLevel)))return false;
            for(const auto& V:*Ranks){const TSharedPtr<FJsonObject>* R;FCelestReactiveCritRank P;if(!V->TryGetObject(R)||!(*R)->TryGetNumberField(TEXT("chance"),P.Chance)||!FMath::IsFinite(P.Chance)||P.Chance<0||P.Chance>1||!(*R)->TryGetNumberField(TEXT("heal"),P.Heal)||!FMath::IsFinite(P.Heal)||P.Heal<0||P.Heal>1e9)return false;Skill.ReactiveCritRanks.Add(P);}
        }
        if((*S)->HasField(TEXT("protectionRanks")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Ranks;if(!(*S)->TryGetArrayField(TEXT("protectionRanks"),Ranks)||(Ranks->Num()!=0&&(Skill.Type!=TEXT("passive")||Ranks->Num()!=Skill.MaximumLevel)))return false;
            for(const auto& V:*Ranks)
            {
                const TSharedPtr<FJsonObject>* R;FCelestProtectionRank P;
                if(!V->TryGetObject(R)||!(*R)->TryGetNumberField(TEXT("poisonDamageReduction"),P.PoisonDamageReduction)||!(*R)->TryGetNumberField(TEXT("darknessDamageReduction"),P.DarknessDamageReduction)||!(*R)->TryGetNumberField(TEXT("curseResistance"),P.CurseResistance))return false;
                for(double N:{P.PoisonDamageReduction,P.DarknessDamageReduction,P.CurseResistance})if(!FMath::IsFinite(N)||N<0||N>1)return false;
                Skill.ProtectionRanks.Add(P);
            }
        }
        if((*S)->HasField(TEXT("targetedModifierRanks")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Ranks;
            if(!(*S)->TryGetArrayField(TEXT("targetedModifierRanks"),Ranks)||(Ranks->Num()!=0&&(Skill.Type!=TEXT("passive")||Ranks->Num()!=Skill.MaximumLevel)))return false;
            for(const auto& V:*Ranks)
            {
                const TSharedPtr<FJsonObject>* R;const TArray<TSharedPtr<FJsonValue>>* Effects;FCelestTargetedModifierRank Rank;
                if(!V->TryGetObject(R)||!(*R)->TryGetArrayField(TEXT("effects"),Effects)||Effects->Num()>64)return false;
                for(const auto& Item:*Effects)
                {
                    const TSharedPtr<FJsonObject>* E;FCelestTargetedModifier M;FString Kind;double Number;
                    if(!Item->TryGetObject(E)||!Integer(*E,TEXT("skillNumber"),0,263,Number)||!(*E)->TryGetStringField(TEXT("kind"),Kind)
                        ||!(*E)->TryGetBoolField(TEXT("physical"),M.bPhysical)||!(*E)->TryGetBoolField(TEXT("magical"),M.bMagical)
                        ||!(*E)->TryGetNumberField(TEXT("value"),M.Value)||!FMath::IsFinite(M.Value)||M.Value<0||M.Value>1e9
                        ||!(*E)->TryGetStringField(TEXT("replacementName"),M.ReplacementName)||M.ReplacementName.Len()>160)return false;
                    if(Kind!=TEXT("damageFlat")&&Kind!=TEXT("damageFraction")&&Kind!=TEXT("manaFraction")&&Kind!=TEXT("cooldownSeconds")&&Kind!=TEXT("castSeconds"))return false;
                    if((Kind==TEXT("damageFraction")||Kind==TEXT("manaFraction"))&&M.Value>1)return false;
                    M.Kind=FName(*Kind);M.SkillNumber=int32(Number);Rank.Effects.Add(M);
                }
                Skill.TargetedModifierRanks.Add(Rank);
            }
        }
        if ((*S)->HasField(TEXT("projectileRanks")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Ranks;
            const bool Arrow=CelestArrow::CanUseSkill(Parsed.Character.ClassKey,Skill.Number);
            // Only the authenticated backend supplies executable ranks. Target actors
            // and the damage calculator never maintain a skill-number allowlist.
            if(!(*S)->TryGetArrayField(TEXT("projectileRanks"),Ranks) || (Ranks->Num()!=0 && Ranks->Num()!=Skill.MaximumLevel)) return false;
            for(const auto& V:*Ranks)
            {
                const TSharedPtr<FJsonObject>* R; FCelestProjectileRank Rank;
                if(!V->TryGetObject(R) || !(*R)->TryGetNumberField(TEXT("baseDamage"),Rank.BaseDamage)
                    || !(*R)->TryGetNumberField(TEXT("mana"),Rank.Mana) || !(*R)->TryGetNumberField(TEXT("castSeconds"),Rank.CastSeconds)
                    || !(*R)->TryGetNumberField(TEXT("cooldownSeconds"),Rank.CooldownSeconds)) return false;
                if((*R)->HasField(TEXT("requiresStealth"))&&(!(*R)->TryGetBoolField(TEXT("requiresStealth"),Rank.bRequiresStealth)||!Rank.bRequiresStealth||(Skill.Number!=90&&Skill.Number!=92)||!(*R)->TryGetNumberField(TEXT("temporaryRevealSeconds"),Rank.TemporaryRevealSeconds)||!FMath::IsFinite(Rank.TemporaryRevealSeconds)||Rank.TemporaryRevealSeconds<0||Rank.TemporaryRevealSeconds>1))return false;
                if((*R)->HasField(TEXT("areaHitSlots")))
                {
                    double Slots,PerTarget;
                    if(!Integer(*R,TEXT("areaHitSlots"),1,32,Slots)||!Integer(*R,TEXT("areaMaxHitsPerTarget"),1,32,PerTarget)||!(*R)->TryGetNumberField(TEXT("areaSequenceSeconds"),Rank.AreaSequenceSeconds)||!(*R)->TryGetNumberField(TEXT("areaSequenceMinSeconds"),Rank.AreaSequenceMinSeconds)||!(*R)->TryGetNumberField(TEXT("areaSequenceMaxSeconds"),Rank.AreaSequenceMaxSeconds)||!(*R)->TryGetBoolField(TEXT("areaSequenceScalesWithAttackSpeed"),Rank.bAreaSequenceScalesWithAttackSpeed))return false;
                    Rank.AreaHitSlots=int32(Slots);Rank.AreaMaxHitsPerTarget=int32(PerTarget);for(double N:{Rank.AreaSequenceSeconds,Rank.AreaSequenceMinSeconds,Rank.AreaSequenceMaxSeconds})if(!FMath::IsFinite(N)||N<=0||N>60)return false;if(Rank.AreaSequenceMinSeconds>Rank.AreaSequenceMaxSeconds||PerTarget>Slots)return false;
                }
                if((*R)->HasField(TEXT("danceHitCount")))
                {
                    double Count;if(Skill.Number!=113||!Integer(*R,TEXT("danceHitCount"),1,32,Count)||!(*R)->TryGetNumberField(TEXT("danceSeconds"),Rank.DanceSeconds)||!FMath::IsFinite(Rank.DanceSeconds)||Rank.DanceSeconds<=0||Rank.DanceSeconds>30)return false;Rank.DanceHitCount=int32(Count);
                }
                if((*R)->HasField(TEXT("areaRadiusCentimeters")))
                {
                    double AreaMaximum;
                    if(!(*R)->TryGetNumberField(TEXT("areaRadiusCentimeters"),Rank.AreaRadiusCentimeters)||!(*R)->TryGetNumberField(TEXT("healthCostFraction"),Rank.HealthCostFraction)||!(*R)->TryGetNumberField(TEXT("areaLengthCentimeters"),Rank.AreaLengthCentimeters)||!(*R)->TryGetNumberField(TEXT("areaNearWidthCentimeters"),Rank.AreaNearWidthCentimeters)||!(*R)->TryGetNumberField(TEXT("areaFarWidthCentimeters"),Rank.AreaFarWidthCentimeters)||!Integer(*R,TEXT("areaMaxTargets"),0,100,AreaMaximum))return false;
                    const TArray<TSharedPtr<FJsonValue>>* RayAngles;double PerRay;
                    if(!(*R)->TryGetArrayField(TEXT("areaRayAngles"),RayAngles)||RayAngles->Num()>8||!(*R)->TryGetNumberField(TEXT("areaRayWidthCentimeters"),Rank.AreaRayWidthCentimeters)||!Integer(*R,TEXT("areaTargetsPerRay"),0,100,PerRay)||!(*R)->TryGetBoolField(TEXT("areaRepeatTargetAcrossRays"),Rank.bAreaRepeatTargetAcrossRays)||!(*R)->TryGetNumberField(TEXT("knockbackCentimeters"),Rank.KnockbackCentimeters))return false;
                    Rank.AreaTargetsPerRay=int32(PerRay);for(const auto& Angle:*RayAngles){double Degrees;if(!Angle->TryGetNumber(Degrees)||!FMath::IsFinite(Degrees)||FMath::Abs(Degrees)>180)return false;Rank.AreaRayAngles.Add(Degrees);}
                    for(double N:{Rank.AreaRayWidthCentimeters,Rank.KnockbackCentimeters})if(!FMath::IsFinite(N)||N<0||N>5000)return false;
                    if(!Rank.AreaRayAngles.IsEmpty()&&(Rank.AreaLengthCentimeters<=0||Rank.AreaRayWidthCentimeters<=0||Rank.AreaTargetsPerRay<=0))return false;
                    Rank.AreaMaxTargets=int32(AreaMaximum);for(double N:{Rank.AreaRadiusCentimeters,Rank.AreaLengthCentimeters,Rank.AreaNearWidthCentimeters,Rank.AreaFarWidthCentimeters})if(!FMath::IsFinite(N)||N<0||N>5000)return false;
                    if(Rank.AreaRadiusCentimeters<=0||!FMath::IsFinite(Rank.HealthCostFraction)||Rank.HealthCostFraction<0||Rank.HealthCostFraction>=1||(Rank.AreaRayAngles.IsEmpty()&&((Rank.AreaLengthCentimeters>0)!=(Rank.AreaNearWidthCentimeters>0&&Rank.AreaFarWidthCentimeters>0))))return false;
                }
                if((*R)->HasField(TEXT("boundTether")))
                {
                    const TSharedPtr<FJsonObject>* B;
                    if(Skill.Number!=53||!(*R)->TryGetObjectField(TEXT("boundTether"),B)||!(*B)->TryGetNumberField(TEXT("anchorOffsetMeters"),Rank.BoundAnchorOffset)||!(*B)->TryGetNumberField(TEXT("radiusMeters"),Rank.BoundRadius)||!(*B)->TryGetNumberField(TEXT("maxSeconds"),Rank.BoundMaxSeconds)||!(*B)->TryGetNumberField(TEXT("smallSlowFraction"),Rank.BoundSmallSlow)||!(*B)->TryGetNumberField(TEXT("mediumSlowFraction"),Rank.BoundMediumSlow))return false;
                    Rank.BoundAnchorOffset*=100;Rank.BoundRadius*=100;
                    if(!FMath::IsFinite(Rank.BoundAnchorOffset)||!FMath::IsFinite(Rank.BoundRadius)||!FMath::IsFinite(Rank.BoundMaxSeconds)||!FMath::IsFinite(Rank.BoundSmallSlow)||!FMath::IsFinite(Rank.BoundMediumSlow)||Rank.BoundAnchorOffset<0||Rank.BoundAnchorOffset>500||Rank.BoundRadius<=0||Rank.BoundRadius>500||Rank.BoundMaxSeconds<=0||Rank.BoundMaxSeconds>10||Rank.BoundSmallSlow<0||Rank.BoundSmallSlow>=1||Rank.BoundMediumSlow<0||Rank.BoundMediumSlow>=1)return false;
                }
                if((*R)->HasField(TEXT("shadowChargeMinSeconds"))&&(!(*R)->TryGetNumberField(TEXT("shadowChargeMinSeconds"),Rank.ShadowChargeMinSeconds)||!(*R)->TryGetNumberField(TEXT("shadowChargeMaxSeconds"),Rank.ShadowChargeMaxSeconds)||Skill.Number!=90||!FMath::IsFinite(Rank.ShadowChargeMinSeconds)||!FMath::IsFinite(Rank.ShadowChargeMaxSeconds)||Rank.ShadowChargeMinSeconds<=0||Rank.ShadowChargeMaxSeconds<Rank.ShadowChargeMinSeconds||Rank.ShadowChargeMaxSeconds>10))return false;
                if((*R)->HasField(TEXT("activationThreat"))&&(!(*R)->TryGetNumberField(TEXT("activationThreat"),Rank.ActivationThreat)||!FMath::IsFinite(Rank.ActivationThreat)||Rank.ActivationThreat<0||Rank.ActivationThreat>1e9))return false;
                if((*R)->HasField(TEXT("hitEffects")))
                {
                    const TSharedPtr<FJsonObject>* E;FString School;const TArray<TSharedPtr<FJsonValue>>* Types;
                    if(!(*R)->TryGetObjectField(TEXT("hitEffects"),E)
                        ||!(*E)->TryGetBoolField(TEXT("guaranteedHit"),Rank.HitEffects.bGuaranteedHit)
                        ||!(*E)->TryGetBoolField(TEXT("guaranteedCritical"),Rank.HitEffects.bGuaranteedCritical)
                        ||!(*E)->TryGetNumberField(TEXT("penetrationBonus"),Rank.HitEffects.PenetrationBonus)
                        ||!(*E)->TryGetNumberField(TEXT("replayChance"),Rank.HitEffects.ReplayChance)
                        ||!(*E)->TryGetNumberField(TEXT("replaySeconds"),Rank.HitEffects.ReplaySeconds)
                        ||!(*E)->TryGetNumberField(TEXT("replayFraction"),Rank.HitEffects.ReplayFraction)
                        ||!(*E)->TryGetNumberField(TEXT("critRatingBonus"),Rank.HitEffects.CritRatingBonus)
                        ||!(*E)->TryGetNumberField(TEXT("healFlat"),Rank.HitEffects.HealFlat)
                        ||!(*E)->TryGetNumberField(TEXT("healDamageFraction"),Rank.HitEffects.HealDamageFraction)
                        ||!(*E)->TryGetNumberField(TEXT("creatureBonusBase"),Rank.HitEffects.CreatureBonusBase)
                        ||!(*E)->TryGetNumberField(TEXT("creatureBonusFraction"),Rank.HitEffects.CreatureBonusFraction)
                        ||!(*E)->TryGetStringField(TEXT("damageSchool"),School)
                        ||!(*E)->TryGetArrayField(TEXT("creatureTypes"),Types)||Types->Num()>2)return false;
                    Rank.HitEffects.DamageSchool=FName(*School);
                    for(const auto& T:*Types){FString Type;if(!T->TryGetString(Type))return false;Rank.HitEffects.CreatureTypes.Add(FName(*Type));}
                    if(!Rank.HitEffects.IsValid())return false;
                }
                if(Skill.Number==230){if(!(*R)->TryGetNumberField(TEXT("advanceCentimeters"),Rank.AdvanceCentimeters)||!(*R)->TryGetNumberField(TEXT("advanceSeconds"),Rank.AdvanceSeconds)||!FMath::IsNearlyEqual(Rank.AdvanceCentimeters,200.)||!FMath::IsNearlyEqual(Rank.AdvanceSeconds,1.))return false;}
                else if((*R)->HasField(TEXT("advanceCentimeters"))||(*R)->HasField(TEXT("advanceSeconds")))return false;
                if(Skill.Number==38){if(!(*R)->TryGetNumberField(TEXT("magicalBaseDamage"),Rank.MagicalBaseDamage)||!FMath::IsFinite(Rank.MagicalBaseDamage)||Rank.MagicalBaseDamage<0||Rank.MagicalBaseDamage>1e9||Rank.AreaRadiusCentimeters<=0)return false;}
                else if((*R)->HasField(TEXT("magicalBaseDamage")))return false;
                for(double N:{Rank.BaseDamage,Rank.Mana,Rank.CastSeconds,Rank.CooldownSeconds})if(!FMath::IsFinite(N)||N<0||N>1e9)return false;
                if((*R)->HasField(TEXT("delivery"))||(*R)->HasField(TEXT("damageType"))||(*R)->HasField(TEXT("rangeCentimeters")))
                {
                    FString Delivery,DamageType;
                    if(Arrow||!(*R)->TryGetStringField(TEXT("delivery"),Delivery)||(Delivery!=TEXT("direct")&&Delivery!=TEXT("charge")&&Delivery!=TEXT("physicalProjectile")&&Delivery!=TEXT("status"))
                        ||!(*R)->TryGetStringField(TEXT("damageType"),DamageType)||DamageType!=(Delivery==TEXT("status")?TEXT("magical"):TEXT("physical"))
                        ||!(*R)->TryGetNumberField(TEXT("rangeCentimeters"),Rank.RangeCentimeters)
                        ||!FMath::IsFinite(Rank.RangeCentimeters)||Rank.RangeCentimeters<=0||Rank.RangeCentimeters>(Rank.AreaRadiusCentimeters>0?5000:Rank.DanceHitCount>0?350:Delivery==TEXT("physicalProjectile")||Delivery==TEXT("status")?1000:Delivery==TEXT("charge")?500:Skill.Number==249&&Delivery==TEXT("direct")?450:300))return false;
                    Rank.bCharge=Delivery==TEXT("charge");
                    if(Rank.bCharge&&((Skill.Number!=23&&Skill.Number!=95)||(!Parsed.Character.ClassKey.Equals(TEXT("knight"),ESearchCase::IgnoreCase)&&!Parsed.Character.ClassKey.Equals(TEXT("templar"),ESearchCase::IgnoreCase))))return false;
                    Rank.bPhysicalProjectile=Delivery==TEXT("physicalProjectile");Rank.bStatusOnly=Delivery==TEXT("status");Rank.bPhysicalDirect=!Rank.bPhysicalProjectile&&!Rank.bStatusOnly;
                }
                if((*R)->HasField(TEXT("burstWindowSeconds")))
                {
                    double Uses;
                    if(Skill.Number!=70||!(*R)->TryGetNumberField(TEXT("burstWindowSeconds"),Rank.BurstWindowSeconds)||!(*R)->TryGetNumberField(TEXT("burstIntervalSeconds"),Rank.BurstIntervalSeconds)
                        ||!(*R)->TryGetNumberField(TEXT("burstThreshold"),Rank.BurstThreshold)||!Integer(*R,TEXT("burstUses"),1,3,Uses)
                        ||!(*R)->TryGetNumberField(TEXT("burstMultiplier"),Rank.BurstMultiplier)||!(*R)->TryGetNumberField(TEXT("burstArmorIgnore"),Rank.BurstArmorIgnore))return false;
                    Rank.BurstUses=int32(Uses);
                    for(double N:{Rank.BurstWindowSeconds,Rank.BurstIntervalSeconds,Rank.BurstThreshold,Rank.BurstMultiplier,Rank.BurstArmorIgnore})if(!FMath::IsFinite(N)||N<0||N>86400)return false;
                    if(Rank.BurstWindowSeconds<=0||Rank.BurstIntervalSeconds<=0||Rank.BurstThreshold>1||Rank.BurstArmorIgnore>1||Rank.BurstMultiplier<1)return false;
                }
                if(Arrow)
                {
                    const TArray<TSharedPtr<FJsonValue>>* Waves;
                    if(!(*R)->TryGetArrayField(TEXT("arrowWaves"),Waves)||Waves->IsEmpty()||Waves->Num()>3)return false;
                    for(const auto& Wave:*Waves){double Count;if(!Wave->TryGetNumber(Count)||!FMath::IsFinite(Count)||Count<1||Count>5||Count!=FMath::FloorToDouble(Count))return false;Rank.ArrowWaves.Add(int32(Count));}
                    if(Skill.Number==24){if(Rank.ArrowWaves!=TArray<int32>{1,1})return false;}
                    else if(Skill.Number!=88&&(Rank.ArrowWaves.Num()!=1||Rank.ArrowWaves[0]!=1))return false;
                    if(Skill.Number==47){double Shots;if(!Integer(*R,TEXT("explosiveShots"),3,3,Shots)||!(*R)->TryGetNumberField(TEXT("explosionDelay"),Rank.ExplosionDelay)||!FMath::IsNearlyEqual(Rank.ExplosionDelay,2.))return false;Rank.ExplosiveShots=int32(Shots);}
                }
                if(!ArrowEffects(*R,Rank.ArrowEffects)||!DebuffEffects(*R,Rank.Debuffs))return false;
                if((*R)->HasField(TEXT("areaExecution"))){const TSharedPtr<FJsonObject>* Plan;if(!(*R)->TryGetObjectField(TEXT("areaExecution"),Plan)||!CelestBatchArea::Validate(*Plan,Skill.Number))return false;FJsonSerializer::Serialize((*Plan).ToSharedRef(),TJsonWriterFactory<>::Create(&Rank.AreaExecutionJson));Rank.bPhysicalDirect=(*Plan)->GetArrayField(TEXT("phases"))[0]->AsObject()->GetBoolField(TEXT("physical"));}
                Skill.ProjectileRanks.Add(Rank);
            }
        }
        if ((*S)->HasField(TEXT("passiveStats")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Columns;
            if (!(*S)->TryGetArrayField(TEXT("passiveStats"),Columns) || Columns->Num()>64) return false;
            TSet<FString> Seen;
            for (const auto& V:*Columns)
            {
                const TSharedPtr<FJsonObject>* C; const TArray<TSharedPtr<FJsonValue>>* Values;
                FCelestPassiveStatColumn Column; FString Key,Source; bool Fraction;
                if (!V->TryGetObject(C) || !(*C)->TryGetStringField(TEXT("key"),Key) || Key.IsEmpty() || Key.Len()>64
                    || !(*C)->TryGetStringField(TEXT("sourceAttribute"),Source) || Source.Len()>64
                    || !(*C)->TryGetBoolField(TEXT("fraction"),Fraction)
                    || !(*C)->TryGetArrayField(TEXT("values"),Values) || Values->Num()!=Skill.MaximumLevel || Values->Num()>1000) return false;
                for (TCHAR Ch:Key+Source) if (!FChar::IsAlnum(Ch)) return false;
                const FString ID=Key+TEXT(":")+Source+(Fraction?TEXT(":fraction"):TEXT(":flat"));
                if (Seen.Contains(ID) || (Skill.Type!=TEXT("passive"))) return false;
                Seen.Add(ID); Column.Key=FName(*Key); Column.SourceAttribute=Source.IsEmpty()?NAME_None:FName(*Source); Column.bFraction=Fraction;
                if (!Parsed.StatProfile.Base.ContainsByPredicate([&Column](const auto& V){return V.Key==Column.Key;})
                    || (!Column.SourceAttribute.IsNone() && !Parsed.StatProfile.Base.ContainsByPredicate([&Column](const auto& V){return V.Key==Column.SourceAttribute && V.bAttribute;}))) return false;
                for (const auto& RankAmount:*Values)
                { double Amount; if (RankAmount->Type!=EJson::Number || !RankAmount->TryGetNumber(Amount) || !FMath::IsFinite(Amount) || FMath::Abs(Amount)>1e9) return false; Column.Values.Add(Amount); }
                Skill.PassiveStats.Add(MoveTemp(Column));
            }
        }
        if ((*S)->HasField(TEXT("tooltipRows")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Rows;
            if (!(*S)->TryGetStringField(TEXT("tooltipCategory"),Skill.TooltipCategory) || Skill.TooltipCategory.Len()>128
                || !(*S)->TryGetArrayField(TEXT("tooltipRows"),Rows) || Rows->Num()>96) return false;
            TSet<FString> Keys;
            for (const auto& V:*Rows)
            {
                const TSharedPtr<FJsonObject>* Row; const TArray<TSharedPtr<FJsonValue>>* Values;
                FCelestSkillValueColumn Column;
                if (!V->TryGetObject(Row) || !(*Row)->TryGetStringField(TEXT("key"),Column.Key) || Column.Key.IsEmpty() || Column.Key.Len()>96 || Keys.Contains(Column.Key)
                    || !(*Row)->TryGetStringField(TEXT("label"),Column.Label) || Column.Label.IsEmpty() || Column.Label.Len()>256
                    || !(*Row)->TryGetArrayField(TEXT("values"),Values) || Values->Num()!=Skill.MaximumLevel || Values->Num()>1000) return false;
                for (const auto& RankValue:*Values)
                { FString Display; if (RankValue->Type!=EJson::String || !RankValue->TryGetString(Display) || Display.Len()>512) return false; Column.Values.Add(Display); }
                Keys.Add(Column.Key); Skill.TooltipRows.Add(MoveTemp(Column));
            }
        }
        if ((*S)->HasField(TEXT("discoveryLevel"))) { double D; if (!Integer(*S,TEXT("discoveryLevel"),-1,MAX_int32,D)) return false; Skill.DiscoveryLevel=static_cast<int32>(D); }
        if ((*S)->HasField(TEXT("rankCosts")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Costs;
            if (!(*S)->TryGetArrayField(TEXT("rankCosts"),Costs) || Costs->Num()!=Skill.MaximumLevel || Costs->Num()>1000) return false;
            for (const auto& V:*Costs) { double C; if (!V->TryGetNumber(C) || C < -1 || C > MAX_int32 || FMath::FloorToDouble(C)!=C) return false; Skill.RankCosts.Add(static_cast<int32>(C)); }
            if (!(*S)->TryGetBoolField(TEXT("furtherLevelsDefined"),Skill.bFurtherLevelsDefined)
                || !(*S)->TryGetBoolField(TEXT("raceCore"),Skill.bRaceCore)) return false;
        }
        if ((*S)->HasField(TEXT("requirements")))
        {
            const TArray<TSharedPtr<FJsonValue>>* Reqs; double Defined;
            if (!(*S)->TryGetArrayField(TEXT("requirements"),Reqs) || Reqs->Num()>16
                || !Integer(*S,TEXT("definedLearningRanks"),1,1000,Defined)
                || !(*S)->TryGetStringField(TEXT("treeBranch"),Skill.TreeBranch) || Skill.TreeBranch.Len()>32) return false;
            Skill.DefinedLearningRanks=static_cast<int32>(Defined);
            if((*S)->HasField(TEXT("prerequisitePolicyVersion")))
            {double Version;if(!Integer(*S,TEXT("prerequisitePolicyVersion"),2,2,Version))return false;Skill.bFractionalPrerequisites=true;}
            if ((*S)->HasField(TEXT("furtherPrerequisiteLevel"))) { double F; if (!Integer(*S,TEXT("furtherPrerequisiteLevel"),0,1000,F)) return false; Skill.FurtherPrerequisiteLevel=static_cast<int32>(F); }
            TSet<int32> RequiredNumbers;
            for (const auto& V:*Reqs)
            {
                const TSharedPtr<FJsonObject>* O; double Number,Rank;
                if (!V->TryGetObject(O) || !Integer(*O,TEXT("number"),1,MAX_int32,Number) || !Integer(*O,TEXT("level"),1,1000,Rank)
                    || Number==Skill.Number || RequiredNumbers.Contains(static_cast<int32>(Number))) return false;
                FCelestLearnedSkill R; R.Number=static_cast<int32>(Number); R.Level=static_cast<int32>(Rank); Skill.Requirements.Add(R); RequiredNumbers.Add(R.Number);
            }
        }
        if (Skill.LearnedLevel>0) { FCelestLearnedSkill Rank; Rank.Number=Skill.Number; Rank.Level=Skill.LearnedLevel; Parsed.State.LearnedSkills.Add(Rank); }
        SkillNumbers.Add(Skill.Number); Parsed.Skills.Add(MoveTemp(Skill));
    }
    if ((*Character)->HasField(TEXT("learnedSkills")))
    {
        const TArray<TSharedPtr<FJsonValue>>* Ranks; TSet<int32> Seen;
        if (!(*Character)->TryGetArrayField(TEXT("learnedSkills"),Ranks) || Ranks->Num()>512) return false;
        Parsed.State.LearnedSkills.Reset();
        for (const auto& V:*Ranks)
        {
            const TSharedPtr<FJsonObject>* O; double Number,Rank;
            if (!V->TryGetObject(O) || !Integer(*O,TEXT("number"),1,MAX_int32,Number) || !Integer(*O,TEXT("level"),1,1000,Rank) || Seen.Contains(static_cast<int32>(Number))) return false;
            FCelestLearnedSkill R; R.Number=static_cast<int32>(Number); R.Level=static_cast<int32>(Rank); Parsed.State.LearnedSkills.Add(R); Seen.Add(R.Number);
        }
    }
    if((*Character)->HasField(TEXT("unbrokenCooldownRemaining"))&&(!(*Character)->TryGetNumberField(TEXT("unbrokenCooldownRemaining"),Parsed.State.UnbrokenCooldownRemaining)||!FMath::IsFinite(Parsed.State.UnbrokenCooldownRemaining)||Parsed.State.UnbrokenCooldownRemaining<0||Parsed.State.UnbrokenCooldownRemaining>86400))return false;
    if(Root->HasField(TEXT("skillBonusCatalog")))
    {
        const TArray<TSharedPtr<FJsonValue>>* Bonus;if(!Root->TryGetArrayField(TEXT("skillBonusCatalog"),Bonus))return false;
        if(!Bonus->IsEmpty()){auto Alternative=MakeShared<FJsonObject>(*Root);Alternative->RemoveField(TEXT("skillBonusCatalog"));auto BareCharacter=MakeShared<FJsonObject>(**Character);BareCharacter->RemoveField(TEXT("activeBuffs"));Alternative->SetObjectField(TEXT("character"),BareCharacter);Alternative->SetArrayField(TEXT("skillCatalog"),*Bonus);FString AlternativeJson;FJsonSerializer::Serialize(Alternative,TJsonWriterFactory<>::Create(&AlternativeJson));FCelestAdmission Extra;if(!ParseAdmission(AlternativeJson,Extra))return false;Parsed.BonusSkills=MoveTemp(Extra.Skills);}
    }
    if((*Character)->HasField(TEXT("skillCooldowns")))
    {
        const TArray<TSharedPtr<FJsonValue>>* Entries;TSet<int32> Seen;
        if(!(*Character)->TryGetArrayField(TEXT("skillCooldowns"),Entries)||Entries->Num()>512)return false;
        for(const auto& V:*Entries)
        {
            const TSharedPtr<FJsonObject>* O;double Number;FCelestSkillCooldown C;
            if(!V->TryGetObject(O)||!Integer(*O,TEXT("number"),1,MAX_int32,Number))return false;
            C.Number=int32(Number);
            if(Seen.Contains(C.Number)||!(*O)->TryGetNumberField(TEXT("duration"),C.Duration)
                ||!(*O)->TryGetNumberField(TEXT("startsAtUtc"),C.StartsAt)||!(*O)->TryGetNumberField(TEXT("untilUtc"),C.Until)
                ||!CelestCooldowns::ValidSaved(C))return false;
            Seen.Add(C.Number);Parsed.State.SavedSkillCooldowns.Add(C);
        }
    }
    if ((*Character)->HasField(TEXT("activeBuffs")))
    {
        const TArray<TSharedPtr<FJsonValue>>* Buffs;
        if(!(*Character)->TryGetArrayField(TEXT("activeBuffs"),Buffs)||Buffs->Num()>64)return false;
        TSet<int32> SeenBuffs;
        for(const auto& V:*Buffs)
        {
            const TSharedPtr<FJsonObject>* B;double Number,BuffLevel,Remaining;
            if(!V->TryGetObject(B)||!Integer(*B,TEXT("number"),1,MAX_int32,Number)||!Integer(*B,TEXT("level"),1,1000,BuffLevel)||SeenBuffs.Contains(int32(Number))
                ||!(*B)->TryGetNumberField(TEXT("remainingSeconds"),Remaining)||!FMath::IsFinite(Remaining)||((Number==240||Number==158)?Remaining!=0:Remaining<=0)||Remaining>86400
                ||!Parsed.State.LearnedSkills.ContainsByPredicate([=](const auto& R){return R.Number==Number&&R.Level>=BuffLevel;}))return false;
            double Bonus=0;if((*B)->HasField(TEXT("bonusLevels"))&&!Integer(*B,TEXT("bonusLevels"),0,1,Bonus))return false;
            if(Bonus>0&&!Parsed.State.LearnedSkills.ContainsByPredicate([](const auto& R){return R.Number==222&&R.Level>0;}))return false;
            const auto& BuffCatalog=Bonus>0?Parsed.BonusSkills:Parsed.Skills;
            const auto* Definition=BuffCatalog.FindByPredicate([=](const auto& V){return V.Number==Number;});
            if(!Definition||!Definition->MovementBuffRanks.IsValidIndex(int32(BuffLevel)-1))return false;
            FCelestActiveBuff Buff;Buff.Number=Number;Buff.Level=BuffLevel;Buff.bLevelBonus=Bonus>0;Buff.RemainingSeconds=Remaining;
            const auto& Rank=Definition->MovementBuffRanks[int32(BuffLevel)-1];
            if(Number==188){if(!(*B)->TryGetNumberField(TEXT("stealthDelayRemaining"),Buff.StealthDelayRemaining)||!(*B)->TryGetNumberField(TEXT("stealthRevealRemaining"),Buff.StealthRevealRemaining)||!FMath::IsFinite(Buff.StealthDelayRemaining)||!FMath::IsFinite(Buff.StealthRevealRemaining)||Buff.StealthDelayRemaining<0||Buff.StealthDelayRemaining>Rank.StealthDelaySeconds||Buff.StealthRevealRemaining<0||Buff.StealthRevealRemaining>1||Buff.StealthRevealRemaining>Remaining||(Buff.StealthDelayRemaining>0&&Buff.StealthRevealRemaining>0))return false;}
            else if((*B)->HasField(TEXT("stealthDelayRemaining"))||(*B)->HasField(TEXT("stealthRevealRemaining")))return false;
            if(Remaining>Rank.DurationSeconds+Buff.StealthDelayRemaining)return false;
            if(Rank.RandomDamageMaximum>0)
            {if(!(*B)->TryGetNumberField(TEXT("rolledDamage"),Buff.RolledDamage)||!FMath::IsFinite(Buff.RolledDamage)||Buff.RolledDamage<Rank.RandomDamageMinimum||Buff.RolledDamage>Rank.RandomDamageMaximum||Buff.RolledDamage!=FMath::FloorToDouble(Buff.RolledDamage))return false;}
            else if((*B)->HasField(TEXT("rolledDamage")))return false;
            if(Rank.VitalityExchangeFraction>0)
            {if(!(*B)->TryGetNumberField(TEXT("exchangedVitality"),Buff.ExchangedVitality)||!FMath::IsFinite(Buff.ExchangedVitality)||Buff.ExchangedVitality<0||Buff.ExchangedVitality>1e9)return false;}
            else if((*B)->HasField(TEXT("exchangedVitality")))return false;
            if(Number==34){if(!(*B)->TryGetNumberField(TEXT("shieldRemaining"),Buff.ShieldRemaining)||!FMath::IsFinite(Buff.ShieldRemaining)||Buff.ShieldRemaining<=0||Buff.ShieldRemaining>1e12||!(*B)->TryGetBoolField(TEXT("shieldSupport"),Buff.bShieldSupport))return false;}
            else if((*B)->HasField(TEXT("shieldRemaining"))||(*B)->HasField(TEXT("shieldSupport")))return false;
            Parsed.State.ActiveBuffs.Add(Buff);SeenBuffs.Add(Buff.Number);
        }
    }
    if ((*Character)->HasField(TEXT("toolbarSkills")))
    {
        const TArray<TSharedPtr<FJsonValue>>* Bindings; TSet<int32> Slots,Bound;
        if (!(*Character)->TryGetArrayField(TEXT("toolbarSkills"),Bindings) || Bindings->Num()>29) return false;
        for (const auto& V:*Bindings)
        {
            const TSharedPtr<FJsonObject>* O; double Bar,Index,Number;
            if (!V->TryGetObject(O) || !Integer(*O,TEXT("bar"),0,3,Bar) || !Integer(*O,TEXT("index"),0,9,Index) || !Integer(*O,TEXT("number"),1,MAX_int32,Number)) return false;
            if (Index>=(Bar<2?10:Bar==2?5:4)) return false;
            const int32 Slot=static_cast<int32>(Bar)*10+static_cast<int32>(Index);
            if (Slots.Contains(Slot) || Bound.Contains(static_cast<int32>(Number)) || !Parsed.State.LearnedSkills.ContainsByPredicate([Number](const auto& R){return R.Number==Number && R.Level>0;})) return false;
            if (Bar==0 && !Parsed.State.Inventory.Toolbar[static_cast<int32>(Index)].IsEmpty()) return false;
            FCelestToolbarSkill Binding; Binding.Bar=Bar; Binding.Index=Index; Binding.Number=Number; Parsed.State.ToolbarSkills.Add(Binding); Slots.Add(Slot); Bound.Add(Binding.Number);
        }
    }
    if (!(*Character)->TryGetStringField(TEXT("position"), Position) || Position.ParseIntoArray(Coordinates, TEXT(","), false) != 3) return false;
    double Values[3];
    for (int32 I = 0; I < 3; I++) if (!LexTryParseString(Values[I], *Coordinates[I]) || !FMath::IsFinite(Values[I]) || FMath::Abs(Values[I]) > 1e8) return false;
    Parsed.State.Position = FVector(Values[0], Values[1], Values[2]);
    FString LastSaved;
    Parsed.bHasSavedPosition = (*Character)->TryGetStringField(TEXT("lastSavedAt"), LastSaved) || !Parsed.State.Position.IsNearlyZero();
    if(Parsed.State.bDead&&(!Parsed.State.bHasVitals||Parsed.State.CurrentHealth!=0||!Parsed.State.ActiveBuffs.IsEmpty()))return false;
    if((*Character)->HasField(TEXT("forgottenSpellTarget"))){double TargetNumber;if(!Integer(*Character,TEXT("forgottenSpellTarget"),0,263,TargetNumber)||TargetNumber==222)return false;Parsed.State.ForgottenSpellTarget=int32(TargetNumber);if(TargetNumber>0&&(!Parsed.State.LearnedSkills.ContainsByPredicate([](const auto& R){return R.Number==222;})||!Parsed.State.LearnedSkills.ContainsByPredicate([=](const auto& R){return R.Number==TargetNumber;})))return false;}
    if ((*Character)->HasField(TEXT("companions")))
    {
        const TArray<TSharedPtr<FJsonValue>>* Pets;
        if (!(*Character)->TryGetArrayField(TEXT("companions"), Pets) || Pets->Num()>CelestCompanions::Capacity) return false;
        for (const auto& Value : *Pets)
        {
            const TSharedPtr<FJsonObject>* Item;
            FCelestCompanionRecord Pet;
            double PetLevel, PetXp, PetPoints, Formation;
            if (!Value->TryGetObject(Item) || !(*Item)->TryGetStringField(TEXT("id"),Pet.Id) ||
                !(*Item)->TryGetStringField(TEXT("variant"),Pet.Variant) ||
                !Integer(*Item,TEXT("level"),1,200,PetLevel) ||
                !(*Item)->TryGetNumberField(TEXT("experience"),PetXp) ||
                !FMath::IsFinite(PetXp) || PetXp<0. || PetXp>90071992547409. ||
                !Integer(*Item,TEXT("skillpoints"),0,199,PetPoints) ||
                !Integer(*Item,TEXT("formationSlot"),-1,2,Formation)) return false;
            const int64 Hundredths=FMath::RoundToInt64(PetXp*100.);
            if (double(Hundredths)/100.!=PetXp) return false;
            if ((*Item)->HasField(TEXT("summoned")) && !(*Item)->TryGetBoolField(TEXT("summoned"),Pet.bSummoned)) return false;
            double Trust=0;
            if ((*Item)->HasField(TEXT("trust")) && !Integer(*Item,TEXT("trust"),0,100,Trust)) return false;
            Pet.Trust=int32(Trust);
            if((*Item)->HasField(TEXT("care")))
            {
                const TSharedPtr<FJsonObject>* Care;
                double Version,Kills,Feedings,Hunger,Legacy,Diet,Berries,Iron,Poison,Evolution;
                if(!(*Item)->TryGetObjectField(TEXT("care"),Care)||
                    !Integer(*Care,TEXT("version"),1,1,Version)||
                    !Integer(*Care,TEXT("kills"),0,200,Kills)||
                    !Integer(*Care,TEXT("feedings"),0,25,Feedings)||
                    !Integer(*Care,TEXT("hungerMilliseconds"),0,3600000,Hunger)||
                    !Integer(*Care,TEXT("legacyTrust"),0,100,Legacy)||
                    !Integer(*Care,TEXT("diet"),0,3,Diet)||!Integer(*Care,TEXT("berries"),0,4,Berries)||
                    !Integer(*Care,TEXT("iron"),0,4,Iron)||!Integer(*Care,TEXT("poison"),0,4,Poison)||
                    !Integer(*Care,TEXT("evolution"),0,3,Evolution))return false;
                Pet.CareVersion=int32(Version);Pet.TrustKills=int32(Kills);Pet.TrustFeedings=int32(Feedings);
                Pet.HungerMilliseconds=int32(Hunger);Pet.LegacyTrust=int32(Legacy);
                Pet.LockedDiet=int32(Diet);Pet.BerryFeedings=int32(Berries);Pet.IronFeedings=int32(Iron);
                Pet.PoisonFeedings=int32(Poison);Pet.Evolution=int32(Evolution);
            }
            if ((*Item)->HasField(TEXT("name")) && (!(*Item)->TryGetStringField(TEXT("name"),Pet.Name) ||
                !CelestCompanions::IsValidName(Pet.Name))) return false;
            Pet.Level=int32(PetLevel); Pet.Experience=Hundredths; Pet.Skillpoints=int32(PetPoints); Pet.FormationSlot=int32(Formation);
            Parsed.State.Companions.Add(MoveTemp(Pet));
        }
    }
    if (!CelestCompanions::IsValid(Parsed.State)) return false;
    for(auto& Skill:Parsed.Skills)Skill.bCanReceiveLevelBonus=Parsed.BonusSkills.ContainsByPredicate([&](const auto& V){return V.Number==Skill.Number;});
    Out = MoveTemp(Parsed); return true;
}
bool CelestPlayProtocol::SaveBody(const FString& Lease, int32 Sequence, const FString& SaveId, bool bRelease, const FCelestPlayState& State, FString& Out)
{
    if (Lease.Len() != 43 || Sequence < 1 || SaveId.IsEmpty() || State.Position.ContainsNaN()
        || State.Position.GetAbsMax() > 1e8 || State.Level < 1 || State.Experience < 0 || State.Experience > 9007199254740991LL || State.Skillpoints < 0) return false;
    auto Root = MakeShared<FJsonObject>(); auto Body = MakeShared<FJsonObject>();
    if (!State.Inventory.IsValid()) return false;
    if(!FMath::IsFinite(State.UnbrokenCooldownRemaining)||State.UnbrokenCooldownRemaining<0||State.UnbrokenCooldownRemaining>86400)return false;
    if(State.ForgottenSpellTarget<0||State.ForgottenSpellTarget>263||State.ForgottenSpellTarget==222)return false;
    Body->SetNumberField(TEXT("forgottenSpellTarget"),State.ForgottenSpellTarget);
    if (!CelestCompanions::IsValid(State)) return false;
    if (!State.Companions.IsEmpty())
    {
        TArray<TSharedPtr<FJsonValue>> Pets;
        for (const auto& Pet : State.Companions)
        {
            auto Item = MakeShared<FJsonObject>();
            Item->SetStringField(TEXT("id"),Pet.Id);
            Item->SetStringField(TEXT("variant"),Pet.Variant);
            if (!Pet.Name.IsEmpty()) Item->SetStringField(TEXT("name"),Pet.Name);
            Item->SetNumberField(TEXT("level"),Pet.Level);
            Item->SetNumberField(TEXT("experience"),double(Pet.Experience)/100.);
            Item->SetNumberField(TEXT("skillpoints"),Pet.Skillpoints);
            Item->SetNumberField(TEXT("formationSlot"),Pet.FormationSlot);
            if (Pet.bSummoned) Item->SetBoolField(TEXT("summoned"),true);
            if (Pet.Trust>0) Item->SetNumberField(TEXT("trust"),Pet.Trust);
            if(Pet.CareVersion==1)
            {
                auto Care=MakeShared<FJsonObject>();
                Care->SetNumberField(TEXT("version"),1);
                Care->SetNumberField(TEXT("kills"),Pet.TrustKills);
                Care->SetNumberField(TEXT("feedings"),Pet.TrustFeedings);
                Care->SetNumberField(TEXT("hungerMilliseconds"),Pet.HungerMilliseconds);
                Care->SetNumberField(TEXT("legacyTrust"),Pet.LegacyTrust);
                Care->SetNumberField(TEXT("diet"),Pet.LockedDiet);
                Care->SetNumberField(TEXT("berries"),Pet.BerryFeedings);
                Care->SetNumberField(TEXT("iron"),Pet.IronFeedings);
                Care->SetNumberField(TEXT("poison"),Pet.PoisonFeedings);
                Care->SetNumberField(TEXT("evolution"),Pet.Evolution);
                Item->SetObjectField(TEXT("care"),Care);
            }
            Pets.Add(MakeShared<FJsonValueObject>(Item));
        }
        Body->SetArrayField(TEXT("companions"),Pets);
    }
    Body->SetNumberField(TEXT("unbrokenCooldownRemaining"),State.UnbrokenCooldownRemaining);
    Body->SetObjectField(TEXT("inventoryState"),CelestInventoryProtocol::Serialize(State.Inventory));
    TArray<TSharedPtr<FJsonValue>> Ranks; TSet<int32> Numbers;
    if (State.LearnedSkills.Num()>512) return false;
    for (const auto& Rank:State.LearnedSkills)
    {
        if (Rank.Number<1 || Rank.Level<1 || Rank.Level>1000 || Numbers.Contains(Rank.Number)) return false;
        Numbers.Add(Rank.Number); auto Object=MakeShared<FJsonObject>(); Object->SetNumberField(TEXT("number"),Rank.Number); Object->SetNumberField(TEXT("level"),Rank.Level);
        Ranks.Add(MakeShared<FJsonValueObject>(Object));
    }
    Body->SetArrayField(TEXT("learnedSkills"),Ranks);
    TArray<TSharedPtr<FJsonValue>> Cooldowns;TSet<int32> CooldownNumbers;
    if(State.SavedSkillCooldowns.Num()>512)return false;
    for(const auto& C:State.SavedSkillCooldowns)
    {
        if(!CelestCooldowns::ValidSaved(C)||CooldownNumbers.Contains(C.Number))return false;
        CooldownNumbers.Add(C.Number);auto O=MakeShared<FJsonObject>();
        O->SetNumberField(TEXT("number"),C.Number);O->SetNumberField(TEXT("duration"),C.Duration);
        O->SetNumberField(TEXT("startsAtUtc"),C.StartsAt);O->SetNumberField(TEXT("untilUtc"),C.Until);
        Cooldowns.Add(MakeShared<FJsonValueObject>(O));
    }
    Body->SetArrayField(TEXT("skillCooldowns"),Cooldowns);
    TArray<TSharedPtr<FJsonValue>> Buffs;
    if(State.ActiveBuffs.Num()>64)return false;
    TSet<int32> SeenSavedBuffs;
    for(const auto& B:State.ActiveBuffs)
    {
        if(B.Number<1||B.Level<1||B.Level>1000||SeenSavedBuffs.Contains(B.Number)||!FMath::IsFinite(B.RemainingSeconds)||((B.Number==240||B.Number==158)?B.RemainingSeconds!=0:B.RemainingSeconds<=0)||B.RemainingSeconds>86400
            ||!State.LearnedSkills.ContainsByPredicate([&](const auto& R){return R.Number==B.Number&&R.Level>=B.Level;}))return false;
        SeenSavedBuffs.Add(B.Number);
        auto J=MakeShared<FJsonObject>();J->SetNumberField(TEXT("number"),B.Number);J->SetNumberField(TEXT("level"),B.Level);
        J->SetNumberField(TEXT("remainingSeconds"),B.RemainingSeconds);if(B.bLevelBonus)J->SetNumberField(TEXT("bonusLevels"),1);
        if(B.Number==188){if(!FMath::IsFinite(B.StealthDelayRemaining)||!FMath::IsFinite(B.StealthRevealRemaining)||B.StealthDelayRemaining<0||B.StealthDelayRemaining>10||B.StealthRevealRemaining<0||B.StealthRevealRemaining>1)return false;J->SetNumberField(TEXT("stealthDelayRemaining"),B.StealthDelayRemaining);J->SetNumberField(TEXT("stealthRevealRemaining"),B.StealthRevealRemaining);}
        if(B.Number==34){if(!FMath::IsFinite(B.ShieldRemaining)||B.ShieldRemaining<=0||B.ShieldRemaining>1e12)return false;J->SetNumberField(TEXT("shieldRemaining"),B.ShieldRemaining);J->SetBoolField(TEXT("shieldSupport"),B.bShieldSupport);}
        if(B.Number==169)J->SetNumberField(TEXT("rolledDamage"),B.RolledDamage);
        if(B.Number==175)J->SetNumberField(TEXT("exchangedVitality"),B.ExchangedVitality);
        Buffs.Add(MakeShared<FJsonValueObject>(J));
    }
    Body->SetArrayField(TEXT("activeBuffs"),Buffs);
    TArray<TSharedPtr<FJsonValue>> Quests; TSet<FString> SeenQuests;
    for (const auto& Q:State.CompletedSkillQuests)
    {
        if ((Q!=TEXT("foundation") && Q!=TEXT("specialization")) || SeenQuests.Contains(Q)
            || (Q==TEXT("foundation") && FMath::Max(State.Level,State.HighestLevel)<10)
            || (Q==TEXT("specialization") && (FMath::Max(State.Level,State.HighestLevel)<40 || !State.CompletedSkillQuests.Contains(TEXT("foundation"))))) return false;
        SeenQuests.Add(Q);Quests.Add(MakeShared<FJsonValueString>(Q));
    }
    Body->SetArrayField(TEXT("completedSkillQuests"),Quests);
    if (State.ToolbarSkills.Num()>29) return false;
    TArray<TSharedPtr<FJsonValue>> SkillBindings; TSet<int32> BoundSlots,BoundSkills;
    for (const auto& B:State.ToolbarSkills)
    {
        if (B.Bar<0 || B.Bar>3 || B.Index<0 || B.Index>=(B.Bar<2?10:B.Bar==2?5:4) || B.Number<1 || BoundSlots.Contains(B.Bar*10+B.Index) || BoundSkills.Contains(B.Number)
            || !State.LearnedSkills.ContainsByPredicate([&B](const auto& R){return R.Number==B.Number && R.Level>0;})
            || (B.Bar==0 && !State.Inventory.Toolbar[B.Index].IsEmpty())) return false;
        auto O=MakeShared<FJsonObject>(); O->SetNumberField(TEXT("bar"),B.Bar); O->SetNumberField(TEXT("index"),B.Index); O->SetNumberField(TEXT("number"),B.Number);
        SkillBindings.Add(MakeShared<FJsonValueObject>(O)); BoundSlots.Add(B.Bar*10+B.Index); BoundSkills.Add(B.Number);
    }
    Body->SetArrayField(TEXT("toolbarSkills"),SkillBindings);

    if (State.ToolbarSettings.Mode < 0 || State.ToolbarSettings.Mode > 3) return false;
    auto Hud = MakeShared<FJsonObject>(); auto Fast = MakeShared<FJsonObject>(); auto Toolbar = MakeShared<FJsonObject>();
    Toolbar->SetNumberField(TEXT("mode"), State.ToolbarSettings.Mode); Toolbar->SetBoolField(TEXT("isLocked"), State.ToolbarSettings.bIsLocked);
    Fast->SetObjectField(TEXT("toolbar"), Toolbar); Hud->SetObjectField(TEXT("fastSettings"), Fast);
    Hud->SetObjectField(TEXT("settings"), MakeShared<FJsonObject>()); Body->SetObjectField(TEXT("hudProfile"), Hud);
    TArray<TSharedPtr<FJsonValue>> Position = { MakeShared<FJsonValueNumber>(State.Position.X), MakeShared<FJsonValueNumber>(State.Position.Y), MakeShared<FJsonValueNumber>(State.Position.Z) };
    Body->SetArrayField(TEXT("position"), Position); Body->SetNumberField(TEXT("level"), State.Level);
    if(State.bHasVitals)Body->SetBoolField(TEXT("isDead"),State.bDead);
    Body->SetNumberField(TEXT("highestLevel"),FMath::Max(State.HighestLevel,State.Level));
    if(State.bHasRespawnPoint)
    {
        if(State.RespawnPoint.ContainsNaN()||State.RespawnPoint.GetAbsMax()>1e8)return false;
        Body->SetArrayField(TEXT("respawnPoint"),{MakeShared<FJsonValueNumber>(State.RespawnPoint.X),MakeShared<FJsonValueNumber>(State.RespawnPoint.Y),MakeShared<FJsonValueNumber>(State.RespawnPoint.Z)});
    }
    Body->SetNumberField(TEXT("experience"), State.Experience); Body->SetNumberField(TEXT("skillpoints"), State.Skillpoints); Body->SetNumberField(TEXT("moral"), State.Moral);
    if (State.bHasVitals)
    {
        if (!FMath::IsFinite(State.CurrentHealth) || !FMath::IsFinite(State.CurrentMana) || State.CurrentHealth < 0 || State.CurrentMana < 0 || State.CurrentHealth > 1e12 || State.CurrentMana > 1e12) return false;
        Body->SetNumberField(TEXT("currentHealth"), State.CurrentHealth); Body->SetNumberField(TEXT("currentMana"), State.CurrentMana);
    }
    Root->SetStringField(TEXT("playSessionId"), Lease); Root->SetNumberField(TEXT("sequence"), Sequence);
    Root->SetStringField(TEXT("saveId"), SaveId); Root->SetBoolField(TEXT("release"), bRelease); Root->SetObjectField(TEXT("state"), Body);
    return FJsonSerializer::Serialize(Root, TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Out));
}
bool CelestPlayProtocol::ParseSave(const FString& Json, int32 Sequence, bool bRelease)
{
    TSharedPtr<FJsonObject> Root; bool Saved, Released; double Number;
    return FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) && Root
        && Root->TryGetBoolField(TEXT("saved"), Saved) && Saved
        && Root->TryGetBoolField(TEXT("released"), Released) && Released == bRelease
        && Integer(Root, TEXT("sequence"), Sequence, Sequence, Number);
}
