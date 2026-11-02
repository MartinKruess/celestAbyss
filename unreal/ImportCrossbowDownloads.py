"""Import downloaded Mixamo sources into the isolated review project only."""
import json,re
from pathlib import Path
import unreal
root=Path('D:/Projects/celestAbyss')
assert Path(unreal.Paths.project_dir()).resolve()==(root/'tmp/DownloadedAnimationReview').resolve()
source=root/'unreal/ArtSource/Animations/Weapons20261102'
tools=unreal.AssetToolsHelpers.get_asset_tools()
report=[]
previous=json.loads((root/'tmp/downloaded-animation-import.json').read_text())
unreal._download_source_mesh=unreal.load_asset(previous[0]['sourceMesh'])
skeleton=unreal._download_source_mesh.get_editor_property('skeleton')
for file in sorted(source.glob('*.fbx')):
    name=re.sub('[^A-Za-z0-9_]','_',file.stem)
    options=unreal.FbxImportUI()
    options.set_editor_property('automated_import_should_detect_type',False)
    options.set_editor_property('import_as_skeletal',True)
    options.set_editor_property('import_mesh',skeleton is None)
    options.set_editor_property('import_animations',True)
    options.set_editor_property('import_materials',False)
    options.set_editor_property('import_textures',False)
    options.anim_sequence_import_data.set_editor_property('use_default_sample_rate',False)
    options.anim_sequence_import_data.set_editor_property('custom_sample_rate',60)
    options.set_editor_property('mesh_type_to_import',unreal.FBXImportType.FBXIT_SKELETAL_MESH if skeleton is None else unreal.FBXImportType.FBXIT_ANIMATION)
    if skeleton:options.set_editor_property('skeleton',skeleton)
    task=unreal.AssetImportTask()
    task.filename=str(file);task.destination_path='/Game/WeaponReview20261102/Source/'+name
    task.destination_name=name;task.automated=True;task.replace_existing=True;task.save=True
    task.options=options;task.factory=unreal.FbxFactory()
    tools.import_asset_tasks([task])
    registry=unreal.AssetRegistryHelpers.get_asset_registry()
    assets=[entry.get_asset() for entry in registry.get_assets_by_path(task.destination_path,True)]
    for generated in assets:unreal.EditorAssetLibrary.save_loaded_asset(generated,False)
    meshes=[a for a in assets if isinstance(a,unreal.SkeletalMesh)]
    animations=[a for a in assets if isinstance(a,unreal.AnimSequence)]
    if meshes:
        unreal._download_source_mesh=meshes[0]
        skeleton=meshes[0].get_editor_property('skeleton')
    assert animations, 'No animation imported: '+str(file)
    # Mixamo exports also contain the model's original Take 001. Review the named download take.
    preferred=[a for a in animations if 'mixamo_com' in a.get_name().lower()]
    if not preferred and len(animations)==1:preferred=animations
    assert len(preferred)==1, 'Ambiguous downloaded animation take: '+str(file)
    for animation in preferred:
        report.append(dict(file=file.name,asset=animation.get_path_name(),seconds=animation.get_play_length(),
            frames=unreal.AnimationLibrary.get_num_frames(animation),skeleton=animation.get_skeleton().get_path_name(),
            sourceMesh=unreal._download_source_mesh.get_path_name(),otherTakes=[a.get_path_name() for a in animations if a!=animation]))
(root/'tmp/crossbow-download-import.json').write_text(json.dumps(report,indent=2))
unreal.log('[CelestDownloads] Imported '+str(len(report))+' animation candidates into isolated staging.')
