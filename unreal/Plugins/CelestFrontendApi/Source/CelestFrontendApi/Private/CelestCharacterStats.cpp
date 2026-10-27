#include "CelestCharacterStats.h"
#include "Dom/JsonObject.h"

double FCelestStatsSnapshot::Get(FName Key) const
{ for (const auto& Item : Values) if (Item.Key == Key) return Item.Value; return 0; }
namespace
{
    bool Number(const TSharedPtr<FJsonObject>& Json, const TCHAR* Key, double& Value)
    { return Json && Json->TryGetNumberField(Key, Value) && FMath::IsFinite(Value) && FMath::Abs(Value) <= 1e12; }
    bool Key(const TSharedPtr<FJsonObject>& Json, const TCHAR* Field, FName& Out)
    {
        FString Text;
        if (!Json || !Json->TryGetStringField(Field, Text) || Text.IsEmpty() || Text.Len() > 64) return false;
        for (TCHAR C : Text) if (!FChar::IsAlnum(C)) return false;
        Out = FName(*Text); return true;
    }
}
bool CelestStats::Parse(const TSharedPtr<FJsonObject>& Json, FCelestStatProfile& Out)
{
    FCelestStatProfile P; double Version, Base, Maximum, Needed;
    const TArray<TSharedPtr<FJsonValue>> *Values, *BaseAttributes, *Rules, *Growth, *Notices;
    if (!Number(Json, TEXT("version"), Version) || Version != 2
        || !Number(Json, TEXT("baseLevel"), Base) || Base != 1
        || !Number(Json, TEXT("maximumLevel"), Maximum) || Maximum < 1 || Maximum > 10000 || FMath::FloorToDouble(Maximum) != Maximum
        || !Number(Json, TEXT("neededExperience"), Needed) || Needed < 0 || FMath::FloorToDouble(Needed) != Needed
        || !Json->TryGetArrayField(TEXT("baseValues"), Values) || Values->Num() < 2 || Values->Num() > 64
        || !Json->TryGetArrayField(TEXT("baseAttributes"), BaseAttributes) || BaseAttributes->Num() < 1 || BaseAttributes->Num() > 32
        || !Json->TryGetArrayField(TEXT("conversions"), Rules) || Rules->Num() > 128
        || !Json->TryGetArrayField(TEXT("growth"), Growth) || Growth->Num() > 32
        || !Json->TryGetArrayField(TEXT("notices"), Notices) || Notices->Num() > 16) return false;
    P.BaseLevel = 1; P.MaximumLevel = static_cast<int32>(Maximum); P.NeededExperience = static_cast<int64>(Needed);
    if (Json->HasField(TEXT("regenerationIntervalSeconds"))
        && (!Number(Json,TEXT("regenerationIntervalSeconds"),P.RegenerationIntervalSeconds) || P.RegenerationIntervalSeconds<0 || P.RegenerationIntervalSeconds>3600)) return false;
    if (Json->HasField(TEXT("experienceLevels")))
    {
        const TArray<TSharedPtr<FJsonValue>>* Levels;
        if (!Json->TryGetArrayField(TEXT("experienceLevels"),Levels) || Levels->Num()>P.MaximumLevel) return false;
        for (const auto& Value:*Levels)
        {
            const TSharedPtr<FJsonObject>* O; double L,Xp;
            if (!Value->TryGetObject(O) || !Number(*O,TEXT("level"),L) || L<1 || L>P.MaximumLevel || FMath::FloorToDouble(L)!=L
                || !Number(*O,TEXT("neededXp"),Xp) || Xp<0 || FMath::FloorToDouble(Xp)!=Xp || (L<P.MaximumLevel && Xp<=0) || P.ExperienceToNext.Contains(static_cast<int32>(L))) return false;
            P.ExperienceToNext.Add(static_cast<int32>(L),static_cast<int64>(Xp));
        }
    }
    if(Json->HasField(TEXT("skillPointAwards")))
    {
        const TArray<TSharedPtr<FJsonValue>>* Awards;
        if(!Json->TryGetArrayField(TEXT("skillPointAwards"),Awards)||Awards->Num()!=P.MaximumLevel)return false;
        for(const auto& V:*Awards)
        {
            const TSharedPtr<FJsonObject>* O;double L,Points;
            if(!V->TryGetObject(O)||!Number(*O,TEXT("level"),L)||L<1||L>P.MaximumLevel||FMath::FloorToDouble(L)!=L
                ||!Number(*O,TEXT("points"),Points)||Points<0||Points>MAX_int32||FMath::FloorToDouble(Points)!=Points||P.SkillPointsOnReach.Contains(static_cast<int32>(L)))return false;
            P.SkillPointsOnReach.Add(static_cast<int32>(L),static_cast<int32>(Points));
        }
    }
    TSet<FName> Keys, Attributes;
    TArray<TSharedPtr<FJsonValue>> Stats = *Values; Stats.Append(*BaseAttributes);
    int32 Index = 0;
    for (const auto& Value : Stats)
    {
        const TSharedPtr<FJsonObject>* O; FCelestStatValue S;
        if (!Value->TryGetObject(O) || !Key(*O, TEXT("key"), S.Key) || Keys.Contains(S.Key)
            || !Number(*O, TEXT("value"), S.Value) || !(*O)->TryGetStringField(TEXT("label"), S.Label) || S.Label.Len() > 128
            || !(*O)->TryGetBoolField(TEXT("known"), S.bKnown) || !(*O)->TryGetBoolField(TEXT("attribute"), S.bAttribute)
            || S.bAttribute != (Index >= Values->Num()) || S.Value < 0) return false;
        ++Index;
        Keys.Add(S.Key); if (S.bAttribute) Attributes.Add(S.Key); P.Base.Add(S);
    }
    TSet<FString> Pairs;
    for (const auto& Value : *Rules)
    {
        const TSharedPtr<FJsonObject>* O; FCelestStatConversion R;
        if (!Value->TryGetObject(O) || !Key(*O, TEXT("attribute"), R.Attribute) || !Key(*O, TEXT("target"), R.Target)
            || !Attributes.Contains(R.Attribute) || !Keys.Contains(R.Target) || Attributes.Contains(R.Target) || !Number(*O, TEXT("factor"), R.Factor)) return false;
        FString Pair = R.Attribute.ToString() + TEXT(":") + R.Target.ToString(); if (Pairs.Contains(Pair)) return false;
        Pairs.Add(Pair); P.Conversions.Add(R);
    }
    for (const auto& Value : *Growth)
    {
        const TSharedPtr<FJsonObject>* O; FName K; double Gain;
        if (!Value->TryGetObject(O) || !Key(*O, TEXT("key"), K) || !Attributes.Contains(K) || P.Growth.Contains(K) || !Number(*O, TEXT("perLevel"), Gain)) return false;
        P.Growth.Add(K, Gain);
    }
    for (const auto& Value : *Notices) { FString S; if (!Value->TryGetString(S) || S.Len() > 512) return false; P.Notices.Add(S); }
    const auto* HP = P.Base.FindByPredicate([](const auto& S) { return S.Key == TEXT("maxHealth") && S.bKnown && !S.bAttribute; });
    const auto* MP = P.Base.FindByPredicate([](const auto& S) { return S.Key == TEXT("maxMana") && S.bKnown && !S.bAttribute; });
    if (!HP || HP->Value <= 0 || !MP || MP->Value < 0) return false;
    Out = MoveTemp(P); return true;
}
bool CelestStats::Calculate(const FCelestStatProfile& Profile, int32 Level, const TMap<FName, TArray<FCelestStatBonus>>& Sources, FCelestStatsSnapshot& Out)
{
    if (Level < Profile.BaseLevel || Level > Profile.MaximumLevel) return false;
    FCelestStatsSnapshot Result; Result.Values = Profile.Base; Result.Notices = Profile.Notices; Result.NeededExperience = Profile.ExperienceToNext.Contains(Level)?Profile.ExperienceToNext.FindRef(Level):Profile.NeededExperience;
    TMap<FName, double> Gains;
    for (const auto& Gain : Profile.Growth) Gains.Add(Gain.Key, Gain.Value * (Level - Profile.BaseLevel));
    for (const auto& Source : Sources) for (const auto& Bonus : Source.Value)
    {
        auto* Target = Result.Values.FindByPredicate([&](const auto& S) { return S.Key == Bonus.Key; });
        if (!Target || !FMath::IsFinite(Bonus.Amount) || FMath::Abs(Bonus.Amount) > 1e9) return false;
        if (!Bonus.SourceAttribute.IsNone() || Bonus.bFraction) continue;
        if (Target->bAttribute) Gains.FindOrAdd(Bonus.Key) += Bonus.Amount; else Target->Value += Bonus.Amount;
    }
    // Direct values exclude attributes. Convert the full base + growth + source attributes once.
    for (auto& Value : Result.Values) if (Value.bAttribute) Value.Value += Gains.FindRef(Value.Key);
    const auto FlatAttributes=Result;
    for (const auto& Source:Sources) for (const auto& Bonus:Source.Value)
        if (Bonus.bFraction && Bonus.SourceAttribute.IsNone())
            for (auto& Target:Result.Values) if (Target.Key==Bonus.Key && Target.bAttribute) Target.Value+=FlatAttributes.Get(Bonus.Key)*Bonus.Amount;
    const auto Attributes=Result;
    for (const auto& Source:Sources) for (const auto& Bonus:Source.Value)
        if (!Bonus.SourceAttribute.IsNone())
        {
            const auto* Attribute=Attributes.Values.FindByPredicate([&Bonus](const auto& V){return V.Key==Bonus.SourceAttribute && V.bAttribute;});
            if (!Attribute) return false;
            for (auto& Target:Result.Values) if (Target.Key==Bonus.Key) Target.Value+=Attribute->Value*Bonus.Amount;
        }
    for (const auto& Rule : Profile.Conversions)
        for (auto& Target : Result.Values) if (Target.Key == Rule.Target) Target.Value += Result.Get(Rule.Attribute) * Rule.Factor;
    const auto Converted=Result;
    for (const auto& Source:Sources) for (const auto& Bonus:Source.Value)
        if (Bonus.bFraction && Bonus.SourceAttribute.IsNone())
            for (auto& Target:Result.Values) if (Target.Key==Bonus.Key && !Target.bAttribute) Target.Value+=Converted.Get(Bonus.Key)*Bonus.Amount;
    for (auto& Value : Result.Values)
    {
        if (!FMath::IsFinite(Value.Value) || FMath::Abs(Value.Value) > 1e12) return false;
        if (!Value.bAttribute) Value.Value = FMath::Max(0.0, Value.Value);
    }
    if (Result.Get(TEXT("maxHealth")) <= 0) return false;
    Out = MoveTemp(Result); return true;
}
FCelestVitalState CelestStats::ClampVital(double Current, double Maximum)
{ FCelestVitalState V; V.Maximum = FMath::Max(0.0, Maximum); V.Current = FMath::Clamp(Current, 0.0, V.Maximum); V.bReady = true; return V; }

bool CelestStats::AddExperience(const FCelestStatProfile& Profile,int64 Amount,int32& Level,int64& Experience)
{
    if (Amount<=0 || Experience<0 || Amount>9007199254740991LL-Experience || Level<1 || Level>Profile.MaximumLevel) return false;
    int32 NewLevel=Level; int64 NewExperience=Experience+Amount;
    while (NewLevel<Profile.MaximumLevel)
    {
        const auto* Needed=Profile.ExperienceToNext.Find(NewLevel);
        if (!Needed || *Needed<=0) return false;
        if (NewExperience<*Needed) break;
        NewExperience-=*Needed; ++NewLevel;
    }
    if (NewLevel==Profile.MaximumLevel) NewExperience=0;
    Level=NewLevel; Experience=NewExperience; return true;
}
