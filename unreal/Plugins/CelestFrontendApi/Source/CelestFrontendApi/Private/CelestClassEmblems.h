#pragma once
#include "CoreMinimal.h"
#include "Engine/Texture2D.h"

inline UTexture2D* CelestClassEmblem(const FString& ClassKey)
{
    const FString Key=ClassKey.ToLower();
    static const TSet<FString> Known={TEXT("adventurer"),TEXT("hunter"),TEXT("butcher"),TEXT("druide"),TEXT("gladiator"),TEXT("healer"),TEXT("herbalist"),TEXT("knight"),TEXT("luminet"),TEXT("ritualist"),TEXT("summoner"),TEXT("shamane"),TEXT("villian")};
    if(!Known.Contains(Key)) return nullptr;
    const FString Path=FString::Printf(TEXT("/Game/UI/Icons/ClassEmblems/T_Class_%s.T_Class_%s"),*Key,*Key);
    return LoadObject<UTexture2D>(nullptr,*Path,nullptr,LOAD_NoWarn);
}
