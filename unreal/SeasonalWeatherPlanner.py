"""Reproducible regional weather windows for the Unreal weather preview."""

from dataclasses import dataclass
from enum import Enum
from random import Random
from typing import Callable

from SeasonalWeather import (
    CLIMATES, CalendarState, Precipitation, Season, Sky, WeatherState,
    describe_weather, initial_sky, snow_cover_after_step,
)


WINDOW_MINUTES = 30
BLEND_MINUTES = 5
LIGHT_SHOWER_MINUTES = (4, 12)
SHOWER_MINUTES = (10, 30)
FOG_MINUTES = (20, 45)
SKIES = tuple(Sky)


@dataclass(frozen=True)
class BiomeWeather:
    precipitation: int
    dry: bool = False
    winter_fog: int = 0


BIOME_WEATHER = {
    "forest": BiomeWeather(25, winter_fog=10),
    "deciduous_forest": BiomeWeather(25, winter_fog=10),
    "coniferous_forest": BiomeWeather(25, winter_fog=10),
    "grassland": BiomeWeather(10),
    "steppe": BiomeWeather(8, dry=True),
    "desert": BiomeWeather(5, dry=True),
    "deep_desert": BiomeWeather(2, dry=True),
    "volcanic_area": BiomeWeather(12),
    "volcanic_foothill": BiomeWeather(15),
    "snow_area": BiomeWeather(25, winter_fog=15),
    "frozen_lands": BiomeWeather(35, winter_fog=15),
    "swamp": BiomeWeather(20, winter_fog=30),
    "ocean_air": BiomeWeather(30),
    "mountains": BiomeWeather(35),
    "mountain_foothills": BiomeWeather(20),
    "highlands": BiomeWeather(25),
}


def weather_region(biome: str) -> str:
    return "volcanic_foothill" if biome == "volcanic_crater" else biome


def event_chances(biome: str, season: Season, sky: Sky) -> tuple[int, int]:
    """Return precipitation and fog percentages for one event draw."""
    profile = BIOME_WEATHER[weather_region(biome)]
    if sky is Sky.CLEAR:
        return 0, 0
    if sky is Sky.PARTLY_CLOUDY:
        return profile.precipitation + (2 if profile.dry else 5), 0
    precipitation = profile.precipitation + (8 if profile.dry else 20)
    fog = min(100 - precipitation, profile.winter_fog) if season is Season.WINTER else 0
    return precipitation, fog


class EventKind(str, Enum):
    PRECIPITATION = "precipitation"
    FOG = "fog"


@dataclass(frozen=True)
class WeatherEvent:
    kind: EventKind
    start_minute: int
    end_minute: int

    def active_at(self, minute: float) -> bool:
        return self.start_minute <= minute < self.end_minute


@dataclass(frozen=True)
class WeatherFrame:
    cloud_cover: float
    sky: Sky
    precipitation: bool
    precipitation_strength: float
    fog_density: float
    ambient_flurries: bool


@dataclass(frozen=True)
class WeatherWindow:
    region: str
    start_minute: int
    start_sky: Sky
    main_sky: Sky
    end_sky: Sky
    event: WeatherEvent | None = None

    @property
    def end_minute(self) -> int:
        return self.start_minute + WINDOW_MINUTES

    def sample(self, minute: float) -> WeatherFrame:
        elapsed = minute - self.start_minute
        if not 0 <= elapsed <= WINDOW_MINUTES:
            raise ValueError("Weather sample lies outside its window.")
        if elapsed < BLEND_MINUTES:
            cover = blend_sky(self.start_sky, self.main_sky, elapsed / BLEND_MINUTES)
        elif elapsed > WINDOW_MINUTES - BLEND_MINUTES:
            cover = blend_sky(self.main_sky, self.end_sky, (elapsed - WINDOW_MINUTES + BLEND_MINUTES) / BLEND_MINUTES)
        else:
            cover = SKIES.index(self.main_sky) / (len(SKIES) - 1)
        sky = SKIES[int(cover * (len(SKIES) - 1) + 0.5)]
        precipitation = False
        strength = 0.0
        fog = 0.0
        if self.event and self.event.active_at(minute):
            envelope = min(1.0, (minute - self.event.start_minute) / BLEND_MINUTES,
                           (self.event.end_minute - minute) / BLEND_MINUTES)
            if self.event.kind is EventKind.PRECIPITATION:
                precipitation = sky is not Sky.CLEAR
                if precipitation:
                    strength = cover * envelope
            else:
                fog = envelope
        return WeatherFrame(cover, sky, precipitation, strength, fog, self.region == "frozen_lands")


def blend_sky(before: Sky, after: Sky, progress: float) -> float:
    first = SKIES.index(before)
    return (first + (SKIES.index(after) - first) * progress) / (len(SKIES) - 1)


def adjacent_sky(current: Sky, season: Season, roll: int) -> Sky:
    """Use seasonal weights and keep the current sky if the draw skips a state."""
    candidate = initial_sky(season, roll)
    return candidate if abs(SKIES.index(candidate) - SKIES.index(current)) <= 1 else current


def plan_window(
    biome: str,
    season: Season,
    start_minute: int,
    seed: int,
    previous: WeatherWindow | None = None,
) -> WeatherWindow:
    """Plan a window on a continuous absolute minute clock using a stable region seed."""
    if biome not in CLIMATES:
        raise ValueError(f"Unknown climate: {biome}")
    region = weather_region(biome)
    if previous and (previous.region != region or previous.end_minute != start_minute):
        raise ValueError("The previous weather window must be adjacent and in the same region.")

    random = Random(f"{seed}:{region}:{start_minute}")
    start_sky = previous.end_sky if previous else initial_sky(season, random.randrange(100))
    main_sky = adjacent_sky(start_sky, season, random.randrange(100))
    end_sky = adjacent_sky(main_sky, season, random.randrange(100))

    if previous and previous.event and previous.event.end_minute > start_minute:
        event = previous.event
    else:
        precipitation, fog = event_chances(region, season, main_sky)
        roll = random.randrange(100)
        end_minute = start_minute + WINDOW_MINUTES
        event = None
        if roll < precipitation:
            limits = LIGHT_SHOWER_MINUTES if main_sky is Sky.PARTLY_CLOUDY else SHOWER_MINUTES
            duration = random.randint(*limits)
            first = start_minute + (BLEND_MINUTES if start_sky is Sky.CLEAR else 0)
            last = end_minute - duration - (BLEND_MINUTES if end_sky is Sky.CLEAR else 0)
            event_start = random.randint(first, last)
            event = WeatherEvent(EventKind.PRECIPITATION, event_start, event_start + duration)
        elif roll < precipitation + fog:
            event_start = random.randrange(start_minute, end_minute)
            event = WeatherEvent(EventKind.FOG, event_start, event_start + random.randint(*FOG_MINUTES))
    return WeatherWindow(region, start_minute, start_sky, main_sky, end_sky, event)


def local_weather(
    biome: str, calendar: CalendarState, frame: WeatherFrame, snow_layers: int,
) -> WeatherState:
    region = weather_region(biome)
    source_air = None
    if biome != region:
        source_air = describe_weather(CLIMATES[region], calendar, frame.sky, frame.precipitation, 0).air_temperature
    return describe_weather(CLIMATES[biome], calendar, frame.sky, frame.precipitation, snow_layers,
                            precipitation_air_temperature=source_air)


def finish_snow_step(
    biome: str, window: WeatherWindow, calendar_at: Callable[[int], CalendarState], snow_layers: int,
) -> int:
    """Apply at most one snow-cover change per finished weather window."""
    if weather_region(biome) != window.region:
        raise ValueError("Snow cover must use the biome's own weather region.")
    end = window.end_minute
    final = local_weather(biome, calendar_at(end), window.sample(end), snow_layers)
    snowfall = False
    if window.event and window.event.kind is EventKind.PRECIPITATION:
        snowfall = any(
            local_weather(biome, calendar_at(minute), window.sample(minute), snow_layers).precipitation is Precipitation.SNOW
            for minute in range(window.event.start_minute, window.event.end_minute)
        )
    return snow_cover_after_step(CLIMATES[biome], final, snowfall)
