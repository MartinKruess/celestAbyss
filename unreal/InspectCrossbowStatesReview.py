import unreal
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
# Three consistent views, cycled by rerunning this helper.
index=(getattr(unreal,'_crossbow_inspection_view',-1)+1)%3
unreal._crossbow_inspection_view=index
for key in ['_crossbow_states_tick']:
    if hasattr(unreal,key):unreal.unregister_slate_post_tick_callback(getattr(unreal,key));delattr(unreal,key)
for actor in actors.get_all_level_actors():
    if isinstance(actor,unreal.SkeletalMeshActor):
        clip=actor.skeletal_mesh_component.get_editor_property('animation_data').anim_to_play
        if clip:unreal.CelestBreathingEditorLibrary.preview_animation_pose(actor.skeletal_mesh_component,clip,.2)
unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),'r.AntiAliasingMethod 0')
city=next(a for a in actors.get_all_level_actors() if a.get_actor_label()=='Crossbow - 01 City - on back')
weapon=next(a for a in actors.get_all_level_actors() if a.get_actor_label()=='Dummy crossbow - 01 City - on back')
weapon.set_actor_location(city.get_actor_location()+unreal.Vector(0,-18,115),False,False)
weapon.set_actor_rotation(unreal.Rotator(pitch=60,yaw=0,roll=90),False)
center=unreal.Vector(0,525,110)
offsets=[unreal.Vector(850,0,110),unreal.Vector(0,-950,150),unreal.Vector(1,0,1250)]
eye=center+offsets[index]
editor.set_level_viewport_camera_info(eye,unreal.MathLibrary.find_look_at_rotation(eye,center))
unreal.log('CROSSBOW_INSPECTION_VIEW '+str(index))
