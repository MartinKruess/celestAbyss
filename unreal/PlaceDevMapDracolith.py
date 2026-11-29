"""Place the approved static Dracolith model just below the dev map descent."""

from math import cos, radians, sin
from pathlib import Path

import unreal as u


MAP = "/Game/ThirdPerson/Lvl_ThirdPerson"
DRAGON = "/Game/Creatures/WorldBosses/ArmoredDragon"
NAME = "Dracolith"

assert Path(u.Paths.get_project_file_path()).name == "CelestAbyss.uproject"
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
assert not editor.get_game_world(), "End play before placing Dracolith."
assert editor.get_editor_world().get_path_name() == MAP + ".Lvl_ThirdPerson", "Open Lvl_ThirdPerson first."
save = u.EditorLoadingAndSavingUtils
assert not save.get_dirty_map_packages(), "Save pending map work before placing Dracolith."

mesh = u.load_asset(DRAGON + "/SM_Dracolith")
material = u.load_asset(DRAGON + "/MI_ArmoredDragon_SofterHighlights")
assert mesh and material
center = u.Vector(-3250, 9600, -609)
rotation = u.Rotator(yaw=-65)
up = u.Vector(0, 0, 1)
heading = radians(rotation.yaw)
world = editor.get_editor_world()
existing = [actor for actor in actors.get_all_level_actors() if actor.get_actor_label() == NAME]
assert len(existing) <= 1


def rotate_offset(offset):
    return u.Vector(offset.x * cos(heading) - offset.y * sin(heading),
                    offset.x * sin(heading) + offset.y * cos(heading), offset.z)


# Check the flat tile below the 9-degree ramp and leave the middle of the route clear.
support = []
for offset in (-450, 0, 450):
    point = center + rotate_offset(u.Vector(offset, 0, 0))
    hit = u.SystemLibrary.line_trace_single(world, point + up * 160, point - up * 160,
                                           u.TraceTypeQuery.ECC_VISIBILITY, False,
                                           existing, u.DrawDebugTrace.NONE, True)
    assert hit, f"No ground at {point}"
    info = hit.to_dict()
    assert info["impact_normal"].z > 0.98
    support.append(info["impact_point"].z)
assert max(support) - min(support) < 0.5, support
center.z = support[1]

created = not existing
if existing:
    dragon = existing[0]
    assert isinstance(dragon, u.StaticMeshActor) and dragon.static_mesh_component.get_editor_property("static_mesh") == mesh
else:
    bounds = mesh.get_bounds()
    floor_to_pivot = u.Vector(-bounds.origin.x, -bounds.origin.y, bounds.box_extent.z - bounds.origin.z)
    dragon = actors.spawn_actor_from_class(u.StaticMeshActor, center + rotate_offset(floor_to_pivot), rotation)
    assert dragon
    dragon.set_actor_label(NAME)
    component = dragon.static_mesh_component
    assert component.set_static_mesh(mesh)
    component.set_material(0, material)

component = dragon.static_mesh_component
if created or component.get_collision_profile_name() != "NoCollision" or dragon.get_actor_enable_collision():
    dragon.modify()
    component.modify()
    component.set_collision_profile_name("NoCollision")
    dragon.set_actor_enable_collision(False)
    assert levels.save_current_level(), "Could not save the Dracolith placement."

assert component.get_material(0) == material
assert not dragon.get_actor_enable_collision()
assert abs(dragon.get_actor_bounds(False)[0].z - dragon.get_actor_bounds(False)[1].z - center.z) < 0.5
actors.clear_actor_selection_set()
eye = u.Vector(-2700, 7550, 550)
editor.set_level_viewport_camera_info(eye, u.MathLibrary.find_look_at_rotation(eye, center + up * 180))
u.log(f"DRACOLITH_PLACED: {dragon.get_path_name()}, ground {center.to_tuple()}")
