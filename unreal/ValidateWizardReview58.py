"""Check baked animation dependencies and sample standing spells before installing only animations."""
import json,math
from pathlib import Path
import unreal

stage=Path('D:/Projects/celestAbyss/tmp/WizardAnimationReview')
registry=unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
entries=json.loads((stage/'retargeted.json').read_text(encoding='utf-8'))
options=unreal.AssetRegistryDependencyOptions(include_soft_package_references=True,include_hard_package_references=True)
report={'animations':[],'external_dependencies':[],'spell_samples':{}}
first=unreal.load_asset(entries[0]['asset'].split('.')[0])
pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(first,0.,unreal.AnimPoseEvaluationOptions())
report['palm_offsets']={}
for side,handedness in [('r',1),('l',-1)]:
    hand=unreal.AnimPoseExtensions.get_bone_pose(pose,'hand_'+side,unreal.AnimPoseSpaces.WORLD)
    points={}
    for finger in ['middle','index','pinky']:
        point=unreal.AnimPoseExtensions.get_bone_pose(pose,finger+'_01_'+side,unreal.AnimPoseSpaces.WORLD).translation
        points[finger]=list(unreal.MathLibrary.inverse_transform_location(hand,point).to_tuple())
    f=points['middle'];a=[i-p for i,p in zip(points['index'],points['pinky'])]
    normal=[f[1]*a[2]-f[2]*a[1],f[2]*a[0]-f[0]*a[2],f[0]*a[1]-f[1]*a[0]]
    length=math.sqrt(sum(n*n for n in normal))
    report['palm_offsets'][side]=[v+handedness*n/length*10 for v,n in zip(f,normal)]
for entry in entries:
    package=entry['asset'].split('.')[0]
    asset=unreal.load_asset(package)
    if not isinstance(asset,unreal.AnimSequence): raise RuntimeError('Not a baked animation: '+package)
    if entry['skeleton']!='/Game/Characters/Mannequins/Meshes/SK_Mannequin.SK_Mannequin': raise RuntimeError('Wrong target skeleton.')
    dependencies=[str(name) for name in registry.get_dependencies(package,options)]
    unexpected=[name for name in dependencies if name.startswith('/Game/') and not name.startswith('/Game/Characters/') and not name.startswith('/Game/Combat/Animations/Wizard/')]
    if unexpected: raise RuntimeError('Baked animation still depends on source: '+str(unexpected))
    report['external_dependencies']+=dependencies
    report['animations'].append({'package':package,'seconds':asset.get_play_length(),'dependencies':dependencies})
    if 'Attack' in asset.get_name() and 'Jump' not in asset.get_name():
        samples=[]
        for frame in range(unreal.AnimationLibrary.get_num_frames(asset)+1):
            time=min(asset.get_play_length(),frame/30.)
            pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(asset,time,unreal.AnimPoseEvaluationOptions())
            sample={'time':time}
            for bone in ['root','pelvis','hand_r','hand_l','lowerarm_r','foot_r','foot_l']:
                transform=unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD)
                sample[bone]=list(transform.translation.to_tuple())
                if bone=='hand_r':
                    sample['right_fingers']=list(unreal.MathLibrary.transform_direction(transform,unreal.Vector(-1,0,0)).to_tuple())
            if not all(math.isfinite(value) for bone in ['root','pelvis','hand_r','hand_l','lowerarm_r','foot_r','foot_l'] for value in sample[bone]): raise RuntimeError('Invalid pose: '+package)
            samples.append(sample)
        report['spell_samples'][asset.get_name()]=samples
report['external_dependencies']=sorted(set(report['external_dependencies']))
(stage/'validated.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
unreal.log('[CelestWizard] Baked library validated; no source-character dependencies remain.')
