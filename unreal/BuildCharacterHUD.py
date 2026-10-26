"""Explicitly rebuild the editable compact HP/Mana HUD; does not start gameplay."""
import unreal

if not unreal.CelestUiEditorLibrary.rebuild_character_hud_template():
    raise RuntimeError('Compact character HUD compilation or save failed')
unreal.log('[CelestUI] Compact character HUD built, compiled and saved.')
