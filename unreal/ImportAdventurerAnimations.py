"""Import the two selected weapon rolls into the isolated review project."""
import hashlib, json
from pathlib import Path
import unreal

root=Path('D:/Projects/celestAbyss')
assert Path(unreal.Paths.project_dir()).resolve()==root/'tmp/DownloadedAnimationReview'
tools=unreal.AssetToolsHelpers.get_asset_tools()
previous=json.loads((root/'tmp/crossbow-download-import.json').read_text())
source=unreal.load_asset(previous[0]['sourceMesh'])
target=unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple')
retarget=unreal.load_asset('/Game/WeaponReview20261102/Rigs/RTG_Weapon20261102_Mixamo_Quinn')
assert source and target and retarget
registry=unreal.AssetRegistryHelpers.get_asset_registry()
report=[]
for file,name in [('Standing Melee Attack Horizontal.fbx', 'A_Standing_Melee_Attack_Horizontal'), ('Standing Melee Attack Downward.fbx', 'A_Standing_Melee_Attack_Downward'), ('Standing Melee Attack Backhand.fbx', 'A_Standing_Melee_Attack_Backhand'), ('Standing Melee Combo Attack Ver. 1.fbx', 'A_Standing_Melee_Combo_Attack_Ver_1'), ('Standing Melee Combo Attack Ver. 2.fbx', 'A_Standing_Melee_Combo_Attack_Ver_2'), ('Standing Melee Combo Attack Ver. 3.fbx', 'A_Standing_Melee_Combo_Attack_Ver_3'), ('Standing Melee Attack 360 High.fbx', 'A_Standing_Melee_Attack_360_High'), ('Standing Block Idle.fbx', 'A_Standing_Block_Idle')]:
    folder='/Game/AdventurerReview20261106/Source/'+name
    options=unreal.FbxImportUI()
    for key,value in dict(automated_import_should_detect_type=False,import_as_skeletal=True,
                          import_mesh=False,import_animations=True,import_materials=False,
                          import_textures=False,skeleton=source.get_editor_property('skeleton'),
                          mesh_type_to_import=unreal.FBXImportType.FBXIT_ANIMATION).items():
        options.set_editor_property(key,value)
    options.anim_sequence_import_data.set_editor_property('use_default_sample_rate',False)
    options.anim_sequence_import_data.set_editor_property('custom_sample_rate',60)
    task=unreal.AssetImportTask()
    task.filename=str(root/'unreal/ArtSource/Animations/Adventurer20261106'/file)
    task.destination_path=folder;task.destination_name=name;task.automated=True
    task.replace_existing=False;task.save=True;task.options=options;task.factory=unreal.FbxFactory()
    tools.import_asset_tasks([task])
    clips=[a.get_asset() for a in registry.get_assets_by_path(folder,True)
           if isinstance(a.get_asset(),unreal.AnimSequence)]
    selected=[a for a in clips if 'mixamo_com' in a.get_name().lower()]
    if not selected and len(clips)==1:selected=clips
    assert len(selected)==1,[(a.get_name()) for a in clips]
    inputs=unreal.IKRetargetBatchOperationInputs()
    for key,value in dict(assets_to_retarget=[registry.get_asset_by_object_path(selected[0].get_path_name())],
                          source_mesh=source,target_mesh=target,ik_retarget_asset=retarget,
                          target_path='/Game/AdventurerReview20261106/Quinn',prefix='RT_',
                          include_referenced_assets=False,overwrite_existing_files=False).items():
        inputs.set_editor_property(key,value)
    results=unreal.IKRetargetBatchOperation.run_batch_retarget(inputs)
    assert len(results)==1
    clip=tools.duplicate_asset(name,'/Game/Combat/Animations/Adventurer/Candidates',results[0].get_asset())
    assert clip
    digest=hashlib.sha256(Path(task.filename).read_bytes()).hexdigest()
    unreal.EditorAssetLibrary.set_metadata_tag(clip,'Celest.SourceFile',file)
    unreal.EditorAssetLibrary.set_metadata_tag(clip,'Celest.SourceSHA256',digest)
    unreal.EditorAssetLibrary.set_metadata_tag(clip,'Celest.Status','Weapon animation candidate; no gameplay binding')
    unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
    samples=[]
    for i in range(13):
        pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.get_play_length()*i/12,unreal.AnimPoseEvaluationOptions())
        samples.append({bone:list(unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD).translation.to_tuple())
                        for bone in ['root','pelvis','hand_l','hand_r','foot_l','foot_r']})
    report.append(dict(file=file,asset=clip.get_path_name(),sourceSHA256=digest,
                       seconds=clip.get_play_length(),frames=unreal.AnimationLibrary.get_num_frames(clip),samples=samples))
(root/'unreal/ArtSource/Animations/Adventurer20261106/manifest.json').write_text(json.dumps(report,indent=2))

unreal.SystemLibrary.quit_editor()
