"""Author and bind the greataxe ground strike in a dedicated Schmetterschlag review stage."""
import ast
import copy
import json
import math
from pathlib import Path
import types

import unreal as u

root = Path(__file__).resolve().parent.parent
assert Path(u.Paths.project_dir()).resolve() == root / "tmp/DownloadedAnimationReview"
folder = "/Game/Combat/Animations/CrystalGreataxe/Schmetterschlag/"
assets = u.EditorAssetLibrary
V, Q = u.Vector, u.Quat
rig = types.ModuleType("greataxe_rig")
rig.math = math
tree = ast.parse((root / "unreal/GestureRig.py").read_text())
functions = [node for node in tree.body if isinstance(node, ast.FunctionDef)]
exec(compile(ast.Module(body=functions, type_ignores=[]), "GestureRig", "exec"), rig.__dict__)

stance = u.load_asset("/Game/Combat/Animations/CrystalGreataxe/Stances/A_CrystalGreataxe_Fight")
mesh = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
opts = u.AnimPoseEvaluationOptions()
opts.set_editor_property("should_retarget", False)
sample = u.AnimPoseExtensions.get_anim_pose_at_time(stance, 0., opts)
rig.names = [str(name) for name in u.AnimPoseExtensions.get_bone_names(sample)]
component = u.new_object(u.SkeletalMeshComponent)
component.set_skeletal_mesh_asset(mesh)
rig.parents = {name: str(component.get_parent_bone(name)) for name in rig.names}
base = {name: rig.packed(u.AnimPoseExtensions.get_bone_pose(sample, name, u.AnimPoseSpaces.LOCAL))
        for name in rig.names}
rig.rest = rest = rig.components(base)
dock = json.loads((root / "unreal/ArtSource/Weapons/CrystalGreataxe/stances.json").read_text())["states"][-1]
hand = rest["hand_r"]
rest_q = rig.qmul(hand["q"], u.Rotator(*dock["rotation"]).quaternion().to_tuple())
rest_p = rig.add(hand["p"], rig.rotate(hand["q"], dock["position"]))
offsets = {side: rig.rotate(rig.inv(rest_q), rig.sub(rest["hand_" + side]["p"], rest_p))
           for side in "rl"}
wrists = {side: rig.qmul(rig.inv(rest_q), rest["hand_" + side]["q"]) for side in "rl"}
vertices = [tuple(map(float, line.split()[1:])) for line in
            (root / "unreal/ArtSource/Weapons/CrystalGreataxe/SM_CrystalGreataxe.obj").read_text().splitlines()
            if line.startswith("v ")]

def mix(a, b, t):
    return rig.add(rig.mul(a, 1. - t), rig.mul(b, t))

def smooth(t):
    return t*t*(3. - 2.*t)

def axe_rotation(angle):
    pitch = math.radians(angle)
    # Mannequin faces +Y. Keep the cutting edge in the swing plane.
    shaft = V(0, math.cos(pitch), math.sin(pitch))
    edge = V(0, math.sin(pitch), -math.cos(pitch))
    return u.MathLibrary.make_rot_from_zx(shaft, edge).quaternion().to_tuple()

def solve_arm(pose, side, target, wrist, pole):
    upper, lower, hand = (bone + "_" + side for bone in ("upperarm", "lowerarm", "hand"))
    c = rig.components(pose)
    shoulder, elbow, grip = (c[name]["p"] for name in (upper, lower, hand))
    a, b = rig.length(rig.sub(elbow, shoulder)), rig.length(rig.sub(grip, elbow))
    delta = rig.sub(target, shoulder)
    direction = rig.unit(delta)
    distance = min(a + b - .5, max(abs(a - b) + .5, rig.length(delta)))
    pole = rig.unit(rig.sub(pole, rig.mul(direction, rig.dot(pole, direction))))
    along = (a*a + distance*distance - b*b) / (2.*distance)
    elbow_target = rig.add(shoulder, rig.add(rig.mul(direction, along),
                            rig.mul(pole, math.sqrt(max(0., a*a - along*along)))))
    rig.turn(pose, upper, rig.between(rig.sub(elbow, shoulder), rig.sub(elbow_target, shoulder)))
    c = rig.components(pose)
    rig.turn(pose, lower, rig.between(rig.sub(c[hand]["p"], c[lower]["p"]),
             rig.sub(rig.add(shoulder, rig.mul(direction, distance)), elbow_target)))
    c = rig.components(pose)
    pose[hand]["q"] = rig.qmul(rig.inv(c[lower]["q"]), wrist)
    return rig.length(rig.sub(c[hand]["p"], target))

# Frame, axe origin, pitch, pelvis shift (forward/up), chest pitch and turn.
impact, end = 44, 90
strike_advance_cm = 10.
right_grip_slide_cm = 8.
right_grip_direction = math.copysign(1., offsets["l"][2] - offsets["r"][2])
hit_q = axe_rotation(-53)
hit_z = -min(rig.rotate(hit_q, vertex)[2] for vertex in vertices)
keys = [
    (0, rest_p, None, (0, 0), (0, 0)),
    (8, rig.add(rest_p, (-5, -5, -4)), None, (-5, -4), (3, -6)),
    (20, (-33, 9, 134), 101, (-6, -3), (3, -10)),
    (31, (-25, 4, 157), 141, (-3, 1), (8, -8)),
    (35, (-22, 8, 158), 136, (-2, 0), (6, -5)),
    (40, (-18, 33, 143), 68, (7, -6), (-9, -2)),
    (42, (-17, 55, 122), 9, (11, -11), (-19, 0)),
    (impact, (-17, 70, hit_z), -53, (17, -16), (-30, 3)),
    (49, (-17, 70, hit_z), -53, (18, -19), (-35, 3)),
    (57, (-17, 65, hit_z + 5), -48, (12, -16), (-29, 2)),
    (68, (-17, 43, 111), -4, (6, -10), (-15, 0)),
    (79, (-23, 36, 111), 48, (1, -4), (-5, 0)),
    (end, rest_p, None, (0, 0), (0, 0)),
]

def parameters(frame):
    for start, finish in zip(keys, keys[1:]):
        a, p, pitch, hips, chest = start
        b, next_p, next_pitch, next_hips, next_chest = finish
        if frame <= b:
            t = (frame - a) / (b - a)
            w = t if 35 <= a < impact else smooth(t)
            if pitch is not None and next_pitch is not None:
                q = axe_rotation(pitch + w*(next_pitch - pitch))
            else:
                q = rig.slerp(rest_q if pitch is None else axe_rotation(pitch),
                              rest_q if next_pitch is None else axe_rotation(next_pitch), w)
            return mix(p, next_p, w), q, mix(hips, next_hips, w), mix(chest, next_chest, w)
    raise ValueError(frame)

def body_pose(frame, advance, drop, lean, twist):
    pose = copy.deepcopy(base)
    pelvis_parent = rest[rig.parents["pelvis"]]["q"]
    pose["pelvis"]["p"] = rig.add(base["pelvis"]["p"],
                                  rig.rotate(rig.inv(pelvis_parent), (0, advance, drop)))
    # Rock back from the hips at the top of the wind-up.
    hip_rock = 5. * smooth(min(1., max(0., (frame - 14.) / 17.))) * (
        1. - smooth(min(1., max(0., (frame - 34.) / 8.))))
    rig.turn(pose, "pelvis", rig.axisq((1, 0, 0), math.radians(hip_rock)))
    for bone, weight in (("spine_01", .35), ("spine_03", .4), ("spine_05", .25)):
        rig.turn(pose, bone, rig.qmul(rig.axisq((0, 0, 1), math.radians(weight*twist)),
                                     rig.axisq((1, 0, 0), math.radians(weight*lean))))
    return pose

def hand_offset(side, weight):
    slide = right_grip_direction * right_grip_slide_cm * weight if side == "r" else 0.
    return rig.add(offsets[side], (0., 0., slide))

def arm_extension(c, side, target):
    shoulder, elbow, hand = (c[name + "_" + side]["p"] for name in ("upperarm", "lowerarm", "hand"))
    length = rig.length(rig.sub(elbow, shoulder)) + rig.length(rig.sub(hand, elbow))
    return rig.length(rig.sub(target, shoulder)) / length

def shaft_clearance(head, p, q):
    shaft = rig.rotate(q, (0., 0., 1.))
    delta = rig.sub(head, p)
    return rig.length(rig.sub(delta, rig.mul(shaft, rig.dot(delta, shaft))))

# Fit the grounded axe to both arm chains. The head-bone clearance is a proxy
# for the visible mesh, so the resulting pose also needs a viewport check.
_, _, hips, chest = parameters(impact)
contact_body = rig.components(body_pose(impact, *hips, *chest))
head = contact_body["head"]["p"]
best = None
for pitch in range(-92, -34):
    q = axe_rotation(pitch)
    z = -min(rig.rotate(q, vertex)[2] for vertex in vertices)
    grip_points = {side: rig.rotate(q, hand_offset(side, 1.)) for side in "rl"}
    for x in range(-48, 49):
        if abs(x - head[0]) < 17.:
            continue
        for y in range(65, 141):
            p = (x, y, z)
            ratios = [arm_extension(contact_body, side, rig.add(p, grip_points[side])) for side in "rl"]
            clearance = shaft_clearance(head, p, q)
            if not (.81 <= ratios[0] <= .90 and .91 <= ratios[1] <= .975) or clearance < 20.:
                continue
            shoulder_clearance = min(shaft_clearance(contact_body["upperarm_" + side]["p"], p, q)
                                     for side in "rl")
            if shoulder_clearance < 13.:
                continue
            score = (ratios[0] - .85)**2 + (ratios[1] - .95)**2
            score += .000002 * ((x + 17)**2 + (pitch + 53)**2)
            if best is None or score < best[0]:
                best = (score, p, q, ratios, clearance, shoulder_clearance)
assert best is not None
_, contact_p, contact_q, contact_reach, contact_clearance, shoulder_clearance = best
print("SLAM_REACH", contact_p, contact_reach, "SHAFT_HEAD_CM", contact_clearance, "SHAFT_SHOULDER_CM", shoulder_clearance)

frames, axe_keys, metrics = [], [], []
for frame in range(end + 1):
    p, q, (advance, drop), (lean, twist) = parameters(frame)
    grip_weight = smooth(min(1., frame / 32.)) * smooth(min(1., (end - frame) / 32.))
    reach_weight = smooth(min(1., max(0., (frame - 24.) / 20.))) * smooth(min(1., (end - frame) / 33.))
    p = rig.add(p, (0., strike_advance_cm * reach_weight, 0.))
    contact_weight = smooth(min(1., max(0., (frame - 38.) / 6.))) * smooth(min(1., max(0., (61. - frame) / 12.)))
    p = rig.add(p, rig.mul(rig.sub(contact_p, (-17., 80., hit_z)), contact_weight))
    q = rig.qmul(rig.slerp((0., 0., 0., 1.), rig.qmul(contact_q, rig.inv(hit_q)), contact_weight), q)
    low = min(rig.rotate(q, vertex)[2] for vertex in vertices)
    p = (p[0], p[1], max(p[2], -low))
    pose = body_pose(frame, advance, drop, lean, twist)
    errors = []
    if frame not in (0, end):
        for side in "rl":
            hip, knee, ankle = (rest[bone + "_" + side]["p"] for bone in ("thigh", "calf", "foot"))
            rig.solve_leg(pose, side, ankle, rig.sub(knee, hip))
            shoulder, elbow = (rest[bone + "_" + side]["p"] for bone in ("upperarm", "lowerarm"))
            lift = smooth(min(1., max(0., (p[2]-110.) / 37.)))
            pole = mix(rig.sub(elbow, shoulder), (-1. if side == "r" else 1., 0., -.45), lift)
            grip = hand_offset(side, grip_weight)
            errors.append(solve_arm(pose, side, rig.add(p, rig.rotate(q, grip)),
                                     rig.qmul(q, wrists[side]), pole))
    c = rig.components(pose)
    for marker, target in (("ik_hand_r", "hand_r"), ("ik_hand_l", "hand_l"),
                           ("ik_hand_gun", "hand_r"), ("ik_foot_r", "foot_r"), ("ik_foot_l", "foot_l")):
        parent = c[rig.parents[marker]]
        pose[marker]["p"] = rig.rotate(rig.inv(parent["q"]), rig.sub(c[target]["p"], parent["p"]))
        pose[marker]["q"] = rig.qmul(rig.inv(parent["q"]), c[target]["q"])
    frames.append(pose)
    axe_keys.append((p, q))
    metrics.append((frame, p[2] + low, max(errors, default=0.),
                    max(rig.length(rig.sub(c["foot_"+side]["p"], rest["foot_"+side]["p"])) for side in "rl")))

print("SLAM_CONTACT", metrics[impact], "WORST_GRIP", max(metrics, key=lambda row: row[2]))
print("SLAM_OUTLIERS", [row for row in metrics if row[2] > 1.])
assert abs(metrics[impact][1]) < .01
assert max(row[2] for row in metrics) < 1.
assert max(row[3] for row in metrics) < .01

def duplicate_or_load(source, destination):
    return u.load_asset(destination) if assets.does_asset_exist(destination) else assets.duplicate_asset(source, destination)

clip = duplicate_or_load(stance.get_path_name(), folder + "A_Schmetterschlag_Draft")
controller = clip.get_editor_property("controller")
tracks = {str(name).lower() for name in clip.get_editor_property("data_model_interface").get_bone_track_names()}
controller.open_bracket("Schmetterschlag from fight stance", False)
try:
    controller.set_frame_rate(u.FrameRate(60, 1), False)
    controller.set_number_of_frames(u.FrameNumber(end), False)
    for bone in rig.names:
        if bone.lower() not in tracks:
            controller.add_bone_curve(bone, False)
        transforms = [pose[bone] for pose in frames]
        assert controller.set_bone_track_keys(bone, [V(*x["p"]) for x in transforms],
            [Q(*x["q"]) for x in transforms], [V(*x["s"]) for x in transforms], False), bone
finally:
    controller.close_bracket(False)

tools = u.AssetToolsHelpers.get_asset_tools()
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
sequencer = u.LevelSequenceEditorBlueprintLibrary
level_path = folder + "L_Schmetterschlag"
sequence_path = folder + "LS_Schmetterschlag"
if assets.does_asset_exist(level_path):
    assert levels.load_level(level_path)
    for actor in actors.get_all_level_actors():
        if actor.get_actor_label().startswith("96 "):
            actors.destroy_actor(actor)
else:
    assert levels.new_level(level_path)
if assets.does_asset_exist(sequence_path):
    assert assets.delete_asset(sequence_path)
sequence = tools.create_asset("LS_Schmetterschlag", folder, u.LevelSequence, u.LevelSequenceFactoryNew())
sequence.set_display_rate(u.FrameRate(60, 1))
sequence.set_playback_start(0)
sequence.set_playback_end(end + 1)

def spawn(cls, label, position):
    actor = actors.spawn_actor_from_class(cls, V(*position))
    actor.set_actor_label("96 " + label)
    return actor

def static(label, mesh_asset, position):
    actor = spawn(u.StaticMeshActor, label, position)
    component = actor.static_mesh_component
    component.set_static_mesh(mesh_asset)
    component.set_mobility(u.ComponentMobility.MOVABLE)
    component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    return actor

def transform_track(actor, keys):
    section = sequence.add_possessable(actor).add_track(u.MovieScene3DTransformTrack).add_section()
    section.set_range(0, end + 1)
    section.set_editor_property("use_quaternion_interpolation", True)
    last_angles = None
    for frame, position, angles, scale in keys:
        if last_angles is not None:
            angles = tuple(a + 360. * round((b - a) / 360.) for a, b in zip(angles, last_angles))
        last_angles = angles
        for channel, value in zip(section.get_all_channels(), (*position, *angles, *scale)):
            channel.add_key(u.FrameNumber(frame), float(value), 0., u.MovieSceneTimeUnit.DISPLAY_RATE,
                            u.MovieSceneKeyInterpolation.LINEAR)

floor = static("Boden", u.load_asset("/Engine/BasicShapes/Plane"), (0, 0, -.25))
floor.set_actor_scale3d(V(20, 20, 1))
for pitch, yaw, intensity in [(-48, 55, 4.5), (-55, -135, 2.8), (-28, -45, 1.8)]:
    light = spawn(u.DirectionalLight, "Licht", (0, 0, 330))
    light.set_actor_rotation(u.Rotator(pitch=pitch, yaw=yaw), False)
    light.light_component.set_mobility(u.ComponentMobility.MOVABLE)
    light.light_component.set_editor_property("intensity", intensity)

body = spawn(u.SkeletalMeshActor, "Butcher", (0, 0, 0))
body.skeletal_mesh_component.set_skeletal_mesh_asset(mesh)
body.skeletal_mesh_component.set_editor_property("disable_post_process_blueprint", True)
body.skeletal_mesh_component.override_animation_data(clip, False, False, 0., 1.)
section = sequence.add_possessable(body).add_track(u.MovieSceneSkeletalAnimationTrack).add_section()
params = section.get_editor_property("params")
params.set_editor_property("animation", clip)
section.set_editor_property("params", params)
section.set_range(0, end + 1)

axe = static("Kristallaxt", u.load_asset("/Game/Combat/Weapons/CrystalGreataxe/Draft/SM_CrystalGreataxe"), rest_p)
axe.set_actor_rotation(Q(*rest_q).rotator(), False)
transform_track(axe, [(frame, position, Q(*rotation).rotator().to_tuple(), (1., 1., 1.))
                      for frame, (position, rotation) in enumerate(axe_keys)])

material = assets.load_asset(folder + "M_Erdspalte") if assets.does_asset_exist(folder + "M_Erdspalte") else None
if material is None:
    material = tools.create_asset("M_Erdspalte", folder, u.Material, u.MaterialFactoryNew())
    material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    lib = u.MaterialEditingLibrary
    color = lib.create_material_expression(material, u.MaterialExpressionConstant3Vector, -240, 0)
    color.set_editor_property("constant", u.LinearColor(.014, .009, .006, 1.))
    lib.connect_material_property(color, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(material)
    assert assets.save_loaded_asset(material, False)

hit_p, hit_q = axe_keys[impact]
contact = min((rig.add(hit_p, rig.rotate(hit_q, vertex)) for vertex in vertices), key=lambda v: v[2])
cube = u.load_asset("/Engine/BasicShapes/Cube")
angles = (-25, 0, 25)
segments = 8
for branch, degrees in enumerate(angles):
    theta = math.radians(degrees)
    direction = (math.sin(theta), math.cos(theta), 0.)
    side = (math.cos(theta), -math.sin(theta), 0.)
    endpoint = rig.mul(direction, 400.)
    points = []
    for index in range(segments + 1):
        t = index / segments
        jagged = 0. if index in (0, segments) else (1 if (index + branch) % 2 else -1) * (3 + (index * 7 + branch) % 8)
        p = rig.add(mix(contact, endpoint, t), rig.mul(side, jagged))
        points.append((p[0], p[1], .4 + branch * .07))
    for index, (start, finish) in enumerate(zip(points, points[1:])):
        delta = rig.sub(finish, start)
        yaw = math.degrees(math.atan2(delta[1], delta[0]))
        width = 8. - 5.5 * index / (segments - 1)
        length = rig.length(delta) + 3.
        start_frame = impact + index * 2
        hidden = (.0001, .0001, .0001)
        actor = static(f"Erdspalte {branch + 1}.{index + 1}", cube, start)
        actor.static_mesh_component.set_material(0, material)
        actor.set_actor_scale3d(V(*hidden))
        transform_track(actor, [
            (0, start, (0, 0, yaw), hidden),
            (start_frame - 1, start, (0, 0, yaw), hidden),
            (start_frame, start, (0, 0, yaw), (.025, width / 150., .008)),
            (start_frame + 3, mix(start, finish, .5), (0, 0, yaw), (length / 100., width / 100., .008)),
            (end, mix(start, finish, .5), (0, 0, yaw), (length / 100., width / 100., .008)),
        ])

assert assets.save_loaded_asset(clip, False)
assert assets.save_loaded_asset(sequence, False)
eye, focus = V(390, 530, 330), V(0, 145, 75)
editor.set_level_viewport_camera_info(eye, u.MathLibrary.find_look_at_rotation(eye, focus))
assert levels.save_current_level()
assert sequencer.open_level_sequence(sequence)
for frame in (0, 31, impact, impact + 17):
    sequencer.set_current_time(frame)
    sequencer.force_update()
    assert rig.length(rig.sub(axe.get_actor_location().to_tuple(), axe_keys[frame][0])) < .05, frame
    assert abs(rig.dot(axe.get_actor_rotation().quaternion().to_tuple(), axe_keys[frame][1])) > .9999, frame

report_dir = root / "unreal/AnimationWork/CrystalGreataxe/Schmetterschlag"
report_dir.mkdir(parents=True, exist_ok=True)
(report_dir / "review.json").write_text(json.dumps({
    "skill": 96, "clip": clip.get_path_name(), "level": level_path, "sequence": sequence_path,
    "fps": 60, "frames": end, "impactFrame": impact, "contactCm": contact,
    "maxGripErrorCm": max(row[2] for row in metrics), "maxFootDriftCm": max(row[3] for row in metrics),
    "fissures": len(angles), "fissureEndpointAnglesDegrees": angles, "endpointRangeCm": 400,
    "fissuresFullyExtendedFrame": impact + 17,
    "strikeAdvanceCm": strike_advance_cm, "rightGripSlideCm": right_grip_slide_cm,
    "impactArmExtension": dict(zip("rl", contact_reach)), "impactShaftToHeadBoneCm": contact_clearance,
    "impactShaftToShoulderBoneCm": shoulder_clearance
}, indent=2) + "\n")
sequencer.set_current_time(impact)
sequencer.force_update()
print("SCHMETTERSCHLAG_SAVED", clip.get_path_name(), sequence.get_path_name())
