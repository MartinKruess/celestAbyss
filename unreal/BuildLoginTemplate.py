"""Rebuild only the editable login Widget Blueprint in the current editor project.

Run in an isolated editor/commandlet after backing up Content/UI/WBP_Login.uasset.
This does not start a game, connect to the backend or change other assets.
"""
import unreal
from pathlib import Path

icon_sources = Path(__file__).resolve().parent / 'UI' / 'Icons' / 'Lucide'
for filename, asset_name in [('eye.png', 'T_LucideEye'), ('eye-off.png', 'T_LucideEyeOff')]:
    task = unreal.AssetImportTask()
    task.filename = str(icon_sources / filename)
    task.destination_path = '/Game/UI/Icons'
    task.destination_name = asset_name
    task.automated = True
    task.replace_existing = True
    task.save = False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.load_asset('/Game/UI/Icons/' + asset_name)
    if not isinstance(texture, unreal.Texture2D):
        raise RuntimeError('Lucide icon import failed: ' + asset_name)
    texture.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    unreal.EditorAssetLibrary.save_loaded_asset(texture)

if not unreal.CelestUiEditorLibrary.rebuild_login_template('/Game/UI/WBP_Login'):
    raise RuntimeError('Login template compilation or save failed')
unreal.log('[CelestUI] Editable login template built, compiled and saved.')
