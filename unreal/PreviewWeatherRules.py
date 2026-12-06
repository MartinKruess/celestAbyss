"""Render test blocks for the shared weather rules in an isolated Unreal project."""

from dataclasses import asdict
from datetime import date, datetime, timedelta, timezone
import json
from pathlib import Path
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from PreviewHornbeamSeasons import configure_capture, spawn
from SeasonalWeather import CLIMATES, SNOW_THRESHOLD, Sky, advance_weather, calendar_state, initial_sky
from SeasonalWeatherPlanner import WINDOW_MINUTES, finish_snow_step, local_weather, plan_window


ZONES = ("desert", "volcanic_foothill", "volcanic_crater")
TEST_EVENTS = (
    (Sky.PARTLY_CLOUDY, True),
    (Sky.PARTLY_CLOUDY, True),
    (Sky.OVERCAST, True),
    (Sky.OVERCAST, False),
)
REVIEW_TIMEZONE = timezone(timedelta(hours=1))
PLANNER_START = int(datetime(2026, 1, 15, 23, 45, tzinfo=REVIEW_TIMEZONE).timestamp() // 60)
PLANNER_CASES = (("volcanic_area", 12), ("swamp", 1), ("frozen_lands", 21))


def block_material():
    assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    folder = "/Game/Review/SeasonalFoliage"
    name = "M_WeatherRuleBlock"
    if assets.does_asset_exist(f"{folder}/{name}"):
        return assets.load_asset(f"{folder}/{name}")
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, folder, unreal.Material, unreal.MaterialFactoryNew()
    )
    assert material
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    editor = unreal.MaterialEditingLibrary
    tint = editor.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -220, 0)
    tint.set_editor_property("parameter_name", "RuleColor")
    tint.set_editor_property("default_value", unreal.LinearColor(0.1, 0.1, 0.1, 1))
    assert editor.connect_material_property(tint, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    assert not editor.recompile_material(material), "Weather block material failed to compile."
    return material


def make_block(actors, mesh, material, y, z, size):
    actor = spawn(actors, unreal.StaticMeshActor, unreal.Vector(0, y, z))
    actor.set_actor_scale3d(unreal.Vector(*size))
    component = actor.static_mesh_component
    component.set_mobility(unreal.ComponentMobility.MOVABLE)
    component.set_static_mesh(mesh)
    instance = component.create_dynamic_material_instance(0, material)
    return component, instance


def capture_frame(world, camera, target, output, filename):
    camera.capture_scene()
    unreal.RenderingLibrary.read_render_target_pixel(world, target, 0, 0)
    camera.capture_scene()
    unreal.RenderingLibrary.export_render_target(world, target, str(output), filename)
    assert (output / filename).is_file()


def review_time(minute):
    return datetime.fromtimestamp(minute * 60, REVIEW_TIMEZONE)


def review_calendar(minute):
    return calendar_state(review_time(minute).date())


def planner_review(world, camera, target, output, blocks):
    boundary = PLANNER_START + WINDOW_MINUTES
    plans = {}
    snow_at_boundary = {}
    for zone, seed in PLANNER_CASES:
        first = plan_window(zone, review_calendar(PLANNER_START).season, PLANNER_START, seed)
        second = plan_window(zone, review_calendar(boundary).season, boundary, seed, first)
        plans[zone] = (first, second)
        snow_at_boundary[zone] = finish_snow_step(zone, first, review_calendar, 0)

    frames = []
    for elapsed in (13, 17, 29, 34, 46):
        minute = PLANNER_START + elapsed
        is_second = minute >= boundary
        regions = {}
        for (zone, _), (body, first_cap, second_cap) in zip(PLANNER_CASES, blocks.values()):
            frame = plans[zone][int(is_second)].sample(minute)
            snow_layers = snow_at_boundary[zone] if is_second else 0
            state = local_weather(zone, review_calendar(minute), frame, snow_layers)
            alpha = frame.fog_density
            blue = frame.precipitation_strength
            ambient = 0.12 if frame.ambient_flurries else 0.0
            base = 0.10 + 0.28 * frame.cloud_cover + ambient
            color = unreal.LinearColor(base + 0.25 * alpha, base + 0.32 * alpha, base + 0.34 * blue + 0.32 * alpha, 1)
            body.set_vector_parameter_value("RuleColor", color)
            first_cap.set_visibility(state.snow_layers >= 1)
            second_cap.set_visibility(state.snow_layers >= 2)
            regions[zone] = {"frame": asdict(frame), "weather": asdict(state)}
        filename = f"planner-{elapsed:02d}.png"
        capture_frame(world, camera, target, output, filename)
        frames.append({"time": review_time(minute).isoformat(), "image": filename, "zones": regions})
    review = {"windows": {zone: [asdict(window) for window in windows] for zone, windows in plans.items()},
              "frames": frames}
    (output / "planner.json").write_text(json.dumps(review, indent=2), encoding="utf-8")
    unreal.log("WEATHER_PLANNER_PREVIEW_COMPLETE")


def main():
    output = Path(unreal.Paths.project_saved_dir()).resolve() / "WeatherRuleReview"
    output.mkdir(parents=True, exist_ok=True)
    unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    material = block_material()
    cube = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
    assert cube

    blocks = {}
    all_components = []
    for index, name in enumerate(ZONES):
        y = (index - 1) * 145
        body, body_color = make_block(actors, cube, material, y, 0, (1, 1, 1))
        first, first_color = make_block(actors, cube, material, y, 55, (1.04, 1.04, 0.10))
        second, second_color = make_block(actors, cube, material, y, 66, (1.08, 1.08, 0.12))
        first_color.set_vector_parameter_value("RuleColor", unreal.LinearColor(0.47, 0.64, 0.81, 1))
        second_color.set_vector_parameter_value("RuleColor", unreal.LinearColor(0.83, 0.93, 1, 1))
        blocks[name] = (body_color, first, second)
        all_components.extend((body, first, second))

    position = unreal.Vector(-510, 0, 245)
    capture = spawn(actors, unreal.SceneCapture2D, position)
    rotation = unreal.MathLibrary.find_look_at_rotation(position, unreal.Vector(0, 0, 15))
    capture.set_actor_rotation(rotation, False)
    camera, target = configure_capture(capture, world, all_components[0])
    for component in all_components[1:]:
        camera.show_only_component(component)
    camera.capture_scene()
    unreal.AutomationUtilsBlueprintLibrary.finish_all_asset_compilation()

    layers = dict.fromkeys(ZONES, 0)
    results = []
    start = date(2026, 1, 15)
    events = ((initial_sky(calendar_state(start).season, roll=0), False), *TEST_EVENTS)
    for index, (sky, wet) in enumerate(events):
        day = start + timedelta(days=index)
        climate_date = calendar_state(day)
        states = {}
        for zone, (body, first, second) in blocks.items():
            source_air = states["volcanic_foothill"].air_temperature if zone == "volcanic_crater" else None
            state = advance_weather(
                CLIMATES[zone], climate_date, sky, wet, layers[zone],
                precipitation_air_temperature=source_air,
            )
            states[zone] = state
            layers[zone] = state.snow_layers
            color = unreal.LinearColor(0.08, 0.32, 0.55, 1) if state.air_temperature < SNOW_THRESHOLD else (
                unreal.LinearColor(0.67, 0.24, 0.07, 1)
            )
            body.set_vector_parameter_value("RuleColor", color)
            first.set_visibility(state.snow_layers >= 1)
            second.set_visibility(state.snow_layers >= 2)

        filename = f"step-{index}.png"
        capture_frame(world, camera, target, output, filename)
        results.append({"date": day.isoformat(), "image": filename,
                        "zones": {name: asdict(state) for name, state in states.items()}})
    (output / "steps.json").write_text(json.dumps(results, indent=2), encoding="utf-8")
    unreal.log("WEATHER_RULE_PREVIEW_COMPLETE")
    planner_review(world, camera, target, output, blocks)


if __name__ == "__main__":
    main()
