#pragma once
#include "CoreMinimal.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "CelestMeleeAutoAttack.h"

namespace CelestCombatRange
{
    constexpr double Magic=1000.,Bow=1200.,Crossbow=1000.;
    // The current weaponless hunter test represents a bow. Equipment selection
    // will choose Bow/Crossbow explicitly when that gameplay path is connected.
    inline double ForClass(const FString& Key)
    {return Key.Equals(TEXT("hunter"),ESearchCase::IgnoreCase)?Bow:Magic;}
    inline double ForAutoAttack(const FString& Key)
    {return CelestMeleeAuto::IsClass(Key)?CelestMeleeAuto::Range:ForClass(Key);}

    inline bool FacingSurface(AActor* Target,const FVector& From,FVector& Surface)
    {
        if(!IsValid(Target)||From.ContainsNaN())return false;
        TInlineComponentArray<UPrimitiveComponent*> Components(Target);
        double Best=TNumericLimits<double>::Max();bool bFound=false;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(CelestRangeSurface),false);
        for(auto* C:Components)
        {
            if(!C->IsQueryCollisionEnabled()||C->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block)continue;
            FHitResult Hit;
            if(C->LineTraceComponent(Hit,From,C->Bounds.Origin,Query))
            {
                const FVector P=Hit.bStartPenetrating?From:Hit.ImpactPoint;
                const double D=FVector::DistSquared(From,P);
                if(D<Best){Best=D;Surface=P;bFound=true;}
            }
            else
            {
                FVector Closest;
                if(C->GetClosestPointOnCollision(From,Closest)==0.f){Surface=From;Best=0;bFound=true;}
            }
        }
        return bFound;
    }
    inline bool VisibleWithin(AActor* Source,AActor* Target,double Range)
    {
        if(!IsValid(Source)||!IsValid(Target)||Source->GetWorld()!=Target->GetWorld())return false;
        const FVector From=Source->GetActorLocation();FVector Surface;
        if(!FacingSurface(Target,From,Surface)||FVector::DistSquared(From,Surface)>FMath::Square(Range))return false;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(CelestRangeSight),false);Query.AddIgnoredActor(Source);
        FHitResult Hit;
        return !Source->GetWorld()->LineTraceSingleByChannel(Hit,From,Surface+(Surface-From).GetSafeNormal(),ECC_Visibility,Query)||Hit.GetActor()==Target;
    }
}
