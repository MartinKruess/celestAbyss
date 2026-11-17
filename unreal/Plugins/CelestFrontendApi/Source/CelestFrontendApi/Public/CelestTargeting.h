#pragma once
#include "CoreMinimal.h"

namespace CelestTargeting
{
    constexpr double AcquireRange=1500.,ReleaseRange=2000.,ArrivalMargin=30.;
    constexpr double SettleSeconds=.2,StuckSeconds=2.,MaximumApproachSeconds=15.;
    inline bool InsideViewport(FVector2D Screen,int32 Width,int32 Height)
    {return Width>0&&Height>0&&Screen.X>=0&&Screen.Y>=0&&Screen.X<=Width&&Screen.Y<=Height;}
    inline double CenterScore(FVector2D Screen,int32 Width,int32 Height)
    {return FVector2D(Screen.X/Width-.5,Screen.Y/Height-.5).SizeSquared();}
    inline int32 NextIndex(int32 Current,int32 Count)
    {return Count<=0||(Count==1&&Current==0)?INDEX_NONE:Current==INDEX_NONE?0:(Current+1)%Count;}
}
