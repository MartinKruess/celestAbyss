"""Separate soul look workshop; no combat or character changes."""
import unreal
DEST='/Game/Combat/VFX/Souls'
LEVEL='/Game/Combat/Previews/L_SoulEnergyReview'
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if editor.get_game_world():raise RuntimeError('Stop PIE before opening the workshop')
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
# Never discard a user's unsaved map on entry.
if unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages():raise RuntimeError('Save the current map before opening the workshop')
if unreal.EditorAssetLibrary.does_asset_exist(LEVEL):levels.load_level(LEVEL)
elif not levels.new_level(LEVEL):raise RuntimeError('Cannot create soul workshop')
for a in actors.get_all_level_actors():
    if 'SoulReview' in a.tags:actors.destroy_actor(a)
for x,name,label in [(0,'MI_SoulEnergy_Turquoise','Soul energy - first draft'),(190,'MI_SoulMarker_Turquoise','Soul marker - first draft')]:
    a=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(x,0,150),unreal.Rotator(0,0,90))
    a.tags=['SoulReview'];a.set_actor_label(label)
    a.set_actor_location(unreal.Vector(x,0,150),False,False)
    a.set_actor_rotation(unreal.Rotator(pitch=0,yaw=0,roll=90),False)
    a.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'))
    a.static_mesh_component.set_material(0,unreal.load_asset(DEST+'/'+name))
    a.static_mesh_component.set_editor_property('cast_shadow',False)
    a.set_actor_scale3d(unreal.Vector(1.9,1.9 if 'Marker' in name else 2.4,1))
surface=unreal.load_asset(DEST+'/MI_SpectralSurface_Turquoise')
if surface:
    a=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(-190,0,150))
    a.tags=['SoulReview'];a.set_actor_label('Spectral surface - shape independent colour study')
    a.set_actor_location(unreal.Vector(-190,0,150),False,False)
    a.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Sphere'))
    a.static_mesh_component.set_material(0,surface)
    a.static_mesh_component.set_editor_property('cast_shadow',False)
    a.set_actor_scale3d(unreal.Vector(1.4,1.4,1.4))
actors.clear_actor_selection_set()
editor.set_level_viewport_camera_info(unreal.Vector(0,-610,155),unreal.Rotator(0,90,0))
world=editor.get_editor_world()
for cmd in ['r.EyeAdaptationQuality 0','ShowFlag.Translucency 1','ShowFlag.Materials 1','ShowFlag.Grid 0','ShowFlag.SelectionOutline 0']:
    unreal.SystemLibrary.execute_console_command(world,cmd)
levels.save_current_level()
def settle(delta):
    editor.set_level_viewport_camera_info(unreal.Vector(0,-610,155),unreal.Rotator(pitch=0,yaw=90,roll=0))
    unreal.unregister_slate_post_tick_callback(unreal._soul_camera_settle)
unreal._soul_camera_settle=unreal.register_slate_post_tick_callback(settle)
unreal.log('SOUL_REVIEW_READY '+LEVEL)
