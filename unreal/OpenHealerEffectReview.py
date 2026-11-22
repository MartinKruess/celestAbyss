"""Open the Healer's named VFX stations in the isolated Unreal review project.

Launch FrontendApiHost with -ExecCmds="py <absolute path to this file>".
The unsaved preview loops the native recipient effects and the Ice Lance draft.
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
from IceLancePreview import IceLancePreview

GAP_SECONDS = 1.0
# Style and duration from CelestHealingVisual. Recovery uses its full five-pulse preview.
HEALING = {64: (0, 1.2), 78: (1, 1.2), 58: (2, 1.4), 124: (3, 15.8)}
ICE_LANCE = 29
COLUMNS = 4


def healer_skills():
    catalog = json.loads((ROOT / "data/skills.json").read_text(encoding="utf-8"))
    rows = [skill for skill in catalog if "Healer" in skill["charClass"] or "Priest" in skill["charClass"]
            or (skill.get("isClassCore") and "Aurora" in skill.get("allowedRaces", []))]
    active = [skill for skill in rows if skill["type"] != "passive"]
    assert {*HEALING, ICE_LANCE} <= {skill["nr"] for skill in active}
    order = {number: index for index, number in enumerate(HEALING)}
    return sorted(active, key=lambda skill: (order.get(skill["nr"], len(HEALING)), skill["nr"]))


def make_review():
    assert Path(u.Paths.project_dir()).resolve() == HOST.resolve()
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert not editor.get_game_world()
    # No content package is created for the generated scene.
    world = u.EditorLoadingAndSavingUtils.new_blank_map(False)
    assert world

    floor = actors.spawn_actor_from_class(u.StaticMeshActor, u.Vector(0, 700, -8))
    floor.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Plane.Plane"))
    floor.set_actor_scale3d(u.Vector(25, 23, 1))
    light = actors.spawn_actor_from_class(u.DirectionalLight, u.Vector(0, 0, 550))
    light.set_actor_rotation(u.Rotator(pitch=-52, yaw=-22), False)
    light.light_component.set_editor_property("intensity", 1.4)

    skills = healer_skills()
    center = u.Vector(0, (math.ceil(len(skills) / COLUMNS) - 1) * 190, 85)
    camera = u.Vector(0, -1100, 1760)
    editor.set_level_viewport_camera_info(camera, u.MathLibrary.find_look_at_rotation(camera, center))
    viewport = levels.get_active_viewport_config_key()
    levels.editor_set_game_view(True, viewport)
    levels.set_level_viewport_fov(90.0, viewport)
    for command in ("r.EyeAdaptationQuality 0", "ShowFlag.Grid 0", "ShowFlag.Billboard 0",
                    "ShowFlag.SelectionOutline 0", "r.BloomQuality 4"):
        u.SystemLibrary.execute_console_command(world, command)

    healing_class = u.load_class(None, "/Script/CelestFrontendApi.CelestHealingVisual")
    assert healing_class
    label_material = u.load_asset("/Engine/EngineMaterials/DefaultTextMaterialTranslucent.DefaultTextMaterialTranslucent")
    assert label_material
    labels = []
    effects = []
    for index, skill in enumerate(skills):
        row, column = divmod(index, COLUMNS)
        origin = u.Vector(((COLUMNS - 1) / 2 - column) * 420, row * 380, 0)
        title = actors.spawn_actor_from_class(u.TextRenderActor, origin + u.Vector(0, 100, 235))
        title.set_actor_label(skill["skillName_de"])
        text = title.text_render
        text.set_text(skill["skillName_de"])
        text.set_world_size(43)
        text.set_text_material(label_material)
        text.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
        text.set_text_render_color(u.Color(255, 255, 255, 255))
        labels.append(title)
        if skill["nr"] == ICE_LANCE:
            ice_origin = origin
        if skill["nr"] in HEALING:
            style, fade_end = HEALING[skill["nr"]]
            anchor = actors.spawn_actor_from_class(u.TargetPoint, origin)
            effect = actors.spawn_actor_from_class(healing_class, origin)
            effect.start(anchor, style, 15.0)
            effects.append((effect, fade_end))
    ice = IceLancePreview(ROOT, actors, ice_origin)
    ice.update(ice.active_seconds, camera)
    actors.clear_actor_selection_set()

    started = time.monotonic()
    next_frame = 0.0
    report = ROOT / "tmp/healer-effect-review"
    report.mkdir(parents=True, exist_ok=True)
    (report / "stations.json").write_text(json.dumps(
        {"active": [skill["skillName_de"] for skill in skills], "loops": len(effects), "gap": GAP_SECONDS},
        ensure_ascii=False, indent=2), encoding="utf-8")
    capture = "-CelestCaptureHealerReview" in u.SystemLibrary.get_command_line()
    did_capture = False

    def animate(_delta):
        nonlocal next_frame, did_capture
        if editor.get_editor_world() != world:
            u.unregister_slate_post_tick_callback(handle)
            return
        elapsed = time.monotonic() - started
        if elapsed < next_frame:
            return
        next_frame = elapsed + 1 / 30
        view, _ = editor.get_level_viewport_camera_info()
        facing = u.MathLibrary.find_look_at_rotation(u.Vector(), view - center)
        for title in labels:
            title.set_actor_rotation(facing, False)
        ice.update(elapsed % (ice.active_seconds + GAP_SECONDS), view)
        for effect, duration in effects:
            age = elapsed % (duration + GAP_SECONDS)
            effect.set_is_temporarily_hidden_in_editor(age >= duration)
            effect.preview_at(min(age, duration), view)
        if capture and not did_capture and elapsed >= 5 and 0.48 < elapsed % (ice.active_seconds + GAP_SECONDS) < .70:
            u.AutomationLibrary.take_high_res_screenshot(1600, 1000, str(report / "ice-lance.png"))
            did_capture = True

    handle = u.register_slate_post_tick_callback(animate)
    u.log(f"Healer review ready: {len(labels)} stations, {len(effects)} loops")


make_review()
