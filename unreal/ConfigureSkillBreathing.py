"""Install the shared breathing graph and tag already choreographed clips.

Run once after installing the plugin, using the editor Python console or commandlet.
Future clips: add CelestBreathingProfile under Animation / Meta Data in the editor.
Quiet needs no markers. Charging/Forceful use normalized source-clip phases.
"""
from pathlib import Path
import unreal

idle = unreal.load_asset('/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle')
wind = unreal.load_asset('/Game/Combat/Animations/Prototypes/A_WindPalmPush_Draft')
if not idle or not wind:
    raise RuntimeError('Existing idle or approved wind draft is missing.')

layer = unreal.CelestBreathingEditorLibrary.create_breathing_layer(idle.get_editor_property('skeleton'))
if not layer or not unreal.EditorAssetLibrary.save_loaded_asset(layer, False):
    raise RuntimeError('Shared breathing graph could not be created/saved.')

def profile_for(clip):
    profiles = unreal.AnimationLibrary.get_meta_data_of_class(clip, unreal.CelestBreathingProfile)
    if len(profiles) > 1:
        raise RuntimeError('Duplicate breathing profiles: ' + clip.get_path_name())
    return profiles[0] if profiles else unreal.AnimationLibrary.add_meta_data(clip, unreal.CelestBreathingProfile)

# Retain the approved baked breath at exactly its current intensity.
profile = profile_for(wind)
profile.set_editor_property('style', unreal.CelestBreathStyle.AUTHORED)
for name, frame in [('inhale_start', 13), ('inhale_end', 23), ('exhale_start', 26), ('exhale_end', 33)]:
    profile.set_editor_property(name, frame / 48.)
if not unreal.EditorAssetLibrary.save_loaded_asset(wind, False):
    raise RuntimeError('Could not save the authored-breath tag.')
Path('D:/Projects/celestAbyss/tmp/skill-breathing-configured.txt').write_text('Shared graph saved; wind tagged Authored; bone tracks unchanged.\n')
unreal.log('[CelestBreathing] Shared graph saved; approved wind breath tagged Authored, no extra layer during the push.')
