#include "CelestRecallProfile.h"
bool UCelestRecallProfile::IsUsable() const
{
    for(float V:{FarewellDuration,PortalOpenDuration,BeamDuration,DissolveDuration,FragmentTravelDuration,CloseDuration,PortalHeightOffset,LocalCellSize})
        if(!FMath::IsFinite(V)||V<=0)return false;
    if(ParticleCount<1||ParticleCount>50||SurfacePoints.Num()<ParticleCount)return false;
    for(const auto& P:SurfacePoints)if(P.ContainsNaN())return false;
    return true;
}
double UCelestRecallProfile::Progress(double Age) const { return FMath::Clamp((Age-DissolveAt())/DissolveDuration,0.,1.); }
double UCelestRecallProfile::CellThreshold(const FVector& P,double Size)
{
    const uint32 X=uint32(FMath::FloorToInt(P.X/Size)),Y=uint32(FMath::FloorToInt(P.Y/Size)),Z=uint32(FMath::FloorToInt(P.Z/Size));
    const uint32 H=(X*73856093u)^(Y*19349663u)^(Z*83492791u);
    return double((H%1021u)+1u)/1022.;
}
