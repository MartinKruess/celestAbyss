"""Import the downloaded, locally vendored static font faces into the client UI."""
from pathlib import Path
import unreal

source = Path(__file__).resolve().parent / 'UI' / 'Fonts'
if not source.is_dir():
    source = Path(__file__).resolve().parent.parent / 'ThirdParty' / 'Fonts'
faces = [
    ('Inter/Inter_18pt-Regular.ttf', 'InterRegular'),
    ('Inter/Inter_18pt-Medium.ttf', 'InterMedium'),
    ('Inter/Inter_18pt-SemiBold.ttf', 'InterSemibold'),
    ('Marcellus/Marcellus-Regular.ttf', 'Marcellus'),
    ('Cinzel/Cinzel-Regular.ttf', 'CinzelRegular'),
    ('Cinzel/Cinzel-SemiBold.ttf', 'CinzelSemibold'),
]
for filename, name in faces:
    factory = unreal.FontFileImportFactory()
    factory.set_editor_property('batch_create_font_asset', unreal.BatchCreateFontAsset.CREATE_IF_NO_FONT_EXISTS)
    task = unreal.AssetImportTask()
    task.filename = str(source / filename)
    task.destination_path = '/Game/UI/Fonts'
    task.destination_name = name
    task.factory = factory
    task.automated = True
    task.replace_existing = True
    task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    face = unreal.load_asset('/Game/UI/Fonts/' + name)
    font = unreal.load_asset('/Game/UI/Fonts/' + name + '_Font')
    if not isinstance(face, unreal.FontFace) or not isinstance(font, unreal.Font):
        raise RuntimeError('UI font import failed: ' + name)
    unreal.EditorAssetLibrary.save_loaded_asset(face)
    unreal.EditorAssetLibrary.save_loaded_asset(font)
unreal.log('[CelestUI] Six UI font faces and Font assets imported successfully.')
