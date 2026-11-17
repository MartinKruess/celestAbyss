"""Preserve the template mesh/animation/input graph and add native movement rules."""
import unreal
if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world():
    raise RuntimeError('Stop PIE first.')
bp=unreal.load_asset('/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter')
parent=unreal.load_class(None,'/Script/CelestFrontendApi.CelestCharacter')
if not bp or not parent: raise RuntimeError('Character Blueprint or native parent missing.')
unreal.BlueprintEditorLibrary.reparent_blueprint(bp,parent)
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
if not unreal.EditorAssetLibrary.save_loaded_asset(bp): raise RuntimeError('Character Blueprint save failed.')
unreal.log('[CelestMovement] Existing character Blueprint now uses native walk/run and stamina rules.')
