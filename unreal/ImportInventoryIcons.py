"""Import official Lucide inventory action glyphs as tintable UI textures."""
from pathlib import Path
import unreal
source=Path(__file__).parent/'UI/Icons/Lucide'
for filename,name in [('swords','T_LucideSwords'),('layers','T_LucideLayers'),('arrow-up-to-line','T_LucideArrowUpToLine')]:
    task=unreal.AssetImportTask()
    task.filename=str(source/(filename+'.png'));task.destination_path='/Game/UI/Icons'
    task.destination_name=name;task.automated=True;task.replace_existing=True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture=unreal.load_asset('/Game/UI/Icons/'+name)
    if not isinstance(texture,unreal.Texture2D):raise RuntimeError('Icon import failed: '+name)
    texture.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    if not unreal.EditorAssetLibrary.save_loaded_asset(texture):raise RuntimeError('Icon not saved: '+name)
unreal.log('[CelestInventoryIcons] Three Lucide icons imported and saved.')
