#pragma once
// Docks exported from the user-accepted review scene; cosmetic only.
namespace CelestCrossbowPose {
inline FTransform Dock(uint8 State) {
switch(State) {
case 1: return FTransform(FRotator(-26.7210822306,-19.2902461322,115.564026072),FVector(1.62141210854,-18.577323085,8.44827386588));
case 2: return FTransform(FRotator(-5.25156359573,-175.292827437,6.98282108004),FVector(-15.5588639434,-2.95536779609,6.88211194366));
case 3: return FTransform(FRotator(-6.81702083044,-171.544088682,4.79603657551),FVector(-15.5493286135,-4.11303267356,6.29370647455));
case 4: return FTransform(FRotator(-11.579595176,177.303011525,9.99604880277),FVector(-16.8161478858,-2.16156666848,5.60600608405));
default: return FTransform::Identity;
}
}
}
