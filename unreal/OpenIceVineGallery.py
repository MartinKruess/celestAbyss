"""Open the isolated Ice Vines V3 comparison in the Unreal Editor."""

import json
from pathlib import Path
from random import Random
import sys
import time

import unreal as u

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "unreal"))
from BuildIceVineSurface import MATERIAL_PATH
from IceVineGalleryShape import draw_gallery_vine as draw_vine
from IceVineBindingZones import GOLEM_MESH, PROFILES, QUINN_MESH, WOLF_MESH
from OpenIceVineBindingPrototype import (
    BIND, CAST_START, GROWTH, HOLD, INTERRUPT, LIMIT, LOOP,
    MOTION, RELEASE, SPAWN, STOP_POSE, UP, VINE_COUNT, find_ground,
    path_length, plan_vines, sample_path, visible_path, zone_frame,
)

STAGED_PROJECT = ROOT / "tmp/ice-lance-v2/native/FrontendApiHost"
LEVEL = "/Game/Combat/Previews/L_IceVineGallery"
REPORT = ROOT / "tmp/ice-vine-binding"
GOLEM_SCALE = 1.55
WOLF_MATERIAL_MESH = "/Game/RigReview/Wolf/SKM_Wolf/SkeletalMeshes/SKM_Wolf"


def whip_path(anchor, target, outward, swing):
    # Wind back during emergence, then swing the bend forward before the tip lands.
    root = anchor + UP * 5
    reach = (target - root).length()
    high = root + UP * min(115, reach * .85) + outward * (48 * (1.0 - swing))
    sweep = target + UP * (42 * (1.0 - swing)) + outward * (59 - swing * 84)
    points = [anchor, anchor + UP * 2.5, root]
    for index in range(1, 25):
        t = index / 24
        s = 1 - t
        points.append(root * s**3 + high * (3 * s*s*t) + sweep * (3 * s*t*t) + target * t**3)
    return points


class Station:
    def __init__(self, world, actors, existing, name, origin, yaw, package, clip_path, stop_pose, zone_scale, ice, camera):
        self.world = world
        self.name = name
        self.origin = origin
        self.zone_scale = zone_scale
        self.stop_pose = stop_pose
        self.zones = PROFILES[package]
        figure, self.clip = u.load_asset(package), u.load_asset(clip_path)
        assert figure and self.clip, (package, clip_path)
        assert self.clip.get_skeleton() == figure.get_editor_property("skeleton")
        self.target = existing.get(name)
        self.created = self.target is None
        if self.created:
            self.target = actors.spawn_actor_from_class(u.SkeletalMeshActor, origin, u.Rotator(yaw=yaw))
            self.target.set_actor_label(name)
        self.body = self.target.skeletal_mesh_component
        if self.created:
            self.body.set_skeletal_mesh_asset(figure)
            self.body.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            if package == WOLF_MESH:
                center, extent = self.target.get_actor_bounds(False)
                factor = 122 / (2 * max(extent.x, extent.y))
                self.target.set_actor_scale3d(u.Vector(factor, factor, factor))
                self.target.set_actor_location(origin + u.Vector(-center.x, -center.y, extent.z - center.z) * factor,
                                               False, False)
                source = u.load_asset(WOLF_MATERIAL_MESH)
                if source:
                    material = source.get_editor_property("materials")[0].get_editor_property("material_interface")
                    self.body.set_material(0, material)
            else:
                self.target.set_actor_scale3d(u.Vector(1, 1, 1) * zone_scale)
            self.body.override_animation_data(self.clip, True, False, 0., 1.)
        self.body.set_update_animation_in_editor(True)
        assert self.body.get_skeletal_mesh_asset() == figure
        assert all(self.body.does_socket_exist(bone)
                   for zone in self.zones for bone in (zone.start_bone, zone.end_bone))
        self.vines = []
        for index in range(VINE_COUNT):
            vine = self.spawn(actors, u.DynamicMeshActor, f"{name} – Eisranke {index + 1}", u.Vector())
            component = vine.get_component_by_class(u.DynamicMeshComponent)
            component.set_material(0, ice)
            component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            self.vines.append((vine, component.get_dynamic_mesh()))
        height = 320 if package == GOLEM_MESH else 205 if package == QUINN_MESH else 152
        title_pos = origin + UP * height
        self.title = self.spawn(actors, u.TextRenderActor, f"{name} – Status", title_pos)
        self.title.set_actor_rotation(u.MathLibrary.find_look_at_rotation(title_pos, camera), False)
        self.title.text_render.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
        self.title.text_render.set_world_size(24)
        self.title.text_render.set_text(name)
        self.cycle = -1
        self.plan = []
        self.whips = []
        self.report = {}

    @staticmethod
    def spawn(actors, cls, name, point):
        actor = actors.spawn_actor_from_class(cls, point, transient=True)
        assert actor, name
        actor.set_actor_label(name)
        return actor

    def pose_at(self, age):
        progress = max(0.0, min(1.0, (age - .20) / (INTERRUPT - .20)))
        recovery = max(0.0, min(1.0, (age - INTERRUPT - HOLD) / RELEASE))
        return self.stop_pose * progress * (1 - recovery)

    def resolve(self, cycle):
        u.CelestBreathingEditorLibrary.preview_animation_pose(self.body, self.clip, self.pose_at(SPAWN))
        self.plan = plan_vines(self.world, self.body, self.target, self.zones, Random(431 + cycle),
                               zone_scale=self.zone_scale)
        self.whips = []
        used = [anchor for _, anchor, _, _ in self.plan]
        center = self.origin
        for x, y in ((-94, -52), (94, -52), (0, 103), (-115, 25), (115, 25)):
            if len(self.plan) + len(self.whips) == VINE_COUNT:
                break
            outward = u.Vector(x, y, 0)
            position = find_ground(self.world, self.target, center + outward + UP * 58)
            if position is None or any((position - other).length() < 33 for other in used):
                continue
            used.append(position)
            self.whips.append((position, outward * (1 / outward.length())))
        self.report = {"zones": [zone.name for zone, *_ in self.plan], "whips": len(self.whips),
                       "maximumVisibleCm": 0.0, "fullCoilsDuringHold": True}

    def update(self, age, cycle):
        if cycle != self.cycle:
            self.cycle = cycle
            self.plan = []
            self.whips = []
            self.report = {}
        if age >= SPAWN and not self.report:
            self.resolve(cycle)
        u.CelestBreathingEditorLibrary.preview_animation_pose(self.body, self.clip, self.pose_at(age))
        release = max(0.0, min(1.0, (age - INTERRUPT - HOLD) / RELEASE))
        vine_age = max(0.0, age - SPAWN)
        for index, (vine, mesh) in enumerate(self.vines):
            visible = []
            coiled = index < len(self.plan)
            if coiled and release < 1:
                zone, anchor, direction, _ = self.plan[index]
                points = sample_path(self.body, zone, anchor, direction, vine_age * (3.7 + index * .27),
                                     zone_scale=self.zone_scale)
                distance = path_length(points)
                length = min(LIMIT, distance)
                delay = index * .045
                rise = max(0.0, min(1.0, (vine_age - delay) / GROWTH))
                wrap = max(0.0, min(1.0, (vine_age - delay - GROWTH) / (BIND - delay)))
                visible = visible_path(points, min(length, (50 * rise + max(0, length - 50) * wrap) * (1 - release)))
                base, axis = zone_frame(self.body, zone)
                if INTERRUPT <= age < INTERRUPT + HOLD:
                    self.report["fullCoilsDuringHold"] &= distance <= LIMIT
            elif len(self.plan) <= index < len(self.plan) + len(self.whips) and SPAWN <= age < INTERRUPT + .40:
                anchor, direction = self.whips[index - len(self.plan)]
                base, axis = self.origin + UP * min(120, 78 * self.zone_scale), UP
                swing = max(0.0, min(1.0, (vine_age - GROWTH) / BIND))
                points = whip_path(anchor, base, direction, swing)
                fade = 1 - max(0.0, min(1.0, (age - INTERRUPT) / .40))
                length = min(LIMIT, path_length(points))
                extension = min(length, 150) * min(1.0, vine_age / GROWTH)
                extension += max(0, length - 150) * swing
                visible = visible_path(points, extension * fade)
            vine.set_is_temporarily_hidden_in_editor(len(visible) < 2)
            if len(visible) > 1:
                draw_vine(mesh, visible, base, axis, direction, coiled)
                self.report["maximumVisibleCm"] = max(self.report["maximumVisibleCm"],
                                                      round(path_length(visible), 1))
        caption = self.name
        if SPAWN <= age < INTERRUPT + HOLD and self.report:
            caption += f" · {len(self.plan)} Wicklungen"
            if self.whips and age < INTERRUPT + .40:
                caption += f" + {len(self.whips)} Hieb"
        elif CAST_START <= age < SPAWN:
            caption += " · Zauber"
        self.title.text_render.set_text(caption)


def open_gallery():
    assert Path(u.Paths.project_dir()).resolve() == STAGED_PROJECT.resolve()
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert not editor.get_game_world()
    if u.EditorAssetLibrary.does_asset_exist(LEVEL):
        assert levels.load_level(LEVEL)
    else:
        assert levels.new_level(LEVEL)
        platform = actors.spawn_actor_from_class(u.StaticMeshActor, u.Vector(0, 0, -11))
        platform.set_actor_label("Kollisionsboden")
        platform.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Cube"))
        platform.static_mesh_component.set_collision_profile_name("BlockAll")
        platform.set_actor_scale3d(u.Vector(22, 14, .22))
        for yaw, pitch, intensity in ((48, -49, 3.2), (-75, -30, 2.4)):
            light = actors.spawn_actor_from_class(u.DirectionalLight, u.Vector(0, 0, 510))
            light.set_actor_rotation(u.Rotator(yaw=yaw, pitch=pitch), False)
            light.light_component.set_editor_property("intensity", intensity)
            light.light_component.set_editor_property("forward_shading_priority", int(yaw > 0))
            light.light_component.set_editor_property("cast_shadows", yaw > 0)
        assert levels.save_current_level()
    world = editor.get_editor_world()
    for light in actors.get_all_level_actors():
        if isinstance(light, u.DirectionalLight):
            light.light_component.set_mobility(u.ComponentMobility.MOVABLE)
    ice = u.load_asset(MATERIAL_PATH)
    assert ice
    camera = u.Vector(60, -1050, 370)
    existing = {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()
                if isinstance(actor, u.SkeletalMeshActor)}
    stations = [
        Station(world, actors, existing, "Quinn", u.Vector(-350, 0, 0), -105, QUINN_MESH, MOTION, STOP_POSE, 1, ice, camera),
        Station(world, actors, existing, "Steingolem", u.Vector(0, 20, 0), 155, GOLEM_MESH,
                "/Game/StoneGolem/Animations/AS_StoneGolem_attack1", .64, GOLEM_SCALE, ice, camera),
        Station(world, actors, existing, "Grauwolf", u.Vector(350, 0, 0), -90, WOLF_MESH, WOLF_MESH + "_Anim",
                .46, 1, ice, camera),
    ]
    if any(station.created for station in stations):
        assert levels.save_current_level()
    editor.set_level_viewport_camera_info(camera, u.MathLibrary.find_look_at_rotation(camera, u.Vector(0, 20, 160)))
    viewport = levels.get_active_viewport_config_key()
    levels.editor_set_game_view(True, viewport)
    levels.set_level_viewport_fov(53, viewport)
    for command in ("r.MotionBlurQuality 0", "r.EyeAdaptationQuality 0", "ShowFlag.Grid 0"):
        u.SystemLibrary.execute_console_command(world, command)
    actors.clear_actor_selection_set()
    REPORT.mkdir(parents=True, exist_ok=True)
    start = time.monotonic()
    next_frame = 0.0
    captures = [("gallery-wickeln", INTERRUPT - .25), ("gallery-peitsche", INTERRUPT + .05),
                ("gallery-halten", INTERRUPT + .65)]
    history = {}

    def tick(_dt):
        nonlocal next_frame
        if editor.get_editor_world() != world:
            u.unregister_slate_post_tick_callback(handle)
            return
        elapsed = time.monotonic() - start
        if elapsed < next_frame:
            return
        next_frame = elapsed + 1 / 30
        age = elapsed % LOOP
        cycle = int(elapsed / LOOP)
        snapshot = captures[0] if captures and cycle >= 1 and captures[0][1] <= age < captures[0][1] + .17 else None
        if snapshot:
            age = snapshot[1]
        for station in stations:
            station.update(age, cycle)
        if age >= LOOP - .25 and cycle not in history and cycle < 8:
            history[cycle] = {station.name: station.report for station in stations}
            (REPORT / "gallery-v3.json").write_text(json.dumps(history, ensure_ascii=False, indent=2),
                                                    encoding="utf-8")
        if snapshot:
            next_frame = elapsed + .24
            u.AutomationLibrary.take_high_res_screenshot(1600, 900, str(REPORT / f"{snapshot[0]}.png"))
            captures.pop(0)

    handle = u.register_slate_post_tick_callback(tick)
    u.log("Ice Vines V3 gallery ready: Quinn, Stone Golem, Gray Wolf")


if __name__ == "__main__":
    open_gallery()
