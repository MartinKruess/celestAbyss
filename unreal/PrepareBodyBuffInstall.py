"""Save only our review map; refuse restart if unrelated changes exist."""
import json
from pathlib import Path
import unreal
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert not editor.get_game_world(), 'Stop PIE before installation.'
maps=unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages()
content=unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()
assert not content, 'Unrelated dirty content must be resolved before restarting.'
assert all(p.get_path_name().startswith('/Game/Combat/Previews/L_SelfBuff_Review_') for p in maps), 'Unrelated map changes must be resolved first.'
if maps:assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
report={'dirtyMaps':[p.get_path_name() for p in unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages()],
 'dirtyContent':[p.get_path_name() for p in unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()],
 'playSession':bool(editor.get_game_world())}
assert not report['dirtyMaps'] and not report['dirtyContent'] and not report['playSession']
Path('D:/Projects/celestAbyss/tmp/body-buff-editor-preflight.json').write_text(json.dumps(report,indent=2))
unreal.log('[CelestBodyBuff] Editor safe to restart: '+json.dumps(report))
