"""Open the Healer's named VFX stations in the isolated Unreal review project.

Run in FrontendApiHost with "py <absolute path to this file>".
The generated map loops the native healing effects and the ice previews.
Pass --focus-ice or --focus-vines for a close view.
"""
import json
import math
import sys
import time
from pathlib import Path

import unreal as u


ROOT = Path(__file__).resolve().parents[1]
HOST = ROOT / "unreal/FrontendApiHost"
sys.path.insert(0, str(ROOT / "unreal"))
from BuildIceLanceV2 import IceLanceV2Preview, RISE_TIME, HOLD_TIME
from IceVinesPreview import IceVinesPreview, BREAK as VINES_BREAK, FINISH as VINES_FINISH

GAP_SECONDS = 1.0
# Style and duration from CelestHealingVisual. Recovery uses its full five-pulse preview.
HEALING = {64: (0, 1.2), 78: (1, 1.2), 58: (2, 1.4), 124: (3, 15.8)}
ICE_LANCE = 29
ICE_VINES = 30
COLUMNS = 4


def healer_skills():
    catalog = json.loads((ROOT / "data/skills.json").read_text(encoding="utf-8"))
    rows = [skill for skill in catalog if "Healer" in skill["charClass"] or "Priest" in skill["charClass"]
            or (skill.get("isClassCore") and "Aurora" in skill.get("allowedRaces", []))]
    active = [skill for skill in rows if skill["type"] != "passive"]
    assert {*HEALING, ICE_LANCE, ICE_VINES} <= {skill["nr"] for skill in active}
    order = {number: index for index, number in enumerate(HEALING)}
    return sorted(active, key=lambda skill: (order.get(skill["nr"], len(HEALING)), skill["nr"]))


def make_review(focus=None):
    assert Path(u.Paths.project_dir()).resolve() == HOST.resolve()
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert not editor.get_game_world()
    # No content package is created for the generated scene.
    world = u.EditorLoadingAndSavingUtils.new_blank_map(False)
    assert world

    floor = actors.spawn_actor_from_class(u.StaticMeshActor, u.Vector(0, 700, 0))
    floor.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Plane.Plane"))
    floor.set_actor_scale3d(u.Vector(25, 23, 1))
    light = actors.spawn_actor_from_class(u.DirectionalLight, u.Vector(0, 0, 550))
    light.set_actor_rotation(u.Rotator(pitch=-52, yaw=-22), False)
    light.light_component.set_editor_property("intensity", 2.0)
    light.light_component.set_editor_property("forward_shading_priority", 1)
    fill = actors.spawn_actor_from_class(u.DirectionalLight, u.Vector(0, 0, 375))
    fill.set_actor_rotation(u.Rotator(pitch=-32, yaw=65), False)
    fill.light_component.set_editor_property("intensity", .85)
    fill.light_component.set_editor_property("cast_shadows", False)

    skills = healer_skills()
    center = u.Vector(0, (math.ceil(len(skills) / COLUMNS) - 1) * 190, 85)
    camera = u.Vector(0, -1100, 1760)
    editor.set_level_viewport_camera_info(camera, u.MathLibrary.find_look_at_rotation(camera, center))
    viewport = levels.get_active_viewport_config_key()
    levels.editor_set_game_view(True, viewport)
    levels.set_level_viewport_fov(90.0, viewport)
    for command in ("r.EyeAdaptationQuality 0", "r.MotionBlurQuality 0", "ShowFlag.Grid 0", "ShowFlag.Billboard 0",
                    "ShowFlag.SelectionOutline 0", "r.BloomQuality 4"):
        u.SystemLibrary.execute_console_command(world, command)

    healing_class = u.load_class(None, "/Script/CelestFrontendApi.CelestHealingVisual")
    assert healing_class
    label_material = u.load_asset("/Engine/EngineMaterials/DefaultTextMaterialTranslucent.DefaultTextMaterialTranslucent")
    assert label_material
    labels = []
    effects = []
    stations = {}
    for index, skill in enumerate(skills):
        row, column = divmod(index, COLUMNS)
        origin = u.Vector(((COLUMNS - 1) / 2 - column) * 420, row * 380, 0)
        stations[skill["nr"]] = origin
        title_offset = u.Vector(0, 45, 169 if focus == ICE_VINES else 345) if focus else u.Vector(0, 100, 235)
        title = actors.spawn_actor_from_class(u.TextRenderActor, origin + title_offset)
        title.set_actor_label(skill["skillName_de"])
        text = title.text_render
        text.set_text(skill["skillName_de"])
        text.set_world_size(31 if focus else 43)
        text.set_text_material(label_material)
        text.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
        text.set_text_render_color(u.Color(255, 255, 255, 255))
        title.set_is_temporarily_hidden_in_editor(focus is not None and skill["nr"] != focus)
        labels.append(title)
        if skill["nr"] in HEALING:
            style, fade_end = HEALING[skill["nr"]]
            anchor = actors.spawn_actor_from_class(u.TargetPoint, origin)
            effect = actors.spawn_actor_from_class(healing_class, origin)
            effect.start(anchor, style, 15.0)
            effects.append((effect, fade_end))
    if focus:
        origin = stations[focus]
        center = origin + u.Vector(0, 0, 144 if focus == ICE_LANCE else 100)
        camera = origin + u.Vector(95, -500, 227)
        editor.set_level_viewport_camera_info(camera, u.MathLibrary.find_look_at_rotation(camera, center))
        levels.set_level_viewport_fov(58, viewport)
    ice = IceLanceV2Preview(actors, stations[ICE_LANCE])
    vines = IceVinesPreview(actors, stations[ICE_VINES])
    ice.update(ice.active_seconds)
    vines.update(VINES_FINISH)
    actors.clear_actor_selection_set()

    started = time.monotonic()
    next_frame = 0.0
    capture_until = 0.0
    report = ROOT / "tmp/healer-effect-review"
    report.mkdir(parents=True, exist_ok=True)
    (report / "stations.json").write_text(json.dumps({
        "active": [skill["skillName_de"] for skill in skills],
        "healingLoops": len(effects), "iceLoops": ["Eislanze V2", "Eisranken"], "gap": GAP_SECONDS,
    }, ensure_ascii=False, indent=2), encoding="utf-8")
    capture = "--capture" in sys.argv or "-CelestCaptureHealerReview" in u.SystemLibrary.get_command_line()
    samples = {
        ICE_LANCE: [("ice-lance-rise", .16), ("ice-lance-hold", .9),
                    ("ice-lance-return", RISE_TIME + HOLD_TIME + .16)],
        ICE_VINES: [("ice-vines-rise", .23), ("ice-vines-hold", .9), ("ice-vines-break", VINES_BREAK + .17)],
    }.get(focus, [("healer-stations", .85)])

    def animate(_delta):
        nonlocal next_frame, capture_until
        if editor.get_editor_world() != world:
            u.unregister_slate_post_tick_callback(handle)
            return
        elapsed = time.monotonic() - started
        if elapsed < max(next_frame, capture_until):
            return
        next_frame = elapsed + 1 / 30
        view, _ = editor.get_level_viewport_camera_info()
        facing = u.MathLibrary.find_look_at_rotation(u.Vector(), view - center)
        for title in labels:
            title.set_actor_rotation(facing, False)
        ice_age = elapsed % (ice.active_seconds + GAP_SECONDS)
        vines_age = elapsed % (VINES_FINISH + GAP_SECONDS)
        ice.update(ice_age)
        vines.update(vines_age)
        for effect, duration in effects:
            healing_age = elapsed % (duration + GAP_SECONDS)
            effect.set_is_temporarily_hidden_in_editor(healing_age >= duration)
            effect.preview_at(min(healing_age, duration), view)
        if capture and samples and elapsed >= 5:
            age = vines_age if focus == ICE_VINES else ice_age
            name, sample = samples[0]
            if sample <= age <= sample + .10:
                if focus == ICE_VINES:
                    vines.update(sample)
                else:
                    ice.update(sample)
                capture_until = elapsed + .20
                u.AutomationLibrary.take_high_res_screenshot(1440, 900, str(report / f"{name}.png"))
                samples.pop(0)

    handle = u.register_slate_post_tick_callback(animate)
    u.log(f"Healer review ready: {len(labels)} stations, {len(effects)} healing loops, Ice Lance V2 and Ice Vines")


make_review(ICE_VINES if "--focus-vines" in sys.argv else ICE_LANCE if "--focus-ice" in sys.argv else None)
