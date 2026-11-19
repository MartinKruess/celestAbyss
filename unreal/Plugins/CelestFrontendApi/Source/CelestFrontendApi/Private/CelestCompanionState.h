#pragma once

#include "CelestPlayTypes.h"
#include "CelestCompanionCare.h"

class ACelestPlayerController;
class UWorld;
class ACelestCreature;

namespace CelestCompanions
{
    bool IsValidName(const FString& Name);
    constexpr int32 FormationCapacity=3;
    constexpr int32 Capacity=FormationCapacity+2*FCelestInventoryState::Capacity;

    struct FDefinition
    {
        const TCHAR* Variant;
        const TCHAR* Name;
        const TCHAR* Description;
        const TCHAR* Stone;
        const TCHAR* Type;
        const TCHAR* Rarity;
        double MaximumChance;
        double Health, Mana, PhysicalAttack, MagicalAttack, PhysicalDefense, MagicalDefense;
        double Accuracy, Dodge, Crit, CritDamage, Block, Penetration, AttackSpeed, MovementSpeed;
        double HealthGrowth, PhysicalAttackGrowth, PhysicalDefenseGrowth, MagicalDefenseGrowth;
    };

    inline double SizeAtLevel(int32 Level) { return Level>=40 ? 1.65 : Level>=10 ? 1.3 : 1.; }

    inline int32 TrustAttributeBonus(int32 Trust) { return FMath::Clamp(Trust,0,100)/10; }

    struct FSupportBonus { double Strength=0., Vitality=0., Dexterity=0., Wisdom=0.; };

    inline FDefinition StatsAtLevel(FDefinition Stats, int32 Level, int32 Trust=0,FSupportBonus Support={})
    {
        const int32 Steps=FMath::Clamp(Level,1,200)-1;
        Stats.Health*=FMath::Pow(Stats.HealthGrowth,Steps);
        Stats.PhysicalAttack*=FMath::Pow(Stats.PhysicalAttackGrowth,Steps);
        Stats.PhysicalDefense*=FMath::Pow(Stats.PhysicalDefenseGrowth,Steps);
        Stats.MagicalDefense*=FMath::Pow(Stats.MagicalDefenseGrowth,Steps);
        const double Bonus=TrustAttributeBonus(Trust);
#include "CelestCompanionTrustConversions.inl"
        return Stats;
    }

    inline const FDefinition* Definition(const FString& Variant)
    {
        static const FDefinition Definitions[] = {
#include "CelestCompanionCatalog.inl"
        };
        for (const auto& Entry : Definitions)
            if (Variant == Entry.Variant) return &Entry;
        return nullptr;
    }

    inline FString CardKey(const FString& Variant) { return TEXT("pet-card-") + Variant; }
    inline FString DisplayName(const FCelestCompanionRecord& Pet)
    {
        const auto* Data=Definition(Pet.Variant);
        return !Pet.Name.IsEmpty() ? Pet.Name : Pet.Variant==TEXT("world-blue-slime")&&Pet.Evolution ?
            FString(SlimeFormName(Pet.Evolution)) : Data ? FString(Data->Type) : FString{};
    }
    inline bool IsCard(const FString& Key) { return Key.StartsWith(TEXT("pet-card-"), ESearchCase::CaseSensitive); }
    bool IsValid(const FCelestPlayState& State);
    bool CanCatch(const FCelestPlayState& State, const FString& Variant);
    bool Catch(FCelestPlayState& State, const FString& Variant);
    bool Sell(FCelestPlayState& State,const FString& Id,int32 Amount);
    bool Move(FCelestPlayState& State, const FString& Id, int32 FormationSlot, int32 InventorySlot);
    bool GrantExperience(FCelestCompanionRecord& Pet,const FCelestStatProfile& Profile,int64 Award,int32 BreedRank);
    void AwardActiveExperience(UWorld* World,ACelestPlayerController* Player,int64 Award,const ACelestCreature& Creature);
    void RestoreSummoned(ACelestPlayerController* Player);
}
