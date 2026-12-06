import unittest
from datetime import datetime, timedelta, timezone

from SeasonalWeather import CLIMATES, Precipitation, Season, Sky, calendar_state
from SeasonalWeatherPlanner import (
    BIOME_WEATHER, EventKind, WINDOW_MINUTES, adjacent_sky, event_chances, finish_snow_step,
    local_weather, plan_window,
)


REVIEW_TIMEZONE = timezone(timedelta(hours=1))
START = int(datetime(2026, 1, 15, 23, 45, tzinfo=REVIEW_TIMEZONE).timestamp() // 60)


def calendar_at(minute):
    return calendar_state(datetime.fromtimestamp(minute * 60, REVIEW_TIMEZONE).date())


class WeatherPlannerTests(unittest.TestCase):
    def test_biome_weights_match_the_playtest_profiles(self):
        self.assertEqual(set(BIOME_WEATHER) | {"volcanic_crater"}, set(CLIMATES))
        for biome, heavy in (("deciduous_forest", 45), ("coniferous_forest", 45),
                             ("frozen_lands", 55), ("ocean_air", 50), ("mountains", 55), ("desert", 13)):
            self.assertEqual(event_chances(biome, Season.WINTER, Sky.OVERCAST)[0], heavy)
        self.assertEqual(event_chances("desert", Season.WINTER, Sky.PARTLY_CLOUDY), (7, 0))
        self.assertEqual(event_chances("swamp", Season.WINTER, Sky.OVERCAST), (40, 30))
        self.assertEqual(event_chances("swamp", Season.WINTER, Sky.CLEAR), (0, 0))

    def test_clouds_blend_and_adjacent_windows_share_the_same_boundary(self):
        first = plan_window("volcanic_area", Season.WINTER, START, seed=12)
        second = plan_window("volcanic_area", Season.WINTER, first.end_minute, seed=12, previous=first)
        self.assertEqual(first.start_sky, Sky.PARTLY_CLOUDY)
        self.assertEqual(first.main_sky, Sky.OVERCAST)
        self.assertAlmostEqual(first.sample(START + 2.5).cloud_cover, 0.75)
        self.assertEqual(first.sample(first.end_minute).cloud_cover, second.sample(first.end_minute).cloud_cover)
        self.assertEqual(adjacent_sky(Sky.CLEAR, Season.WINTER, 99), Sky.CLEAR)
        self.assertEqual(adjacent_sky(Sky.OVERCAST, Season.WINTER, 0), Sky.OVERCAST)

    def test_full_length_shower_holds_across_midnight(self):
        first = plan_window("mountains", Season.WINTER, START, seed=71)
        self.assertEqual(first.event.kind, EventKind.PRECIPITATION)
        self.assertEqual((first.event.start_minute, first.event.end_minute), (START, START + 30))
        self.assertNotEqual(calendar_at(START + 14).day, calendar_at(START + 15).day)
        for elapsed in (10, 14, 15, 20, 29):
            self.assertTrue(first.sample(START + elapsed).precipitation)
        self.assertFalse(first.sample(START + 30).precipitation)

    def test_short_shower_can_start_late_without_overrunning_window(self):
        window = plan_window("desert", Season.WINTER, START, seed=347)
        self.assertEqual((window.event.start_minute - START, window.event.end_minute - START), (25, 29))
        self.assertFalse(window.sample(START + 24).precipitation)
        self.assertTrue(window.sample(START + 26).precipitation)
        self.assertFalse(window.sample(START + 29).precipitation)

    def test_fog_carries_between_windows_and_fades_without_restart(self):
        first = plan_window("swamp", Season.WINTER, START, seed=1)
        second = plan_window("swamp", Season.WINTER, first.end_minute, seed=1, previous=first)
        self.assertEqual(first.event.kind, EventKind.FOG)
        self.assertEqual(first.event, second.event)
        self.assertEqual(first.sample(START + 30).fog_density, second.sample(START + 30).fog_density)
        self.assertGreater(second.sample(START + 41).fog_density, second.sample(START + 44).fog_density)
        self.assertEqual(second.sample(START + 45).fog_density, 0.0)

    def test_crater_shares_weather_but_stays_clear_of_snow(self):
        foot = plan_window("volcanic_foothill", Season.WINTER, START, seed=3)
        crater = plan_window("volcanic_crater", Season.WINTER, START, seed=3)
        self.assertEqual(foot, crater)
        frame = foot.sample(START + 22)
        foot_weather = local_weather("volcanic_foothill", calendar_at(START), frame, 0)
        crater_weather = local_weather("volcanic_crater", calendar_at(START), frame, 0)
        self.assertEqual(foot_weather.precipitation, Precipitation.SNOW)
        self.assertEqual(crater_weather.precipitation, Precipitation.SNOW)
        self.assertGreaterEqual(crater_weather.surface_temperature, 2)
        self.assertEqual(finish_snow_step("volcanic_crater", crater, calendar_at, 0), 0)

    def test_snow_cover_advances_at_most_once_per_window(self):
        window = plan_window("desert", Season.WINTER, START, seed=347)
        minute = START + 26
        for _ in range(10):
            state = local_weather("desert", calendar_at(minute), window.sample(minute), 0)
            self.assertEqual(state.precipitation, Precipitation.SNOW)
            self.assertEqual(state.snow_layers, 0)
        self.assertEqual(finish_snow_step("desert", window, calendar_at, 0), 1)

    def test_frozen_flurries_and_permanent_cover_are_independent_of_snowfall(self):
        summer_start = int(datetime(2026, 7, 15, 12, 0, tzinfo=REVIEW_TIMEZONE).timestamp() // 60)
        for biome, ambient in (("snow_area", False), ("frozen_lands", True)):
            window = plan_window(biome, Season.SUMMER, summer_start, seed=21)
            frame = window.sample(window.end_minute)
            self.assertEqual(frame.ambient_flurries, ambient)
            self.assertFalse(frame.precipitation)
            self.assertEqual(local_weather(biome, calendar_at(summer_start), frame, 0).snow_layers, 2)
            self.assertEqual(finish_snow_step(biome, window, calendar_at, 0), 2)

    def test_deterministic_replay_and_event_limits_across_biomes(self):
        for biome in CLIMATES:
            previous = None
            for index in range(60):
                start = START + index * WINDOW_MINUTES
                season = calendar_at(start).season
                window = plan_window(biome, season, start, seed=14, previous=previous)
                self.assertEqual(window, plan_window(biome, season, start, seed=14, previous=previous))
                if window.event and window.event.kind is EventKind.PRECIPITATION:
                    low, high = (4, 12) if window.main_sky is Sky.PARTLY_CLOUDY else (10, 30)
                    self.assertGreaterEqual(window.event.end_minute - window.event.start_minute, low)
                    self.assertLessEqual(window.event.end_minute - window.event.start_minute, high)
                    self.assertGreaterEqual(window.event.start_minute, start)
                    self.assertLessEqual(window.event.end_minute, window.end_minute)
                    for minute in range(window.event.start_minute, window.event.end_minute):
                        self.assertTrue(window.sample(minute).precipitation)
                previous = window


if __name__ == "__main__":
    unittest.main()
