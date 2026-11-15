"""Place Blade Sword A with its source materials across from the red comparison."""
import unreal as u

viewport = u.get_editor_subsystem(u.UnrealEditorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
assert not levels.is_in_play_in_editor()
assert viewport.get_editor_world().get_name() == "L_WaffenAura_Vergleich"
by_label = {a.get_actor_label(): a for a in actors.get_all_level_actors()}
red = by_label["04 Blade Sword A"]
V, R = u.Vector, u.Rotator
offset = V(216,0,0)

def place(kind, label, location, rotation):
    actor = by_label.get(label)
    if not actor:
        actor = actors.spawn_actor_from_class(kind, location, rotation)
        assert actor
        actor.set_actor_label(label)
    else:
        actor.set_actor_location_and_rotation(location, rotation, False, False)
    return actor

reference = place(u.SkeletalMeshActor, "06 Blade Sword A | Violettes Original",
                  red.get_actor_location()+offset, red.get_actor_rotation())
mesh = red.skeletal_mesh_component.get_editor_property("skeletal_mesh_asset")
assert mesh
component = reference.skeletal_mesh_component
component.set_skeletal_mesh_asset(mesh)
component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
reference.set_actor_scale3d(red.get_actor_scale3d())
for slot, entry in enumerate(mesh.get_editor_property("materials")):
    material = entry.get_editor_property("material_interface")
    component.set_material(slot, material)
    assert component.get_material(slot) == material

old_plinth = by_label["04 Sockel"]
plinth = place(u.StaticMeshActor, "06 Sockel", old_plinth.get_actor_location()+offset,
               old_plinth.get_actor_rotation())
plinth.static_mesh_component.set_static_mesh(old_plinth.static_mesh_component.get_editor_property("static_mesh"))
plinth.static_mesh_component.set_material(0,old_plinth.static_mesh_component.get_material(0))
plinth.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
plinth.set_actor_scale3d(old_plinth.get_actor_scale3d())
row_y = old_plinth.get_actor_location().y
label_pos = V(277,row_y,9)
label = place(u.TextRenderActor, "06 Beschriftung", label_pos, R())
label.text_render.set_text("06 Violettes Original")
label.text_render.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
label.text_render.set_world_size(11.)
label.text_render.set_text_render_color(u.Color(218,225,240,255))

eye, focus = V(360,row_y-230,162), V(108,row_y,94)
viewport.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,focus))
assert levels.save_current_level()
u.log("WEAPON_AURA_VIOLET_REFERENCE_READY")

