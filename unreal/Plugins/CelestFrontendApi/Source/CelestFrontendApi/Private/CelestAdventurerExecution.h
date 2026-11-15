#pragma once

namespace CelestAdventurerExecution
{
    inline constexpr float Rate = 1.5f;
    constexpr double Seconds(double AuthoredSeconds)
    {
        return AuthoredSeconds / Rate;
    }
}
