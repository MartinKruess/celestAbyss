"""Bake separately named Quinn shield skill clips in the isolated host."""
import json
from pathlib import Path
import unreal
root=Path('D:/Projects/celestAbyss');assert Path(unreal.Paths.project_dir()).resolve()==(root/'unreal/FrontendApiHost').resolve()
source=unreal.load_asset('/Game/Weapon_Shield_Animations/Mesh/SK_Mannequin')
target=unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple')
folder='/Game/Combat/Animations/Shield';tools=unreal.AssetToolsHelpers.get_asset_tools();rigs=[]
for name,mesh in [('IK_Shield_Source',source),('IK_Shield_Quinn',target)]:
    assert not unreal.EditorAssetLibrary.does_asset_exist(folder+'/'+name)
    rig=tools.create_asset(name,folder,unreal.IKRigDefinition,unreal.IKRigDefinitionFactory());assert rig
    c=unreal.IKRigController.get_controller(rig);assert c.set_skeletal_mesh(mesh);assert c.apply_auto_generated_retarget_definition()
    unreal.EditorAssetLibrary.save_loaded_asset(rig,False);rigs.append(rig)
rt=tools.create_asset('RTG_Shield_Quinn',folder,unreal.IKRetargeter,unreal.IKRetargetFactory());assert rt
c=unreal.IKRetargeterController.get_controller(rt)
for side,rig,mesh in [(unreal.RetargetSourceOrTarget.SOURCE,rigs[0],source),(unreal.RetargetSourceOrTarget.TARGET,rigs[1],target)]:
    c.set_ik_rig(side,rig);c.set_preview_mesh(side,mesh)
c.add_default_ops();c.auto_map_chains(unreal.AutoMapChainType.FUZZY,True);c.auto_align_all_bones(unreal.RetargetSourceOrTarget.TARGET)
unreal.EditorAssetLibrary.save_loaded_asset(rt,False)
registry=unreal.AssetRegistryHelpers.get_asset_registry()
paths=['/Game/Weapon_Shield_Animations/Animations/Anim_Weapon_Shield_Attack_06','/Game/Combat/Animations/Prototypes/A_ShieldStorm_RunInsert_Draft','/Game/Combat/Animations/Prototypes/A_ShieldStorm_RunLoop_Draft']
desired=['A_Knight_094_Schildstoss_Quinn','A_ShieldStorm_Quinn','A_ShieldStorm_Run_Quinn']
clips=[]
for path,name in zip(paths,desired):
    original=unreal.load_asset(path);assert original
    inputs=unreal.IKRetargetBatchOperationInputs()
    inputs.set_editor_property('assets_to_retarget',[registry.get_asset_by_object_path(original.get_path_name())])
    for key,value in [('source_mesh',source),('target_mesh',target),('ik_retarget_asset',rt),('target_path',folder),('prefix','RT_'),('include_referenced_assets',False),('overwrite_existing_files',False)]:inputs.set_editor_property(key,value)
    results=unreal.IKRetargetBatchOperation.run_batch_retarget(inputs);assert len(results)==1
    clip=results[0].get_asset();assert tools.rename_assets([unreal.AssetRenameData(clip,folder,name)])
    assert clip.get_skeleton()==target.get_editor_property('skeleton')
    clip.set_editor_property('enable_root_motion',False);unreal.EditorAssetLibrary.save_loaded_asset(clip,False);clips.append(clip)
def segment(clip,name,start,end):
    result=unreal.EditorAssetLibrary.duplicate_asset(clip.get_path_name(),folder+'/'+name);assert result
    model=clip.get_editor_property('data_model_interface');fps=model.get_frame_rate();rate=fps.numerator/fps.denominator
    names=[str(n) for n in model.get_bone_track_names()]
    poses=[unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,f/rate,unreal.AnimPoseEvaluationOptions()) for f in range(start,end+1)]
    ctrl=result.get_editor_property('controller');ctrl.open_bracket('Extract authored shield phase',False)
    try:
        ctrl.set_frame_rate(fps,False);ctrl.set_number_of_frames(unreal.FrameNumber(end-start),False)
        for n in names:
            transforms=[unreal.AnimPoseExtensions.get_bone_pose(p,n,unreal.AnimPoseSpaces.LOCAL) for p in poses]
            assert ctrl.set_bone_track_keys(n,[t.translation for t in transforms],[t.rotation for t in transforms],[t.scale3d for t in transforms],False)
    finally:ctrl.close_bracket(False)
    result.set_editor_property('enable_root_motion',False);assert unreal.EditorAssetLibrary.save_loaded_asset(result,False)
    return result
clips+=[segment(clips[1],'A_ShieldStorm_Start_Quinn',0,7),segment(clips[1],'A_ShieldStorm_Finish_Quinn',40,80)]
report=[{'asset':a.get_path_name(),'seconds':a.get_play_length(),'skeleton':a.get_skeleton().get_path_name()} for a in clips]
(root/'tmp/shield-storm/retarget.json').write_text(json.dumps(report,indent=2));unreal.log('[ShieldSkills] Five Quinn clips saved; sources unchanged.')
