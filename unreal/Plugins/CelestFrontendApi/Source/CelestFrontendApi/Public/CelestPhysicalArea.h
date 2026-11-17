#pragma once
#include "CoreMinimal.h"
// Current creature collision bounds projected onto the caster's ground plane.
// Separating-axis overlap includes targets whose body intersects an area edge.
namespace CelestPhysicalArea
{
 inline bool TrapezoidOverlapsBounds(const FVector& Center,const FVector& Forward,const FBox& Bounds,double Length,double NearWidth,double FarWidth)
 {
  if(!Bounds.IsValid||Length<=0||NearWidth<=0||FarWidth<=0)return false;
  const FVector F=Forward.GetSafeNormal2D(),R=FVector::CrossProduct(FVector::UpVector,F);if(F.IsNearlyZero())return false;
  const FVector2D A[4]={{0,-NearWidth*.5},{Length,-FarWidth*.5},{Length,FarWidth*.5},{0,NearWidth*.5}};
  FVector2D B[4];const FVector Corners[4]={{Bounds.Min.X,Bounds.Min.Y,Center.Z},{Bounds.Max.X,Bounds.Min.Y,Center.Z},{Bounds.Max.X,Bounds.Max.Y,Center.Z},{Bounds.Min.X,Bounds.Max.Y,Center.Z}};
  for(int32 I=0;I<4;++I){const FVector D=Corners[I]-Center;B[I]={FVector::DotProduct(D,F),FVector::DotProduct(D,R)};}
  for(int32 Shape=0;Shape<2;++Shape)for(int32 I=0;I<4;++I)
  {
   const FVector2D* P=Shape?B:A;const FVector2D E=P[(I+1)%4]-P[I];const FVector2D Axis(-E.Y,E.X);double MinA=MAX_dbl,MaxA=-MAX_dbl,MinB=MAX_dbl,MaxB=-MAX_dbl;
   for(int32 J=0;J<4;++J){const double X=FVector2D::DotProduct(A[J],Axis),Y=FVector2D::DotProduct(B[J],Axis);MinA=FMath::Min(MinA,X);MaxA=FMath::Max(MaxA,X);MinB=FMath::Min(MinB,Y);MaxB=FMath::Max(MaxB,Y);}
   if(MaxA<MinB-1e-6||MaxB<MinA-1e-6)return false;
  }
  return true;
 }
}
