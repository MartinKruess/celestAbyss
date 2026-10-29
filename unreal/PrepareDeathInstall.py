"""Refuse to close an active player or unsaved work before plugin replacement."""
import json
from pathlib import Path
import unreal
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert not editor.get_game_world(), 'Finish the player session normally before restarting.'
report={
 'dirtyMaps':[p.get_path_name() for p in unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages()],
 'dirtyContent':[p.get_path_name() for p in unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()],
 'playSession':False,
}
assert not report['dirtyMaps'] and not report['dirtyContent'], 'Resolve unsaved editor work before restarting.'
Path('D:/Projects/celestAbyss/tmp/death-editor-preflight.json').write_text(json.dumps(report,indent=2))
unreal.log('[CelestDeath] No active player or unsaved editor changes; safe to restart.')
