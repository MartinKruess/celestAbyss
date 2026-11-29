"""Import the baked Goblin and set up a four-clip review map in Unreal."""

import os
from pathlib import Path

import unreal as u


FOLDER = "/Game/Creatures/Goblins/ForestGoblin"
DEST = FOLDER + "/Animation"
MAP = FOLDER + "/Lookdev/L_ForestGoblinAnimationReview"
LABELS = ("Idle", "Walk", "Jog", "Attack")
assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)


def import_animation(glb):
    task = u.AssetImportTask()
    task.filename = str(glb)
    task.destination_path = DEST
    task.automated = True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    imported = task.get_objects()
    mesh, = [item for item in imported if isinstance(item, u.SkeletalMesh)]
    clips = {}
    for item in imported:
        if isinstance(item, u.AnimSequence):
            label = next(label for label in LABELS if item.get_name().endswith("_" + label))
            clips[label] = item
    assert set(clips) == set(LABELS), list(clips)
    skeleton = mesh.get_editor_property("skeleton")
    for item, desired in [(mesh, "SKM_ForestGoblin"), (skeleton, "SK_ForestGoblin"),
                          *((clip, "A_ForestGoblin_" + label) for label, clip in clips.items())]:
        package = f"{DEST}/{desired}"
        if item.get_path_name() != f"{package}.{desired}":
            assert assets.rename_asset(item.get_path_name(), package), (item.get_name(), desired)
        assert assets.save_loaded_asset(item, False)
    material = u.load_asset(FOLDER + "/M_ForestGoblin")
    assert material
    material.set_editor_property("used_with_skeletal_mesh", True)
    u.MaterialEditingLibrary.recompile_material(material)
    assert assets.save_loaded_asset(material, False)
    slots = list(mesh.get_editor_property("materials"))
    assert len(slots) == 1
    slots[0].set_editor_property("material_interface", material)
    mesh.set_editor_property("materials", slots)
    mesh.set_editor_property("physics_asset", None)
    assert assets.save_loaded_asset(mesh, False)
    for clip in clips.values():
        assert clip.get_editor_property("skeleton") == skeleton
    u.log(f"FOREST_GOBLIN_ANIM_IMPORTED {mesh.get_path_name()} {[(name, c.get_play_length()) for name, c in clips.items()]}")
    return mesh, clips


def review(mesh, clips):
    if assets.does_asset_exist(MAP):
        assert levels.load_level(MAP)
        return
    assert levels.new_level(MAP)
    editor.get_editor_world().get_world_settings().set_editor_property("default_game_mode", u.GameModeBase)

    def spawn(cls, label, point, rotation=None):
        actor = actors.spawn_actor_from_class(cls, u.Vector(*point), rotation or u.Rotator())
        actor.set_actor_label(label)
        return actor

    floor = spawn(u.StaticMeshActor, "Review Ground", (0, 0, -50))
    floor.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Cube"))
    floor.set_actor_scale3d(u.Vector(25, 25, 1))
    sun = spawn(u.DirectionalLight, "Key", (0, 0, 0), u.Rotator(pitch=-43, yaw=153))
    sun.light_component.set_mobility(u.ComponentMobility.MOVABLE)
    sun.light_component.set_intensity(4)
    spawn(u.SkyAtmosphere, "Sky", (0, 0, 0))
    sky = spawn(u.SkyLight, "Sky Fill", (0, 0, 0))
    sky.light_component.set_mobility(u.ComponentMobility.MOVABLE)
    sky.light_component.set_editor_property("real_time_capture", True)
    dagger = u.load_asset("/Game/Combat/Weapons/MeleeReview/SM_Melee_Dagger")
    assert dagger
    for y, label in zip((-265, -88, 88, 265), LABELS):
        actor = spawn(u.SkeletalMeshActor, "Forest Goblin " + label, (0, y, 0))
        component = actor.get_editor_property("skeletal_mesh_component")
        component.set_skeletal_mesh_asset(mesh)
        component.override_animation_data(clips[label], True, True, 0, 1)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        knife = spawn(u.StaticMeshActor, "Dagger " + label, (0, y, 0))
        knife.static_mesh_component.set_mobility(u.ComponentMobility.MOVABLE)
        knife.static_mesh_component.set_static_mesh(dagger)
        knife.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        rule = u.AttachmentRule.SNAP_TO_TARGET
        assert knife.attach_to_component(component, "weapon_r", rule, rule, rule, False)
        knife.static_mesh_component.set_relative_rotation(u.Rotator(pitch=-110), False, False)
        knife.set_actor_relative_scale3d(u.Vector(.62, .62, .62))

    eye = u.Vector(560, 0, 152)
    rotation = u.MathLibrary.find_look_at_rotation(eye, u.Vector(0, 0, 82))
    spawn(u.PlayerStart, "Review Start", tuple(eye.to_tuple()), rotation)
    actors.clear_actor_selection_set()
    editor.set_level_viewport_camera_info(eye, rotation)
    assert levels.save_current_level()
    u.log(f"FOREST_GOBLIN_ANIM_REVIEW {MAP}; dagger bounds {dagger.get_bounds()}")


review(*import_animation(Path(os.environ["CELEST_GOBLIN_GLTF"])))
