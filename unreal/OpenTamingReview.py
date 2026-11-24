"""Play the two possible taming outcomes against the local RigReview Gray Wolf."""

import json
from math import cos, pi, sin
from pathlib import Path
from random import Random
import sys
import time

import unreal as u

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "unreal"))

from IceVineBindingZones import QUINN_MESH, WOLF_MESH
from TamingReviewMaterials import mote_material, progress_material, ring_material, wolf_material

CAST = 3.
LOOP = 4.9
REPORT = ROOT / "tmp/taming-review"
WOLF_TEXTURED = "/Game/RigReview/Wolf/SKM_Wolf/SkeletalMeshes/SKM_Wolf"
CAMERA = u.Vector(8, -618, 226)
LOOK_AT = u.Vector(0, 0, 102)


def smooth(value):
    t = min(1., max(0., value))
    return t * t * (3. - 2. * t)


def make_card(actors, plane, name, parent, sort_order=0):
    actor = actors.spawn_actor_from_class(u.StaticMeshActor, u.Vector())
    actor.set_actor_label(name)
    plane_component = actor.static_mesh_component
    plane_component.set_mobility(u.ComponentMobility.MOVABLE)
    plane_component.set_static_mesh(plane)
    plane_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    plane_component.set_cast_shadow(False)
    plane_component.set_editor_property("translucency_sort_priority", sort_order)
    instance = u.MaterialLibrary.create_dynamic_material_instance(actor, parent)
    plane_component.set_material(0, instance)
    return actor, instance


def place(actor, location, rotation, width, height):
    actor.set_actor_location(location, False, False)
    actor.set_actor_rotation(rotation, False)
    actor.set_actor_scale3d(u.Vector(width / 100, height / 100, 1))


def card_rotation(location, camera):
    return u.MathLibrary.make_rot_from_zx(camera - location, u.Vector(-1, 0, 0))


class Subject:
    def __init__(self, actors, name, asset, animation, origin, yaw):
        self.actor = actors.spawn_actor_from_class(u.SkeletalMeshActor, origin, u.Rotator(yaw=yaw))
        self.actor.set_actor_label(name)
        self.actor.set_actor_location(origin, False, False)
        self.actor.set_actor_rotation(u.Rotator(yaw=yaw), False)
        self.mesh = self.actor.skeletal_mesh_component
        self.animation = u.load_asset(animation)
        assert self.animation
        self.mesh.set_skeletal_mesh_asset(u.load_asset(asset))
        self.mesh.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        self.mesh.override_animation_data(self.animation, False, False, 0, 1)
        self.mesh.set_update_animation_in_editor(True)
        self.pose(.35)
        center, extent = self.actor.get_actor_bounds(False)
        self.scale = 1.
        if asset == WOLF_MESH:
            self.scale = 163. / (2. * max(extent.x, extent.y))
            self.actor.set_actor_scale3d(u.Vector(1, 1, 1) * self.scale)
            source = u.load_asset(WOLF_TEXTURED)
            assert source
            self.mesh.set_material(0, source.get_editor_property("materials")[0].get_editor_property("material_interface"))
        self.location = origin + (origin - center) * self.scale + u.Vector(0, 0, extent.z * self.scale - 6)
        self.actor.set_actor_location(self.location, False, False)

    def pose(self, time_seconds):
        u.CelestBreathingEditorLibrary.preview_animation_pose(
            self.mesh, self.animation, min(self.animation.get_play_length() - .001, time_seconds))


class Review:
    def __init__(self, actors, origin, show_progress=False):
        self.origin = origin
        plane = u.load_asset("/Engine/BasicShapes/Plane")
        self.caster = Subject(actors, "Zähmen – Figur", QUINN_MESH,
                              "/Game/Combat/Animations/Prototypes/A_WindPalmPush_Draft", origin + u.Vector(152, 5, 0), 12)
        self.wolf = Subject(actors, "Zähmen – Grauwolf", WOLF_MESH, WOLF_MESH + "_Anim", origin + u.Vector(-144, 28, 0), -69)
        self.ring, self.ring_style = make_card(actors, plane, "Zähmen – Bodenkreis", ring_material())
        self.progress = None
        if show_progress:
            self.progress, self.progress_style = make_card(actors, plane, "Zähmen – Pfote und Fortschritt", progress_material(), 8)
            self.title = actors.spawn_actor_from_class(u.TextRenderActor, u.Vector())
            self.title.set_actor_label("Zähmen – Versuch und Ausgang")
            self.title.text_render.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
            self.title.text_render.set_world_size(13.5)
            self.title.text_render.set_text_material(u.load_asset("/Engine/EngineMaterials/DefaultTextMaterialTranslucent"))
        self.wolf_glow = u.MaterialLibrary.create_dynamic_material_instance(self.wolf.actor, wolf_material())
        self.wolf_glow.set_scalar_parameter_value("BodyScale", self.wolf.scale)
        self.wolf_slots = [self.wolf.mesh.get_material(i) for i in range(self.wolf.mesh.get_num_materials())]
        self.releasing = None
        self.last_text = None
        mote = mote_material()
        self.stone, _ = make_card(actors, plane, "Zähmen – Licht am Bindungsstein", mote, 2)
        rng = Random(133)
        self.motes = []
        for index in range(40):
            actor, _ = make_card(actors, plane, f"Zähmen – Lichtpartikel {index + 1}", mote, 1)
            self.motes.append((actor, rng.random() * 2 * pi, rng.uniform(-1, 1), rng.uniform(-1, 1), rng.random()))

    def update(self, age, success, camera):
        result = max(0., age - CAST)
        channel = age < CAST
        outcome = 0 if channel else 1 if success else 2
        progress = min(1., age / CAST)
        activity = 1. if channel else 1. - smooth(result / .32)
        bound_time = min(age, CAST)
        bound_offset = u.Vector(6. * sin(bound_time * 2.1) * smooth(bound_time / .52),
                                3. * sin(bound_time * 1.65), 0)
        lunge = 43. * smooth((result - .24) / .68) if outcome == 2 else 0.
        wolf_offset = bound_offset + u.Vector(lunge, 0, 0)
        self.wolf.actor.set_actor_location(self.wolf.location + wolf_offset, False, False)
        self.wolf.actor.set_actor_rotation(u.Rotator(yaw=-69 + 4. * sin(bound_time * 2.1)), False)
        self.wolf.pose(.42 + .055 * sin(bound_time * 2.7) + (.55 * result if outcome == 2 else 0.))
        self.caster.pose(.27 + .09 * smooth(age / .48) - .17 * smooth((result - .25) / .55))

        ring_origin = self.origin + u.Vector(-144, 28, .55) + bound_offset
        place(self.ring, ring_origin, u.Rotator(), 258, 258)
        self.ring.set_is_temporarily_hidden_in_editor(result >= .78)
        for parameter, value in (("Clock", age), ("Progress", progress), ("Outcome", outcome), ("ResultAge", result)):
            self.ring_style.set_scalar_parameter_value(parameter, value)

        if self.progress:
            indicator = self.origin + u.Vector(-144, 28, 133) + wolf_offset
            self.update_indicator(indicator, camera, progress, outcome, result)

        releasing = outcome == 1
        if releasing != self.releasing:
            self.wolf.mesh.set_overlay_material(None if releasing else self.wolf_glow)
            for index, slot in enumerate(self.wolf_slots):
                self.wolf.mesh.set_material(index, self.wolf_glow if releasing else slot)
            self.releasing = releasing
        self.wolf.actor.set_is_temporarily_hidden_in_editor(releasing and result >= .60)
        visibility = smooth(age / .35) * (1. - smooth((result - .39) / .21)) if releasing else smooth(age / .35) * activity
        for parameter, value in (("Clock", age), ("Dissolve", result), ("Releasing", float(releasing)), ("Visibility", visibility)):
            self.wolf_glow.set_scalar_parameter_value(parameter, value)

        hand = min((self.caster.mesh.get_socket_location(f"hand_{side}") for side in ("l", "r")), key=lambda point: point.x)
        hand += u.Vector(-5, -5, 1)
        self.stone.set_is_temporarily_hidden_in_editor(result > .94)
        pulse = 1. - smooth(abs(result - .66) / .16) if releasing else 0.
        stone_size = (10. + 11. * pulse) * (.4 + .6 * smooth(age / .22))
        place(self.stone, hand, card_rotation(hand, camera), stone_size, stone_size)

        for index, (actor, angle, lateral, height, seed) in enumerate(self.motes):
            visible = False
            center = ring_origin + u.Vector(0, 0, 49)
            if channel and index < 20:
                orbit = angle + age * (1.1 + seed * .9)
                location = center + u.Vector(66 * cos(orbit), 44 * sin(orbit), height * 32 + 13 * sin(orbit))
                size = (2.2 + seed * 3.7) * smooth(age / .3) * (.62 + .38 * sin(orbit * 1.5) ** 2)
                visible = True
            elif channel and index < 29:
                travel = (seed + age * .67) % 1.
                arc = sin(pi * travel)
                location = hand * (1 - travel) + (center + u.Vector(23, 0, 16)) * travel
                location += u.Vector(0, 11 * arc * lateral, 12 * arc * height)
                size = (2.9 + seed * 2.9) * arc * smooth(age / .32)
                visible = True
            elif releasing:
                flight = (result - seed * .17) / .69
                if 0 <= flight <= 1:
                    start = center + u.Vector(69 * lateral, 29 * cos(angle), 34 * height)
                    draw = smooth(flight)
                    arc = sin(pi * flight)
                    location = start * (1 - draw) + hand * draw + u.Vector(0, -47 * arc * seed, arc * (29 + 51 * seed))
                    size = (3 + seed * 7) * (1. - .77 * draw)
                    visible = True
            elif outcome == 2 and index < 27 and result < .62:
                radius = 93 + (33 + 39 * seed) * result
                location = ring_origin + u.Vector(radius * cos(angle), radius * sin(angle), 3 + result * (15 + 26 * seed))
                size = (4 + seed * 5) * (1. - smooth(result / .62))
                visible = True
            actor.set_is_temporarily_hidden_in_editor(not visible)
            if visible:
                place(actor, location, card_rotation(location, camera), size * (1.3 if channel else 1.8), size)

    def update_indicator(self, indicator, camera, progress, outcome, result):
        place(self.progress, indicator, card_rotation(indicator, camera), 143, 21)
        self.progress_style.set_scalar_parameter_value("Progress", progress)
        self.progress_style.set_scalar_parameter_value("Visibility", 1. - smooth(result / .42))
        text = f"Zähmen  ·  {int(progress * 100)} %" if not outcome else "Gebunden" if outcome == 1 else "Zähmung fehlgeschlagen"
        text_position = indicator + u.Vector(0, 0, 17)
        self.title.set_actor_location(text_position, False, False)
        self.title.set_actor_rotation(u.MathLibrary.find_look_at_rotation(text_position, camera), False)
        self.title.set_is_temporarily_hidden_in_editor(result > 1.22)
        if text != self.last_text:
            self.title.text_render.set_text(text)
            self.title.text_render.set_text_render_color(u.Color(229, 202, 190, 255) if outcome == 2 else u.Color(174, 223, 242, 255))
            self.last_text = text


def open_review():
    assert Path(u.Paths.project_dir()).name == "FrontendApiHost"
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert not editor.get_game_world()
    world = u.EditorLoadingAndSavingUtils.new_blank_map(False)
    floor = actors.spawn_actor_from_class(u.StaticMeshActor, u.Vector(0, 60, -6))
    floor.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Cube"))
    floor.set_actor_scale3d(u.Vector(21, 17, .12))
    for yaw, pitch, power in ((-46, -49, 4.5), (134, -34, 2.8)):
        light = actors.spawn_actor_from_class(u.DirectionalLight, u.Vector(0, 0, 400))
        light.set_actor_rotation(u.Rotator(yaw=yaw, pitch=pitch), False)
        light.light_component.set_mobility(u.ComponentMobility.MOVABLE)
        light.light_component.set_editor_property("intensity", power)
        light.light_component.set_editor_property("forward_shading_priority", int(yaw < 0))
        light.light_component.set_editor_property("cast_shadows", yaw < 0)
    show_progress = "--show-progress" in sys.argv
    review = Review(actors, u.Vector(), show_progress)
    activate_view = u.MathLibrary.find_look_at_rotation(CAMERA, LOOK_AT)
    editor.set_level_viewport_camera_info(CAMERA, activate_view)
    viewport = levels.get_active_viewport_config_key()
    levels.editor_set_game_view(True, viewport)
    levels.set_level_viewport_fov(55, viewport)
    for command in ("r.EyeAdaptationQuality 0", "r.MotionBlurQuality 0", "ShowFlag.Grid 0"):
        u.SystemLibrary.execute_console_command(world, command)
    actors.clear_actor_selection_set()
    REPORT.mkdir(parents=True, exist_ok=True)
    (REPORT / "scene.json").write_text(json.dumps({"castSeconds": CAST, "outcomes": ["success", "fail"],
        "target": review.wolf.actor.get_actor_label(), "progressMeaning": "cast time"}, indent=2), encoding="utf-8")
    started = time.monotonic()
    next_update = 0.
    samples = [("channel", 1.92, True), ("success-flash", 3.09, True), ("success-stone", 3.50, True), ("fail", 3.29, False)]
    pending = None

    def tick(_delta):
        nonlocal next_update, pending
        if editor.get_editor_world() != world:
            u.unregister_slate_post_tick_callback(handle)
            return
        elapsed = time.monotonic() - started
        if elapsed < next_update:
            return
        if pending:
            u.AutomationLibrary.take_high_res_screenshot(1440, 900, str(REPORT / f"{pending}.png"))
            pending = None
            next_update = elapsed + .7
        elif elapsed > 7 and samples:
            pending, age, success = samples.pop(0)
            editor.set_level_viewport_camera_info(CAMERA, activate_view)
            review.update(age, success, CAMERA)
            next_update = elapsed + .21
        else:
            review.update(elapsed % LOOP, int(elapsed / LOOP) % 2 == 0, CAMERA)
            next_update = elapsed + 1. / 30

    handle = u.register_slate_post_tick_callback(tick)
    u.log("Taming review ready: 3-second progress, success dissolve, and failed ring break.")


if __name__ == "__main__":
    open_review()
