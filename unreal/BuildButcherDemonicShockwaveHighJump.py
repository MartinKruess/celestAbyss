"""Build the separate Butcher skill 227 animation and Sequencer review."""
import ast
import copy
import json
import math
from pathlib import Path
import types

import unreal as u

root = Path(__file__).resolve().parent.parent
project = Path("E:/CelestAbyss_UE/CelestAbyss")
assert Path(u.Paths.project_dir()).resolve() == project
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not editor.get_game_world()
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
V, Q = u.Vector, u.Quat
folder = "/Game/Combat/Animations/CrystalGreataxe/Skill227HighJumpPreview"
name = "DemonischeSchockwelle_Hochsprung"
level = folder + "/L_" + name
sequence_path = folder + "/LS_" + name
clip_path = folder + "/A_" + name
frame_count = 114
fps = 60

rig = types.ModuleType("gesture_math")
rig.math = math
tree = ast.parse((root / "unreal/GestureRig.py").read_text())
exec(compile(ast.Module(body=[n for n in tree.body if isinstance(n, ast.FunctionDef)],
                       type_ignores=[]), "GestureRig", "exec"), rig.__dict__)
source = u.load_asset("/Game/Combat/Animations/CrystalGreataxe/Stances/A_CrystalGreataxe_Fight")
body_asset = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
axe_asset = u.load_asset("/Game/Combat/Weapons/CrystalGreataxe/Draft/SM_CrystalGreataxe")
assert source and body_asset and axe_asset
options = u.AnimPoseEvaluationOptions()
options.set_editor_property("should_retarget", False)
sample = u.AnimPoseExtensions.get_anim_pose_at_time(source, 0., options)
rig.names = [str(n) for n in u.AnimPoseExtensions.get_bone_names(sample)]
mesh = u.new_object(u.SkeletalMeshComponent)
mesh.set_skeletal_mesh_asset(body_asset)
rig.parents = {n: str(mesh.get_parent_bone(n)) for n in rig.names}
base = {n: rig.packed(u.AnimPoseExtensions.get_bone_pose(sample, n, u.AnimPoseSpaces.LOCAL))
        for n in rig.names}
rig.rest = rest = rig.components(base)
up = (0., 0., 1.)
lateral = rig.sub(rest["upperarm_r"]["p"], rest["upperarm_l"]["p"])
right = rig.right = rig.unit((lateral[0], lateral[1], 0.))
forward = rig.forward = rig.unit(rig.cross(right, up))
dock = json.loads((root / "unreal/ArtSource/Weapons/CrystalGreataxe/stances.json").read_text())["states"][-1]
start_q = rig.qmul(rest["hand_r"]["q"], u.Rotator(*dock["rotation"]).quaternion().to_tuple())
start_p = rig.add(rest["hand_r"]["p"], rig.rotate(rest["hand_r"]["q"], dock["position"]))
hand_offsets = {s: rig.rotate(rig.inv(start_q), rig.sub(rest["hand_" + s]["p"], start_p)) for s in "rl"}
hand_rotations = {s: rig.qmul(rig.inv(start_q), rest["hand_" + s]["q"]) for s in "rl"}
shoulder_mid = rig.mul(rig.add(rest["upperarm_r"]["p"], rest["upperarm_l"]["p"]), .5)
center_xy = (shoulder_mid[0], shoulder_mid[1], 0.)
# The mesh's long local Z axis points from pommel to head.
down_q = u.MathLibrary.make_rot_from_zy(V(0, 0, -1), V(*forward)).quaternion().to_tuple()
original_down_q = u.MathLibrary.make_rot_from_zy(V(0, 0, -1), V(*right)).quaternion().to_tuple()
spin = math.radians(-600)
release_q = rig.qmul(rig.axisq(forward, -spin), down_q)
dip_q = rig.qmul(rig.axisq(right, math.radians(-55)), original_down_q)
source_vertices = {
    tuple(float(v) for v in line.split()[1:]) for line in
    (root / "unreal/ArtSource/Weapons/CrystalGreataxe/SM_CrystalGreataxe.obj").read_text().splitlines()
    if line.startswith("v ")
}
# The OBJ importer reflects the thin Y dimension, which is symmetric.
def bottom(q):
    return min(rig.rotate(q, p)[2] for p in source_vertices)

def point(f, r, z):
    return rig.add(center_xy, rig.add(rig.mul(forward, f), rig.add(rig.mul(right, r), (0., 0., z))))

def mix(a, b, t):
    return rig.add(rig.mul(a, 1. - t), rig.mul(b, t))

def smooth(t):
    t = min(1., max(0., t))
    return t * t * (3. - 2. * t)

def ease(frame, a, b):
    return smooth((frame - a) / (b - a))

def curve(frame, keys):
    for (a, x), (b, y) in zip(keys, keys[1:]):
        if frame <= b:
            return x + (y - x) * ease(frame, a, b)
    return keys[-1][1]

def arm(pose, side, target, wrist_q, weight):
    c = rig.components(pose)
    upper, lower, hand = ("upperarm_" + side, "lowerarm_" + side, "hand_" + side)
    shoulder, elbow, wrist = (c[n]["p"] for n in (upper, lower, hand))
    goal = mix(wrist, target, weight)
    direction = rig.unit(rig.sub(goal, shoulder))
    a, b = rig.length(rig.sub(elbow, shoulder)), rig.length(rig.sub(wrist, elbow))
    distance = min(a + b - .35, max(abs(a - b) + .5, rig.length(rig.sub(goal, shoulder))))
    outward = rig.mul(right, 1 if side == "r" else -1)
    pole = rig.add(outward, rig.mul(up, -.6))
    pole = rig.unit(rig.sub(pole, rig.mul(direction, rig.dot(pole, direction))))
    along = (a*a + distance*distance - b*b) / (2*distance)
    new_elbow = rig.add(shoulder, rig.add(rig.mul(direction, along),
                                         rig.mul(pole, math.sqrt(max(0., a*a - along*along)))))
    rig.turn(pose, upper, rig.between(rig.sub(elbow, shoulder), rig.sub(new_elbow, shoulder)))
    c = rig.components(pose)
    rig.turn(pose, lower, rig.between(rig.sub(c[hand]["p"], c[lower]["p"]),
                                     rig.sub(rig.add(shoulder, rig.mul(direction, distance)), new_elbow)))
    c = rig.components(pose)
    world_q = rig.slerp(rest[hand]["q"], wrist_q, weight)
    pose[hand]["q"] = rig.qmul(rig.inv(c[lower]["q"]), world_q)

def weapon(frame):
    dip = point(39., -13., -bottom(dip_q) + 1.2)
    release = point(56., -10., 109.)
    catch = point(48., -1., 173.)
    impact = point(51., -2., -bottom(down_q) - 2.5)
    if frame <= 18:
        t = ease(frame, 0, 18)
        return mix(start_p, dip, t), rig.slerp(start_q, dip_q, t)
    if frame <= 30:
        t = ease(frame, 18, 30)
        return mix(dip, release, t), rig.slerp(dip_q, release_q, ease(frame, 18, 28))
    if frame <= 62:
        t = (frame - 30) / 32
        p = rig.add(mix(release, catch, t), (0., 0., 365. * t * (1.-t)))
        return p, rig.qmul(rig.axisq(forward, spin*t), release_q)
    if frame <= 81:
        t = ((frame - 62) / 19) ** 1.35
        return mix(catch, impact, t), down_q
    t = ease(frame, 85, frame_count)
    # Extract vertically before swinging the blade back past the body.
    pull = rig.mul(up, 17. * ease(frame, 85, 94) * (1.-ease(frame, 94, frame_count)))
    return rig.add(mix(impact, start_p, t), pull), rig.slerp(down_q, start_q, t)

jump_source = u.load_asset("/Game/Combat/Animations/Adventurer/Candidates/A_Adventurer_106_Game")
assert jump_source
def pelvis_height(t):
    pose = u.AnimPoseExtensions.get_anim_pose_at_time(jump_source, t, options)
    return u.AnimPoseExtensions.get_bone_pose(pose, "pelvis", u.AnimPoseSpaces.WORLD).translation.z
jump_peak = max(pelvis_height(i/60.) for i in range(121)) - pelvis_height(0.)
extra_peak = max(20., min(65., jump_peak - 29.))
def extra_lift(frame):
    return extra_peak * ease(frame,46,60) * (1.-ease(frame,62,77))
def axe_lift(frame):
    if frame < 62:
        return extra_peak * ease(frame,30,59)
    return extra_lift(frame)

frames, axe_keys, grip_error, floor_clearance = [], [], [], []
for frame in range(frame_count + 1):
    pose = copy.deepcopy(base)
    p, q = weapon(frame)
    lift_offset = extra_lift(frame)
    p = rig.add(p, (0., 0., axe_lift(frame)))
    minimum = -2.5 if 80 <= frame <= 87 else .6
    p = rig.add(p, (0., 0., max(0., minimum - p[2] - bottom(q))))
    axe_keys.append((p, q))
    floor_clearance.append(p[2] + bottom(q))
    air = max(0., 1. - ((frame - 60.) / 14.) ** 2) if 46 < frame < 74 else 0.
    crouch = curve(frame, [(0,0), (19,14), (31,2), (43,17), (48,1), (69,1),
                           (81,37), (87,35), (107,1), (114,0)])
    advance = curve(frame, [(0,0), (46,0), (73,16), (87,17), (114,0)])
    pose["pelvis"]["p"] = rig.add(base["pelvis"]["p"],
                                rig.add(rig.mul(forward, advance), (0., 0., 29.*air - crouch + lift_offset)))
    lean = curve(frame, [(0,0), (19,19), (36,1), (58,-11), (70,11), (81,28), (91,19), (114,0)])
    rig.turn(pose, "spine_02", rig.axisq(right, math.radians(lean)))
    rig.turn(pose, "head", rig.axisq(right, math.radians(-lean*.48 - 12.*air)))
    leg_weight = ease(frame, 0, 10) * (1.-ease(frame, 106, 114))
    for side in "rl":
        landing = curve(frame, [(0,0), (46,0), (73,27 if side == "r" else -11),
                                (96,27 if side == "r" else -11), (114,0)])
        lift = air * (36. if side == "r" else 44.) + lift_offset
        if side == "l":
            lift += 10. * ease(frame, 74, 83) * (1.-ease(frame, 91, 105))
        else:
            lift += 7. * ease(frame, 94, 102) * (1.-ease(frame, 102, 114))
        foot = "foot_" + side
        goal = rig.add(rest[foot]["p"], rig.add(rig.mul(forward, landing), (0., 0., lift)))
        if leg_weight > 0:
            before = {n: pose[n]["q"] for n in ("thigh_"+side, "calf_"+side, foot)}
            rig.solve_leg(pose, side, goal)
            for n, old in before.items():
                pose[n]["q"] = rig.slerp(old, pose[n]["q"], leg_weight)
    targets = {}
    for side in "rl":
        hand = "hand_" + side
        sign = 1 if side == "r" else -1
        contact = 1.-ease(frame, 9 if side == "r" else 30, 17 if side == "r" else 34)
        contact = max(contact, ease(frame, 53, 62))
        closer = 4. * ease(frame, 54, 62) * (1.-ease(frame, 91, 114))
        target = rig.add(p, rig.rotate(q, rig.add(hand_offsets[side], (0., 0., closer))))
        targets[side] = (target, contact)
        free = point(21.+8.*air, sign*(30.-13.*air), 96.+68.*air+lift_offset)
        reach = ease(frame, 0, 7) * (1.-ease(frame, 106, 114))
        wrist_q = rig.slerp(rest[hand]["q"], rig.qmul(q, hand_rotations[side]), contact)
        arm(pose, side, mix(free, target, contact), wrist_q, reach)
        for finger in ("index", "middle", "ring", "pinky"):
            for joint in ("01", "02", "03"):
                n = f"{finger}_{joint}_{side}"
                if n in pose:
                    ref = u.AnimPoseExtensions.get_ref_bone_pose(sample, n, u.AnimPoseSpaces.LOCAL)
                    pose[n]["q"] = rig.slerp(ref.rotation.to_tuple(), base[n]["q"], .35+.65*contact)
    c = rig.components(pose)
    grip_error.append([rig.length(rig.sub(c["hand_"+s]["p"], targets[s][0])) for s in "rl"])
    for marker, bone in (("ik_hand_gun","hand_r"), ("ik_hand_l","hand_l"), ("ik_hand_r","hand_r"),
                         ("ik_foot_l","foot_l"), ("ik_foot_r","foot_r")):
        if marker in pose:
            parent = c[rig.parents[marker]]
            pose[marker]["p"] = rig.rotate(rig.inv(parent["q"]), rig.sub(c[bone]["p"], parent["p"]))
            pose[marker]["q"] = rig.qmul(rig.inv(parent["q"]), c[bone]["q"])
    frames.append(pose)

clip = u.load_asset(clip_path) if assets.does_asset_exist(clip_path) else assets.duplicate_asset(source.get_path_name(), clip_path)
assert clip
controller = clip.get_editor_property("controller")
tracks = {str(n).lower() for n in clip.get_editor_property("data_model_interface").get_bone_track_names()}
controller.open_bracket("Demonic shockwave body draft", False)
try:
    controller.set_frame_rate(u.FrameRate(fps, 1), False)
    controller.set_number_of_frames(u.FrameNumber(frame_count), False)
    for bone in rig.names:
        if bone.lower() not in tracks:
            controller.add_bone_curve(bone, False)
        keys = [pose[bone] for pose in frames]
        assert controller.set_bone_track_keys(bone, [V(*k["p"]) for k in keys],
                                              [Q(*k["q"]) for k in keys], [V(*k["s"]) for k in keys], False), bone
finally:
    controller.close_bracket(False)
assert assets.save_loaded_asset(clip, False)

def spawn(cls, label, position=(0., 0., 0.)):
    actor = actors.spawn_actor_from_class(cls, V(*position))
    assert actor
    actor.set_actor_label(label)
    return actor

if assets.does_asset_exist(level):
    assert levels.load_level(level)
    for actor in actors.get_all_level_actors():
        if str(actor.get_actor_label()).startswith("227 "):
            actors.destroy_actor(actor)
else:
    assert levels.new_level(level)
if assets.does_asset_exist(sequence_path):
    assert assets.delete_asset(sequence_path)
sequence = tools.create_asset("LS_" + name, folder, u.LevelSequence, u.LevelSequenceFactoryNew())
sequence.set_display_rate(u.FrameRate(fps, 1))
sequence.set_playback_start(0)
sequence.set_playback_end(frame_count + 1)

def static(label, mesh, position=(0., 0., 0.)):
    actor = spawn(u.StaticMeshActor, "227 " + label, position)
    component = actor.static_mesh_component
    component.set_static_mesh(mesh)
    component.set_mobility(u.ComponentMobility.MOVABLE)
    component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    return actor

floor = static("Floor", u.load_asset("/Engine/BasicShapes/Plane"), (0., 0., -.25))
floor.set_actor_scale3d(V(25, 25, 1))
for pitch, yaw, intensity in [(-44,54,4.5),(-53,-135,2.8),(-26,-48,2.2)]:
    light = spawn(u.DirectionalLight, "227 Review light", (0.,0.,350.))
    light.set_actor_rotation(u.Rotator(pitch=pitch, yaw=yaw), False)
    light.light_component.set_editor_property("intensity", intensity)

body = spawn(u.SkeletalMeshActor, "227 Butcher")
body.skeletal_mesh_component.set_skeletal_mesh_asset(body_asset)
body.skeletal_mesh_component.set_editor_property("disable_post_process_blueprint", True)
body.skeletal_mesh_component.override_animation_data(clip, False, False, 0., 1.)
section = sequence.add_possessable(body).add_track(u.MovieSceneSkeletalAnimationTrack).add_section()
params = section.get_editor_property("params")
params.set_editor_property("animation", clip)
section.set_editor_property("params", params)
section.set_range(0, frame_count + 1)

def transform_track(actor, keys):
    section = sequence.add_possessable(actor).add_track(u.MovieScene3DTransformTrack).add_section()
    section.set_range(0, frame_count + 1)
    channels = list(section.get_all_channels())
    assert len(channels) >= 9
    last = None
    for frame, position, rotation, scale in keys:
        # Unwrap consecutive Euler samples to keep the complete airborne turn.
        angles = tuple(rotation)
        if last is not None:
            angles = tuple(a + 360.*round((b-a)/360.) for a,b in zip(angles,last))
        last = angles
        for channel, value in zip(channels, (*position, *angles, *scale)):
            channel.add_key(u.FrameNumber(frame), float(value), 0., u.MovieSceneTimeUnit.DISPLAY_RATE,
                            u.MovieSceneKeyInterpolation.LINEAR)

axe = static("Crystal greataxe", axe_asset, start_p)
axe.set_actor_rotation(Q(*start_q).rotator(), False)
transform_track(axe, [(f, p, Q(*q).rotator().to_tuple(), (1.,1.,1.))
                      for f,(p,q) in enumerate(axe_keys)])

def material(name, rgb, opacity):
    path = folder + "/" + name
    if assets.does_asset_exist(path):
        return u.load_asset(path)
    mat = tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    mat.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    lib = u.MaterialEditingLibrary
    color = lib.create_material_expression(mat, u.MaterialExpressionConstant3Vector, -240, 0)
    color.set_editor_property("constant", u.LinearColor(*rgb, 1.))
    alpha = lib.create_material_expression(mat, u.MaterialExpressionConstant, -240, 100)
    alpha.set_editor_property("r", opacity)
    lib.connect_material_property(color, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.connect_material_property(alpha, "", u.MaterialProperty.MP_OPACITY)
    lib.recompile_material(mat)
    assert assets.save_loaded_asset(mat, False)
    return mat

sphere = u.load_asset("/Engine/BasicShapes/Sphere")
smoke_mat = material("M_227_SmokePreview", (.15,.13,.17), .15)
wave_mat = material("M_227_WavePreview", (1.4,.20,2.8), .56)
hidden = (.0001,)*3
for index in range(9):
    angle = index * math.tau/9
    radial = rig.add(rig.mul(forward, math.cos(angle)), rig.mul(right, math.sin(angle)))
    start = rig.add(center_xy, rig.mul(radial, 21.))
    smoke = static("Smoke %02d" % index, sphere, start)
    smoke.set_actor_scale3d(V(*hidden))
    smoke.static_mesh_component.set_material(0, smoke_mat)
    f = 81 + index % 3
    transform_track(smoke, [(0,start,(0,0,0),hidden),(f-1,start,(0,0,0),hidden),
        (f,start,(0,0,0),(.12,.12,.08)),
        (f+12,rig.add(start,rig.add(rig.mul(radial,20.),(0.,0.,35.))),(0,0,0),(.37,.29,.28)),
        (f+27,rig.add(start,rig.add(rig.mul(radial,37.),(0.,0.,62.))),(0,0,0),hidden)])
impact_position, impact_rotation = axe_keys[81]
blade_vertices = [p for p in source_vertices if p[2] > 0. and abs(p[0]) >= 10.]
wave_height = impact_position[2] + max(rig.rotate(impact_rotation, p)[2] for p in blade_vertices)
for index in range(15):
    angle = math.radians(-45. + 90. * index / 14)
    direction = rig.add(rig.mul(forward, math.cos(angle)), rig.mul(right, math.sin(angle)))
    yaw = math.degrees(math.atan2(direction[1],direction[0])) + 90.
    origin = rig.add(center_xy, (0.,0.,wave_height))
    wave = static("Wave %02d" % index, sphere, origin)
    wave.set_actor_scale3d(V(*hidden))
    wave.static_mesh_component.set_material(0, wave_mat)
    rot = (0.,0.,yaw)
    transform_track(wave, [(0,origin,rot,hidden),(84,origin,rot,hidden),
        (85,rig.add(origin,rig.mul(direction,35.)),rot,(.09,.08,.065)),
        (94,rig.add(origin,rig.mul(direction,155.)),rot,(.22,.10,.085)),
        (105,rig.add(origin,rig.mul(direction,295.)),rot,(.36,.065,.05)),
        (112,rig.add(origin,rig.mul(direction,300.)),rot,hidden)])

focus = V(*point(37,0,115))
eye = V(*point(320,310,180))
editor.set_level_viewport_camera_info(eye, u.MathLibrary.find_look_at_rotation(eye, focus))
assert assets.save_loaded_asset(sequence, False)
assert levels.save_current_level()
output = root / "unreal/AnimationWork/CrystalGreataxe/DemonicShockwave"
output.mkdir(exist_ok=True)
(output / "review-hochsprung.json").write_text(json.dumps({
    "clip": clip_path, "level": level, "sequence": sequence_path, "fps":fps,
    "sourceJumpPeakCm":jump_peak, "extraPeakCm":extra_peak, "duration":frame_count/fps, "rightRelease":17, "axeFree":30, "catch":62, "impact":81,
    "wave":85, "waveHeightCm":wave_height, "rotationDegrees":600, "stanceReturn":114,
    "leftGripErrorCmAtDip":grip_error[18][1], "gripErrorCmAtCatch":grip_error[62], "gripErrorCmAtImpact":grip_error[81],
    "axeMinimumHeightCm":min(floor_clearance),
}, indent=2)+"\n", encoding="utf-8")
u.log("BUTCHER_227_PREVIEW_SAVED")
