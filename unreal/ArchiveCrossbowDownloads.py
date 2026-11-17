"""Archive distinct crossbow candidates and compare sampled skeletal motion."""
import unreal,json,hashlib,math
from pathlib import Path
root=Path('D:/Projects/celestAbyss')
entries=json.loads((root/'tmp/crossbow-download-retarget.json').read_text())
originals=json.loads((root/'tmp/crossbow-download-import.json').read_text())
names=['A_Crossbow_Run_Forward','A_Crossbow_Run_Forward_Alternative','A_Crossbow_Idle_Drawn','A_Crossbow_Rifle_Run']
folder='/Game/Combat/Animations/Crossbow/Working'
rows=[];packages=[]
for source,entry,name in zip(originals,entries,names):
    clip=unreal.load_asset(entry['asset']);asset=unreal.load_asset(folder+'/'+name) or unreal.AssetToolsHelpers.get_asset_tools().duplicate_asset(name,folder,clip)
    digest=hashlib.sha256((root/'unreal/ArtSource/Animations/Weapons20261102'/source['file']).read_bytes()).hexdigest()
    unreal.EditorAssetLibrary.set_metadata_tag(asset,'Celest.SourceFile',source['file'])
    unreal.EditorAssetLibrary.set_metadata_tag(asset,'Celest.SourceSHA256',digest)
    unreal.EditorAssetLibrary.set_metadata_tag(asset,'Celest.Status','Working derivative; weapon contacts and gameplay pending')
    unreal.EditorAssetLibrary.save_loaded_asset(asset,False);packages.append(folder+'/'+name)
    rows.append(dict(file=source['file'],asset=asset.get_path_name(),seconds=asset.get_play_length(),frames=unreal.AnimationLibrary.get_num_frames(asset),sourceSHA256=digest))
a,b=[unreal.load_asset(e['asset']) for e in rows[:2]]
max_position=0.;max_rotation=0.
for i in range(121):
    poses=[unreal.AnimPoseExtensions.get_anim_pose_at_time(c,c.get_play_length()*i/120,unreal.AnimPoseEvaluationOptions()) for c in [a,b]]
    for bone in unreal.AnimPoseExtensions.get_bone_names(poses[0]):
        t=[unreal.AnimPoseExtensions.get_bone_pose(p,bone,unreal.AnimPoseSpaces.LOCAL) for p in poses]
        max_position=max(max_position,(t[0].translation-t[1].translation).length())
        q=[x.rotation.to_tuple() for x in t];dot=min(1.,abs(sum(x*y for x,y in zip(*q)))/math.sqrt(sum(x*x for x in q[0])*sum(x*x for x in q[1])))
        max_rotation=max(max_rotation,math.degrees(2*math.acos(dot)))
report=dict(animations=rows,runComparison=dict(maxLocalPositionDifferenceCm=max_position,maxLocalRotationDifferenceDegrees=max_rotation,sameDuration=abs(a.get_play_length()-b.get_play_length())<1e-6),gameplayBound=False)
(root/'unreal/ArtSource/Animations/Weapons20261102/manifest.json').write_text(json.dumps(report,indent=2))
options=unreal.MigrationOptions();options.set_editor_property('asset_conflict',unreal.AssetMigrationConflict.SKIP)
for destination in [root/'unreal/FrontendApiHost/Content',Path('E:/CelestAbyss_UE/CelestAbyss/Content')]:
    unreal.AssetToolsHelpers.get_asset_tools().migrate_packages(packages,str(destination),options)
unreal.log('CROSSBOW_CANDIDATES_ARCHIVED '+json.dumps(report['runComparison']))
