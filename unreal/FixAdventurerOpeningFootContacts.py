"""Plant support feet and retain lifted turn steps in the opening combo."""
import ast,copy,types,json,math,shutil,time
from pathlib import Path
import unreal
root=Path(__file__).resolve().parent.parent
assert Path(unreal.Paths.project_dir()).resolve()==root/'tmp/DownloadedAnimationReview'
assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
folder=root/'unreal/AnimationWork/Adventurer'
asset='/Game/Combat/Animations/Adventurer/Drafts/A_Adventurer_WhirlingBlade_Assembly_Draft'
clip=unreal.load_asset(asset);assert clip
assert asset not in [p.get_path_name() for p in unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()]
file=Path(unreal.Paths.project_content_dir())/(asset.replace('/Game/','')+'.uasset')
backup=folder/('BeforeOpeningContacts-'+str(time.time_ns()));backup.mkdir(parents=True);shutil.copy2(file,backup/file.name)
r=types.ModuleType('contact_rig');r.math=math
tree=ast.parse((root/'unreal/GestureRig.py').read_text())
exec(compile(ast.Module(body=[n for n in tree.body if isinstance(n,ast.FunctionDef)],type_ignores=[]),'GestureRig-functions','exec'),r.__dict__)
opts=unreal.AnimPoseEvaluationOptions();opts.set_editor_property('should_retarget',False);opts.set_editor_property('evaluate_curves',False)
count=unreal.AnimationLibrary.get_num_frames(clip)
sample=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,0.,opts)
r.names=[str(n) for n in unreal.AnimPoseExtensions.get_bone_names(sample)]
mesh=unreal.new_object(unreal.SkeletalMeshComponent);mesh.set_skeletal_mesh_asset(unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple'))
r.parents={n:str(mesh.get_parent_bone(n)) for n in r.names}
poses=[]
for i in range(count+1):
    p=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,i/60.,opts)
    poses.append({n:r.packed(unreal.AnimPoseExtensions.get_bone_pose(p,n,unreal.AnimPoseSpaces.LOCAL)) for n in r.names})
original=copy.deepcopy(poses);world=[r.components(p) for p in original[:165]]
r.rest=copy.deepcopy(world[0])
def smooth(t):
    t=max(0.,min(1.,t));return t*t*(3-2*t)
def lerp(a,b,t):return r.add(r.mul(a,1-t),r.mul(b,t))
goals=[];lowering=[]
for i in range(165):
    pose=poses[i];targets={}
    for side in ['l','r']:
        bone='foot_'+side;current=world[i][bone];anchor=world[0][bone]
        if side=='r':
            weight=1-smooth((i-104)/36)
            target=r.add(current['p'],r.mul(r.sub(anchor['p'],world[min(i,104)][bone]['p']),weight))
            rotation=r.slerp(current['q'],anchor['q'],weight)
        elif i<=60:
            target=anchor['p'];rotation=anchor['q']
        elif i<104:
            t=smooth((i-60)/44)
            target=r.add(current['p'],r.mul(r.sub(anchor['p'],world[60][bone]['p']),1-t))
            rotation=r.slerp(anchor['q'],current['q'],t)
        elif i<=140:
            target=world[104][bone]['p'];rotation=world[104][bone]['q']
        else:
            t=smooth((i-140)/24)
            target=lerp(world[104][bone]['p'],current['p'],t)
            target=r.add(target,(0,0,7*math.sin(math.pi*t)))
            rotation=r.slerp(world[104][bone]['q'],current['q'],t)
        targets[side]=(target,rotation)
    # Keep the knees short of full extension; lower pelvis only if reach requires it.
    drop=0.
    for side,(target,_) in targets.items():
        c=r.components(pose);hip=c['thigh_'+side]['p'];knee=c['calf_'+side]['p'];ankle=c['foot_'+side]['p']
        reach=r.length(r.sub(knee,hip))+r.length(r.sub(ankle,knee))-.2
        horizontal=(hip[0]-target[0])**2+(hip[1]-target[1])**2
        assert horizontal<reach*reach
        allowed=math.sqrt(reach*reach-horizontal)
        drop=max(drop,hip[2]-target[2]-allowed)
    assert drop<8.,('Excess pelvis correction',i,drop)
    if drop>0:
        c=r.components(pose);parent=c[r.parents['pelvis']]
        pose['pelvis']['p']=r.add(pose['pelvis']['p'],r.rotate(r.inv(parent['q']),(0,0,-drop)))
    lowering.append(max(0,drop))
    for side,(target,rotation) in targets.items():
        foot='foot_'+side
        original_hip=world[i]['thigh_'+side]['p'];original_knee=world[i]['calf_'+side]['p']
        pole=r.sub(original_knee,original_hip)
        r.rest[foot]['q']=rotation
        r.solve_leg(pose,side,target,pole)
    # Keep marker tracks on the newly solved feet, in their real parent space.
    for side in ['l','r']:
        c=r.components(pose);marker='ik_foot_'+side;foot='foot_'+side;parent=c[r.parents[marker]]
        pose[marker]['p']=r.rotate(r.inv(parent['q']),r.sub(c[foot]['p'],parent['p']))
        pose[marker]['q']=r.qmul(r.inv(parent['q']),c[foot]['q'])
    goals.append(targets)
changed=['pelvis']+[b+'_'+s for s in ['l','r'] for b in ['thigh','calf','foot','ik_foot']]
ctl=clip.get_editor_property('controller');ctl.open_bracket('Opening support contacts with lifted turn steps',False)
try:
    for bone in changed:
        assert ctl.set_bone_track_keys(bone,[unreal.Vector(*p[bone]['p']) for p in poses],[unreal.Quat(*p[bone]['q']) for p in poses],[unreal.Vector(*p[bone]['s']) for p in poses],False)
finally:ctl.close_bracket(False)
error=0.;preserved=0.;markers=0.
for i in range(count+1):
    p=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,i/60.,opts)
    after={n:r.packed(unreal.AnimPoseExtensions.get_bone_pose(p,n,unreal.AnimPoseSpaces.LOCAL)) for n in r.names}
    if i<165:
        c=r.components(after)
        for side,(target,_) in goals[i].items():
            error=max(error,r.length(r.sub(c['foot_'+side]['p'],target)))
            markers=max(markers,r.length(r.sub(c['ik_foot_'+side]['p'],c['foot_'+side]['p'])))
    for n in r.names:
        if n not in changed or i>=165:
            preserved=max(preserved,max(abs(x-y) for key in ['p','q','s'] for x,y in zip(after[n][key],original[i][n][key])))
assert error<.05 and markers<.05 and preserved<.001,(error,markers,preserved)
assert unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
report=dict(asset=asset,backup=str(backup),supportContacts=dict(left=[[0,60],[104,140]],right=[[0,104]]),leftLiftedReturnFrames=[140,164],maxFootTargetErrorCm=error,maxFootMarkerErrorCm=markers,maxPreservedLocalComponentError=preserved,maxRequiredPelvisLoweringCm=max(lowering),unchangedFromFrame=165,status='foot-contact draft; visual review pending')
(folder/'whirling-blade-opening-contacts.json').write_text(json.dumps(report,indent=2)+'\n')
unreal.log('[AdventurerContacts] '+json.dumps(report))
