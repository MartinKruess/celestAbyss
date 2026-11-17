"""Import the supplied companion emblem for the inventory sidebar."""
from pathlib import Path
import unreal as u

folder = '/Game/UI/Icons/Inventory'
file = Path(__file__).with_name('UI') / 'Icons' / 'Inventory' / 'T_InventoryBeast.png'
task = u.AssetImportTask()
task.filename = str(file)
task.destination_path = folder
task.automated = True
task.replace_existing = True
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
texture = u.load_asset(folder + '/T_InventoryBeast')
assert isinstance(texture, u.Texture2D)
texture.set_editor_property('lod_group', u.TextureGroup.TEXTUREGROUP_UI)
texture.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_EDITOR_ICON)
texture.set_editor_property('mip_gen_settings', u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
assert u.EditorAssetLibrary.save_loaded_asset(texture, False)
u.log('INVENTORY_BEAST_ICON_SAVED')
