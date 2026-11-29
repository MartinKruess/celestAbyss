#include "CelestDevMap.h"
#include "CelestGameMode.h"
#include "CelestSkills.h"
#include "CelestTrainingTarget.h"
#include "CelestDevMonster.h"
#include "CelestDevSlime.h"
#include "CelestDevGoblin.h"
#include "CelestStorageAccess.h"
#include "CelestSkillQuestCube.h"
#include "CelestMerchant.h"
#include "CelestResourceNode.h"
#include "CelestDamageTestZone.h"
#include "CelestDamagePreviewArea.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "CelestDevMapConfig.inl"

bool CelestDevMap::IsTown(const UWorld& World, const FVector& Position)
{
    // The central town on the prototype map ends at the existing weapon transition boundaries.
    return Position.X < 1950 && Position.X > -1900 && Position.Y < 1900 && Position.Y > -1900 &&
        World.GetMapName().EndsWith(TEXT("Lvl_ThirdPerson"));
}

bool CelestDevMap::IsInTown(const AActor* Actor)
{
    return IsValid(Actor) && Actor->GetWorld() && IsTown(*Actor->GetWorld(), Actor->GetActorLocation());
}

bool CelestDevMap::IsHostileSkill(const FCelestSkillSummary& Skill)
{
    // Taming acts on a wild creature through its own execution path.
    return !Skill.ProjectileRanks.IsEmpty() || Skill.Number == 133;
}

double CelestDevMap::MazeGoblinGroundOffset(const FVector& SurfaceNormal)
{
    // The existing 1 m square collider must clear the uphill edge at every yaw.
    return 52. + 50. * FMath::Sqrt(2.) * SurfaceNormal.Size2D() / SurfaceNormal.Z;
}

TOptional<FVector> CelestDevMap::FindMazeGoblinSpawn(const UWorld& World, const FVector& FloorPosition)
{
    constexpr double FloorTolerance = 85.;
    FHitResult Hit;
    const FVector Vertical(0., 0., FloorTolerance);
    if (!World.LineTraceSingleByChannel(Hit, FloorPosition + Vertical, FloorPosition - Vertical, ECC_Visibility)
        || Hit.ImpactNormal.Z < .9)
        return {};
    return Hit.ImpactPoint + FVector(0., 0., MazeGoblinGroundOffset(Hit.ImpactNormal));
}

void ACelestGameMode::SpawnDevMapFixtures()
{
    auto Ground=[&](FVector P,double Height)->TOptional<FVector>
    {
        FHitResult Hit;
        if(!GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,1000),P-FVector(0,0,1000),ECC_Visibility)||Hit.ImpactNormal.Z<.9)return {};
        return FVector(P.X,P.Y,Hit.ImpactPoint.Z+Height);
    };
    auto Station=[&](UClass* Class,FVector Position)
    {if(const auto P=Ground(Position,50);P.IsSet())GetWorld()->SpawnActor<AActor>(Class,P.GetValue(),FRotator(0,180,0));};
    Station(ACelestStorageAccess::StaticClass(),CelestDevMap::storagePosition);
    Station(ACelestSkillQuestCube::StaticClass(),CelestDevMap::skillNpcPosition);
    Station(ACelestMerchant::StaticClass(),CelestDevMap::merchantPosition);
    for(int32 Kind=0;Kind<4;++Kind)
        if(const auto P=Ground(FVector(1300,-900+Kind*300,0),0);P.IsSet())
            if(auto* Node=GetWorld()->SpawnActor<ACelestResourceNode>(P.GetValue(),FRotator::ZeroRotator))Node->Configure(Kind);
    constexpr int32 DpsTargetNumbers[] = {2, 42, 43, 41};
    static_assert(UE_ARRAY_COUNT(DpsTargetNumbers) == UE_ARRAY_COUNT(CelestDevMap::dpsPositions));
    for(int32 I=0;I<UE_ARRAY_COUNT(CelestDevMap::dpsPositions);++I)
        if(const auto P=Ground(CelestDevMap::dpsPositions[I],50);P.IsSet())
            if(auto* Target=GetWorld()->SpawnActor<ACelestTrainingTarget>(P.GetValue(),FRotator::ZeroRotator))
            {Target->SetTargetNumber(DpsTargetNumbers[I]);Target->ConfigureDpsTarget();}
    if(const auto P=Ground(CelestDevMap::damageBlockPosition,100);P.IsSet())
        if(auto* Target=GetWorld()->SpawnActor<ACelestTrainingTarget>(P.GetValue(),FRotator::ZeroRotator))
        {Target->SetTargetNumber(40);Target->ConfigureDpsTarget();}
    for(int32 I=0;I<UE_ARRAY_COUNT(CelestDevMap::areaPositions);++I)
    {
        if(const auto P=Ground(CelestDevMap::areaPositions[I],50);P.IsSet())
            if(auto* Target=GetWorld()->SpawnActor<ACelestTrainingTarget>(P.GetValue(),FRotator::ZeroRotator))
            {Target->SetTargetNumber(30+I);Target->ConfigureDpsTarget();}
    }
    const bool bWolfTamingTest = FParse::Param(FCommandLine::Get(), TEXT("CelestGrayWolfTamingFixtures"));
    UClass* ArenaMonster = bWolfTamingTest ? ACelestDevMonster::StaticClass() : ACelestDevGoblin::StaticClass();
    for(int32 I=0;I<UE_ARRAY_COUNT(CelestDevMap::monsterPositions);++I)
    {
        if(const auto P=Ground(CelestDevMap::monsterPositions[I],52);P.IsSet())
            if(auto* Monster=GetWorld()->SpawnActor<ACelestDevMonster>(I==CelestDevMap::SlimeIndex?ACelestDevSlime::StaticClass():ArenaMonster,P.GetValue(),FRotator::ZeroRotator))
            {
                Monster->Configure(I==0,3+I);
                if(bWolfTamingTest && I!=CelestDevMap::SlimeIndex)Monster->EnableGrayWolfTamingFixture();
                Monster->ItemRewardDefinition=I==0?TEXT("test-small-heal-potion"):TEXT("test-small-mana-potion");
                Monster->ItemRewardAmount=5;
            }
    }
    for (int32 I = 0; I < UE_ARRAY_COUNT(CelestDevMap::mazeGoblinPositions); ++I)
    {
        if (const auto Position = CelestDevMap::FindMazeGoblinSpawn(*GetWorld(), CelestDevMap::mazeGoblinPositions[I]); Position.IsSet())
        {
            if (auto* Goblin = GetWorld()->SpawnActor<ACelestDevGoblin>(Position.GetValue(), FRotator::ZeroRotator))
            {
                Goblin->ConfigureMazeFixture(6 + I);
            }
        }
    }
    // Keep the synthetic floating-number fixtures outside the expanded arena.
    GetWorld()->SpawnActor<ACelestDamagePreviewArea>(FVector(8500,0,0),FRotator::ZeroRotator);
    if(const auto P=Ground(FVector(-800,900,0),5);P.IsSet())GetWorld()->SpawnActor<ACelestDamageTestZone>(P.GetValue(),FRotator(0,180,0));
}
