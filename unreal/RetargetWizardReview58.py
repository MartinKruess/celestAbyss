"""Bake spell candidates onto Quinn in isolated staging. Source rigs remain in staging only."""
import json
from pathlib import Path
import unreal

stage=Path('D:/Projects/celestAbyss/tmp/WizardAnimationReview')
registry=unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
tools=unreal.AssetToolsHelpers.get_asset_tools()
source=unreal.load_asset('/Game/BattleWizardPolyart/Meshes/WizardSM')
target=unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple')
if source is None or target is None: raise RuntimeError('Missing preview meshes.')
folder='/Game/WizardReview/Rigs'
rigs=[]
for name,mesh in [('IK_Wizard',source),('IK_Quinn',target)]:
    rig=unreal.load_asset(folder+'/'+name)
    if not rig: rig=tools.create_asset(name,folder,unreal.IKRigDefinition,unreal.IKRigDefinitionFactory())
    controller=unreal.IKRigController.get_controller(rig)
    if not controller.set_skeletal_mesh(mesh): raise RuntimeError('Cannot set retarget mesh.')
    if not controller.apply_auto_generated_retarget_definition(): raise RuntimeError('Cannot characterize skeleton: '+name)
    unreal.EditorAssetLibrary.save_loaded_asset(rig,False)
    rigs.append(rig)
retarget=unreal.load_asset(folder+'/RTG_Wizard_Quinn')
if not retarget: retarget=tools.create_asset('RTG_Wizard_Quinn',folder,unreal.IKRetargeter,unreal.IKRetargetFactory())
controller=unreal.IKRetargeterController.get_controller(retarget)
controller.set_ik_rig(unreal.RetargetSourceOrTarget.SOURCE,rigs[0])
controller.set_ik_rig(unreal.RetargetSourceOrTarget.TARGET,rigs[1])
controller.set_preview_mesh(unreal.RetargetSourceOrTarget.SOURCE,source)
controller.set_preview_mesh(unreal.RetargetSourceOrTarget.TARGET,target)
controller.add_default_ops()
controller.auto_map_chains(unreal.AutoMapChainType.FUZZY,True)
controller.auto_align_all_bones(unreal.RetargetSourceOrTarget.TARGET)
unreal.EditorAssetLibrary.save_loaded_asset(retarget,False)
metadata=json.loads((stage/'candidates.json').read_text(encoding='utf-8'))
inputs=unreal.IKRetargetBatchOperationInputs()
inputs.set_editor_property('assets_to_retarget',[registry.get_asset_by_object_path(entry['package']+'.'+entry['package'].split('/')[-1]) for entry in metadata])
inputs.set_editor_property('source_mesh',source)
inputs.set_editor_property('target_mesh',target)
inputs.set_editor_property('ik_retarget_asset',retarget)
inputs.set_editor_property('target_path','/Game/Combat/Animations/Wizard')
inputs.set_editor_property('prefix','A_Herby_')
inputs.set_editor_property('include_referenced_assets',False)
inputs.set_editor_property('overwrite_existing_files',True)
results=unreal.IKRetargetBatchOperation.run_batch_retarget(inputs)
report=[]
for result in results:
    asset=result.get_asset()
    unreal.EditorAssetLibrary.save_loaded_asset(asset,False)
    report.append({'asset':asset.get_path_name(),'seconds':asset.get_play_length(),'skeleton':asset.get_editor_property('skeleton').get_path_name()})
if len(report)!=len(metadata): raise RuntimeError('Retarget count mismatch: '+str(len(report)))
(stage/'retargeted.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
unreal.log('[CelestWizard] Wizard library baked onto Quinn; not installed into the game.')
