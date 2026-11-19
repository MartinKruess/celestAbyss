#pragma once
#include "CelestPlayTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace CelestCompanions
{
    constexpr int32 TrustKillLimit=200;
    constexpr int32 TrustFeedingLimit=25;
    constexpr int32 HungerIntervalMilliseconds=3600000;
    inline int32 ActiveHungerIntervalMilliseconds()
    { return FParse::Param(FCommandLine::Get(),TEXT("CelestPetCareTestMinute"))?60000:HungerIntervalMilliseconds; }
    inline int32 CareTrust(const FCelestCompanionRecord& Pet)
    { return FMath::Max(Pet.LegacyTrust,Pet.TrustKills/4+Pet.TrustFeedings*2); }

    // Older saves retain their earned trust. New progress is tracked by source.
    inline void InitializeCare(FCelestCompanionRecord& Pet)
    {
        if(Pet.CareVersion!=0)return;
        Pet.LegacyTrust=Pet.Trust;
        Pet.TrustKills=FMath::Min(Pet.Trust,50)*4;
        Pet.CareVersion=1;
    }
    inline bool ValidCare(const FCelestCompanionRecord& Pet)
    {
        if(Pet.LockedDiet<0||Pet.LockedDiet>3||Pet.Evolution<0||Pet.Evolution>3||
            Pet.BerryFeedings<0||Pet.BerryFeedings>4||Pet.IronFeedings<0||Pet.IronFeedings>4||Pet.PoisonFeedings<0||Pet.PoisonFeedings>4)return false;
        const bool Slime=Pet.Variant==TEXT("world-blue-slime");
        if(!Slime&&(Pet.LockedDiet||Pet.Evolution||Pet.BerryFeedings||Pet.IronFeedings||Pet.PoisonFeedings))return false;
        if(Slime&&((Pet.LockedDiet==0&&(Pet.TrustFeedings||Pet.Evolution))||
            (Pet.LockedDiet>0&&(Pet.TrustFeedings<5||Pet.BerryFeedings||Pet.IronFeedings||Pet.PoisonFeedings||
                Pet.Evolution!=(Pet.TrustFeedings==25?Pet.LockedDiet:0)))))return false;
        if(Pet.CareVersion==0)return Pet.TrustKills==0&&Pet.TrustFeedings==0&&Pet.HungerMilliseconds==0&&Pet.LegacyTrust==0&&
            Pet.LockedDiet==0&&Pet.Evolution==0&&Pet.BerryFeedings==0&&Pet.IronFeedings==0&&Pet.PoisonFeedings==0;
        return Pet.CareVersion==1&&Pet.TrustKills>=0&&Pet.TrustKills<=TrustKillLimit&&
            Pet.TrustFeedings>=0&&Pet.TrustFeedings<=TrustFeedingLimit&&Pet.LegacyTrust>=0&&Pet.LegacyTrust<=100&&
            Pet.HungerMilliseconds>=0&&Pet.HungerMilliseconds<=HungerIntervalMilliseconds&&Pet.Trust==CareTrust(Pet);
    }
    inline void AwardTrustKill(FCelestCompanionRecord& Pet)
    {
        InitializeCare(Pet);
        Pet.TrustKills=FMath::Min(TrustKillLimit,Pet.TrustKills+1);
        Pet.Trust=CareTrust(Pet);
    }
    inline void AdvanceHunger(FCelestCompanionRecord& Pet,int32 Milliseconds)
    {
        InitializeCare(Pet);
        const int32 Interval=ActiveHungerIntervalMilliseconds();
        if(Pet.Level>=10&&Milliseconds>0&&Pet.HungerMilliseconds<Interval)
            Pet.HungerMilliseconds+=FMath::Min(Milliseconds,Interval-Pet.HungerMilliseconds);
    }
    inline bool IsHungry(const FCelestCompanionRecord& Pet)
    { return Pet.Level>=10&&Pet.HungerMilliseconds>=ActiveHungerIntervalMilliseconds(); }
    inline bool WantsHungerHint(const FCelestCompanionRecord& Pet)
    { return IsHungry(Pet)&&Pet.TrustFeedings<TrustFeedingLimit; }
    inline bool Feed(FCelestCompanionRecord& Pet)
    {
        if(!IsHungry(Pet))return false;
        InitializeCare(Pet);
        Pet.HungerMilliseconds=0;
        Pet.TrustFeedings=FMath::Min(TrustFeedingLimit,Pet.TrustFeedings+1);
        Pet.Trust=CareTrust(Pet);
        return true;
    }
    inline int32 FoodDiet(const FString& Item)
    { return Item==TEXT("berries")?1:Item==TEXT("iron-ore")?2:Item==TEXT("poison-mushroom")?3:0; }
    inline bool AcceptsFood(const FString& Variant,const FString& Item)
    { return (Variant==TEXT("world-gray-wolf")&&Item==TEXT("test-pet-meat"))||
        (Variant==TEXT("world-blue-slime")&&FoodDiet(Item)>0); }
    inline bool FeedFood(FCelestCompanionRecord& Pet,const FString& Item)
    {
        if(!AcceptsFood(Pet.Variant,Item)||!IsHungry(Pet))return false;
        if(Pet.Variant!=TEXT("world-blue-slime"))return Feed(Pet);
        const int32 Diet=FoodDiet(Item);
        if(Pet.LockedDiet&&Pet.LockedDiet!=Diet)return false;
        InitializeCare(Pet);
        Pet.HungerMilliseconds=0;
        if(!Pet.LockedDiet)
        {
            int32& Count=Diet==1?Pet.BerryFeedings: Diet==2?Pet.IronFeedings:Pet.PoisonFeedings;
            if(++Count==5)
            {
                Pet.LockedDiet=Diet;Pet.TrustFeedings=5;
                Pet.BerryFeedings=Pet.IronFeedings=Pet.PoisonFeedings=0;
            }
        }
        else Pet.TrustFeedings=FMath::Min(TrustFeedingLimit,Pet.TrustFeedings+1);
        Pet.Trust=CareTrust(Pet);
        if(Pet.TrustFeedings==TrustFeedingLimit&&Pet.Evolution==0)Pet.Evolution=Pet.LockedDiet;
        return true;
    }
    struct FSlimeFormText { const TCHAR* NameDe;const TCHAR* NameEn;const TCHAR* DescriptionDe;const TCHAR* DescriptionEn; };
    inline const FSlimeFormText& SlimeFormText(int32 Evolution)
    {
        static const FSlimeFormText Forms[]={
#include "CelestSlimeForms.inl"
        };
        return Forms[FMath::Clamp(Evolution,0,3)];
    }
    inline const TCHAR* SlimeFormName(int32 Evolution,const FString& Language=TEXT("de"))
    {const auto& Form=SlimeFormText(Evolution);return Language.StartsWith(TEXT("en"))?Form.NameEn:Form.NameDe;}
    inline const TCHAR* SlimeFormDescription(int32 Evolution,const FString& Language=TEXT("de"))
    {const auto& Form=SlimeFormText(Evolution);return Language.StartsWith(TEXT("en"))?Form.DescriptionEn:Form.DescriptionDe;}
}
