"""Preview three coordinated ice vines interrupting an existing attack in Unreal."""

import json
from math import acos, cos, degrees, pi, sin
from pathlib import Path
import sys
import time

import unreal as u

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "unreal"))
from IceVinesPreview import ICE_DIR, MATERIAL_NAME, tube
from IceVineBindingZones import PROFILES, QUINN_MESH


LEVEL = "/Game/Combat/Previews/L_IceVineBindingPrototype"
MOTION = "/Game/Combat/Animations/Shield/A_Knight_019_Ruestungsbrecher_Quinn"
LIMIT = 300.0
VINE_COUNT = 3
ATTACK_START = .20
CAST_START = .44
CAST_TIME = .50
SPAWN = CAST_START + CAST_TIME
GROWTH = .5
BIND = .42
INTERRUPT = SPAWN + GROWTH + BIND
HOLD = 3.0
RELEASE = .35
LOOP = INTERRUPT + HOLD + RELEASE + .7
# The first authored contact of Rüstungsbrecher is at source frame 42 / 60 fps.
ATTACK_CONTACT = 42 / 60
STOP_POSE = 34 / 60
VINE_RADIUS = 4.2
ARMOR_CLEARANCE = 1.5
GROUND_ANCHOR = 5.0
APPROACH_STEPS = 20
COIL_ENTRY = 2 + APPROACH_STEPS
COIL_ANGLE = 2.15 * pi
UP = u.Vector(0, 0, 1)
def dot(a, b):
    return a.x * b.x + a.y * b.y + a.z * b.z


def cross(a, b):
    return u.Vector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x)


def unit(vector):
    return vector * (1.0 / max(1e-6, vector.length()))


def zone_frame(body, zone):
    bottom = body.get_socket_location(zone.start_bone)
    axis = body.get_socket_location(zone.end_bone) - bottom
    return bottom + axis * zone.start_fraction, unit(axis)


def sample_path(body, zone, anchor, entry_hint, motion=0.0, zone_scale=1.0):
    base, axis = zone_frame(body, zone)
    radius = zone.radius * zone_scale + ARMOR_CLEARANCE + VINE_RADIUS
    height = zone.length * zone_scale
    projected = entry_hint - axis * dot(entry_hint, axis)
    outward = unit(projected if projected.length() > .1 else cross(axis, UP))
    around = cross(axis, outward)
    coil_sway = .12 * sin(motion * .82)
    outward = outward * cos(coil_sway) + around * sin(coil_sway)
    around = cross(axis, outward)
    entry = base + outward * radius
    root = anchor + UP * GROUND_ANCHOR
    reach = (entry - root).length()
    start_control = root + UP * max(12, min(61, reach * .38))
    coil_tangent = unit(around * (radius * COIL_ANGLE) + axis * height)
    end_control = entry - coil_tangent * max(9, min(radius * 1.65, reach * .22))
    sway = entry_hint * (7.0 * sin(motion)) + cross(UP, entry_hint) * (4.0 * sin(motion * .73))
    points = [anchor, anchor + UP * (GROUND_ANCHOR / 2), root]
    # Displacement and slope both reach zero at the root and at the coil.
    # The same free section bends as the target moves, including during growth.
    for i in range(1, APPROACH_STEPS + 1):
        t = (1 - cos(pi * i / APPROACH_STEPS)) * .5
        s = 1 - t
        points.append(root * s**3 + start_control * (3 * s*s*t) +
                      end_control * (3 * s*t*t) + entry * t**3 + sway * (16 * t*t*s*s))
    for i in range(1, 25):
        portion = i / 24
        turn = COIL_ANGLE * portion
        points.append(base + axis * (height * portion) +
                      (outward * cos(turn) + around * sin(turn)) * radius)
    return points


def path_length(points):
    return sum((b - a).length() for a, b in zip(points, points[1:]))


def visible_path(points, wanted):
    shown = [points[0]]
    for start, end in zip(points, points[1:]):
        length = (end - start).length()
        if length <= 1e-4:
            continue
        if wanted < length:
            if wanted > .02:
                shown.append(start + (end - start) * (wanted / length))
            break
        shown.append(end)
        wanted -= length
    return shown


def find_ground(world, target, beside_zone):
    start = beside_zone + UP * 18
    finish = beside_zone - UP * (LIMIT + 18)
    result = u.SystemLibrary.line_trace_single(
        world, start, finish, u.TraceTypeQuery.TRACE_TYPE_QUERY1, False,
        [target], u.DrawDebugTrace.NONE, True)
    if result is None:
        return None
    hit = result.to_dict()
    if not hit["initial_overlap"] and hit["impact_normal"].z >= .72:
        return hit["impact_point"]
    return None


def plan_vines(world, body, target, zones, rng=None, zone_scale=1.0):
    candidates = []
    forward = target.get_actor_forward_vector()
    right = target.get_actor_right_vector()
    for zone in zones:
        if not all(body.does_socket_exist(bone) for bone in (zone.start_bone, zone.end_bone)):
            continue
        base, _ = zone_frame(body, zone)
        preferred = forward * zone.outward_forward + right * zone.outward_right
        outward = unit(u.Vector(preferred.x, preferred.y, 0))
        beside_zone = base + outward * (44 + zone.radius * zone_scale)
        tangent = cross(UP, outward)
        for shift in (0, -30, 30, -60, 60):
            anchor = find_ground(world, target, beside_zone + tangent * shift)
            if anchor is None:
                continue
            length = path_length(sample_path(body, zone, anchor, outward, zone_scale=zone_scale))
            if length <= LIMIT:
                candidates.append((length + abs(shift) * .22, zone, anchor, outward, length))
    ordered = sorted(candidates, key=lambda entry: entry[0])
    if rng is None:
        chosen = []
        for _, zone, anchor, direction, length in ordered:
            if any(other == zone or (position - anchor).length() < 33 for other, position, _, _ in chosen):
                continue
            chosen.append((zone, anchor, direction, length))
            if len(chosen) == VINE_COUNT:
                break
        return chosen

    grouped = {}
    for _, zone, anchor, direction, length in ordered:
        grouped.setdefault(zone, []).append((zone, anchor, direction, length))
    groups = list(grouped.values())
    rng.shuffle(groups)

    def resolve(index, remaining, selected):
        if not remaining:
            return selected
        if len(groups) - index < remaining:
            return None
        for option in groups[index]:
            if all((option[1] - other[1]).length() >= 33 for other in selected):
                plan = resolve(index + 1, remaining - 1, selected + [option])
                if plan is not None:
                    return plan
        return resolve(index + 1, remaining, selected)

    for count in range(min(VINE_COUNT, len(groups)), 0, -1):
        plan = resolve(0, count, [])
        if plan is not None:
            return plan
    return []


def attack_pose(age):
    progress = (age - ATTACK_START) / (INTERRUPT - ATTACK_START)
    return STOP_POSE * max(0.0, min(1.0, progress))


def draw_vine(mesh, points, base, axis, entry_hint, coiled=True):
    vertices, colors, faces = [], [], []
    # The diameter stays constant along the visible stem and coil while the tip tapers.
    widths = []
    distance_from_tip = 0.0
    for a, b in reversed(list(zip(points, points[1:]))):
        distance_from_tip += (b - a).length()
        widths.append(min(VINE_RADIUS, 1.6 + distance_from_tip * .32))
    tube(vertices, colors, faces, [p.to_tuple() for p in points], list(reversed(widths)), frame_hint=entry_hint)
    # The thorns grow out of the ice as the next section becomes visible.
    # On the coil they point away from the body, even when the limb rotates.
    for i, size in ((5, 11), (10, 10), (16, 8), (24, 7), (29, 5), (35, 4)):
        if i + 2 >= len(points):
            continue
        point = points[i]
        tangent = unit(points[i + 1] - points[i - 1])
        radial = point - base
        direction = unit(radial - axis * dot(radial, axis)) if coiled and i > COIL_ENTRY else entry_hint
        bend = point + direction * (size * .55) + tangent * 2
        tip = point + direction * size + tangent * 5
        tube(vertices, colors, faces, [p.to_tuple() for p in (point, bend, tip)], [2.8, 1.5])
    buffers = u.GeometryScriptSimpleMeshBuffers()
    buffers.set_editor_property("vertices", [u.Vector(*p) for p in vertices])
    buffers.set_editor_property("triangles", [u.IntVector(a, c, b) for a, b, c in faces])
    buffers.set_editor_property("uv0", [u.Vector2D((x + z * .3) / 150, (y + z * .25) / 150)
                                        for x, y, z in vertices])
    buffers.set_editor_property("vertex_colors", colors)
    mesh.reset()
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh, buffers)
    u.GeometryScript_Normals.set_per_face_normals(mesh)


def open_prototype():
    assert Path(u.Paths.project_dir()).resolve() == (ROOT / "unreal/FrontendApiHost").resolve()
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    assert not editor.get_game_world()
    clip = u.load_asset(MOTION)
    figure = u.load_asset(QUINN_MESH)
    ice = u.load_asset(f"{ICE_DIR}/{MATERIAL_NAME}")
    assert clip and figure and ice

    def spawn(cls, label, location=u.Vector(), transient=False):
        actor = actors.spawn_actor_from_class(cls, location, transient=transient)
        assert actor, label
        actor.set_actor_label(label)
        return actor

    if u.EditorAssetLibrary.does_asset_exist(LEVEL):
        assert levels.load_level(LEVEL)
        target = next(a for a in actors.get_all_level_actors() if a.get_actor_label() == "Wickelziel – Quinn")
    else:
        assert levels.new_level(LEVEL)
        floor = spawn(u.StaticMeshActor, "Testboden")
        floor.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Plane"))
        floor.set_actor_scale3d(u.Vector(16, 16, 1))
        for yaw, strength in ((-34, 2.8), (109, 1.4)):
            light = spawn(u.DirectionalLight, "Testlicht", u.Vector(0, 0, 350))
            light.set_actor_rotation(u.Rotator(pitch=-44, yaw=yaw), False)
            light.light_component.set_editor_property("intensity", strength)
            light.light_component.set_editor_property("forward_shading_priority", 1 if yaw < 0 else 0)
            light.light_component.set_editor_property("cast_shadows", yaw < 0)
        target = spawn(u.SkeletalMeshActor, "Wickelziel – Quinn")
        target.skeletal_mesh_component.set_skeletal_mesh_asset(figure)
        target.skeletal_mesh_component.override_animation_data(clip, True, False, 0., 1.)
        assert levels.save_current_level()

    world = editor.get_editor_world()
    body = target.skeletal_mesh_component
    zones = PROFILES[body.get_skeletal_mesh_asset().get_path_name().split(".")[0]]
    assert clip.get_skeleton() == figure.get_editor_property("skeleton")
    assert all(body.does_socket_exist(bone) for zone in zones for bone in (zone.start_bone, zone.end_bone))
    body.set_update_animation_in_editor(True)
    assert 0 < STOP_POSE < ATTACK_CONTACT < clip.get_play_length()
    vines = []
    for index in range(VINE_COUNT):
        vine = spawn(u.DynamicMeshActor, f"Eisranke {index + 1}", transient=True)
        component = vine.get_component_by_class(u.DynamicMeshComponent)
        component.set_material(0, ice)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        vine.set_is_temporarily_hidden_in_editor(True)
        vines.append((vine, component.get_dynamic_mesh()))

    # The authored Knight fight docks from CelestKnightPose, used only for this preview.
    for name, bone, point, rotation in (
            ("Sword", "hand_r", (-8, 1.9938, -.0954), (-.16950, -.25469, .66190, .68432)),
            ("Shield", "lowerarm_l", (26.3013, -.7230, 1.5031), (-.70863, .10499, .22753, .65958))):
        part = spawn(u.StaticMeshActor, f"Ritter – {name}", transient=True)
        part.static_mesh_component.set_mobility(u.ComponentMobility.MOVABLE)
        part.static_mesh_component.set_static_mesh(u.load_asset(f"/Game/Combat/Weapons/Knight/Prototype/SM_Knight{name}"))
        part.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        snap = u.AttachmentRule.SNAP_TO_TARGET
        assert part.attach_to_component(body, bone, snap, snap, u.AttachmentRule.KEEP_WORLD, False)
        part.set_actor_relative_location(u.Vector(*point), False, False)
        part.set_actor_relative_rotation(u.Quat(*rotation).rotator(), False, False)

    tag = spawn(u.TextRenderActor, "Angriff und Fesselphase", u.Vector(0, 0, 206), transient=True)
    tag.text_render.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
    tag.text_render.set_world_size(17)
    camera = u.Vector(385, 480, 189)
    fill = spawn(u.DirectionalLight, "Fülllicht für Wickelkontakt", transient=True)
    fill.set_actor_rotation(u.MathLibrary.find_look_at_rotation(camera, u.Vector(0, 0, 68)), False)
    fill.light_component.set_editor_property("intensity", 2.2)
    fill.light_component.set_editor_property("cast_shadows", False)
    tag.set_actor_rotation(u.MathLibrary.find_look_at_rotation(tag.get_actor_location(), camera), False)
    editor.set_level_viewport_camera_info(camera, u.MathLibrary.find_look_at_rotation(camera, u.Vector(0, 0, 98)))
    viewport = levels.get_active_viewport_config_key()
    levels.editor_set_game_view(True, viewport)
    levels.set_level_viewport_fov(41, viewport)
    for command in ("r.MotionBlurQuality 0", "r.EyeAdaptationQuality 0", "ShowFlag.Grid 0"):
        u.SystemLibrary.execute_console_command(world, command)
    actors.clear_actor_selection_set()

    report = ROOT / "tmp/ice-vine-binding"
    report.mkdir(parents=True, exist_ok=True)
    start = time.monotonic()
    selected = None
    previous = -1
    next_frame = 0.0
    report_cycle = -1
    captures = [("weich-wachsen", SPAWN + .44), ("weich-wickeln", INTERRUPT - .07),
                ("weich-halten-a", INTERRUPT + .38), ("weich-halten-b", INTERRUPT + 1.43)] if "--capture" in sys.argv else []
    freeze_until = 0.0
    checks = None

    def tick(_delta):
        nonlocal selected, checks, previous, next_frame, freeze_until, report_cycle
        if editor.get_editor_world() != world:
            u.unregister_slate_post_tick_callback(handle)
            return
        elapsed = time.monotonic() - start
        if elapsed < max(next_frame, freeze_until):
            return
        next_frame = elapsed + 1 / 30
        cycle = int(elapsed / LOOP)
        age = elapsed % LOOP
        snapshot = captures[0] if captures and captures[0][1] <= age < captures[0][1] + .15 else None
        if snapshot:
            age = snapshot[1]
        if cycle != previous:
            previous = cycle
            selected = None
            checks = None
        if age >= SPAWN and selected is None:
            u.CelestBreathingEditorLibrary.preview_animation_pose(body, clip, attack_pose(SPAWN))
            selected = plan_vines(world, body, target, zones)
            checks = {
                "holdSeconds": HOLD,
                "fixedGroundCm": GROUND_ANCHOR,
                "sourceAttackContactSeconds": ATTACK_CONTACT,
                "interruptedAtSourceSeconds": STOP_POSE,
                "sustainSamples": 0,
                "sustainPoseMinSeconds": None,
                "sustainPoseMaxSeconds": None,
                "vines": [{"zone": zone.name, "ground": list(anchor.to_tuple()), "plannedCm": round(length, 1),
                           "peakVisibleCm": 0, "heldFullCurve": True,
                           "rootDriftCm": 0, "freeMotionCm": 0, "coilMotionCm": 0, "entryTurnDegrees": 0}
                          for zone, anchor, _, length in selected],
            }
            u.log("Ice Vine attack test plan: " + ", ".join(zone.name for zone, *_ in selected))

        release = max(0.0, min(1.0, (age - INTERRUPT - HOLD) / RELEASE))
        pose = attack_pose(age)
        if release > 0:
            # Recover toward guard instead of resuming the aborted strike.
            pose *= 1 - release
        u.CelestBreathingEditorLibrary.preview_animation_pose(body, clip, pose)

        if age < CAST_START:
            caption = "Rüstungsbrecher · Ausholen"
        elif age < SPAWN:
            caption = "Eisranken · Zauber wird gewirkt"
        elif age < INTERRUPT:
            caption = f"Eisranken · {len(selected)} Wicklungen"
        elif age < INTERRUPT + HOLD:
            caption = f"Angriff unterbrochen · {INTERRUPT + HOLD - age:.1f} s gefesselt".replace(".", ",")
        else:
            caption = "Fessel gelöst"
        tag.text_render.set_text(caption)

        for index, (vine, mesh) in enumerate(vines):
            if not selected or index >= len(selected) or release >= 1:
                vine.set_is_temporarily_hidden_in_editor(True)
                continue
            zone, anchor, direction, _ = selected[index]
            vine_age = max(0.0, age - SPAWN)
            motion = vine_age * (3.7 + index * .27)
            points = sample_path(body, zone, anchor, direction, motion)
            length = path_length(points)
            available = min(LIMIT, length)
            delay = index * .045
            growth = max(0.0, min(1.0, (age - SPAWN - delay) / GROWTH))
            wrap = min(1.0, max(0.0, (age - SPAWN - delay - GROWTH) / (BIND - delay)))
            wanted = (50 * growth + max(0, available - 50) * wrap) * (1 - release)
            visible = visible_path(points, min(available, wanted))
            vine.set_is_temporarily_hidden_in_editor(len(visible) < 2)
            if len(visible) > 1:
                base, axis = zone_frame(body, zone)
                draw_vine(mesh, visible, base, axis, direction)
                row = checks["vines"][index]
                shown = path_length(visible)
                row["peakVisibleCm"] = max(row["peakVisibleCm"], round(shown, 1))
                if INTERRUPT <= age < INTERRUPT + HOLD:
                    row["heldFullCurve"] &= shown + .05 >= length
                    neutral = sample_path(body, zone, anchor, direction)
                    row["rootDriftCm"] = max(row["rootDriftCm"], (points[2] - neutral[2]).length())
                    row["freeMotionCm"] = max(row["freeMotionCm"], (points[12] - neutral[12]).length())
                    row["coilMotionCm"] = max(row["coilMotionCm"], (points[-1] - neutral[-1]).length())
                    into_coil = unit(points[COIL_ENTRY] - points[COIL_ENTRY - 1])
                    from_entry = unit(points[COIL_ENTRY + 1] - points[COIL_ENTRY])
                    angle = degrees(acos(max(-1.0, min(1.0, dot(into_coil, from_entry)))))
                    row["entryTurnDegrees"] = max(row["entryTurnDegrees"], angle)
        if checks and INTERRUPT <= age < INTERRUPT + HOLD:
            if checks["sustainSamples"] == 0:
                checks["sustainPoseMinSeconds"] = checks["sustainPoseMaxSeconds"] = pose
            checks["sustainSamples"] += 1
            checks["sustainPoseMinSeconds"] = min(checks["sustainPoseMinSeconds"], pose)
            checks["sustainPoseMaxSeconds"] = max(checks["sustainPoseMaxSeconds"], pose)
        if release >= 1 and checks and report_cycle != cycle:
            report_cycle = cycle
            (report / "attack-interrupt.json").write_text(json.dumps(checks, ensure_ascii=False, indent=2), encoding="utf-8")
        if snapshot:
            freeze_until = elapsed + .20
            u.AutomationLibrary.take_high_res_screenshot(1440, 900, str(report / f"{snapshot[0]}.png"))
            captures.pop(0)

    handle = u.register_slate_post_tick_callback(tick)
    u.log(f"Ice Vine binding prototype ready: {LEVEL}")


if __name__ == "__main__":
    open_prototype()
