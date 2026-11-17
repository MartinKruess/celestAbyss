"""Keep reviewed downloads as candidates, without binding or replacing game skills."""
import hashlib,json,re
from pathlib import Path
import unreal
root=Path('D:/Projects/celestAbyss')
assert Path(unreal.Paths.project_dir()).resolve()==(root/'tmp/DownloadedAnimationReview').resolve()
entries=json.loads((root/'tmp/downloaded-animation-retarget.json').read_text())
originals=json.loads((root/'tmp/downloaded-animation-import.json').read_text())
assert len(entries)==len(originals)==14
folder='/Game/Combat/Animations/Candidates/Mixamo20261029'
unreal.AssetRegistryHelpers.get_asset_registry().search_all_assets(True)
tools=unreal.AssetToolsHelpers.get_asset_tools()
packages=['/Game/Characters/Mannequins/Meshes/SK_Mannequin','/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple']
manifest=[]
for original,entry in zip(originals,entries):
    stem=re.sub('[^A-Za-z0-9_]','_',Path(original['file']).stem)
    name='A_Mixamo_'+stem
    package=folder+'/'+name
    assert not unreal.EditorAssetLibrary.does_asset_exist(package), 'Never overwrite a prior candidate'
    source=root/'unreal/ArtSource/Animations/Downloads20261029'/original['file']
    digest=hashlib.sha256(source.read_bytes()).hexdigest()
    animation=tools.duplicate_asset(name,folder,unreal.load_asset(entry['asset']))
    assert animation
    unreal.EditorAssetLibrary.set_metadata_tag(animation,'Celest.SourceSHA256',digest)
    unreal.EditorAssetLibrary.set_metadata_tag(animation,'Celest.CandidateStatus','Reviewed phases; gameplay, weapon grip and contacts not approved')
    unreal.EditorAssetLibrary.save_loaded_asset(animation,False)
    packages.append(package)
    manifest.append(dict(file=original['file'],sha256=digest,asset=animation.get_path_name(),seconds=animation.get_play_length(),
        frames=unreal.AnimationLibrary.get_num_frames(animation),sampleRate=60,gameplayBound=False))
options=unreal.MigrationOptions();options.set_editor_property('asset_conflict',unreal.AssetMigrationConflict.SKIP)
tools.migrate_packages(packages,str(root/'unreal/FrontendApiHost/Content'),options)
(root/'unreal/ArtSource/Animations/Downloads20261029/manifest.json').write_text(json.dumps(dict(
    reviewedOn='2026-10-29',sourceFolder='C:/Users/Nitram-PC/Downloads/animations',
    existingImportSourceMatches=0,existingAnimationCount=174,installedInLiveProject=False,
    status='Separate candidate library; existing approved animations preserved; gameplay integration pending.',animations=manifest),indent=2)+'\n')
unreal.log('[CelestDownloads] Fourteen candidate sequences archived in the repository; live game unchanged.')
