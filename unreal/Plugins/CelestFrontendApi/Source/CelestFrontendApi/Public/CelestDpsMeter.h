#pragma once
#include "CoreMinimal.h"

struct FCelestDpsMeter
{
    double Total=0,Started=-1,Last=-1;
    static constexpr double Timeout=3.;
    void Add(double Now,double Damage)
    {
        if(!FMath::IsFinite(Now)||!FMath::IsFinite(Damage)||Damage<=0)return;
        if(Last<0||Now-Last>=Timeout){Total=0;Started=Now;}
        Total+=Damage;Last=Now;
    }
    bool Active(double Now) const {return Last>=0&&Now-Last<Timeout;}
    // Measure first-to-last hit. Waiting to inspect a result never lowers DPS.
    // Timeout only separates series; the next hit replaces the previous result.
    double Duration(double /*Now*/) const {return Last>=0?FMath::Max(0.,Last-Started):0.;}
    double Dps(double Now) const {return Total/FMath::Max(1.,Duration(Now));}
    FString Text(double Now) const
    {return FString::Printf(TEXT("Gesamtschaden: %.0f\nSchaden / Sekunde: %.1f\nDauer: %.1f s"),Total,Dps(Now),Duration(Now));}
};
