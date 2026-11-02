"""Create separate Quinn candidates; never replace approved game animations."""
import json
from pathlib import Path
import unreal
root=Path('D:/Projects/celestAbyss')
assert Path(unreal.Paths.project_dir()).resolve()==(root/'tmp/DownloadedAnimationReview').resolve()
entries=json.loads((root/'tmp/crossbow-download-import.json').read_text())
source=unreal.load_asset(entries[0]['sourceMesh'])
target=unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple')
tools=unreal.AssetToolsHelpers.get_asset_tools();rigs=[]
for name,mesh in [('IK_Weapon20261102_Mixamo',source),('IK_Weapon20261102_Quinn',target)]:
    rig=tools.create_asset(name,'/Game/WeaponReview20261102/Rigs',unreal.IKRigDefinition,unreal.IKRigDefinitionFactory())
    assert rig
    controller=unreal.IKRigController.get_controller(rig)
    assert controller.set_skeletal_mesh(mesh)
    assert controller.apply_auto_generated_retarget_definition(), 'Automatic rig definition failed: '+name
    unreal.EditorAssetLibrary.save_loaded_asset(rig,False);rigs.append(rig)
retarget=tools.create_asset('RTG_Weapon20261102_Mixamo_Quinn','/Game/WeaponReview20261102/Rigs',unreal.IKRetargeter,unreal.IKRetargetFactory())
controller=unreal.IKRetargeterController.get_controller(retarget)
for side,rig,mesh in [(unreal.RetargetSourceOrTarget.SOURCE,rigs[0],source),(unreal.RetargetSourceOrTarget.TARGET,rigs[1],target)]:
    controller.set_ik_rig(side,rig);controller.set_preview_mesh(side,mesh)
controller.add_default_ops();controller.auto_map_chains(unreal.AutoMapChainType.FUZZY,True)
controller.auto_align_all_bones(unreal.RetargetSourceOrTarget.TARGET)
unreal.EditorAssetLibrary.save_loaded_asset(retarget,False)
registry=unreal.AssetRegistryHelpers.get_asset_registry()
inputs=unreal.IKRetargetBatchOperationInputs()
inputs.set_editor_property('assets_to_retarget',[registry.get_asset_by_object_path(e['asset']) for e in entries])
inputs.set_editor_property('source_mesh',source);inputs.set_editor_property('target_mesh',target)
inputs.set_editor_property('ik_retarget_asset',retarget)
inputs.set_editor_property('target_path','/Game/WeaponReview20261102/Quinn')
inputs.set_editor_property('prefix','A_Download_')
inputs.set_editor_property('include_referenced_assets',False)
inputs.set_editor_property('overwrite_existing_files',False)
results=unreal.IKRetargetBatchOperation.run_batch_retarget(inputs)
report=[]
for result in results:
    animation=result.get_asset();unreal.EditorAssetLibrary.save_loaded_asset(animation,False)
    report.append(dict(asset=animation.get_path_name(),seconds=animation.get_play_length(),
        frames=unreal.AnimationLibrary.get_num_frames(animation),skeleton=animation.get_skeleton().get_path_name()))
assert len(report)==len(entries)
(root/'tmp/crossbow-download-retarget.json').write_text(json.dumps(report,indent=2))
unreal.log('[CelestDownloads] '+str(len(report))+' separate Quinn candidates baked; visual review still required.')
