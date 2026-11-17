import unreal,json
from pathlib import Path
options=unreal.get_default_object(unreal.load_class(None,'/Script/UnrealEd.PersonaOptions'))
options.set_editor_property('bAlwaysOpenAnimationAssetsInNewTab',True)
rows=json.loads((Path(__file__).resolve().parent/'ArtSource/Animations/Adventurer20261106/manifest.json').read_text())
sub=unreal.get_editor_subsystem(unreal.AssetEditorSubsystem)
for row in rows:
    assert sub.open_editor_for_assets([unreal.load_asset(row['asset'])])
unreal.log('[AdventurerReview] Eight separate animation tabs requested.')
