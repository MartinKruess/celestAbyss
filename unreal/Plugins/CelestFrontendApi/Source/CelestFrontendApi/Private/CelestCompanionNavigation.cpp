#include "CelestCompanionNavigation.h"
#include "Algo/Reverse.h"
#include "Engine/World.h"

namespace CelestCompanions
{
    namespace
    {
        constexpr double WalkClearanceLift=12.;
    }

    bool PlaceOnGround(UWorld& World,FVector& Point,double GroundOffset,const FCollisionQueryParams& Query)
    {
        FHitResult Ground;
        if (!World.LineTraceSingleByChannel(Ground,Point+FVector(0,0,70),Point-FVector(0,0,110),
            ECC_WorldStatic,Query) || Ground.ImpactNormal.Z<.65) return false;
        Point.Z=Ground.ImpactPoint.Z+GroundOffset;
        // Keep the clearance probe above sloped ground while the actor stays at its normal ground offset.
        return !World.OverlapBlockingTestByChannel(Point+FVector(0,0,WalkClearanceLift),FQuat::Identity,ECC_WorldStatic,
            FCollisionShape::MakeSphere(19.),Query);
    }

    bool WalkStep(UWorld& World,const FVector& From,FVector& To,double GroundOffset,const FCollisionQueryParams& Query)
    {
        const double Distance=FVector::Dist2D(From,To);
        const int32 Segments=FMath::Max(1,FMath::CeilToInt(Distance/30.));
        const FVector Clearance(0,0,WalkClearanceLift);
        FVector Previous=From;
        for (int32 Segment=1; Segment<=Segments; ++Segment)
        {
            FVector Next=FMath::Lerp(From,To,double(Segment)/Segments);
            Next.Z=Previous.Z;
            if (!PlaceOnGround(World,Next,GroundOffset,Query) ||
                FMath::Abs(Next.Z-Previous.Z)>4.+1.2*Distance/Segments ||
                World.SweepTestByChannel(Previous+Clearance,Next+Clearance,FQuat::Identity,ECC_WorldStatic,
                    FCollisionShape::MakeSphere(18.),Query)) return false;
            Previous=Next;
        }
        To=Previous;
        return true;
    }

    bool FindWalkingPath(UWorld& World,const FVector& Start,const FVector& Goal,double GroundOffset,
        const FCollisionQueryParams& Query,TFunctionRef<bool(const FVector&)> CanStop,TArray<FVector>& Route)
    {
        constexpr double CellSize=60.;
        constexpr int32 SearchBudget=150;
        const FIntPoint Directions[]={{1,0},{0,1},{-1,0},{0,-1},{1,1},{-1,1},{-1,-1},{1,-1}};
        struct FNode
        {
            FIntPoint Cell;
            FVector Position;
            double Cost;
            int32 Parent;
        };
        struct FOpenNode
        {
            int32 Index;
            double Priority;
            bool operator<(const FOpenNode& Other) const { return Priority<Other.Priority; }
        };
        Route.Reset();
        TArray<FNode> Nodes{{FIntPoint::ZeroValue,Start,0.,INDEX_NONE}};
        TMap<FIntPoint,int32> Best;
        Best.Add(FIntPoint::ZeroValue,0);
        TArray<FOpenNode> Open{{0,0.}};
        int32 Expanded=0;
        while (!Open.IsEmpty() && Expanded<SearchBudget)
        {
            FOpenNode Entry;
            Open.HeapPop(Entry,EAllowShrinking::No);
            const FNode Node=Nodes[Entry.Index];
            if (Best.FindRef(Node.Cell)!=Entry.Index) continue;
            ++Expanded;
            if (CanStop(Node.Position))
            {
                for (int32 Index=Entry.Index; Nodes[Index].Parent!=INDEX_NONE; Index=Nodes[Index].Parent)
                    Route.Add(Nodes[Index].Position);
                Algo::Reverse(Route);
                return !Route.IsEmpty();
            }
            for (const FIntPoint Offset : Directions)
            {
                const FIntPoint Cell=Node.Cell+Offset;
                const double Cost=Node.Cost+CellSize*(Offset.X && Offset.Y ? FMath::Sqrt(2.) : 1.);
                if (const int32* Existing=Best.Find(Cell); Existing && Nodes[*Existing].Cost<=Cost) continue;
                FVector Point=Start+FVector(Cell.X*CellSize,Cell.Y*CellSize,0.);
                Point.Z=Node.Position.Z;
                if (!WalkStep(World,Node.Position,Point,GroundOffset,Query)) continue;
                const int32 Index=Nodes.Add({Cell,Point,Cost,Entry.Index});
                Best.Add(Cell,Index);
                Open.HeapPush(FOpenNode{Index,Cost+1.25*FVector::Dist(Point,Goal)});
            }
        }
        return false;
    }
}
