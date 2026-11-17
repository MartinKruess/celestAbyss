"""Open the selected animation alongside the normal frontend level."""
import os
import unreal

path = os.environ.get("CELEST_REVIEW_ANIMATION",
    "/Game/Combat/Animations/CrystalGreataxe/ZornDesHenkers_TiefesAusholen/A_ZornDesHenkers_TiefesAusholen_Draft")
animation = unreal.load_asset(path)
assert isinstance(animation, unreal.AnimSequence), path
assert unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).open_editor_for_assets([animation])
unreal.log("CELEST_GAME_ANIMATION_TAB_OPEN " + path)
