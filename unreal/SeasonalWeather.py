"""Calendar and weather rules for the isolated Unreal seasonal preview."""

from dataclasses import dataclass, replace
from datetime import date, timedelta
from enum import Enum
from math import floor, isfinite


class Season(str, Enum):
    SPRING = "spring"
    SUMMER = "summer"
    AUTUMN = "autumn"
    WINTER = "winter"


class Sky(str, Enum):
    CLEAR = "clear"
    PARTLY_CLOUDY = "partly_cloudy"
    OVERCAST = "overcast"


class Wind(str, Enum):
    BREEZE = "breeze"
    LIGHT = "light"
    STRONGER = "stronger"


class PrecipitationLimit(str, Enum):
    DRY = "dry"
    LIGHT = "light"
    UNRESTRICTED = "unrestricted"


class Precipitation(str, Enum):
    NONE = "none"
    RAIN = "rain"
    SNOW = "snow"


SEASONAL_AMPLITUDE = 19.0
SNOW_THRESHOLD = 2.0
MAX_SNOW_LAYERS = 2


@dataclass(frozen=True)
class SkyProfile:
    temperature_offset: int
    wind: Wind
    precipitation_limit: PrecipitationLimit


SKY_PROFILES = {
    Sky.CLEAR: SkyProfile(-1, Wind.BREEZE, PrecipitationLimit.DRY),
    Sky.PARTLY_CLOUDY: SkyProfile(0, Wind.LIGHT, PrecipitationLimit.LIGHT),
    Sky.OVERCAST: SkyProfile(1, Wind.STRONGER, PrecipitationLimit.UNRESTRICTED),
}

# Starting weights in order of increasing cloud coverage.
SKY_WEIGHTS = {
    Season.SPRING: (40, 35, 25),
    Season.SUMMER: (40, 35, 25),
    Season.AUTUMN: (30, 35, 35),
    Season.WINTER: (35, 35, 30),
}


@dataclass(frozen=True)
class CalendarState:
    day: date
    season: Season
    day_index: int
    days_in_season: int

    @property
    def temperature_offset(self) -> float:
        progress = self.day_index / (self.days_in_season - 1)
        if self.season is Season.SPRING:
            return SEASONAL_AMPLITUDE * (2 * progress - 1)
        if self.season is Season.AUTUMN:
            return SEASONAL_AMPLITUDE * (1 - 2 * progress)
        return SEASONAL_AMPLITUDE if self.season is Season.SUMMER else -SEASONAL_AMPLITUDE


@dataclass(frozen=True)
class Climate:
    base_temperature: float
    minimum_air_temperature: float | None = None
    minimum_surface_temperature: float | None = None
    permanent_snow: bool = False


CLIMATES = {
    "forest": Climate(10),
    "deciduous_forest": Climate(10),
    "coniferous_forest": Climate(8),
    "grassland": Climate(12),
    "steppe": Climate(16),
    "desert": Climate(20),
    "deep_desert": Climate(23, minimum_air_temperature=2),
    "volcanic_area": Climate(25),
    "volcanic_foothill": Climate(20),
    "volcanic_crater": Climate(33, minimum_surface_temperature=5),
    "snow_area": Climate(-20, permanent_snow=True),
    "frozen_lands": Climate(-23, permanent_snow=True),
    "swamp": Climate(9),
    "ocean_air": Climate(12),
    "mountains": Climate(5),
    "mountain_foothills": Climate(8),
    "highlands": Climate(-5),
}


@dataclass(frozen=True)
class WeatherState:
    sky: Sky
    wind: Wind
    air_temperature: float
    surface_temperature: float
    precipitation: Precipitation
    precipitation_limit: PrecipitationLimit
    snow_layers: int


def season_boundaries(year: int) -> tuple[date, ...]:
    return (
        date(year, 3, 1),
        date(year, 4, 15),
        date(year, 10, 15),
        date(year, 12, 1),
        date(year + 1, 3, 1),
    )


def calendar_state(day: date) -> CalendarState:
    season_year = day.year - (day < date(day.year, 3, 1))
    boundaries = season_boundaries(season_year)
    for season, start, end in zip(Season, boundaries, boundaries[1:]):
        if start <= day < end:
            return CalendarState(day, season, (day - start).days, (end - start).days)
    raise ValueError(f"No season for {day}")


def preview_date(seconds: float, year: int, seconds_per_season: float = 60) -> date:
    """Map equal preview segments onto unequal real seasons, spring first."""
    if not isfinite(seconds) or seconds < 0:
        raise ValueError("Preview time must be finite and nonnegative.")
    if not isfinite(seconds_per_season) or seconds_per_season <= 0:
        raise ValueError("Each preview season needs a finite, positive duration.")
    cycle, elapsed = divmod(seconds, seconds_per_season * len(Season))
    boundaries = season_boundaries(year + int(cycle))
    index = min(floor(elapsed / seconds_per_season), len(Season) - 1)
    progress = elapsed / seconds_per_season - index
    season_length = (boundaries[index + 1] - boundaries[index]).days
    return boundaries[index] + timedelta(days=min(floor(progress * season_length), season_length - 1))


def initial_sky(season: Season, roll: int) -> Sky:
    """Choose a starting sky from a uniform roll in 0..99."""
    if type(roll) is not int or not 0 <= roll < 100:
        raise ValueError("The initial weather roll must be between 0 and 99.")
    for sky, weight in zip(Sky, SKY_WEIGHTS[season]):
        if roll < weight:
            return sky
        roll -= weight
    raise ValueError(f"Incomplete starting sky weights for {season.value}.")


def describe_weather(
    climate: Climate,
    calendar: CalendarState,
    sky: Sky,
    has_precipitation: bool,
    snow_layers: int,
    *,
    precipitation_air_temperature: float | None = None,
) -> WeatherState:
    """Read the present weather without advancing its snow cover."""
    if type(snow_layers) is not int or not 0 <= snow_layers <= MAX_SNOW_LAYERS:
        raise ValueError("The previous snow cover must be between zero and two layers.")

    profile = SKY_PROFILES[sky]
    air = climate.base_temperature + calendar.temperature_offset + profile.temperature_offset
    if climate.minimum_air_temperature is not None:
        air = max(air, climate.minimum_air_temperature)
    surface = air
    if climate.minimum_surface_temperature is not None:
        surface = max(surface, climate.minimum_surface_temperature)

    falling = Precipitation.NONE
    if has_precipitation and profile.precipitation_limit is not PrecipitationLimit.DRY:
        source_air = air if precipitation_air_temperature is None else precipitation_air_temperature
        falling = Precipitation.SNOW if source_air < SNOW_THRESHOLD else Precipitation.RAIN

    layers = MAX_SNOW_LAYERS if climate.permanent_snow else snow_layers
    return WeatherState(sky, profile.wind, air, surface, falling, profile.precipitation_limit, layers)


def snow_cover_after_step(climate: Climate, state: WeatherState, snow_fell: bool) -> int:
    if climate.permanent_snow:
        return MAX_SNOW_LAYERS
    if state.surface_temperature >= SNOW_THRESHOLD:
        return max(0, state.snow_layers - 1)
    if snow_fell:
        return min(MAX_SNOW_LAYERS, state.snow_layers + 1)
    return state.snow_layers


def advance_weather(
    climate: Climate,
    calendar: CalendarState,
    sky: Sky,
    has_precipitation: bool,
    previous_snow_layers: int,
    *,
    precipitation_air_temperature: float | None = None,
) -> WeatherState:
    """Apply one weather step using its precipitation and surface temperature."""
    state = describe_weather(climate, calendar, sky, has_precipitation, previous_snow_layers,
                             precipitation_air_temperature=precipitation_air_temperature)
    return replace(state, snow_layers=snow_cover_after_step(climate, state, state.precipitation is Precipitation.SNOW))
