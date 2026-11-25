"""Open the Healer's named VFX stations in the isolated Unreal review project.

Run in FrontendApiHost with "py <absolute path to this file>".
The generated map loops the native healing effects and the attack previews.
Pass --focus-ice, --focus-vines, --focus-water-sphere, --focus-energy-strike, --focus-assimilation
--focus-permafrost, --focus-frost-shower or --focus-light-sword for a dedicated view.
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
from AssimilationPreview import AssimilationPreview, FINISH as ASSIMILATION_FINISH
from CrystalLancePreview import CrystalLancePreview
from EnergyStrikePreview import EnergyStrikePreview, CRIT_START, HIT as ENERGY_HIT, FINISH as ENERGY_FINISH
from FrostShowerFieldPreview import place_frost_field
from FrostShowerSnowPreview import FrostShowerSnowPreview
from IceLanceFacetMaterials import depth_ice, mark_creases
from IceVinesPreview import IceVinesPreview, BREAK as VINES_BREAK, FINISH as VINES_FINISH
from HealerIceReviewMaterials import ice as review_ice, texture, water as review_water
from IceVineBindingZones import WOLF_MESH
from LightSwordPreview import (FIELD_RADIUS_CM, FIELD_SWEEP_SECONDS, FINISH as SWORD_FINISH,
                               HIT as SWORD_HIT, PLANTED as SWORD_PLANTED, LightSwordPreview, TILT_DEGREES)
from OpenTamingReview import CAST as TAMING_CAST, LOOP as TAMING_LOOP, Review as TamingReview
from PermafrostActivationPreview import PermafrostActivationPreview, FINISH as PERMAFROST_FINISH
from WaterSpherePreview import WaterSpherePreview, IMPACT_TIME, FINISH as SPHERE_FINISH

GAP_SECONDS = 1.0
# Style and duration from CelestHealingVisual. Recovery uses its full five-pulse preview.
HEALING = {64: (0, 1.2), 78: (1, 1.2), 58: (2, 1.4), 124: (3, 15.8)}
ICE_LANCE = 29
ICE_VINES = 30
ENERGY_STRIKE = 36
WATER_SPHERE = 68
LIGHT_SWORD = 101
TAMING = 133
FROST_SHOWER = 239
PERMAFROST = 240
ASSIMILATION = 242
REVIEWED_COMPANION_SKILLS = {136, 137}  # Beschwören und Zurückrufen
ISOLATED_FOCUS = (ICE_LANCE, WATER_SPHERE, ENERGY_STRIKE, LIGHT_SWORD, FROST_SHOWER, PERMAFROST, ASSIMILATION)
COLUMNS = 4


def healer_skills():
    catalog = json.loads((ROOT / "data/skills.json").read_text(encoding="utf-8"))
    rows = [skill for skill in catalog if "Healer" in skill["charClass"] or "Priest" in skill["charClass"]
            or (skill.get("isClassCore") and "Aurora" in skill.get("allowedRaces", []))]
    active = [skill for skill in rows if skill["type"] != "passive" and skill["nr"] not in REVIEWED_COMPANION_SKILLS]
    expected = {*HEALING, ICE_LANCE, ICE_VINES, WATER_SPHERE, ENERGY_STRIKE, LIGHT_SWORD, TAMING,
                FROST_SHOWER, PERMAFROST, ASSIMILATION}
    assert expected <= {skill["nr"] for skill in active}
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
    floor.set_actor_scale3d(u.Vector(29, 23, 1))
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
    levels.set_level_viewport_fov(78.0, viewport)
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
        if focus is None and skill["nr"] == FROST_SHOWER:
            origin += u.Vector(-500, 0, 0)
        if focus is None and skill["nr"] == TAMING:
            origin = u.Vector(1130, origin.y, origin.z)
        stations[skill["nr"]] = origin
        title_height = {ICE_VINES: 169, WATER_SPHERE: 195, ENERGY_STRIKE: 190,
                        PERMAFROST: 234, ASSIMILATION: 232}.get(focus, 345) if focus else 235
        title_offset = (u.Vector(190 if focus else -105, 65, 188) if skill["nr"] == LIGHT_SWORD
                        else u.Vector(0, 45 if focus else 100, title_height))
        title = actors.spawn_actor_from_class(u.TextRenderActor, origin + title_offset)
        display_name = {WATER_SPHERE: "Kristallisierte Wassersphäre", LIGHT_SWORD: "Schwert des Lichts"}.get(
            skill["nr"], skill["skillName_de"])
        title.set_actor_label(display_name)
        text = title.text_render
        text.set_text(display_name)
        text.set_world_size(31 if focus else 43)
        text.set_text_material(label_material)
        text.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
        text.set_text_render_color(u.Color(255, 255, 255, 255))
        title.set_is_temporarily_hidden_in_editor(focus is not None and (skill["nr"] != focus or focus == FROST_SHOWER))
        labels.append(title)
        if skill["nr"] in HEALING:
            style, fade_end = HEALING[skill["nr"]]
            anchor = actors.spawn_actor_from_class(u.TargetPoint, origin)
            effect = actors.spawn_actor_from_class(healing_class, origin)
            effect.start(anchor, style, 15.0)
            effects.append((effect, fade_end))
            if focus in ISOLATED_FOCUS:
                effect.set_is_temporarily_hidden_in_editor(True)
    snow = None
    if focus:
        origin = stations[focus]
        center = origin + u.Vector(0, 0, 144 if focus == ICE_LANCE else 100)
        camera = origin + (u.Vector(0, -385, 166) if focus in (WATER_SPHERE, ENERGY_STRIKE) else u.Vector(95, -500, 227))
        if focus == PERMAFROST:
            center = origin + u.Vector(0, 0, 196)
            camera = origin + u.Vector(22, -245, 208)
        if focus == FROST_SHOWER:
            center = origin + u.Vector(0, 5, 155)
            camera = origin + u.Vector(100, -1310, 910)
        if focus == LIGHT_SWORD:
            center = origin + u.Vector(-40, 0, 335)
            camera = origin + u.Vector(-65, -1100, 470)
        editor.set_level_viewport_camera_info(camera, u.MathLibrary.find_look_at_rotation(camera, center))
        levels.set_level_viewport_fov(58, viewport)
    if focus in (None, FROST_SHOWER):
        # Keep the overview model clear of its neighbors. The detail view is full-scale.
        display_scale = 1. if focus == FROST_SHOWER else .30
        frost_origin = stations[FROST_SHOWER]
        place_frost_field(actors, frost_origin, display_scale)
        snow = FrostShowerSnowPreview(actors, frost_origin, editor, display_scale)

    sphere_material = review_ice("M_HealerIceReview_CrystalSphere", 3, 7, .27, .14, opacity=(.89, .96))
    shards_material = review_ice("M_HealerIceReview_Shards", 7, 3, .08, .18)
    ice = CrystalLancePreview(actors, stations[ICE_LANCE])
    if all(texture(n, channel) for n, channel in ((9, "BaseColor"), (5, "BaseColor"),
            (5, "Normal"), (3, "BaseColor"), (3, "Normal"))):
        main = ice.crystals[0][0].get_dynamic_mesh_component()
        mark_creases(main.get_dynamic_mesh(), *ice.main_geometry)
        main.set_material(0, depth_ice(9, main=True))
        side_material = depth_ice(5, own_surface=True)
        for shard, _ in ice.crystals[1:]:
            shard.get_dynamic_mesh_component().set_material(0, side_material)
    vines = IceVinesPreview(actors, stations[ICE_VINES])
    sphere = WaterSpherePreview(actors, stations[WATER_SPHERE], review_water(), sphere_material, shards_material)
    energy = EnergyStrikePreview(actors, stations[ENERGY_STRIKE])
    permafrost = PermafrostActivationPreview(actors, stations[PERMAFROST], 1.65 if focus is None else 1.)
    assimilation = AssimilationPreview(actors, stations[ASSIMILATION])
    taming = TamingReview(actors, stations[TAMING]) if focus is None and u.EditorAssetLibrary.does_asset_exist(WOLF_MESH) else None
    previews = {ICE_LANCE: (ice, ice.active_seconds), ICE_VINES: (vines, VINES_FINISH),
                WATER_SPHERE: (sphere, SPHERE_FINISH), ENERGY_STRIKE: (energy, ENERGY_FINISH),
                PERMAFROST: (permafrost, PERMAFROST_FINISH), ASSIMILATION: (assimilation, ASSIMILATION_FINISH)}
    if focus in (None, LIGHT_SWORD):
        previews[LIGHT_SWORD] = LightSwordPreview(actors, stations[LIGHT_SWORD], 1. if focus else .24), SWORD_FINISH
    for preview, duration in previews.values():
        preview.update(duration)
    actors.clear_actor_selection_set()

    started = time.monotonic()
    next_frame = 0.0
    capture_until = 0.0
    pending_capture = None
    written_capture = None
    report = ROOT / "tmp/healer-effect-review"
    report.mkdir(parents=True, exist_ok=True)
    (report / "stations.json").write_text(json.dumps({
        "active": [title.get_actor_label() for title in labels],
        "healingLoops": len(effects), "iceLoops": ["Eislanze – Kristallwachstum", "Eisranken"],
        "projectileLoops": ["Kristallisierte Wassersphäre", "Energieschlag"], "gap": GAP_SECONDS,
        "selfBuffLoops": ["Permafrost – Aktivierung", "Assimilation"],
        "fieldPreviews": ["Frostschauer"] if snow else [],
        "lightSwordPreview": {"impactSeconds": SWORD_HIT, "tiltFromVerticalDegrees": TILT_DEGREES,
                              "fieldStartSeconds": SWORD_PLANTED, "fieldRadiusMeters": FIELD_RADIUS_CM / 100.,
                              "fieldSweepSeconds": FIELD_SWEEP_SECONDS} if LIGHT_SWORD in previews else None,
        "tamingPreview": {"castSeconds": TAMING_CAST, "progressVisible": False} if taming else None,
        "icePackMaterials": bool(sphere_material and shards_material),
    }, ensure_ascii=False, indent=2), encoding="utf-8")
    capture = "--capture" in sys.argv or "-CelestCaptureHealerReview" in u.SystemLibrary.get_command_line()
    samples = {
        FROST_SHOWER: [("frost-shower-storm", 1.1), ("frost-shower-gust", 2.5)],
        PERMAFROST: [("permafrost-flakes-start", .13), ("permafrost-flakes-fall", .33),
                     ("permafrost-flakes-fade", .61)],
        ASSIMILATION: [("assimilation-mana-blue", .58)],
        ICE_LANCE: [("ice-lance-frost-start", .19), ("ice-lance-frost-branches", .48), ("ice-lance-frost-sheet", 1.18), ("ice-lance-phase1", 1.), ("ice-lance-phase2", 1.5), ("ice-lance-final", 2.)],
        ICE_VINES: [("ice-vines-rise", .23), ("ice-vines-hold", .9), ("ice-vines-break", VINES_BREAK + .17)],
        ENERGY_STRIKE: [("energy-strike-flight", .36), ("energy-strike-hit", ENERGY_HIT + .050),
                        ("energy-strike-crit", CRIT_START + ENERGY_HIT + .050)],
        LIGHT_SWORD: [("light-sword-tip", .25), ("light-sword-flight", .48), ("light-sword-impact", SWORD_HIT + .025),
                      ("light-sword-field-wave", SWORD_PLANTED + .36), ("light-sword-field", 2.15),
                      ("light-sword-gold-detail", 2.15), ("light-sword-guard-detail", 2.15)],
        WATER_SPHERE: [("water-sphere-gather", .18), ("water-sphere-freeze", .45), ("water-sphere-flight", .69),
                       ("water-sphere-contact", IMPACT_TIME - .015), ("water-sphere-break", IMPACT_TIME + .035),
                       ("water-sphere-impact", IMPACT_TIME + .11)],
    }.get(focus, [("healer-stations", .85)])

    def animate(_delta):
        nonlocal next_frame, capture_until, pending_capture, written_capture
        if editor.get_editor_world() != world:
            u.unregister_slate_post_tick_callback(handle)
            return
        elapsed = time.monotonic() - started
        if written_capture:
            path, previous_write = written_capture
            if elapsed < capture_until and (not path.exists() or path.stat().st_mtime_ns == previous_write):
                return
            written_capture = None
            capture_until = 0.0
        if pending_capture and elapsed >= capture_until:
            path = report / f"{pending_capture}.png"
            written_capture = path, path.stat().st_mtime_ns if path.exists() else None
            u.AutomationLibrary.take_high_res_screenshot(1440, 900, str(path))
            capture_until = elapsed + 3.0
            pending_capture = None
            return
        if elapsed < max(next_frame, capture_until):
            return
        next_frame = elapsed + 1 / 30
        view, _ = editor.get_level_viewport_camera_info()
        facing = u.MathLibrary.find_look_at_rotation(u.Vector(), view - center)
        for title in labels:
            title.set_actor_rotation(facing, False)
        if focus in ISOLATED_FOCUS:
            if focus in previews:
                preview, duration = previews[focus]
                preview.update(elapsed % (duration + GAP_SECONDS))
        else:
            for preview, duration in previews.values():
                preview.update(elapsed % (duration + GAP_SECONDS))
            for effect, duration in effects:
                healing_age = elapsed % (duration + GAP_SECONDS)
                effect.set_is_temporarily_hidden_in_editor(healing_age >= duration)
                effect.preview_at(min(healing_age, duration), view)
        if snow:
            snow.update(elapsed)
        if taming:
            taming.update(elapsed % TAMING_LOOP, int(elapsed / TAMING_LOOP) % 2 == 0, view)
        if capture and samples and elapsed >= 5:
            if focus in (FROST_SHOWER, PERMAFROST):
                editor.set_level_viewport_camera_info(camera, u.MathLibrary.find_look_at_rotation(camera, center))
            pending_capture, sample = samples.pop(0)
            if pending_capture == "light-sword-guard-detail":
                guard_center = stations[LIGHT_SWORD] + u.Vector(-32, 0, 208)
                guard_camera = guard_center + u.Vector(0, -260, 23)
                editor.set_level_viewport_camera_info(
                    guard_camera, u.MathLibrary.find_look_at_rotation(guard_camera, guard_center))
            elif pending_capture == "light-sword-gold-detail":
                blade_center = stations[LIGHT_SWORD] + u.Vector(-18, 0, 176)
                blade_camera = blade_center + u.Vector(25, -625, 82)
                editor.set_level_viewport_camera_info(
                    blade_camera, u.MathLibrary.find_look_at_rotation(blade_camera, blade_center))
            elif focus == LIGHT_SWORD and sample >= SWORD_PLANTED:
                field_center = stations[LIGHT_SWORD] + u.Vector(40, 0, 75)
                field_camera = field_center + u.Vector(60, -1660, 1480)
                editor.set_level_viewport_camera_info(
                    field_camera, u.MathLibrary.find_look_at_rotation(field_camera, field_center))
            if focus == FROST_SHOWER:
                snow.update(sample)
            else:
                preview, _ = previews[focus or ICE_LANCE]
                preview.update(sample)
                if focus is None:
                    permafrost.update(.33)
                    previews[LIGHT_SWORD][0].update(2.15)
                if taming:
                    taming.update(1.92, True, view)
            capture_until = elapsed + .22

    handle = u.register_slate_post_tick_callback(animate)
    u.log(f"Healer review ready: {len(labels)} stations, {len(effects)} healing loops, {len(previews)} effect previews")


if "--focus-water-sphere" in sys.argv or "-CelestFocusWaterSphere" in u.SystemLibrary.get_command_line():
    make_review(WATER_SPHERE)
elif "--focus-energy-strike" in sys.argv:
    make_review(ENERGY_STRIKE)
elif "--focus-light-sword" in sys.argv:
    make_review(LIGHT_SWORD)
elif "--focus-assimilation" in sys.argv:
    make_review(ASSIMILATION)
elif "--focus-permafrost" in sys.argv or "-CelestFocusPermafrost" in u.SystemLibrary.get_command_line():
    make_review(PERMAFROST)
elif "--focus-frost-shower" in sys.argv or "-CelestFocusFrostShower" in u.SystemLibrary.get_command_line():
    make_review(FROST_SHOWER)
elif "--focus-vines" in sys.argv:
    make_review(ICE_VINES)
else:
    make_review(ICE_LANCE if "--focus-ice" in sys.argv or "-CelestFocusIceLance" in u.SystemLibrary.get_command_line() else None)
