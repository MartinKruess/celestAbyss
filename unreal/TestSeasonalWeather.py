import unittest
from collections import Counter
from datetime import date

from SeasonalWeather import (
    CLIMATES, Precipitation, PrecipitationLimit, Season, Sky, Wind,
    advance_weather, calendar_state, initial_sky, preview_date,
)


class SeasonalWeatherTests(unittest.TestCase):
    def test_calendar_boundaries_including_leap_day(self):
        examples = (
            (date(2028, 2, 29), Season.WINTER),
            (date(2028, 3, 1), Season.SPRING),
            (date(2028, 4, 14), Season.SPRING),
            (date(2028, 4, 15), Season.SUMMER),
            (date(2028, 10, 14), Season.SUMMER),
            (date(2028, 10, 15), Season.AUTUMN),
            (date(2028, 11, 30), Season.AUTUMN),
            (date(2028, 12, 1), Season.WINTER),
        )
        for day, expected in examples:
            with self.subTest(day=day):
                self.assertEqual(calendar_state(day).season, expected)

    def test_preview_keeps_calendar_dates_in_four_minute_cycle(self):
        samples = (
            (0, date(2027, 3, 1)),
            (59.99, date(2027, 4, 14)),
            (60, date(2027, 4, 15)),
            (120, date(2027, 10, 15)),
            (180, date(2027, 12, 1)),
            (239.99, date(2028, 2, 29)),
            (240, date(2028, 3, 1)),
        )
        for elapsed, expected in samples:
            with self.subTest(elapsed=elapsed):
                self.assertEqual(preview_date(elapsed, 2027), expected)

    def test_warmer_spring_trend_can_have_a_cooler_day(self):
        first = calendar_state(date(2026, 3, 23))
        second = calendar_state(date(2026, 3, 24))
        self.assertEqual(first.temperature_offset, 0)
        self.assertGreater(second.temperature_offset, first.temperature_offset)
        yesterday = advance_weather(CLIMATES["forest"], first, Sky.OVERCAST, False, 0)
        today = advance_weather(CLIMATES["forest"], second, Sky.CLEAR, False, 0)
        self.assertLess(today.air_temperature, yesterday.air_temperature)

    def test_desert_builds_and_melts_one_layer_per_step(self):
        winter = calendar_state(date(2026, 1, 15))
        desert = CLIMATES["desert"]
        first = advance_weather(desert, winter, Sky.PARTLY_CLOUDY, True, 0)
        second = advance_weather(desert, winter, Sky.PARTLY_CLOUDY, True, first.snow_layers)
        capped = advance_weather(desert, winter, Sky.PARTLY_CLOUDY, True, second.snow_layers)
        melting = advance_weather(desert, winter, Sky.OVERCAST, True, capped.snow_layers)
        dry = advance_weather(desert, winter, Sky.OVERCAST, False, melting.snow_layers)
        self.assertEqual([first.snow_layers, second.snow_layers, capped.snow_layers, melting.snow_layers,
                          dry.snow_layers], [1, 2, 2, 1, 0])
        self.assertEqual((first.air_temperature, first.precipitation), (1, Precipitation.SNOW))
        self.assertEqual((melting.air_temperature, melting.precipitation), (2, Precipitation.RAIN))

    def test_deep_desert_stays_free_of_snow(self):
        winter = calendar_state(date(2026, 1, 15))
        result = advance_weather(CLIMATES["deep_desert"], winter, Sky.PARTLY_CLOUDY, True, 0)
        self.assertEqual((result.air_temperature, result.precipitation, result.snow_layers),
                         (4, Precipitation.RAIN, 0))

    def test_shared_flakes_accumulate_at_the_foot_but_not_in_the_crater(self):
        winter = calendar_state(date(2026, 1, 15))
        foot = advance_weather(CLIMATES["volcanic_foothill"], winter, Sky.PARTLY_CLOUDY, True, 0)
        crater = advance_weather(CLIMATES["volcanic_crater"], winter, Sky.PARTLY_CLOUDY, True, 0,
                                 precipitation_air_temperature=foot.air_temperature)
        self.assertEqual(foot.precipitation, Precipitation.SNOW)
        self.assertEqual(crater.precipitation, Precipitation.SNOW)
        self.assertEqual((foot.snow_layers, crater.snow_layers), (1, 0))

    def test_cold_clear_weather_preserves_cover(self):
        winter = calendar_state(date(2026, 1, 15))
        result = advance_weather(CLIMATES["snow_area"], winter, Sky.CLEAR, False, 1)
        self.assertEqual((result.precipitation, result.snow_layers), (Precipitation.NONE, 1))

    def test_initial_sky_matches_all_four_seasonal_distributions(self):
        expected = ((40, 35, 25), (40, 35, 25), (30, 35, 35), (35, 35, 30))
        for season, weights in zip(Season, expected):
            with self.subTest(season=season):
                counts = Counter(initial_sky(season, roll) for roll in range(100))
                self.assertEqual(tuple(counts[sky] for sky in Sky), weights)

    def test_sky_controls_temperature_wind_and_precipitation(self):
        for day in (date(2026, 1, 15), date(2026, 7, 15)):
            calendar = calendar_state(day)
            for sky, offset, wind, limit in (
                (Sky.CLEAR, -1, Wind.BREEZE, PrecipitationLimit.DRY),
                (Sky.PARTLY_CLOUDY, 0, Wind.LIGHT, PrecipitationLimit.LIGHT),
                (Sky.OVERCAST, 1, Wind.STRONGER, PrecipitationLimit.UNRESTRICTED),
            ):
                with self.subTest(season=calendar.season, sky=sky):
                    state = advance_weather(CLIMATES["forest"], calendar, sky, True, 0)
                    self.assertEqual(state.air_temperature, 10 + calendar.temperature_offset + offset)
                    self.assertEqual((state.wind, state.precipitation_limit), (wind, limit))
                    self.assertEqual(state.precipitation is Precipitation.NONE, sky is Sky.CLEAR)


if __name__ == "__main__":
    unittest.main()
