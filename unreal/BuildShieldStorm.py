"""Shield-charge animation draft in isolated host; source and gameplay unchanged."""
import copy,json,math,hashlib
from pathlib import Path
import unreal
ROOT=Path('D:/Projects/celestAbyss')
assert Path(unreal.Paths.project_dir()).resolve()==(ROOT/'unreal/FrontendApiHost').resolve()
assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
OUT=ROOT/'tmp/shield-storm'
attack=json.loads((OUT/'Anim_Weapon_Shield_Attack_stormforwards.json').read_text())
run=json.loads((OUT/'Anim_Weapon_Shield_Run.json').read_text())
names=attack['names']; source=attack['frames']; hold=source[3]
def mixv(a,b,t):return [x+(y-x)*t for x,y in zip(a,b)]
def qmul(a,b):
    x,y,z,w=a;X,Y,Z,W=b
    return [w*X+x*W+y*Z-z*Y,w*Y-x*Z+y*W+z*X,w*Z+x*Y-y*X+z*W,w*W-x*X-y*Y-z*Z]
def inv(q):return [-q[0],-q[1],-q[2],q[3]]
def slerp(a,b,t):
    d=sum(x*y for x,y in zip(a,b))
    if d<0:b=[-x for x in b];d=-d
    if d>.9995:q=mixv(a,b,t)
    else:
        angle=math.acos(max(-1,min(1,d)))
        q=[(x*math.sin((1-t)*angle)+y*math.sin(t*angle))/math.sin(angle) for x,y in zip(a,b)]
    length=math.sqrt(sum(x*x for x in q));return [x/length for x in q]
def blend(a,b,t):return {n:{'p':mixv(a[n]['p'],b[n]['p'],t),'q':slerp(a[n]['q'],b[n]['q'],t),'s':mixv(a[n]['s'],b[n]['s'],t)} for n in names}
def sample(frames,index):
    lo=min(int(index),len(frames)-1);hi=min(lo+1,len(frames)-1)
    return blend(frames[lo],frames[hi],index-lo)
def running(index):
    legs=sample(run['frames'],index)
    pose=copy.deepcopy(hold)
    for n in names:
        if n=='pelvis' or n.startswith(('thigh','calf','foot','ball','ik_foot')):pose[n]=copy.deepcopy(legs[n])
    # Keep the authored shield/upper-body direction while pelvis follows the run.
    pose['spine_01']['q']=qmul(qmul(inv(pose['pelvis']['q']),hold['pelvis']['q']),hold['spine_01']['q'])
    return pose
loop=[running(i*1.5) for i in range(17)]
assert all(max(abs(x-y) for x,y in zip(loop[0][n]['q'],loop[-1][n]['q']))<.001 for n in names)
entry=[blend(hold,loop[0],(i/4)**2*(3-2*i/4)) for i in range(1,5)]
exit=[blend(loop[-1],hold,(i/4)**2*(3-2*i/4)) for i in range(1,5)]
insert=entry+loop[1:]+loop[1:]+exit
frames=source[:4]+insert+source[4:]
assert frames[:4]==source[:4] and frames[4+len(insert):]==source[4:]
asset='/Game/Combat/Animations/Prototypes/A_ShieldStorm_RunInsert_Draft'
loopasset='/Game/Combat/Animations/Prototypes/A_ShieldStorm_RunLoop_Draft'
src=unreal.load_asset(attack['asset']); assert src
def save(path,poses):
    assert not unreal.EditorAssetLibrary.does_asset_exist(path), 'Draft already exists; preserve before rebuilding'
    anim=unreal.EditorAssetLibrary.duplicate_asset(src.get_path_name(),path);assert anim
    controller=anim.get_editor_property('controller')
    rate=anim.get_editor_property('platform_target_frame_rate');rate.set_editor_property('default',unreal.FrameRate(30,1))
    controller.open_bracket('Shield storm run insert draft',False)
    try:
        controller.set_frame_rate(unreal.FrameRate(30,1),False)
        controller.set_number_of_frames(unreal.FrameNumber(len(poses)-1),False)
        for n in names:
            # Translation lengths stay authored; only pelvis/IK positions blend.
            assert controller.set_bone_track_keys(n,[unreal.Vector(*p[n]['p']) for p in poses],[unreal.Quat(*p[n]['q']) for p in poses],[unreal.Vector(*p[n]['s']) for p in poses],False),n
    finally:controller.close_bracket(False)
    anim.set_editor_property('enable_root_motion',False)
    assert unreal.EditorAssetLibrary.save_loaded_asset(anim,False)
    return anim
draft=save(asset,frames);save(loopasset,loop)
# Verify saved source portions, quaternion normalization and segment continuity.
errors=[]
for f,pose in enumerate(frames):
    for n,tr in pose.items():
        assert all(math.isfinite(v) for values in tr.values() for v in values)
        assert abs(sum(v*v for v in tr['q'])-1)<.001
for outframe,original in [(i,i) for i in range(4)]+[(i+len(insert),i) for i in range(4,len(source))]:
    pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(draft,outframe/30,unreal.AnimPoseEvaluationOptions())
    for n in names:
        tr=unreal.AnimPoseExtensions.get_bone_pose(pose,n,unreal.AnimPoseSpaces.LOCAL)
        p=[tr.translation.x,tr.translation.y,tr.translation.z]
        errors.append(max(abs(x-y) for x,y in zip(p,source[original][n]['p'])))
assert max(errors)<.05,max(errors)
report={'asset':asset,'loopAsset':loopasset,'source':attack['asset'],'skeleton':attack['skeleton'],'fps':30,'seconds':draft.get_play_length(),'sourceInsertAfterFrame':3,'insertFrames':len(insert),'runCycleSeconds':16/30,'previewRunCycles':2,'sourceRemainderPreserved':True,'savedOriginalTranslationErrorCm':max(errors),'scope':'Animation draft only; no skill, collision, movement or damage binding; in-place run; UE4 source skeleton, not Quinn-retargeted','phases':{'originalStart':[0,3],'entry':[4,7],'run':[8,39],'exit':[40,43],'originalRemainder':[44,80]}}
(OUT/'draft-report.json').write_text(json.dumps(report,indent=2))
unreal.log('[ShieldStorm] Saved separate run-insert and run-loop drafts; source retained.')
