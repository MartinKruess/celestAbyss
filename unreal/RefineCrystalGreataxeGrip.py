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


assets=unreal.EditorAssetLibrary
world=editor.get_editor_world()
assert world and world.get_name()=='L_CrystalGreataxeFourStances',world.get_name() if world else None
source=root/'unreal/ArtSource/Weapons/CrystalGreataxe/stances.json'
manifest=json.loads(source.read_text(encoding='utf8'))
backup=root/'unreal/AnimationWork/CrystalGreataxe'/('BeforeGripFit-'+str(time.time_ns()))
backup.mkdir(parents=True)
content=Path(unreal.Paths.project_content_dir())
def package_file(path,suffix):
    return content/(path.split('.')[0].removeprefix('/Game/')+suffix)
shutil.copy2(package_file(manifest['level'],'.umap'),backup/'L_CrystalGreataxeFourStances.umap')
shutil.copy2(source,backup/source.name)
by_label={actor.get_actor_label():actor for actor in actors.get_all_level_actors()}
track_names=[bone+'_'+side for side in 'lr' for bone in ('upperarm','lowerarm','hand')]+['ik_hand_l','ik_hand_r','ik_hand_gun']
def reject(v,axis):
    return r.sub(v,r.mul(axis,r.dot(v,axis)))
def move_wrist(pose,side,target):
    upper,lower,hand=(bone+'_'+side for bone in ('upperarm','lowerarm','hand'))
    c=r.components(pose)
    shoulder,elbow,wrist=[c[n]['p'] for n in (upper,lower,hand)]
    a=r.length(r.sub(elbow,shoulder)); b=r.length(r.sub(wrist,elbow))
    line=r.sub(target,shoulder); distance=r.length(line); direction=r.unit(line)
    assert abs(a-b)+.25<distance<a+b-.15,(side,distance,a+b)
    upper_direction=r.sub(elbow,shoulder)
    pole=r.unit(reject(upper_direction,direction))
    along=(a*a+distance*distance-b*b)/(2*distance)
    new_elbow=r.add(r.add(shoulder,r.mul(direction,along)),r.mul(pole,math.sqrt(a*a-along*along)))
    r.turn(pose,upper,r.between(upper_direction,r.sub(new_elbow,shoulder)))
    moved=r.components(pose)
    r.turn(pose,lower,r.between(r.sub(moved[hand]['p'],moved[lower]['p']),r.sub(target,new_elbow)))
    moved=r.components(pose)
    pose[hand]['q']=r.unit(r.qmul(r.inv(moved[lower]['q']),c[hand]['q']))
    assert r.length(r.sub(r.components(pose)[hand]['p'],target))<.002

def cup(c,side,shaft):
    wrist=c['hand_'+side]['p']
    knuckle=r.mul(r.add(c['index_01_'+side]['p'],c['pinky_01_'+side]['p']),.5)
    palm=r.unit(reject(r.sub(knuckle,wrist),shaft))
    bend=r.sub(c['middle_02_'+side]['p'],c['middle_01_'+side]['p'])
    bend=reject(reject(bend,shaft),palm)
    if r.length(bend)<.05:
        bend=reject(reject(r.sub(c['thumb_03_'+side]['p'],knuckle),shaft),palm)
    return r.unit(bend)

changes=[]
for key,label in [('Prepare','3  Annaeherung'),('Fight','4  Kampfbereit')]:
    item=next(row for row in manifest['states'] if row['state']==key)
    body=by_label[label].skeletal_mesh_component
    weapon=by_label[label+' - Kristallaxt'].static_mesh_component
    clip=unreal.load_asset(item['clip'])
    assert clip
    assert str(weapon.get_attach_socket_name())=='hand_r'
    pose=sample_pose(clip,0)
    before=r.components(pose)
    old_r=before['hand_r']
    dock_rotation=weapon.get_editor_property('relative_rotation').quaternion()
    dock_location=weapon.get_editor_property('relative_location')
    shaft_rotation=r.qmul(old_r['q'],tuple(dock_rotation.to_tuple()))
    shaft=r.unit(r.rotate(shaft_rotation,(0.,0.,1.)))
    shaft_center=r.add(old_r['p'],r.rotate(old_r['q'],tuple(dock_location.to_tuple())))
    lateral=r.unit(r.sub(before['upperarm_r']['p'],before['upperarm_l']['p']))
    forward=r.unit(reject(r.cross(lateral,up),shaft))
    adjustment=r.mul(forward,1.0)
    for side in 'rl':
        hand=before['hand_'+side]
        outward=r.mul(cup(before,side,shaft),1.6)
        travel=r.mul(shaft,-7. if side=='l' else 0.)
        move_wrist(pose,side,r.add(hand['p'],r.add(adjustment,r.sub(travel,outward))))
    c=r.components(pose)
    for marker,hand in [('ik_hand_gun','hand_r'),('ik_hand_l','hand_l'),('ik_hand_r','hand_r')]:
        parent=c[r.parents[marker]]
        pose[marker]['p']=r.rotate(r.inv(parent['q']),r.sub(c[hand]['p'],parent['p']))
        pose[marker]['q']=r.qmul(r.inv(parent['q']),c[hand]['q'])
    new_r=c['hand_r']
    new_dock=r.rotate(r.inv(new_r['q']),r.sub(r.add(shaft_center,adjustment),new_r['p']))
    new_rot=r.qmul(r.inv(new_r['q']),shaft_rotation)
    old_left=before['hand_l']['p']
    shift=r.dot(r.sub(c['hand_l']['p'],old_left),shaft)
    assert abs(shift+7.)<.03,shift
    file=package_file(item['clip'],'.uasset')
    shutil.copy2(file,backup/file.name)
    changes.append((key,item,body,weapon,clip,pose,new_dock,new_rot,shift))
with unreal.ScopedEditorTransaction('Fit crystal greataxe in both palms'):
    for key,item,body,weapon,clip,pose,new_dock,new_rot,shift in changes:
        ctl=clip.get_editor_property('controller')
        ctl.open_bracket('Fit '+key+' axe grip',True)
        try:
            for bone in track_names:
                t=pose[bone]
                assert ctl.set_bone_track_keys(bone,[V(*t['p'])]*2,[unreal.Quat(*t['q'])]*2,[V(*t['s'])]*2,True),bone
        finally:
            ctl.close_bracket(True)
        assert assets.save_loaded_asset(clip,False)
        unreal.CelestBreathingEditorLibrary.preview_animation_pose(body,clip,0.)
        weapon.modify()
        weapon.set_editor_property('relative_location',V(*new_dock))
        weapon.set_editor_property('relative_rotation',unreal.Quat(*new_rot).rotator())
        item.update(position=list(new_dock),rotation=list(weapon.get_editor_property('relative_rotation').to_tuple()),leftHandTowardPommelCm=round(-shift,2))
assert levels.save_current_level()
source.write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf8')
unreal.log('[CrystalAxeGrip] Saved Prepare and Fight; left hand 7 cm toward pommel; backup '+str(backup))

