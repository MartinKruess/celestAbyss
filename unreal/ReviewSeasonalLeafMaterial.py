"""Images and controlled editor CSV measurements for the separate hornbeam trial."""

from datetime import date
import gc
import json
from math import ceil, sqrt
from pathlib import Path
from time import monotonic

import unreal as u

from PreviewHornbeamSeasons import leaf_cohorts, seasonal_materials, show_season
from PreviewSeasonalLeafMaterial import AUTUMN, SPRING, SUMMER, WINTER, build, set_season
from PreviewWeatherRules import capture_frame
from PreviewWeatherTestMap import SEASONAL_TREE, SEASONAL_TREE_EXTRA_CARDS
from SeasonalWeather import calendar_state


ORIGIN = u.Vector(0, 0, 30000)


class LeafMaterialReview:
    def __init__(self, output, assets=None):
        self.output = Path(output)
        self.output.mkdir(parents=True, exist_ok=True)
        self.editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
        self.actors = u.get_editor_subsystem(u.EditorActorSubsystem)
        self.world = self.editor.get_editor_world()
        self.static, self.mpc, self.report = assets or build()
        self.source = u.load_asset(SEASONAL_TREE)
        self.base, self.source_ids, self.triangle_groups, self.cards = leaf_cohorts(self.source, 0, SEASONAL_TREE_EXTRA_CARDS)
        self.spawned = []
        self.components = []
        self.cache = {}

    def spawn(self, typ, position, rotation=None):
        actor = self.actors.spawn_actor_from_class(typ, position, rotation or u.Rotator(), transient=True)
        assert actor
        self.spawned.append(actor)
        actor.set_actor_label("Jahreszeitenmaterial | Vergleich")
        return actor

    def baseline(self, position, winter):
        actor = self.spawn(u.DynamicMeshActor, position)
        component = actor.get_dynamic_mesh_component()
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        materials = self.cache.get("material")
        if materials is None:
            materials = seasonal_materials(self.world, self.source.get_material(0), self.source.get_material(1))
            self.cache["material"] = materials
        component.configure_material_set(materials)
        dynamic = u.DynamicMesh()
        u.GeometryScript_MeshEdits.append_mesh(dynamic, self.base, u.Transform())
        phase = calendar_state(date(2027, 2, 15) if winter else date(2027, 7, 15))
        show_season(dynamic, self.source_ids, self.triangle_groups, self.cards, phase)
        component.set_dynamic_mesh(dynamic)
        self.components.append(component)
        return component

    def instanced(self, positions, hierarchical=True, kind=None):
        if kind is None:
            kind = u.HierarchicalInstancedStaticMeshComponent if hierarchical else u.InstancedStaticMeshComponent
        actor = self.spawn(u.Actor, ORIGIN)
        subobjects = u.get_engine_subsystem(u.SubobjectDataSubsystem)
        parent = subobjects.k2_gather_subobject_data_for_instance(actor)[0]
        params = u.AddNewSubobjectParams()
        params.set_editor_property("parent_handle", parent)
        params.set_editor_property("new_class", kind)
        handle, failure = subobjects.add_new_subobject(params)
        assert not str(failure), failure
        access = u.SubobjectDataBlueprintFunctionLibrary
        component = access.get_associated_object(access.get_data(handle))
        assert isinstance(component, kind)
        assert component.set_static_mesh(self.static)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        if len(positions) >= 10000:
            component.set_cull_distances(0, 13000)
        transforms = [u.Transform(location=position) for position in positions]
        component.add_instances(transforms, False, True, False)
        assert component.get_instance_count() == len(positions)
        self.components.append(component)
        return component

    def remove(self):
        if self.spawned:
            self.actors.destroy_actors(self.spawned)
        self.spawned.clear()
        self.components.clear()

    def look(self):
        tree = self.spawn(u.StaticMeshActor, ORIGIN)
        tree.static_mesh_component.set_static_mesh(self.static)
        position = ORIGIN + u.Vector(-290, -260, 145)
        rotation = u.MathLibrary.find_look_at_rotation(position, ORIGIN + u.Vector(0, 0, 90))
        capture = self.spawn(u.SceneCapture2D, position, rotation)
        lamp = self.spawn(u.PointLight, ORIGIN + u.Vector(-175, -230, 325))
        lighting = lamp.get_component_by_class(u.PointLightComponent)
        lighting.set_intensity_units(u.LightUnits.LUMENS)
        lighting.set_intensity(18000)
        lighting.set_attenuation_radius(850)
        lighting.set_cast_shadows(False)
        camera = capture.get_component_by_class(u.SceneCaptureComponent2D)
        camera.set_editor_property("capture_every_frame", False)
        camera.set_editor_property("capture_on_movement", False)
        camera.set_editor_property("capture_source", u.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
        camera.set_editor_property("primitive_render_mode", u.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST)
        camera.set_editor_property("fov_angle", 39)
        post = camera.get_editor_property("post_process_settings")
        post.set_editor_property("override_auto_exposure_bias", True)
        post.set_editor_property("auto_exposure_bias", 2.0)
        camera.set_editor_property("post_process_settings", post)
        target = u.RenderingLibrary.create_render_target2d(self.world, 760, 760, u.TextureRenderTargetFormat.RTF_RGBA8)
        camera.set_editor_property("texture_target", target)
        try:
            base = self.baseline(ORIGIN, False)
            camera.show_only_component(base)
            u.AutomationUtilsBlueprintLibrary.finish_all_asset_compilation()
            capture_frame(self.world, camera, target, self.output, "alt-sommer.png")
            camera.clear_show_only_components()
            camera.show_only_component(tree.static_mesh_component)
            for name, mode, day, snow in (
                ("sommer", SUMMER, 0, 0), ("herbst-12", AUTUMN, 12, 0), ("herbst-34-schnee", AUTUMN, 34, 0.42),
                ("herbst-42", AUTUMN, 42, 0), ("herbst-43", AUTUMN, 43, 0), ("winter", WINTER, 45, 0),
                ("fruehling-1", SPRING, 1, 0), ("fruehling-11", SPRING, 11, 0), ("fruehling-30", SPRING, 30, 0),
                ("fruehling-45", SPRING, 45, 0),
            ):
                set_season(self.world, self.mpc, mode, day / 45, snow)
                capture_frame(self.world, camera, target, self.output, f"material-{name}.png")
            camera.clear_show_only_components()
            for hierarchical in (False, True):
                component = self.instanced([ORIGIN], hierarchical)
                camera.show_only_component(component)
                mode = "hism" if hierarchical else "ism"
                set_season(self.world, self.mpc, SUMMER)
                capture_frame(self.world, camera, target, self.output, f"material-{mode}-sommer.png")
                set_season(self.world, self.mpc, SPRING, 11 / 45)
                capture_frame(self.world, camera, target, self.output, f"material-{mode}-fruehling.png")
                camera.clear_show_only_components()
        finally:
            self.remove()

    def compatibility(self):
        assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
        mesh_editor = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
        source = self.static.get_path_name()

        def duplicate(suffix):
            folder, name = source.split(".", 1)[0].rsplit("/", 1)
            path = f"{folder}/{name}_{suffix}"
            return assets.load_asset(path) if assets.does_asset_exist(path) else assets.duplicate_asset(source, path)

        lod_mesh = duplicate("LOD")
        nanite_mesh = duplicate("Nanite")
        for slot in (0, 1):
            trial_material = self.static.get_material(slot)
            u.MaterialEditingLibrary.set_base_material_usage(trial_material, u.MaterialUsage.MATUSAGE_NANITE)
            if slot == 0:
                trial_material.set_editor_property("max_world_position_offset_displacement", 19.0)
            u.MaterialEditingLibrary.recompile_material(trial_material)
        u.AutomationUtilsBlueprintLibrary.finish_all_asset_compilation()
        reduction = u.StaticMeshReductionOptions()
        levels = []
        for triangles, screen in ((1.0, 1.0), (0.50, 0.45)):
            lod = u.StaticMeshReductionSettings()
            lod.set_editor_property("percent_triangles", triangles)
            lod.set_editor_property("screen_size", screen)
            levels.append(lod)
        reduction.set_editor_property("reduction_settings", levels)
        reduction.set_editor_property("auto_compute_lod_screen_size", False)
        lods = mesh_editor.set_lods(lod_mesh, reduction)
        assert lods == 2, lods
        nanite = mesh_editor.get_nanite_settings(nanite_mesh)
        nanite.set_editor_property("enabled", True)
        nanite.set_editor_property("shape_preservation", u.NaniteShapePreservation.PRESERVE_AREA)
        mesh_editor.set_nanite_settings(nanite_mesh, nanite)
        u.AutomationUtilsBlueprintLibrary.finish_all_asset_compilation()

        position = ORIGIN + u.Vector(-315, -245, 180)
        direction = u.MathLibrary.find_look_at_rotation(position, ORIGIN + u.Vector(0, 0, 73))
        capture = self.spawn(u.SceneCapture2D, position, direction)
        camera = capture.get_component_by_class(u.SceneCaptureComponent2D)
        camera.set_editor_property("capture_every_frame", False)
        camera.set_editor_property("capture_on_movement", False)
        camera.set_editor_property("capture_source", u.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
        camera.set_editor_property("primitive_render_mode", u.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST)
        camera.set_editor_property("fov_angle", 45)
        target = u.RenderingLibrary.create_render_target2d(self.world, 760, 760, u.TextureRenderTargetFormat.RTF_RGBA8)
        camera.set_editor_property("texture_target", target)
        lamp = self.spawn(u.PointLight, ORIGIN + u.Vector(-170, -210, 310))
        light = lamp.get_component_by_class(u.PointLightComponent)
        light.set_mobility(u.ComponentMobility.MOVABLE)
        light.set_intensity_units(u.LightUnits.LUMENS)
        light.set_intensity(18000)
        light.set_attenuation_radius(850)
        light.set_cast_shadows(True)
        tree = self.spawn(u.StaticMeshActor, ORIGIN)
        ground = self.spawn(u.StaticMeshActor, ORIGIN - u.Vector(0, 0, 6))
        ground.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Cube.Cube"))
        ground.set_actor_scale3d(u.Vector(6, 6, 0.1))
        foliage = self.instanced([ORIGIN], kind=u.FoliageInstancedStaticMeshComponent)
        foliage.set_visibility(False)
        u.AutomationUtilsBlueprintLibrary.finish_all_asset_compilation()
        try:
            for name, mesh, forced_lod in (("lod0", lod_mesh, 1), ("lod1", lod_mesh, 2), ("nanite", nanite_mesh, 0)):
                tree.static_mesh_component.set_static_mesh(mesh)
                tree.static_mesh_component.set_forced_lod_model(forced_lod)
                camera.clear_show_only_components()
                camera.show_only_component(tree.static_mesh_component)
                camera.set_editor_property(
                    "primitive_render_mode",
                    u.SceneCapturePrimitiveRenderMode.PRM_RENDER_SCENE_PRIMITIVES if name == "nanite"
                    else u.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST,
                )
                for season, day in ((SUMMER, 0), (SPRING, 11), (WINTER, 45)):
                    set_season(self.world, self.mpc, season, day / 45)
                    capture_frame(self.world, camera, target, self.output, f"kompatibel-{name}-{season}.png")
            tree.static_mesh_component.set_visibility(False)
            foliage.set_visibility(True)
            camera.set_editor_property("primitive_render_mode", u.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST)
            camera.clear_show_only_components()
            camera.show_only_component(foliage)
            camera.show_only_component(ground.static_mesh_component)
            for season in (SUMMER, WINTER):
                set_season(self.world, self.mpc, season)
                capture_frame(self.world, camera, target, self.output, f"kompatibel-foliage-schatten-{season}.png")
            assert foliage.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION
            u.log(f"LEAF_COMPATIBILITY_DONE lods={lod_mesh.get_num_lods()} nanite={mesh_editor.get_nanite_settings(nanite_mesh).get_editor_property('enabled')} foliage={foliage.get_instance_count()}")
        finally:
            self.remove()

    def benchmark(self, cases, frames=90):
        self.cases = iter(cases)
        self.frames = frames
        self.view = self.editor.get_level_viewport_camera_info()
        self.rows = []
        self.case = None
        self.stage = "setup"
        self.previous_gpu_stats = u.SystemLibrary.get_console_variable_int_value("r.GPUCsvStatsEnabled")
        u.SystemLibrary.execute_console_command(self.world, "r.GPUCsvStatsEnabled 1")
        u.EditorPythonScripting.set_keep_python_script_alive(True)
        self.handle = u.register_slate_post_tick_callback(self.tick)

    def tick(self, _delta):
        try:
            if self.stage == "setup":
                self.remove()
                case = next(self.cases, None)
                if case is None:
                    self.finish()
                    return
                self.case = case
                variant, count, winter = case
                side = ceil(sqrt(count))
                spacing = 260
                positions = [ORIGIN + u.Vector((i % side - (side - 1) / 2) * spacing,
                                               (i // side - (side - 1) / 2) * spacing, 0)
                             for i in range(count)]
                setup = monotonic()
                if variant == "alt":
                    for position in positions:
                        self.baseline(position, winter)
                else:
                    set_season(self.world, self.mpc, WINTER if winter else SUMMER)
                    self.instanced(positions)
                distance = max(340, min(side, 32) * spacing * 0.95)
                position = ORIGIN + u.Vector(-distance, -distance, distance * 1.25)
                rotation = u.MathLibrary.find_look_at_rotation(position, ORIGIN + u.Vector(0, 0, 90))
                self.editor.set_level_viewport_camera_info(position, rotation)
                gc.collect()
                self.rows.append({"variant": variant, "count": count, "winter": winter,
                                  "components": len(self.components), "slots": self.components[0].get_num_materials(),
                                  "setup_seconds": monotonic() - setup})
                self.stage = "warmup"
                self.timer = monotonic() + 2.5
            elif self.stage == "warmup" and monotonic() >= self.timer:
                variant, count, winter = self.case
                name = f"LeafTrial_{variant}_{count}_{'winter' if winter else 'summer'}"
                self.rows[-1]["capture"] = name
                u.SystemLibrary.execute_console_command(self.world, f"csvprofile filename={name}")
                u.SystemLibrary.execute_console_command(self.world, f"csvprofile frames={self.frames}")
                u.log(f"LEAF_TRIAL_CSV_START {name}")
                self.stage = "capture"
                self.remaining_frames = self.frames + 5
            elif self.stage == "capture":
                self.remaining_frames -= 1
                if self.remaining_frames == 0:
                    self.stage = "setup"
        except Exception:
            self.finish()
            raise

    def finish(self):
        u.unregister_slate_post_tick_callback(self.handle)
        u.SystemLibrary.execute_console_command(self.world, f"r.GPUCsvStatsEnabled {self.previous_gpu_stats}")
        self.remove()
        self.editor.set_level_viewport_camera_info(*self.view)
        (self.output / "benchmark-cases.json").write_text(json.dumps(self.rows, indent=2))
        u.log("LEAF_TRIAL_BENCHMARK_COMPLETE")
