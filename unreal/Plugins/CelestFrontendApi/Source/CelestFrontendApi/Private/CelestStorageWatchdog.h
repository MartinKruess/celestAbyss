#pragma once
#include "CoreMinimal.h"

// Pure state machine; times are monotonic seconds, never the adjustable wall clock.
struct FCelestStorageWatchdog
{
    static constexpr double FailureSeconds=120, CountdownSeconds=120;
    double ProbeFailedAt=-1, LastSaveSucceededAt=-1, RestartAt=-1;
    TMap<FGuid,double> SaveFailures;
    void Probe(bool bSuccess,double Now)
    { if (bSuccess) ProbeFailedAt=-1; else if (ProbeFailedAt<0) ProbeFailedAt=Now; }
    void Save(const FGuid& Handle,bool bSuccess,bool bRetryable,double Now)
    {
        if (bSuccess) { SaveFailures.Remove(Handle); LastSaveSucceededAt=Now; }
        else if (bRetryable && !SaveFailures.Contains(Handle)) SaveFailures.Add(Handle,Now);
    }
    int32 Tick(double Now)
    {
        if (RestartAt<0)
        {
            double Oldest=Now;
            for (const auto& Pair:SaveFailures) Oldest=FMath::Min(Oldest,Pair.Value);
            const bool FailedSaves=!SaveFailures.IsEmpty() && Now-FMath::Max(Oldest,LastSaveSucceededAt)>=FailureSeconds;
            if ((ProbeFailedAt>=0 && Now-ProbeFailedAt>=FailureSeconds) || FailedSaves) RestartAt=Now+CountdownSeconds;
        }
        return RestartAt<0 ? -1 : FMath::Max(0,FMath::CeilToInt(RestartAt-Now));
    }
};
