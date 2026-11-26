"""Bake the approved lunar effect and its portable playback sequence in the review host."""
from pathlib import Path
import sys
import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from LunarIncarnationPreview import FINISH, LunarPreview, moon_values

assert Path(u.Paths.project_dir()).resolve() == Path(__file__).resolve().parent / "FrontendApiHost"
DEST = "/Game/Combat/VFX/HealerSkills"
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
preview = LunarPreview(actors, u.Vector(), authoring=True)
sequence_name = "LS_LunareInkarnation_206"
path = f"{DEST}/{sequence_name}"
sequence = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
    sequence_name, DEST, u.LevelSequence, u.LevelSequenceFactoryNew())
for binding in list(sequence.get_bindings()):
    binding.remove()
fps = 60
end = round(FINISH * fps)
sequence.set_display_rate(u.FrameRate(fps,1))
sequence.set_playback_start(0)
sequence.set_playback_end(end)
ticks = sequence.get_tick_resolution()
linear = u.MovieSceneKeyInterpolation.LINEAR
for is_moon, actor, mid, name in (
        (False,preview.actor,preview.clock,"SM_LunarTrails"),
        (True,preview.moon,preview.moon_light,"SM_LunarMoon")):
    parent = mid.get_editor_property("parent")
    mat_path = f"{DEST}/{parent.get_name()}"
    mat = assets.load_asset(mat_path) if assets.does_asset_exist(mat_path) else assets.duplicate_asset(parent.get_path_name(),mat_path)
    assert mat and assets.save_loaded_asset(mat,False)
    mesh = actor.get_dynamic_mesh_component().get_dynamic_mesh()
    if is_moon:
        u.GeometryScript_UVs.set_num_uv_sets(mesh,1)
        u.GeometryScript_UVs.set_mesh_u_vs_from_planar_projection(mesh,0,u.Transform(),u.GeometryScriptMeshSelection())
    mesh_path = f"{DEST}/{name}"
    if assets.does_asset_exist(mesh_path):
        static = assets.load_asset(mesh_path)
    else:
        options = u.GeometryScriptCreateNewStaticMeshAssetOptions()
        options.enable_collision = False
        static,result = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh,mesh_path,options)
        assert result == u.GeometryScriptOutcomePins.SUCCESS
    copy = u.GeometryScriptCopyMeshToAssetOptions()
    copy.generate_lightmap_u_vs = u.GeometryScriptGenerateLightmapUVOptions.DO_NOT_GENERATE_LIGHTMAP_U_VS
    _,result = u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(mesh,static,copy,u.GeometryScriptMeshWriteLOD())
    assert result == u.GeometryScriptOutcomePins.SUCCESS
    static.set_material(0,mat)
    assert assets.save_loaded_asset(static,False)
    binding = sequence.add_spawnable_from_class(u.StaticMeshActor)
    binding.set_name(name)
    component = binding.get_object_template().static_mesh_component
    component.set_mobility(u.ComponentMobility.MOVABLE)
    component.set_static_mesh(static)
    component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    component.set_cast_shadow(False)
    transform = binding.add_track(u.MovieScene3DTransformTrack).add_section()
    transform.set_range(0,end)
    channels = transform.get_all_channels()
    for channel,value in zip(channels,(0,0,203 if is_moon else 0,0,0,0,1,1,1),strict=True):
        channel.set_default(value)
    # Resolve the component relative to a world actor, then reparent its
    # relative binding to the spawnable of the same class.
    stand_in = actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector())
    temporary_binding = sequence.add_possessable(stand_in)
    child = sequence.add_possessable(stand_in.static_mesh_component)
    child.set_parent(binding)
    temporary_binding.remove()
    actors.destroy_actor(stand_in)
    track = child.add_track(u.MovieSceneComponentMaterialTrack)
    track.set_material_index(0)
    section = track.add_section()
    section.set_range(0,end)
    parameter = u.MaterialParameterInfo(name="Radiance" if is_moon else "Age")
    for frame in (range(end+1) if is_moon else (0,end)):
        age = frame/fps
        size,radiance = moon_values(age)
        if is_moon:
            for channel in channels[6:9]:
                channel.add_key(u.FrameNumber(frame),size,0.,u.MovieSceneTimeUnit.DISPLAY_RATE,linear)
        tick = u.FrameNumber(round(age*ticks.numerator/ticks.denominator))
        section.add_scalar_parameter_key(parameter,tick,radiance if is_moon else age,"","",linear)
assert assets.save_loaded_asset(sequence,False)
u.log("LUNAR_BAKE_OK two spawnable effect meshes, 348 frames")
