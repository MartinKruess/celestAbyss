#pragma once

#include "CoreMinimal.h"

namespace CelestWorldGrid
{
// Fixed by the Overworld plan. Never derive field addresses from loaded regions or terrain bounds.
inline constexpr double North = -1657500.0;
inline constexpr double West = 1657500.0;
inline constexpr double South = 1657500.0;
inline constexpr double East = -1657500.0;
inline constexpr int32 Sizes[] = {200, 250, 500};

struct FGrid
{
    explicit FGrid(const int32 InMeters) : Meters(InMeters), Size(InMeters * 100.0)
    {
    }

    int32 Meters;
    double Size;

    int32 Count() const { return FMath::CeilToInt32((South - North) / Size); }
    double X(const int32 Row) const { return FMath::Min(North + Row * Size, South); }
    double Y(const int32 Column) const { return FMath::Max(West - Column * Size, East); }

    FIntPoint FieldAt(const FVector& Position) const
    {
        return {FMath::FloorToInt32((West - Position.Y) / Size), FMath::FloorToInt32((Position.X - North) / Size)};
    }

    bool Contains(const FIntPoint& Field) const
    {
        const int32 Limit = Count();
        return Field.X >= 0 && Field.X < Limit && Field.Y >= 0 && Field.Y < Limit;
    }

    bool ContainsPosition(const FVector& Position) const
    {
        return Position.X >= North && Position.X < South && Position.Y <= West && Position.Y > East;
    }

    FString Address(const FIntPoint& Field) const
    {
        if (!Contains(Field))
        {
            return {};
        }

        FString Column;
        for (int32 Index = Field.X + 1; Index > 0; Index = (Index - 1) / 26)
        {
            Column.InsertAt(0, static_cast<TCHAR>(TEXT('A') + (Index - 1) % 26));
        }
        return FString::Printf(TEXT("%s%d"), *Column, Field.Y + 1);
    }
};
}
