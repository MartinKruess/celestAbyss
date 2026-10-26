"""Import the supplied race emblems and create the separate character creation template."""
from pathlib import Path
import unreal
sources = Path(__file__).resolve().parent / 'UI' / 'Icons' / 'Races'
for race in ['Human', 'Aurora', 'Umbra', 'ArrowLeft']:
    task = unreal.AssetImportTask()
    task.filename = str(sources / (race.lower() + '-class-icon.png'))
    task.destination_path = '/Game/UI/Icons/Races'
    task.destination_name = 'T_Race' + race
    if race == 'ArrowLeft':
        task.filename = str(sources.parent / 'Lucide' / 'arrow-left.png')
        task.destination_path = '/Game/UI/Icons'
        task.destination_name = 'T_LucideArrowLeft'
    task.automated = True
    task.replace_existing = True
    task.save = False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.load_asset(task.destination_path + '/' + task.destination_name)
    if not isinstance(texture, unreal.Texture2D):
        raise RuntimeError('Race emblem import failed')
    texture.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    unreal.EditorAssetLibrary.save_loaded_asset(texture)
if not unreal.CelestUiEditorLibrary.build_character_creation_template():
    raise RuntimeError('Character creation template did not compile/save')
unreal.log('[CelestUI] Separate character creation template and three race emblems saved.')
