"""Create two greataxe review clips from the confirmed Great Sword Casting source."""
import ast
import json
import math
from pathlib import Path
import types
import unreal as u

root = Path(__file__).resolve().parent.parent
assert Path(u.Paths.project_dir()).resolve() == root / "tmp/DownloadedAnimationReview"
folder = "/Game/Combat/Animations/CrystalGreataxe/CastingVariantsTwoPoses"
source = u.load_asset("/Game/Combat/Animations/Adventurer/Candidates/A_Great_Sword_Casting")
stance = u.load_asset("/Game/Combat/Animations/CrystalGreataxe/Stances/A_CrystalGreataxe_Fight")
body_asset = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
axe_asset = u.load_asset("/Game/Combat/Weapons/CrystalGreataxe/Draft/SM_CrystalGreataxe")
assert source and stance and body_asset and axe_asset
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
V, Q = u.Vector, u.Quat
rig = types.ModuleType("gesture_math")
rig.math = math
tree = ast.parse((root/"unreal/GestureRig.py").read_text())
exec(compile(ast.Module(body=[n for n in tree.body if isinstance(n,ast.FunctionDef)],type_ignores=[]),
             "GestureRig","exec"),rig.__dict__)
opts = u.AnimPoseEvaluationOptions()
opts.set_editor_property("should_retarget",False)
sample = u.AnimPoseExtensions.get_anim_pose_at_time(stance,0.,opts)
rig.names = [str(n) for n in u.AnimPoseExtensions.get_bone_names(sample)]
component = u.new_object(u.SkeletalMeshComponent)
component.set_skeletal_mesh_asset(body_asset)
rig.parents = {n:str(component.get_parent_bone(n)) for n in rig.names}
def pose_at(clip,frame):
    pose = u.AnimPoseExtensions.get_anim_pose_at_time(clip,frame/60.,opts)
    return {n:rig.packed(u.AnimPoseExtensions.get_bone_pose(pose,n,u.AnimPoseSpaces.LOCAL)) for n in rig.names}

fight = pose_at(stance,0.)
rest = rig.components(fight)
dock = json.loads((root/"unreal/ArtSource/Weapons/CrystalGreataxe/stances.json").read_text())["states"][-1]
right_hand = rest["hand_r"]
dock_q = u.Rotator(*dock["rotation"]).quaternion().to_tuple()
fight_q = rig.qmul(right_hand["q"],dock_q)
fight_p = rig.add(right_hand["p"],rig.rotate(right_hand["q"],dock["position"]))
offsets = {s:rig.rotate(rig.inv(fight_q),rig.sub(rest["hand_"+s]["p"],fight_p)) for s in "rl"}
wrist_q = {s:rig.qmul(rig.inv(fight_q),rest["hand_"+s]["q"]) for s in "rl"}
up = (0.,0.,1.)
verts = {tuple(map(float,line.split()[1:])) for line in
    (root/"unreal/ArtSource/Weapons/CrystalGreataxe/SM_CrystalGreataxe.obj").read_text().splitlines()
    if line.startswith("v ")}
blade = [p for p in verts if p[2] > 0. and abs(p[0]) >= 10.]
shaft = [p for p in verts if p[2] <= 0.]

def mix(a,b,t):
    return rig.add(rig.mul(a,1.-t),rig.mul(b,t))

def smooth(x):
    x = min(1.,max(0.,x))
    return x*x*(3.-2.*x)

def ik_arm(pose,side,goal,orientation):
    upper, lower, hand = (bone+"_"+side for bone in ("upperarm","lowerarm","hand"))
    c = rig.components(pose)
    shoulder, elbow, wrist = (c[n]["p"] for n in (upper,lower,hand))
    a,b = rig.length(rig.sub(elbow,shoulder)),rig.length(rig.sub(wrist,elbow))
    direction = rig.unit(rig.sub(goal,shoulder))
    distance = min(a+b-.2,max(abs(a-b)+.2,rig.length(rig.sub(goal,shoulder))))
    # Keep the elbow on the side of the original motion.
    pole = rig.sub(elbow,shoulder)
    pole = rig.unit(rig.sub(pole,rig.mul(direction,rig.dot(pole,direction))))
    along = (a*a+distance*distance-b*b)/(2*distance)
    next_elbow = rig.add(shoulder,rig.add(rig.mul(direction,along),
        rig.mul(pole,math.sqrt(max(0.,a*a-along*along)))))
    rig.turn(pose,upper,rig.between(rig.sub(elbow,shoulder),rig.sub(next_elbow,shoulder)))
    c = rig.components(pose)
    rig.turn(pose,lower,rig.between(rig.sub(c[hand]["p"],c[lower]["p"]),
        rig.sub(rig.add(shoulder,rig.mul(direction,distance)),next_elbow)))
    c = rig.components(pose)
    pose[hand]["q"] = rig.qmul(rig.inv(c[lower]["q"]),orientation)
    return max(0.,rig.length(rig.sub(goal,shoulder))-distance)

def grip_center(pose):
    components = rig.components(pose)
    return mix(components["hand_r"]["p"], components["hand_l"]["p"], .5)

# Pick the highest two-hand hold in the source's overhead segment.
raised = max((pose_at(source, frame) for frame in range(46, 102, 2)),
             key=lambda pose: grip_center(pose)[2])
lowered = pose_at(source, 142)
upper_grip = grip_center(raised)
lower_grip = grip_center(lowered)
local_grip = mix(offsets["r"], offsets["l"], .5)
components = rig.components(raised)
lateral = rig.sub(components["upperarm_r"]["p"], components["upperarm_l"]["p"])
right = rig.unit((lateral[0], lateral[1], 0.))
forward = rig.unit(rig.cross(right, up))
axis = rig.unit(rig.add(forward, rig.mul(right, .45)))
blade_normal = rig.unit(rig.cross(axis, up))

def axe_rotation(pitch):
    shaft_direction = rig.add(rig.mul(axis, math.cos(pitch)), rig.mul(up, math.sin(pitch)))
    edge_direction = rig.add(rig.mul(up, math.cos(pitch)), rig.mul(axis, -math.sin(pitch)))
    return u.MathLibrary.make_rot_from_zx(V(*shaft_direction), V(*edge_direction)).quaternion().to_tuple()

def make_clip(key, hold, impact, end):
    frames, transforms = [], []
    contact = None
    angle = math.radians(40)
    hit_q = axe_rotation(-angle)
    hit_grip_height = rig.rotate(hit_q, local_grip)[2] - min(rig.rotate(hit_q, v)[2] for v in blade)
    hit_grip = (*lower_grip[:2], hit_grip_height)
    for frame in range(end + 1):
        t = smooth((frame-hold)/(impact-hold))
        pose = {n: {"p": mix(raised[n]["p"], lowered[n]["p"], t),
                    "q": rig.slerp(raised[n]["q"], lowered[n]["q"], t),
                    "s": mix(raised[n]["s"], lowered[n]["s"], t)} for n in rig.names}
        # The entire tool moves in one fixed vertical plane from the hold to the hit.
        q = axe_rotation(-angle*t)
        assert abs(rig.dot(rig.rotate(q, (0., 1., 0.)), blade_normal)) > .99999
        p = rig.sub(mix(upper_grip, hit_grip, t), rig.rotate(q, local_grip))
        blade_low = min(rig.rotate(q, v)[2] for v in blade)
        p = (*p[:2], max(-blade_low, p[2]))
        errors = [ik_arm(pose,s,rig.add(p,rig.rotate(q,offsets[s])),rig.qmul(q,wrist_q[s])) for s in "rl"]
        c = rig.components(pose)
        for marker,hand in (("ik_hand_r","hand_r"),("ik_hand_l","hand_l"),("ik_hand_gun","hand_r")):
            if marker in pose:
                parent = c[rig.parents[marker]]
                pose[marker]["p"] = rig.rotate(rig.inv(parent["q"]),rig.sub(c[hand]["p"],parent["p"]))
                pose[marker]["q"] = rig.qmul(rig.inv(parent["q"]),c[hand]["q"])
        if frame == impact:
            contact = dict(frame=frame,bladeHeightCm=p[2]+blade_low,
                           shaftClearanceCm=p[2]+min(rig.rotate(q,v)[2] for v in shaft),
                           gripReachErrorCm=errors)
        frames.append(pose)
        transforms.append((p,q))
    path = folder+"/A_"+key
    clip = u.load_asset(path) if assets.does_asset_exist(path) else assets.duplicate_asset(source.get_path_name(),path)
    controller = clip.get_editor_property("controller")
    tracks = {str(n).lower() for n in clip.get_editor_property("data_model_interface").get_bone_track_names()}
    controller.open_bracket("Fit greataxe and separate hold timing",False)
    try:
        controller.set_frame_rate(u.FrameRate(60,1),False)
        controller.set_number_of_frames(u.FrameNumber(end),False)
        for bone in rig.names:
            if bone.lower() not in tracks:
                controller.add_bone_curve(bone,False)
            t = [pose[bone] for pose in frames]
            assert controller.set_bone_track_keys(bone,[V(*x["p"]) for x in t],[Q(*x["q"]) for x in t],
                                                  [V(*x["s"]) for x in t],False),bone
    finally:
        controller.close_bracket(False)
    assert assets.save_loaded_asset(clip,False)
    assert contact and contact["shaftClearanceCm"] > 15.
    return clip, transforms, contact

variants = [("Schaedelspalter", 46, 62), ("Erdbeben", 5, 21)]
last_frame = max(hit for _, _, hit in variants) + 14
results = [(key, *make_clip(key, hold, hit, last_frame)) for key, hold, hit in variants]
preview_end = last_frame + 1

levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
sequencer = u.LevelSequenceEditorBlueprintLibrary
level = folder+"/L_Axt_HochRunter"
assert not assets.does_asset_exist(level),level
assert levels.new_level(level)
def spawn(cls,label,point):
    actor = actors.spawn_actor_from_class(cls,V(*point))
    actor.set_actor_label(label)
    return actor

floor = spawn(u.StaticMeshActor,"Review floor",(0,0,-.25))
floor.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Plane"))
floor.set_actor_scale3d(V(25,25,1))
for pitch,yaw,intensity in [(-43,53,4.5),(-55,-135,2.8),(-27,-50,2.1)]:
    light = spawn(u.DirectionalLight,"Review light",(0,0,330))
    light.set_actor_rotation(u.Rotator(pitch=pitch,yaw=yaw),False)
    light.light_component.set_mobility(u.ComponentMobility.MOVABLE)
    light.light_component.set_editor_property("intensity",intensity)

sequence = tools.create_asset("LS_Axt_HochRunter",folder,u.LevelSequence,u.LevelSequenceFactoryNew())
sequence.set_display_rate(u.FrameRate(60,1))
sequence.set_playback_start(0)
sequence.set_playback_end(preview_end)
review_axes = []
for index,(key,clip,axe_keys,contact) in enumerate(results):
    stage = ((index-.5)*250.,0.,0.)
    figure = spawn(u.SkeletalMeshActor,key,stage)
    body = figure.skeletal_mesh_component
    body.set_skeletal_mesh_asset(body_asset)
    body.set_editor_property("disable_post_process_blueprint",True)
    body.override_animation_data(clip,False,False,0.,1.)

    section = sequence.add_possessable(figure).add_track(u.MovieSceneSkeletalAnimationTrack).add_section()
    params = section.get_editor_property("params")
    params.set_editor_property("animation",clip)
    section.set_editor_property("params",params)
    section.set_range(0,preview_end)

    axe = spawn(u.StaticMeshActor,key+" - Kristallaxt",rig.add(stage,axe_keys[0][0]))
    review_axes.append(axe)
    axe.static_mesh_component.set_static_mesh(axe_asset)
    axe.static_mesh_component.set_mobility(u.ComponentMobility.MOVABLE)
    axe.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    section = sequence.add_possessable(axe).add_track(u.MovieScene3DTransformTrack).add_section()
    section.set_range(0,preview_end)
    section.set_editor_property("use_quaternion_interpolation", True)
    channels = section.get_all_channels()
    last = None
    for frame,(p,q) in enumerate(axe_keys):
        rotation = Q(*q).rotator()
        angles = (rotation.roll, rotation.pitch, rotation.yaw)
        if last is not None:
            angles = tuple(a+360.*round((b-a)/360.) for a,b in zip(angles,last))
        last = angles
        for channel,value in zip(channels,(*rig.add(p,stage),*angles)):
            channel.add_key(u.FrameNumber(frame),float(value),0.,u.MovieSceneTimeUnit.DISPLAY_RATE,
                            u.MovieSceneKeyInterpolation.LINEAR)
    label = spawn(u.TextRenderActor,key,(stage[0],-105,8))
    label.set_actor_rotation(u.Rotator(yaw=-90),False)
    label.text_render.set_text(key.replace("Schaedel","Schädel"))
    label.text_render.set_world_size(13.)
    label.text_render.set_editor_property("horizontal_alignment",u.HorizTextAligment.EHTA_CENTER)

eye, focus = V(30,560,190),V(0,25,102)
editor.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,focus))
assert assets.save_loaded_asset(sequence,False)
assert levels.save_current_level()
assert sequencer.open_level_sequence(sequence)
for axe, (key, _, keys, contact) in zip(review_axes, results):
    minimum_alignment = 1.
    for frame, (expected_p, expected_q) in enumerate(keys):
        sequencer.set_current_time(frame)
        sequencer.force_update()
        evaluated_q = axe.get_actor_rotation().quaternion().to_tuple()
        alignment = abs(rig.dot(evaluated_q, expected_q))
        minimum_alignment = min(minimum_alignment, alignment)
    contact["minSequencerRotationAlignment"] = minimum_alignment
    assert minimum_alignment > .99999, (key, minimum_alignment)

sequencer.set_current_time(21)
sequencer.force_update()
report = root/"unreal/AnimationWork/CrystalGreataxe/CastingVariantsTwoPoses"
report.mkdir(exist_ok=True)
(report/"review.json").write_text(json.dumps({key:contact for key,_,_,contact in results},indent=2)+"\n")
u.log("BUTCHER_TWO_POSES_OPEN")
