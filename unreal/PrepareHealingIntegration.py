"""Save and close only the isolated, agent-created healing review editor."""
from pathlib import Path
import unreal
root=Path('D:/Projects/celestAbyss')
assert Path(unreal.Paths.project_dir()).resolve()==(root/'unreal/FrontendApiHost').resolve()
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert not editor.get_game_world()
world=editor.get_editor_world()
assert 'L_HealingRecipient_DraftReview' in world.get_path_name()
for key in ['_celest_healing_loop','_celest_healing_mist_loop']:
    callback=getattr(unreal,key,None)
    if callback:
        try:unreal.unregister_slate_post_tick_callback(callback)
        except Exception:pass
for package in unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages():
    assert package.get_path_name().startswith('/Game/Combat/Healing/'),package.get_path_name()
    assert unreal.EditorAssetLibrary.save_directory('/Game/Combat/Healing',only_if_is_dirty=True,recursive=True)
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
unreal.SystemLibrary.quit_editor()
