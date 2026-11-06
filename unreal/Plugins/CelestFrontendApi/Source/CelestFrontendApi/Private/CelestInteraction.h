#pragma once
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"

namespace CelestInteraction
{
inline bool Reachable(const APawn* Pawn,const AActor* Target,double Range=220.)
{
    if(!IsValid(Pawn)||!IsValid(Target)||Pawn->GetWorld()!=Target->GetWorld()
        ||FVector::DistSquared(Pawn->GetActorLocation(),Target->GetActorLocation())>FMath::Square(Range))return false;
    FHitResult Hit;FCollisionQueryParams Query;Query.AddIgnoredActor(Pawn);
    return !Pawn->GetWorld()->LineTraceSingleByChannel(Hit,Pawn->GetActorLocation(),Target->GetActorLocation(),ECC_Visibility,Query)||Hit.GetActor()==Target;
}
template<class T> T* Nearest(const APawn* Pawn,double Range=220.)
{
    if(!IsValid(Pawn))return nullptr;
    T* Best=nullptr;double Distance=FMath::Square(Range);
    for(TActorIterator<T> It(Pawn->GetWorld());It;++It)
    {
        const double Candidate=FVector::DistSquared(Pawn->GetActorLocation(),It->GetActorLocation());
        if(Candidate<=Distance&&Reachable(Pawn,*It,Range)){Best=*It;Distance=Candidate;}
    }
    return Best;
}
}
