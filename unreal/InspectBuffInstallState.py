"""Read-only editor preflight before replacing the native buff plugin."""
import json
from pathlib import Path
import unreal
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
report={
    'dirtyMaps':[p.get_path_name() for p in unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages()],
    'dirtyContent':[p.get_path_name() for p in unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()],
    'playSession':bool(editor.get_game_world()),
    'world':editor.get_editor_world().get_path_name(),
}
Path('D:/Projects/celestAbyss/tmp/movement-buff-editor-preflight.json').write_text(json.dumps(report,indent=2))
unreal.log('[CelestBuffInstall] '+json.dumps(report))
