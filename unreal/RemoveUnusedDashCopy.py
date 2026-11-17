"""Remove only the user's rejected Dash copy, with a verified recoverable backup."""
import json,hashlib,shutil
from pathlib import Path
import unreal
assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
asset='/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_stormforwads'
refs=unreal.EditorAssetLibrary.find_package_referencers_for_asset(asset,True)
assert not refs,'Copy still referenced: '+str(refs)
source=Path(unreal.Paths.project_content_dir())/'Characters/Mannequins/Anims/Unarmed/Jump/MM_stormforwads.uasset'
backup=Path('D:/Projects/celestAbyss/tmp/shield-storm/removed-assets/MM_stormforwads.uasset')
backup.parent.mkdir(parents=True,exist_ok=True)
assert source.is_file()
digest=hashlib.sha256(source.read_bytes()).hexdigest()
if backup.exists():assert hashlib.sha256(backup.read_bytes()).hexdigest()==digest
else:shutil.copy2(source,backup)
assert hashlib.sha256(backup.read_bytes()).hexdigest()==digest
assert unreal.EditorAssetLibrary.delete_asset(asset)
assert not source.exists()
(backup.parent/'removal.json').write_text(json.dumps({'asset':asset,'referencers':[],'sha256':digest,'backup':str(backup)},indent=2))
unreal.log('[ShieldCharge] Rejected Dash copy removed; original MM_Dash retained; backup verified.')
