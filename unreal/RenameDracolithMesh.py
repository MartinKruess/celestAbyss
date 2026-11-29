"""Rename the dragon mesh and save the updated references in its review level."""

import unreal as u


FOLDER = "/Game/Creatures/WorldBosses/ArmoredDragon"
OLD = FOLDER + "/SM_ArmoredDragon"
NEW = FOLDER + "/SM_Dracolith"
REVIEW = FOLDER + "/Lookdev/L_ArmoredDragonReview.L_ArmoredDragonReview"
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
assert not editor.get_game_world()
assert editor.get_editor_world().get_path_name() == REVIEW

mesh = u.load_asset(NEW) if assets.does_asset_exist(NEW) else u.load_asset(OLD)
assert isinstance(mesh, u.StaticMesh)
dragon, = [
    actor for actor in actors.get_all_level_actors()
    if isinstance(actor, u.StaticMeshActor)
    and actor.static_mesh_component.get_editor_property("static_mesh") == mesh
]
if mesh.get_name() != "SM_Dracolith":
    assert assets.rename_asset(OLD, NEW), OLD
    assert mesh.get_path_name() == NEW + ".SM_Dracolith"
assert assets.save_loaded_asset(mesh, False)
dragon.set_actor_label("Dracolith")
assert levels.save_current_level()
assert dragon.static_mesh_component.get_editor_property("static_mesh").get_path_name() == NEW + ".SM_Dracolith"
u.log("DRACOLITH_MESH_RENAMED")
