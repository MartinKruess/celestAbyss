import unreal
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert not editor.get_game_world()
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
sword=next(a for a in actors if a.get_actor_label()=='Idle - SM_KnightSword')
figure=next(a for a in actors if a.get_actor_label()=='01 Knight - Idle')
# Review figures face world +X. Set absolute intended location to avoid repeated offsets.
sword.set_actor_location(figure.get_actor_location()+unreal.Vector(-5,-25,107),False,False)
sword.set_actor_rotation(unreal.MathLibrary.make_rot_from_zy(unreal.Vector(.14,0,-.99),unreal.Vector(0,1,0)),False)
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
unreal.log('Idle sword fitted to red-line reference: hilt clear of forearm, slight forward blade tilt.')
