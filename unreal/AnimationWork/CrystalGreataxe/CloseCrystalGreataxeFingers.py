import ast, copy, math, shutil, time, types
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir()).resolve().parents[1]
assert Path(unreal.Paths.project_dir()).resolve() == root / 'tmp/DownloadedAnimationReview'
assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()

r=types.ModuleType('contact_rig');r.math=math
tree=ast.parse((root/'unreal/GestureRig.py').read_text())
exec(compile(ast.Module(body=[n for n in tree.body if isinstance(n,ast.FunctionDef)],type_ignores=[]),'GestureRig-functions','exec'),r.__dict__)
opts=unreal.AnimPoseEvaluationOptions();opts.set_editor_property('should_retarget',False);opts.set_editor_property('evaluate_curves',False)

import json
import re

editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
V = unreal.Vector
idle = unreal.load_asset('/Game/Combat/Animations/Knight/Drafts/A_Knight_Idle_Draft')
mesh_asset = unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple')
assert idle and mesh_asset
sample = unreal.AnimPoseExtensions.get_anim_pose_at_time(idle,0.,opts)
r.names = [str(n) for n in unreal.AnimPoseExtensions.get_bone_names(sample)]
mesh = unreal.new_object(unreal.SkeletalMeshComponent)
mesh.set_skeletal_mesh_asset(mesh_asset)
r.parents = {n:str(mesh.get_parent_bone(n)) for n in r.names}
up = (0.,0.,1.)
rows = []

def sample_pose(clip, frame):
    p = unreal.AnimPoseExtensions.get_anim_pose_at_time(clip, frame/60., opts)
    return {n:r.packed(unreal.AnimPoseExtensions.get_bone_pose(p,n,unreal.AnimPoseSpaces.LOCAL)) for n in r.names}


assert editor.get_editor_world().get_name() == 'L_CrystalGreataxeFourStances'
backup = root/'unreal/AnimationWork/CrystalGreataxe'/('BeforeFingerClose-'+str(time.time_ns()))
backup.mkdir()
content = Path(unreal.Paths.project_content_dir())
by_label = {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()}

def point(pose, bone):
    return pose[bone]['p']

changes = []
for key, label in [('Prepare','3  Annaeherung'), ('Fight','4  Kampfbereit')]:
    package = '/Game/Combat/Animations/CrystalGreataxe/Stances/A_CrystalGreataxe_'+key
    clip = unreal.load_asset(package)
    original = sample_pose(clip, 0)
    pose = copy.deepcopy(original)
    c = r.components(original)
    weapon = by_label[label+' - Kristallaxt'].static_mesh_component
    hand = c['hand_r']
    axis = r.rotate(r.qmul(hand['q'],tuple(weapon.get_editor_property('relative_rotation').quaternion().to_tuple())),(0.,0.,1.))
    center = r.add(hand['p'],r.rotate(hand['q'],tuple(weapon.get_editor_property('relative_location').to_tuple())))
    edited = []
    for side in 'rl':
        for digit in ('index','middle','ring','pinky'):
            first, second, third = [f'{digit}_{index:02}_{side}' for index in (1,2,3)]
            a, b, d = [point(c,bone) for bone in (first, second, third)]
            inward = r.sub(r.add(center,r.mul(axis,r.dot(r.sub(a,center),axis))),a)
            bend_axis = r.unit(r.cross(r.sub(b,a),r.sub(d,b)))
            if r.dot(r.cross(bend_axis,r.sub(b,a)),inward) < 0:
                bend_axis = r.mul(bend_axis,-1.)
            for bone, angle in [(first,14.),(second,20.),(third,12.)]:
                local_axis = r.rotate(r.inv(c[bone]['q']),bend_axis)
                pose[bone]['q'] = r.unit(r.qmul(original[bone]['q'],r.axisq(local_axis,math.radians(angle))))
                edited.append(bone)
        thumb, tip = ('thumb_02_'+side, 'thumb_03_'+side)
        joint = point(c,thumb)
        toward = r.sub(r.add(center,r.mul(axis,r.dot(r.sub(joint,center),axis))),joint)
        delta = r.between(r.sub(point(c,tip),joint),toward)
        radians = 2*math.acos(min(1.,abs(delta[3])))
        if radians > .001:
            r.turn(pose,thumb,r.slerp((0.,0.,0.,1.),delta,min(1.,math.radians(9.)/radians)))
            edited.append(thumb)
    file = content/(package.removeprefix('/Game/')+'.uasset')
    shutil.copy2(file,backup/file.name)
    changes.append((clip, by_label[label].skeletal_mesh_component, pose, edited))

with unreal.ScopedEditorTransaction('Close fingers around crystal greataxe'):
    for clip, body, pose, edited in changes:
        controller = clip.get_editor_property('controller')
        controller.open_bracket('Close greataxe finger grip',True)
        try:
            for bone in edited:
                t = pose[bone]
                assert controller.set_bone_track_keys(bone,[V(*t['p'])]*2,[unreal.Quat(*t['q'])]*2,[V(*t['s'])]*2,True),bone
        finally:
            controller.close_bracket(True)
        assert unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
        unreal.CelestBreathingEditorLibrary.preview_animation_pose(body,clip,0.)
        actual = sample_pose(clip,0)
        assert all(abs(r.dot(actual[bone]['q'],pose[bone]['q'])) > .9999 for bone in edited)
assert levels.save_current_level()
unreal.log('[CrystalAxeFingers] Saved both grips; backup '+str(backup))
