import unreal,json
from pathlib import Path
root=Path('D:/Projects/celestAbyss')
assert Path(unreal.Paths.project_dir()).resolve()==root/'unreal/FrontendApiHost'
tools=unreal.AssetToolsHelpers.get_asset_tools();registry=unreal.AssetRegistryHelpers.get_asset_registry()
source=unreal.load_asset('/Game/Weapon_Shield_Animations/Mesh/SK_Mannequin');target=unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple');rt=unreal.load_asset('/Game/Combat/Animations/Shield/RTG_Shield_Quinn');assert source and target and rt
rows=[]
for i in range(1,6):
 name='A_Knight_SourceIdle_%02d'%i;dest='/Game/Combat/Animations/Knight/Candidates'
 clip=unreal.load_asset(dest+'/'+name)
 if not clip:
  original=unreal.load_asset('/Game/Weapon_Shield_Animations/Animations/Anim_Weapon_Shield_Idle_%02d'%i);assert original
  inputs=unreal.IKRetargetBatchOperationInputs()
  for k,v in dict(assets_to_retarget=[registry.get_asset_by_object_path(original.get_path_name())],source_mesh=source,target_mesh=target,ik_retarget_asset=rt,target_path=dest,prefix='RT_Knight_',include_referenced_assets=False,overwrite_existing_files=False).items():inputs.set_editor_property(k,v)
  result=unreal.IKRetargetBatchOperation.run_batch_retarget(inputs);assert len(result)==1
  clip=tools.duplicate_asset(name,dest,result[0].get_asset());assert clip
  unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
 rows.append(dict(asset=clip.get_path_name(),seconds=clip.get_play_length()))
(root/'tmp/knight-idle-candidates.json').write_text(json.dumps(rows,indent=2))
unreal.SystemLibrary.quit_editor()
