#pragma once
#include "CoreMinimal.h"
// Exported from the saved L_KnightStatesGripReview; keep user-authored docks.
namespace CelestKnightPose {
inline FName Socket(uint8 State,bool Shield) {
static const TCHAR* Names[4][2]={
{TEXT("pelvis"),TEXT("spine_03")},
{TEXT("pelvis"),TEXT("lowerarm_l")},
{TEXT("hand_r"),TEXT("lowerarm_l")},
{TEXT("hand_r"),TEXT("lowerarm_l")},
};return Names[FMath::Min<int32>(State,3)][Shield?1:0];}
inline FTransform Dock(uint8 State,bool Shield) {
static const FTransform Values[4][2]={
{FTransform(FQuat(0.577179133892,-0.457118391991,-0.267922013998,0.621389389038),FVector(3,7,-21),FVector(1,1,1)),FTransform(FQuat(-0.0968148857355,0.695639014244,-0.181230783463,0.688381135464),FVector(2.15610096421,-22.3582544979,10.0041069591),FVector(1,1,1))},
{FTransform(FQuat(0.577179133892,-0.457118391991,-0.267922013998,0.621389389038),FVector(3,7,-21),FVector(1,1,1)),FTransform(FQuat(-0.633169293404,-0.162877783179,0.20523840189,0.728316366673),FVector(26.279314334,-0.686659209233,1.50607619467),FVector(1,1,1))},
{FTransform(FQuat(0.00381349073723,-0.218474730849,0.684736788273,0.695262372494),FVector(-7.3,3.5,-0.5),FVector(1,1,1)),FTransform(FQuat(-0.708632409573,0.104985564947,0.227528735995,0.659582316875),FVector(26.3012948983,-0.722975319687,1.50311708513),FVector(1,1,1))},
{FTransform(FQuat(-0.169496387243,-0.254688024521,0.661901473999,0.684318184853),FVector(-8,1.99379547979,-0.095390267381),FVector(1,1,1)),FTransform(FQuat(-0.708632409573,0.104985564947,0.227528735995,0.659582316875),FVector(26.3012948983,-0.722975319687,1.50311708513),FVector(1,1,1))},
};return Values[FMath::Min<int32>(State,3)][Shield?1:0];}
}
