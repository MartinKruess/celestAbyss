"""Import prepared class and inventory artwork outside PIE; originals stay in Downloads."""
from pathlib import Path
import unreal

if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world():
    raise RuntimeError('Stop PIE before importing and saving the icon assets.')
source=Path(__file__).parent/'UI/Icons/ClassEmblems'
for filename in source.glob('*.png'):
    name='T_Class_'+filename.stem
    task=unreal.AssetImportTask()
    task.filename=str(filename); task.destination_path='/Game/UI/Icons/ClassEmblems'
    task.destination_name=name; task.automated=True; task.replace_existing=True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture=unreal.load_asset(task.destination_path+'/'+name)
    if not isinstance(texture,unreal.Texture2D): raise RuntimeError('Import failed: '+name)
    texture.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    if not unreal.EditorAssetLibrary.save_loaded_asset(texture): raise RuntimeError('Save failed: '+name)
unreal.log('[CelestClassEmblems] Class and inventory artwork imported and saved.')
