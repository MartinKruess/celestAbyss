"""Persist single-node preview data and verify by reopening the saved review map."""
import unreal
ed=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
camera=ed.get_level_viewport_camera_info()
assert not ed.get_game_world()
for actor in actors.get_all_level_actors():
    label=actor.get_actor_label()
    if label.startswith('Bow state - '):
        state=label.rsplit(' ',1)[-1]
        path=('/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle' if state=='Idle' else '/Game/Combat/Animations/Bow/Drafts/A_BowReady_Draft' if state=='Ready' else '/Game/Combat/Animations/Bow/ReferenceWork/A_Bow'+state+'_ReferenceWork')
        anim=unreal.load_asset(path)
        actor.modify()
        c=actor.skeletal_mesh_component
        c.modify()
        c.override_animation_data(anim,False,False,0.,0.)
        c.set_update_animation_in_editor(True)
        unreal.CelestBreathingEditorLibrary.preview_animation_pose(c,anim,0.)
        assert unreal.EditorAssetLibrary.save_loaded_asset(anim,False)
assert levels.save_current_level()
if hasattr(unreal,'_bow_reference_tick'):
    unreal.unregister_slate_post_tick_callback(unreal._bow_reference_tick)
    del unreal._bow_reference_tick
assert levels.load_level('/Game/Combat/Previews/L_HunterBowStates')
for actor in actors.get_all_level_actors():
    if actor.get_actor_label() in ['Bow state - Fight','Bow state - Prepare']:
        c=actor.skeletal_mesh_component
        data=c.get_editor_property('animation_data')
        anim=data.get_editor_property('anim_to_play')
        assert anim and '/ReferenceWork/' in anim.get_path_name()
        unreal.CelestBreathingEditorLibrary.preview_animation_pose(c,anim,0.)
ed.set_level_viewport_camera_info(*camera)
unreal.log('BOW_REVIEW_REOPEN_VERIFIED')
