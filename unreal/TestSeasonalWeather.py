import unittest
from datetime import date

from SeasonalWeather import CLIMATES, Precipitation, Season, advance_weather, calendar_state, preview_date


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
        yesterday = advance_weather(CLIMATES["forest"], first, 1, False, 0)
        today = advance_weather(CLIMATES["forest"], second, -1, False, 0)
        self.assertLess(today.air_temperature, yesterday.air_temperature)

    def test_desert_builds_and_melts_one_layer_per_step(self):
        winter = calendar_state(date(2026, 1, 15))
        desert = CLIMATES["desert"]
        first = advance_weather(desert, winter, 0, True, 0)
        second = advance_weather(desert, winter, 0, True, first.snow_layers)
        capped = advance_weather(desert, winter, 0, True, second.snow_layers)
        melting = advance_weather(desert, winter, 1, True, capped.snow_layers)
        dry = advance_weather(desert, winter, 1, False, melting.snow_layers)
        self.assertEqual([first.snow_layers, second.snow_layers, capped.snow_layers, melting.snow_layers,
                          dry.snow_layers], [1, 2, 2, 1, 0])
        self.assertEqual((first.air_temperature, first.precipitation), (1, Precipitation.SNOW))
        self.assertEqual((melting.air_temperature, melting.precipitation), (2, Precipitation.RAIN))

    def test_deep_desert_stays_free_of_snow(self):
        winter = calendar_state(date(2026, 1, 15))
        result = advance_weather(CLIMATES["deep_desert"], winter, -1, True, 0)
        self.assertEqual((result.air_temperature, result.precipitation, result.snow_layers),
                         (3, Precipitation.RAIN, 0))

    def test_shared_flakes_accumulate_at_the_foot_but_not_in_the_crater(self):
        winter = calendar_state(date(2026, 1, 15))
        foot = advance_weather(CLIMATES["volcanic_foothill"], winter, 0, True, 0)
        crater = advance_weather(CLIMATES["volcanic_crater"], winter, 0, True, 0,
                                 precipitation_air_temperature=foot.air_temperature)
        self.assertEqual(foot.precipitation, Precipitation.SNOW)
        self.assertEqual(crater.precipitation, Precipitation.SNOW)
        self.assertEqual((foot.snow_layers, crater.snow_layers), (1, 0))

    def test_cold_clear_weather_preserves_cover(self):
        winter = calendar_state(date(2026, 1, 15))
        result = advance_weather(CLIMATES["snow_area"], winter, -1, False, 1)
        self.assertEqual((result.precipitation, result.snow_layers), (Precipitation.NONE, 1))


if __name__ == "__main__":
    unittest.main()
