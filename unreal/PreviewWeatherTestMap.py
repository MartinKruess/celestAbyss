"""Reversible editor weather and foliage review behind the storage and arena wall.

Run on the existing ThirdPerson test map in the Unreal editor. The comparison
actors are transient. The winter and spring transition advances one calendar
day at a time. Call select_step
with a zero-based index on unreal._celest_weather_review in the Python console
to hold a state. Call resume() on the review to continue the loop.
"""

from bisect import bisect_right
from dataclasses import asdict, dataclass
from datetime import date, timedelta
from itertools import accumulate
import json
from pathlib import Path
import sys
from time import monotonic

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from PreviewHornbeamSeasons import leaf_cohorts, seasonal_materials, show_season
from PreviewWeatherRules import capture_frame
from SeasonalWeather import CLIMATES, Precipitation, Season, Sky, advance_weather, calendar_state, season_boundaries


MAP = "/Game/ThirdPerson/Lvl_ThirdPerson"
FLOOR = "Floor4"
LABEL_PREFIX = "Wetterprüfung"
SECONDS_PER_STEP = 60
SECONDS_FOR_SPRING = 60
SECONDS_PER_WINTER_DAY = 3
PLOT_SIZE = 950
SNOW_TILE_SIZE = 860
SNOW_DEPTHS = (4, 12)
CAMERA_POSITION = (1450, 1440, 3570)
CAMERA_TARGET = (1450, 3910, 70)
FOREST_BIOME = "deciduous_forest"
SEASONAL_TREE = "/Game/Assets/Environment/Trees/SM_Tree_Hornbeam_TR029"
SEASONAL_TREE_HEIGHT = 420
# Copy two existing TR029 LOD0 foliage islands to the exposed outer branch.
SEASONAL_TREE_EXTRA_CARDS = (
    (range(19370, 19401), (-17.2, -24.3, -38.5)),
    (range(4403, 4425), (-44.5, -38.7, -47.5)),
)
ASSETS = (
    ("Totholz", "/Game/Assets/Environment/Trees/SM_Tree_DeadTrunk_TR139", (-245, 160), 500),
    ("Hainbuche", "/Game/Assets/Environment/Trees/SM_Tree_Hornbeam_TR022", (100, 145), 620),
    ("Busch", "/Game/Assets/Environment/Bushes/SM_Bush_BU005", (245, -45), 150),
)


@dataclass(frozen=True)
class Plot:
    name: str
    biome: str
    x: int
    y: int


PLOTS = (
    Plot("Wald", FOREST_BIOME, 220, 3300),
    Plot("Steppe", "steppe", 1450, 3300),
    Plot("Wüste außen", "desert", 2680, 3300),
    Plot("Vulkanfuß", "volcanic_foothill", 220, 4600),
    Plot("Krater", "volcanic_crater", 1450, 4600),
    Plot("Schneegebiet", "snow_area", 2680, 4600),
)
WINTER = date(2027, 2, 15)
SPRING_START, SUMMER_START, *_ = season_boundaries(WINTER.year)
STEPS = (
    ("Trocken", SUMMER_START.replace(year=WINTER.year - 1), Sky.OVERCAST, False),
    ("Regenprobe", SUMMER_START.replace(year=WINTER.year - 1), Sky.OVERCAST, True),
    ("Herbstlaub und Schnee im Wald", date(2026, 11, 18), Sky.PARTLY_CLOUDY, True),
    ("Winter – erster Schauer", WINTER - timedelta(days=1), Sky.PARTLY_CLOUDY, True),
    ("Winter – zweiter Schauer", WINTER, Sky.PARTLY_CLOUDY, True),
    ("Regen und Tauwetter", WINTER + timedelta(days=1), Sky.OVERCAST, True),
    *(("Winter", WINTER + timedelta(days=day), Sky.OVERCAST, False)
      for day in range(2, (SPRING_START - WINTER).days)),
    *(("Frühling", SPRING_START + timedelta(days=day), Sky.OVERCAST, False)
      for day in range((SUMMER_START - SPRING_START).days)),
)
SEASON_LABELS = {
    Season.SPRING: "Frühling",
    Season.SUMMER: "Sommer",
    Season.AUTUMN: "Herbst",
    Season.WINTER: "Winter",
}
PRECIPITATION_LABELS = {
    Precipitation.NONE: "Trocken",
    Precipitation.RAIN: "Regen",
    Precipitation.SNOW: "Schneefall",
}


def test_sequence():
    layers = dict.fromkeys((plot.biome for plot in PLOTS), 0)
    sequence = []
    for label, day, sky, wet in STEPS:
        calendar = calendar_state(day)
        states = {}
        for plot in PLOTS:
            biome = plot.biome
            shared_air = states["volcanic_foothill"].air_temperature if biome == "volcanic_crater" else None
            states[biome] = advance_weather(
                CLIMATES[biome], calendar, sky, wet, layers[biome], precipitation_air_temperature=shared_air,
            )
            layers[biome] = states[biome].snow_layers
        sequence.append((label, calendar, states))
    return sequence


def step_duration(calendar):
    if calendar.season is Season.SPRING:
        return SECONDS_FOR_SPRING / calendar.days_in_season
    if calendar.season is Season.WINTER:
        return SECONDS_PER_WINTER_DAY
    return SECONDS_PER_STEP


def align_snow_layers(base, thin, full):
    """Keep both snow levels over the same plot and vary their height."""
    location = base.get_owner().get_actor_location()
    for component, depth in zip((thin, full), SNOW_DEPTHS):
        tile = component.get_owner()
        tile.set_actor_scale3d(u.Vector(SNOW_TILE_SIZE / 100, SNOW_TILE_SIZE / 100, depth / 100))
        tile.set_actor_location(u.Vector(location.x, location.y, location.z + 2 + depth / 2), False, False)


class WeatherMapReview:
    def __init__(self):
        self.editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
        self.actors = u.get_editor_subsystem(u.EditorActorSubsystem)
        world = self.editor.get_editor_world()
        if world.get_path_name() != MAP + ".Lvl_ThirdPerson":
            assert not u.EditorLoadingAndSavingUtils.get_dirty_map_packages(), "Open the test map after saving current map work."
            levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
            assert levels.load_level(MAP), f"Could not open {MAP}."
        self.world = self.editor.get_editor_world()
        self.spawned = []
        self.views = {}
        self.placement = []
        self.sequence = test_sequence()
        durations = (step_duration(calendar) for _, calendar, _ in self.sequence)
        self.step_times = tuple(accumulate(durations, initial=0))
        self.start_step = next(index for index, (_, calendar, _) in enumerate(self.sequence) if calendar.day == WINTER)
        self.spring_growth_start = next(
            calendar.day_index for _, calendar, states in self.sequence
            if calendar.season is Season.SPRING and states[FOREST_BIOME].snow_layers == 0
        )
        self.seasonal_tree = None
        self.leaf_counts = {}
        self.callback = None
        self.started_at = None
        self.step = 0

    def load_local_geometry(self):
        box = u.Box(min=u.Vector(-850, -500, -1200), max=u.Vector(6200, 5950, 1000))
        descs = u.WorldPartitionBlueprintLibrary.get_intersecting_actor_descs(box)
        if not descs:
            raise RuntimeError("The test-map geometry was not found in World Partition.")
        u.WorldPartitionBlueprintLibrary.load_actors([desc.guid for desc in descs])
        floors = [actor for actor in self.actors.get_all_level_actors() if actor.get_actor_label() == FLOOR]
        assert len(floors) == 1, f"Expected one test ground named {FLOOR}."
        self.floor = floors[0]
        floor_mesh = self.floor.static_mesh_component.get_editor_property("static_mesh")
        rotation = self.floor.get_actor_rotation()
        assert floor_mesh.get_name() == "SM_Template_Map_Floor" and abs(rotation.pitch) < 0.01 and abs(rotation.roll) < 0.01

    def ground_height(self, x, y):
        center, extent = self.floor.get_actor_bounds(False)
        if abs(x - center.x) > extent.x or abs(y - center.y) > extent.y:
            raise RuntimeError(f"({x}, {y}) is outside the verified test ground.")
        return center.z + extent.z

    def spawn(self, actor_type, label, position, rotation=None):
        actor = self.actors.spawn_actor_from_class(actor_type, position, rotation or u.Rotator(), transient=True)
        assert actor, label
        self.spawned.append(actor)
        actor.set_actor_label(f"{LABEL_PREFIX} | {label}")
        actor.set_actor_enable_collision(False)
        return actor

    def mesh(self, asset, label, position, scale):
        actor = self.spawn(u.StaticMeshActor, label, position)
        component = actor.static_mesh_component
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_static_mesh(asset)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        actor.set_actor_scale3d(scale)
        return actor

    def tile(self, cube, material, label, x, y, surface, width, length, color):
        actor = self.mesh(cube, label, u.Vector(x, y, surface + 1), u.Vector(width / 100, length / 100, 0.02))
        component = actor.static_mesh_component
        component.set_cast_shadow(False)
        instance = component.create_dynamic_material_instance(0, material)
        instance.set_vector_parameter_value("Color", u.LinearColor(*color, 1))
        return component

    def build_seasonal_tree(self, asset, location, scale):
        slots = [str(slot.get_editor_property("material_slot_name"))
                 for slot in asset.get_editor_property("static_materials")]
        assert slots == ["TwoSided", "Tileable"], slots
        mesh, source_ids, by_triangle, by_card = leaf_cohorts(asset, 0, SEASONAL_TREE_EXTRA_CARDS)
        actor = self.spawn(u.DynamicMeshActor, "Wald – Hainbuche (Jahreszeiten)", location)
        actor.set_actor_scale3d(scale)
        component = actor.get_dynamic_mesh_component()
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        materials = seasonal_materials(component, asset.get_material(0), asset.get_material(1))
        component.configure_material_set(materials)
        self.tree_snow_materials = materials
        component.set_dynamic_mesh(mesh)
        self.seasonal_tree = (component.get_dynamic_mesh(), source_ids, by_triangle, by_card)

    def build(self):
        self.load_local_geometry()
        cube = u.load_asset("/Engine/BasicShapes/Cube.Cube")
        material = u.load_asset("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")
        meshes = [(role, u.load_asset(path), offset, limit) for role, path, offset, limit in ASSETS]
        seasonal_asset = u.load_asset(SEASONAL_TREE)
        assert cube and material and seasonal_asset and all(mesh for _, mesh, _, _ in meshes), "Weather review assets are missing."
        for plot in PLOTS:
            surface = self.ground_height(plot.x, plot.y)
            half = PLOT_SIZE / 2
            for dx in (-half, half):
                for dy in (-half, half):
                    self.ground_height(plot.x + dx, plot.y + dy)
            base = self.tile(cube, material, f"{plot.name} – Feld", plot.x, plot.y, surface, PLOT_SIZE, PLOT_SIZE,
                             (0.17, 0.20, 0.14))
            thin = self.tile(cube, material, f"{plot.name} – Schneeschicht 1", plot.x, plot.y,
                             surface + 3, SNOW_TILE_SIZE, SNOW_TILE_SIZE, (0.43, 0.54, 0.59))
            full = self.tile(cube, material, f"{plot.name} – Schneeschicht 2", plot.x, plot.y,
                             surface + 3, SNOW_TILE_SIZE, SNOW_TILE_SIZE, (0.82, 0.90, 0.95))
            align_snow_layers(base, thin, full)
            assets = []
            for role, asset, (dx, dy), max_height in meshes:
                seasonal = plot.biome == FOREST_BIOME and role == "Hainbuche"
                if seasonal:
                    asset = seasonal_asset
                location = u.Vector(plot.x + dx, plot.y + dy, surface + 3)
                bounds = asset.get_bounding_box()
                height = bounds.max.z - bounds.min.z
                assert height > 0, asset.get_name()
                scale = SEASONAL_TREE_HEIGHT / height if seasonal else min(1.0, max_height / height)
                location.z -= bounds.min.z * scale
                scale_vector = u.Vector(scale, scale, scale)
                if seasonal:
                    self.build_seasonal_tree(asset, location, scale_vector)
                else:
                    self.mesh(asset, f"{plot.name} – {role}", location, scale_vector)
                assets.append({"role": role, "mesh": asset.get_path_name(), "location": [location.x, location.y, location.z]})
            forest = plot.biome == FOREST_BIOME
            sign = self.spawn(u.TextRenderActor, f"{plot.name} – Wetteranzeige",
                              u.Vector(plot.x, plot.y - 405, surface + (145 if forest else 225)), u.Rotator(yaw=-90))
            text = sign.get_component_by_class(u.TextRenderComponent)
            text.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
            text.set_world_size(40 if forest else 56)
            self.views[plot.biome] = (base, thin, full, text)
            self.placement.append({"name": plot.name, "position": [plot.x, plot.y, surface], "meshes": assets})
        self.apply_step(self.start_step)

    def apply_step(self, index):
        if not 0 <= index < len(self.sequence):
            raise ValueError(f"Expected a weather step between 0 and {len(self.sequence) - 1}.")
        label, calendar, states = self.sequence[index]
        self.step = index
        self.leaf_counts = show_season(*self.seasonal_tree, calendar, self.spring_growth_start)
        forest_snow = states[FOREST_BIOME].snow_layers
        for material in self.tree_snow_materials:
            material.set_scalar_parameter_value("SnowAmount", (0.0, 0.42, 0.85)[forest_snow])
        for plot in PLOTS:
            state = states[plot.biome]
            _, thin, full, text = self.views[plot.biome]
            thin.set_visibility(state.snow_layers == 1)
            full.set_visibility(state.snow_layers == 2)
            heading = plot.name
            if plot.biome == FOREST_BIOME:
                heading = f"{heading} · {SEASON_LABELS[calendar.season]} · {calendar.day:%d.%m.}"
            text.set_text(f"{heading}<br>{PRECIPITATION_LABELS[state.precipitation]} · {state.air_temperature:+.0f} °C"
                          f"<br>Schnee {state.snow_layers}/2")
        u.log(f"WEATHER_MAP_REVIEW_STEP {index + 1}/{len(self.sequence)} {label} {calendar.day.isoformat()} {self.leaf_counts}")

    def select_step(self, index):
        self.started_at = None
        self.apply_step(index)

    def resume(self):
        self.started_at = monotonic() - self.step_times[self.step]

    def tick(self, _delta):
        if self.editor.get_editor_world() != self.world:
            self.stop(destroy=False)
        elif self.started_at is not None:
            elapsed = (monotonic() - self.started_at) % self.step_times[-1]
            index = bisect_right(self.step_times, elapsed) - 1
            if index != self.step:
                self.apply_step(index)

    def stop(self, destroy=True):
        if self.callback is not None:
            u.unregister_slate_post_tick_callback(self.callback)
            self.callback = None
        if destroy and self.spawned:
            # The editor actor subsystem enumeration omits transient actors.
            level_actor_ids = {id(actor) for actor in u.GameplayStatics.get_all_actors_of_class(self.world, u.Actor)}
            remaining = [actor for actor in self.spawned if id(actor) in level_actor_ids]
            if remaining:
                self.actors.destroy_actors(remaining)
        self.spawned.clear()

    def capture(self, output):
        output = Path(output)
        output.mkdir(parents=True, exist_ok=True)
        position = u.Vector(*CAMERA_POSITION)
        rotation = u.MathLibrary.find_look_at_rotation(position, u.Vector(*CAMERA_TARGET))
        capture = self.spawn(u.SceneCapture2D, "Wetterprüfung – Übersicht", position, rotation)
        camera = capture.get_component_by_class(u.SceneCaptureComponent2D)
        camera.set_editor_property("capture_every_frame", False)
        camera.set_editor_property("capture_on_movement", False)
        camera.set_editor_property("capture_source", u.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
        camera.set_editor_property("fov_angle", 60)
        settings = camera.get_editor_property("post_process_settings")
        settings.set_editor_property("override_auto_exposure_bias", True)
        settings.set_editor_property("auto_exposure_bias", 1.5)
        camera.set_editor_property("post_process_settings", settings)
        target = u.RenderingLibrary.create_render_target2d(self.world, 1440, 1080, u.TextureRenderTargetFormat.RTF_RGBA8)
        camera.set_editor_property("texture_target", target)
        camera.capture_scene()
        u.AutomationUtilsBlueprintLibrary.finish_all_asset_compilation()
        steps = []
        for index, (label, calendar, states) in enumerate(self.sequence):
            if calendar.season is Season.SPRING and calendar.day_index not in (0, 13, 25, calendar.days_in_season - 1):
                continue
            self.apply_step(index)
            filename = f"wetterfeld-{index + 1}.png"
            capture_frame(self.world, camera, target, output, filename)
            steps.append({"name": label, "date": calendar.day.isoformat(), "image": filename,
                          "season": calendar.season.value, "forest_leaf_cards": self.leaf_counts,
                          "states": {biome: asdict(state) for biome, state in states.items()}})
        report = {"map": MAP, "ground": FLOOR, "seconds_per_weather_step": SECONDS_PER_STEP,
                  "seconds_for_spring": SECONDS_FOR_SPRING, "seconds_per_winter_day": SECONDS_PER_WINTER_DAY,
                  "placement": self.placement, "steps": steps}
        (output / "review.json").write_text(json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
        u.log("WEATHER_MAP_REVIEW_CAPTURE_COMPLETE")


def open_review(capture_folder=None):
    previous = getattr(u, "_celest_weather_review", None)
    if previous:
        previous.stop()
    review = WeatherMapReview()
    try:
        review.build()
        if capture_folder:
            review.capture(capture_folder)
            review.stop()
            return review
        position = u.Vector(*CAMERA_POSITION)
        rotation = u.MathLibrary.find_look_at_rotation(position, u.Vector(*CAMERA_TARGET))
        review.editor.set_level_viewport_camera_info(position, rotation)
        review.resume()
        review.callback = u.register_slate_post_tick_callback(review.tick)
        u.EditorPythonScripting.set_keep_python_script_alive(True)
        u._celest_weather_review = review
        u.log("WEATHER_MAP_REVIEW_LIVE")
        return review
    except Exception:
        review.stop()
        raise


def open_after_startup():
    """Wait for Unreal to finish reopening its startup level."""
    u.EditorPythonScripting.set_keep_python_script_alive(True)
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    since = monotonic()

    def wait_for_stable_world(_delta):
        nonlocal world, since
        current = editor.get_editor_world()
        if current != world or current is None:
            world = current
            since = monotonic()
        elif monotonic() - since >= 3:
            u.unregister_slate_post_tick_callback(handle)
            open_review()

    handle = u.register_slate_post_tick_callback(wait_for_stable_world)


if __name__ == "__main__":
    open_after_startup()
