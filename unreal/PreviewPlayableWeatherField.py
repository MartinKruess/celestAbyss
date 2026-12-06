"""Temporary vegetation field with a reproducible rain, snow and thaw sequence in PIE."""

from datetime import date
from math import floor
from pathlib import Path
from random import Random
from time import monotonic

import unreal as u

from PreviewSeasonalLeafMaterial import (
    AUTUMN, SPRING, WINTER, ROOT, bake_trial_mesh, leaf_material, new_asset, set_season, trial_collection, wood_material,
)
from PreviewWeatherRules import capture_frame
from PreviewWeatherTestMap import FOREST_BIOME, MAP, SEASONAL_TREE, SEASONAL_TREE_EXTRA_CARDS
from SeasonalWeather import CLIMATES, Precipitation, Season, Sky, advance_weather, calendar_state


ORIGIN = u.Vector(5500, 4100, 0)
ENTRY = u.Vector(5000, 2780, 195)
TAG = "CelestWeatherField"
GAME_MODE = "/Game/ThirdPerson/Blueprints/BP_ThirdPersonGameMode.BP_ThirdPersonGameMode_C"
ASSETS = (
    ("Hainbuche", SEASONAL_TREE, 480, SEASONAL_TREE_EXTRA_CARDS),
    ("Rotbuche", "/Game/Assets/Environment/Trees/SM_Tree_Beech_TR075", 420, ()),
    ("Hasel", "/Game/Assets/Environment/Trees/SM_Tree_Hazel_TR051", 145, ()),
)
STAGES = (
    ("Herbstregen", date(2026, 11, 4), Sky.OVERCAST, True),
    ("Erster Schnee", date(2026, 11, 18), Sky.PARTLY_CLOUDY, True),
    ("Zweiter Schnee", date(2027, 2, 15), Sky.OVERCAST, True),
    ("Erster Tautag", date(2027, 3, 13), Sky.OVERCAST, False),
    ("Zweiter Tautag", date(2027, 3, 14), Sky.OVERCAST, False),
    ("Austrieb", date(2027, 3, 28), Sky.PARTLY_CLOUDY, False),
)
STAGE_SECONDS = 12
PARTICLE_COUNT = 180
SEASON = {Season.AUTUMN: AUTUMN, Season.WINTER: WINTER, Season.SPRING: SPRING}


def field_sequence():
    snow_layers = 0
    for label, day, sky, wet in STAGES:
        calendar = calendar_state(day)
        weather = advance_weather(CLIMATES[FOREST_BIOME], calendar, sky, wet, snow_layers)
        snow_layers = weather.snow_layers
        yield label, calendar, weather


def vegetation_assets():
    editor = u.MaterialEditingLibrary
    packages = u.get_editor_subsystem(u.EditorAssetSubsystem)
    mpc = trial_collection()
    hornbeam = u.load_asset(SEASONAL_TREE)
    master_path = f"{ROOT}/M_FieldSharedLeaves"
    master = packages.load_asset(master_path) if packages.does_asset_exist(master_path) else leaf_material(
        hornbeam.get_material(0), hornbeam.get_material(1), mpc, "M_FieldSharedLeaves", texture_parameters=True,
    )
    meshes = []
    for index, (label, path, height, additions) in enumerate(ASSETS):
        source = u.load_asset(path)
        assert [str(slot.get_editor_property("material_slot_name"))
                for slot in source.get_editor_property("static_materials")] == ["TwoSided", "Tileable"]
        bark = source.get_material(1)
        leaves = new_asset(f"MI_FieldLeaves_{index}", u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew)
        editor.set_material_instance_parent(leaves, master)
        overrides = {}
        for owner, texture_name, parameter in (
            (source.get_material(0), "Albedo", "LeafAlbedo"),
            (source.get_material(0), "Mask", "SummerMask"),
            (source.get_material(0), "Mask Winter", "WinterMask"),
            (bark, "Albedo", "TwigAlbedo"),
        ):
            texture = editor.get_material_instance_texture_parameter_value(owner, texture_name)
            assert texture and not texture.get_name().startswith("T_Default"), (label, texture_name)
            editor.set_material_instance_texture_parameter_value(leaves, parameter, texture)
            overrides[parameter] = texture
        editor.update_material_instance(leaves)
        for parameter, texture in overrides.items():
            assert editor.get_material_instance_texture_parameter_value(leaves, parameter) == texture, (label, parameter)
        wood_name = f"M_FieldWood_{index}"
        wood_path = f"{ROOT}/{wood_name}"
        wood = packages.load_asset(wood_path) if packages.does_asset_exist(wood_path) else wood_material(bark, mpc, wood_name)
        mesh_path = f"{ROOT}/SM_FieldVegetation_{index}"
        if packages.does_asset_exist(mesh_path):
            mesh = packages.load_asset(mesh_path)
        else:
            dynamic, audit = bake_trial_mesh(source, additions)
            options = u.GeometryScriptCreateNewStaticMeshAssetOptions(enable_collision=False, enable_nanite=False)
            mesh, outcome = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dynamic, mesh_path, options)
            assert outcome == u.GeometryScriptOutcomePins.SUCCESS, outcome
            u.log(f"FIELD_BAKE {label}: {audit['cards']} foliage surfaces, {audit['material_triangles']} triangles")
        mesh.set_material(0, leaves)
        mesh.set_material(1, wood)
        meshes.append((label, mesh, height))
    return mpc, meshes


def precipitation_material():
    edit = u.MaterialEditingLibrary
    material = new_asset("M_FieldPrecipitation", u.Material, u.MaterialFactoryNew)
    edit.delete_all_material_expressions(material)
    edit.set_base_material_usage(material, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    color = edit.create_material_expression(material, u.MaterialExpressionConstant3Vector, -250, 0)
    color.set_editor_property("constant", u.LinearColor(0.60, 0.79, 0.94, 1))
    assert edit.connect_material_property(color, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert not edit.recompile_material(material)
    return material


class PlayableWeatherField:
    def __init__(self):
        self.editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
        self.levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
        self.actors = u.get_editor_subsystem(u.EditorActorSubsystem)
        assert not self.levels.is_in_play_in_editor(), "Stop the current PIE session before staging the weather field."
        self.editor_world = self.editor.get_editor_world()
        assert self.editor_world.get_path_name() == f"{MAP}.Lvl_ThirdPerson"
        self.spawned = {}
        self.sequence = list(field_sequence())
        self.spring_growth_day = next(calendar.day_index for _, calendar, weather in self.sequence
                                      if calendar.season is Season.SPRING and weather.snow_layers == 0)
        self.cube = u.load_asset("/Engine/BasicShapes/Cube.Cube")
        self.sphere = u.load_asset("/Engine/BasicShapes/Sphere.Sphere")
        self.shape = u.load_asset("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")
        self.callback = None
        self.pie = None
        self.step = None
        self.started_at = None
        self.last_particles = 0.0
        self.world_settings = None
        rng = Random(861)
        self.particles = [(rng.uniform(-1470, 1470), rng.uniform(-1140, 1140), rng.uniform(0, 740))
                          for _ in range(PARTICLE_COUNT)]

    def spawn(self, typ, role, position, rotation=None):
        # PIE duplicates editor actors. Only the test actors are staged and the map is never saved here.
        actor = self.actors.spawn_actor_from_class(typ, position, rotation or u.Rotator(), transient=False)
        assert actor, role
        self.spawned[role] = actor
        actor.set_actor_label(f"Wetterfeld | {role}")
        actor.set_editor_property("tags", [TAG, role])
        actor.set_editor_property("is_spatially_loaded", False)
        actor.set_actor_enable_collision(False)
        return actor

    def instances(self, role, mesh, transforms, material=None, shadows=True, actor_position=ORIGIN):
        actor = self.spawn(u.Actor, role, actor_position)
        subobjects = u.get_engine_subsystem(u.SubobjectDataSubsystem)
        params = u.AddNewSubobjectParams()
        params.set_editor_property("parent_handle", subobjects.k2_gather_subobject_data_for_instance(actor)[0])
        params.set_editor_property("new_class", u.HierarchicalInstancedStaticMeshComponent)
        handle, failure = subobjects.add_new_subobject(params)
        assert not str(failure), failure
        access = u.SubobjectDataBlueprintFunctionLibrary
        component = access.get_associated_object(access.get_data(handle))
        assert component.set_static_mesh(mesh)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(shadows)
        if material:
            component.set_material(0, material)
        component.add_instances(transforms, False, False, False)
        assert component.get_instance_count() == len(transforms)
        return component

    def tile(self, role, color, depth):
        center = ORIGIN + u.Vector(0, 0, depth / 2)
        actor = self.spawn(u.StaticMeshActor, role, center)
        component = actor.static_mesh_component
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_static_mesh(self.cube)
        component.set_cast_shadow(False)
        actor.set_actor_scale3d(u.Vector(30, 24, depth / 100))
        # Editor-only MIDs are recreated on the duplicated component in the PIE world.
        self.tile_colors[role] = color
        return actor

    def stage(self):
        floor_actor = next(actor for actor in self.actors.get_all_level_actors() if actor.get_actor_label() == "Floor5")
        center, extent = floor_actor.get_actor_bounds(False)
        assert abs(ORIGIN.x - center.x) + 1500 <= extent.x and abs(ORIGIN.y - center.y) + 1200 <= extent.y
        self.mpc, assets = vegetation_assets()
        self.tile_colors = {}
        self.tile("Waldboden", (0.17, 0.26, 0.10), 2)
        self.tile("Schneestufe 1", (0.58, 0.67, 0.74), 6)
        self.tile("Schneestufe 2", (0.83, 0.90, 0.96), 12)
        rng = Random(77)
        for index, (label, mesh, height) in enumerate(assets):
            box = mesh.get_bounding_box()
            transforms = []
            for row, y in enumerate((-490, 170, 810)):
                for column, x in enumerate((-1080, -360, 370, 1070)):
                    if (row + column) % 2 != index % 2 and index != 2:
                        continue
                    scale = height / (box.max.z - box.min.z) * rng.uniform(0.82, 1.15)
                    offset_x = 170 if index == 2 else (-100 if index == 1 else 0)
                    offset_y = -230 if index == 2 else 0
                    transforms.append(u.Transform(
                        u.Vector(x + offset_x + rng.uniform(-65, 65), y + offset_y + rng.uniform(-65, 65), 2 - box.min.z * scale),
                        u.Rotator(yaw=rng.uniform(-180, 180)), u.Vector(scale, scale, scale),
                    ))
            self.instances(label, mesh, transforms)
        material = precipitation_material()
        self.instances("Regen", self.cube, self.precipitation_transforms(0, False), material, shadows=False)
        self.instances("Schnee", self.sphere, self.precipitation_transforms(0, True), material, shadows=False)
        self.spawn(u.TextRenderActor, "Wetteranzeige", ORIGIN + u.Vector(0, -1140, 190), u.Rotator(yaw=-90))
        eye = ORIGIN + u.Vector(-1350, -2070, 1220)
        look = u.MathLibrary.find_look_at_rotation(eye, ORIGIN + u.Vector(0, 0, 125))
        camera = self.spawn(u.SceneCapture2D, "Prüfkamera", eye, look).get_component_by_class(u.SceneCaptureComponent2D)
        camera.set_editor_property("capture_every_frame", False)
        camera.set_editor_property("capture_on_movement", False)
        camera.set_editor_property("capture_source", u.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
        camera.set_editor_property("fov_angle", 68)
        exposure = camera.get_editor_property("post_process_settings")
        exposure.set_editor_property("override_auto_exposure_bias", True)
        exposure.set_editor_property("auto_exposure_bias", 2.0)
        camera.set_editor_property("post_process_settings", exposure)
        u.AutomationUtilsBlueprintLibrary.finish_all_asset_compilation()

    def precipitation_transforms(self, elapsed, snow):
        speed = 120 if snow else 840
        scale = u.Vector(0.055, 0.055, 0.045) if snow else u.Vector(0.028, 0.028, 0.31)
        rotation = u.Rotator(roll=15 if snow else 10)
        return [u.Transform(u.Vector(x, y, 16 + (z - elapsed * speed) % 740), rotation, scale)
                for x, y, z in self.particles]

    def start_play(self):
        # This local PIE run uses the template character. Restore the editor setting as soon as PIE copied it.
        self.world_settings = u.GameplayStatics.get_all_actors_of_class(self.editor_world, u.WorldSettings)[0]
        self.original_mode = self.world_settings.get_editor_property("default_game_mode")
        self.world_settings.set_editor_property("default_game_mode", u.load_class(None, GAME_MODE))
        u.EditorPythonScripting.set_keep_python_script_alive(True)
        self.callback = u.register_slate_post_tick_callback(self.tick)
        self.levels.editor_request_begin_play()

    def connect_pie(self, world):
        self.restore_world_settings()
        self.pie = world
        self.runtime = {str(actor.get_editor_property("tags")[1]): actor
                        for actor in u.GameplayStatics.get_all_actors_of_class(world, u.Actor)
                        if actor.actor_has_tag(TAG)}
        assert self.runtime.keys() == self.spawned.keys(), (sorted(self.runtime), sorted(self.spawned))
        for role, color in self.tile_colors.items():
            mesh = self.runtime[role].static_mesh_component
            material = mesh.create_dynamic_material_instance(0, self.shape)
            material.set_vector_parameter_value("Color", u.LinearColor(*color, 1))
        self.particle_components = {kind: self.runtime[kind].get_component_by_class(u.HierarchicalInstancedStaticMeshComponent)
                                    for kind in ("Regen", "Schnee")}
        text = self.runtime["Wetteranzeige"].get_component_by_class(u.TextRenderComponent)
        text.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
        text.set_world_size(55)
        self.text = text
        pawn = u.GameplayStatics.get_player_pawn(world, 0)
        assert isinstance(pawn, u.Character), "The local PIE session did not start with the template character."
        assert pawn.set_actor_location(ENTRY, False, True)
        look = u.MathLibrary.find_look_at_rotation(ENTRY, ORIGIN + u.Vector(0, 0, 150))
        u.GameplayStatics.get_player_controller(world, 0).set_control_rotation(look)
        self.started_at = monotonic()
        self.select(0)
        u.log(f"WEATHER_FIELD_PIE {world.get_path_name()} pawn={pawn.get_class().get_name()}")

    def select(self, step):
        self.step = step
        label, calendar, weather = self.sequence[step]
        progress = (calendar.day_index + 1) / calendar.days_in_season
        if calendar.season is Season.SPRING:
            progress = max(0, calendar.day_index - self.spring_growth_day + 1) / (
                calendar.days_in_season - self.spring_growth_day
            )
        set_season(self.pie, self.mpc, SEASON[calendar.season], progress, (0.0, 0.42, 0.85)[weather.snow_layers])
        for layer in (1, 2):
            self.runtime[f"Schneestufe {layer}"].static_mesh_component.set_visibility(weather.snow_layers == layer)
        self.particle_components["Regen"].set_visibility(weather.precipitation is Precipitation.RAIN)
        self.particle_components["Schnee"].set_visibility(weather.precipitation is Precipitation.SNOW)
        self.text.set_text(f"{label} · {calendar.day:%d.%m.}<br>{weather.air_temperature:+.1f} °C · Schnee {weather.snow_layers}/2")
        u.log(f"WEATHER_FIELD_STAGE {label} {weather.precipitation.value} {weather.snow_layers}")

    def tick(self, _delta):
        try:
            world = self.editor.get_game_world()
            if world and not self.pie:
                if u.GameplayStatics.get_player_controller(world, 0):
                    self.connect_pie(world)
            elif world and self.pie:
                now = monotonic()
                elapsed = now - self.started_at
                step = floor(elapsed / STAGE_SECONDS) % len(self.sequence)
                if step != self.step:
                    self.select(step)
                if now - self.last_particles >= 1 / 20:
                    for kind, component in self.particle_components.items():
                        if component.get_editor_property("visible"):
                            component.batch_update_instances_transforms(
                                0, self.precipitation_transforms(elapsed, kind == "Schnee"), False, True, True,
                            )
                    self.last_particles = now
            elif self.pie:
                self.remove()
        except Exception:
            self.remove()
            raise

    def capture(self, output, step):
        assert self.pie
        self.select(step)
        camera = self.runtime["Prüfkamera"].get_component_by_class(u.SceneCaptureComponent2D)
        target = u.RenderingLibrary.create_render_target2d(self.pie, 1440, 900, u.TextureRenderTargetFormat.RTF_RGBA8)
        camera.set_editor_property("texture_target", target)
        output = Path(output)
        output.mkdir(parents=True, exist_ok=True)
        capture_frame(self.pie, camera, target, output, f"wetterfeld-pie-{step + 1}.png")

    def remove(self):
        if self.callback is not None:
            u.unregister_slate_post_tick_callback(self.callback)
            self.callback = None
        if self.levels.is_in_play_in_editor():
            self.levels.editor_request_end_play()
            self.cleanup_callback = u.register_slate_post_tick_callback(self.clean_after_play)
        else:
            self.clean_editor_actors()

    def restore_world_settings(self):
        if self.world_settings:
            self.world_settings.set_editor_property("default_game_mode", self.original_mode)
            self.world_settings = None

    def clean_after_play(self, _delta):
        if not self.levels.is_in_play_in_editor():
            u.unregister_slate_post_tick_callback(self.cleanup_callback)
            self.clean_editor_actors()

    def clean_editor_actors(self):
        self.restore_world_settings()
        if self.spawned:
            self.actors.destroy_actors(list(self.spawned.values()))
            self.spawned.clear()


def play_field():
    field = PlayableWeatherField()
    try:
        field.stage()
        u._celest_playable_weather_field = field
        field.start_play()
        return field
    except Exception:
        field.remove()
        raise
