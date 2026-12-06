"""Capture fixed views of the Hainbuche at seasonal test points.

Run as an Unreal Editor Python commandlet script with rendering enabled and the
Geometry Scripting and Automation Utils plugins active. The script uses a
temporary map and a review material derived from the native foliage textures.
"""
from collections import Counter
from datetime import date, timedelta
import json
from pathlib import Path
import random
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from SeasonalWeather import calendar_state, preview_date, Season


TREE = "/Game/Assets/Environment/Trees/SM_Tree_Hornbeam_TR031"
REVIEW_MATERIALS = "/Game/Review/SeasonalFoliage"

COHORTS = 40
# Tints multiply the dark, desaturated leaf atlas.
AUTUMN_TINTS = (
    (2.65, 1.95, 0.20),
    (2.20, 0.85, 0.08),
    (1.00, 0.37, 0.09),
)
SPRING_TINT = (0.50, 0.73, 0.19)
SPRING_GREEN_DAYS = 2
PHASES = ("green", "light-yellow", "gold", "dry-brown", "bare")
CAPTURE_DAYS = (0, 10, 20, 30, 43)


def spawn(actors, actor_type, location, rotation=unreal.Rotator()):
    return actors.spawn_actor_from_class(actor_type, location, rotation)


def configure_capture(capture, world, component):
    camera = capture.get_component_by_class(unreal.SceneCaptureComponent2D)
    camera.set_editor_property("capture_every_frame", False)
    camera.set_editor_property("capture_on_movement", False)
    camera.set_editor_property("capture_source", unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
    camera.set_editor_property(
        "primitive_render_mode", unreal.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST
    )
    camera.show_only_component(component)
    camera.set_editor_property("fov_angle", 48.0)
    post_process = camera.get_editor_property("post_process_settings")
    post_process.set_editor_property("override_auto_exposure_method", True)
    post_process.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
    post_process.set_editor_property("override_auto_exposure_bias", True)
    post_process.set_editor_property("auto_exposure_bias", 0.0)
    post_process.set_editor_property("override_auto_exposure_apply_physical_camera_exposure", True)
    post_process.set_editor_property("auto_exposure_apply_physical_camera_exposure", False)
    camera.set_editor_property("post_process_settings", post_process)
    target = unreal.RenderingLibrary.create_render_target2d(
        world, 720, 720, unreal.TextureRenderTargetFormat.RTF_RGBA8
    )
    camera.set_editor_property("texture_target", target)
    return camera, target


def bark_review_material(bark):
    editor = unreal.MaterialEditingLibrary
    assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    name = "M_Hornbeam_BranchSnowReview"
    path = f"{REVIEW_MATERIALS}/{name}"
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, REVIEW_MATERIALS, unreal.Material, unreal.MaterialFactoryNew()
    )
    albedo = editor.create_material_expression(material, unreal.MaterialExpressionTextureSample, -580, -150)
    albedo.set_editor_property("texture", editor.get_material_instance_texture_parameter_value(bark, "Albedo"))
    normal = editor.create_material_expression(material, unreal.MaterialExpressionTextureSample, -580, 130)
    normal.set_editor_property("texture", editor.get_material_instance_texture_parameter_value(bark, "Normal"))
    normal.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    assert editor.connect_material_property(normal, "", unreal.MaterialProperty.MP_NORMAL)

    # Snow gathers on the upward-facing side of the solid branches.
    direction = editor.create_material_expression(material, unreal.MaterialExpressionVertexNormalWS, -580, 400)
    up = editor.create_material_expression(material, unreal.MaterialExpressionComponentMask, -350, 400)
    for channel in ("r", "g", "a"):
        up.set_editor_property(channel, False)
    up.set_editor_property("b", True)
    coverage = editor.create_material_expression(material, unreal.MaterialExpressionSaturate, -150, 400)
    amount = editor.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -150, 220)
    amount.set_editor_property("parameter_name", "SnowAmount")
    weight = editor.create_material_expression(material, unreal.MaterialExpressionMultiply, 50, 250)
    color = editor.create_material_expression(material, unreal.MaterialExpressionLinearInterpolate, 260, -150)
    snow_color = editor.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, 50, 30)
    snow_color.set_editor_property("constant", unreal.LinearColor(0.82, 0.89, 0.94, 1.0))
    for source, target, name in ((direction, up, ""), (up, coverage, ""), (coverage, weight, "A"),
                                 (amount, weight, "B"), (weight, color, "Alpha"), (albedo, color, "A"),
                                 (snow_color, color, "B")):
        assert editor.connect_material_expressions(source, "", target, name), name
    assert editor.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    assert not editor.recompile_material(material), "Snow bark review material failed to compile."
    return material


def review_material(source, bark):
    editor = unreal.MaterialEditingLibrary
    assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    name = "M_Hornbeam_LeafTransitionReview_TwigSnow"
    path = f"{REVIEW_MATERIALS}/{name}"
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, REVIEW_MATERIALS, unreal.Material, unreal.MaterialFactoryNew()
    )
    assert material
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    material.set_editor_property("two_sided", True)

    def node(kind, x, y):
        return editor.create_material_expression(material, getattr(unreal, f"MaterialExpression{kind}"), x, y)

    def connect(start, output, end, input_name):
        assert editor.connect_material_expressions(start, output, end, input_name), input_name

    albedo = node("TextureSample", -1000, -300)
    twig_albedo = node("TextureSample", -1000, -560)
    bark_texture = editor.get_material_instance_texture_parameter_value(bark, "Albedo")
    assert bark_texture, "The Hainbuche bark albedo could not be loaded."
    twig_albedo.set_editor_property("texture", bark_texture)
    summer_mask = node("TextureSample", -1000, 100)
    winter_mask = node("TextureSample", -1000, 450)
    for expression, name in ((albedo, "Albedo"), (summer_mask, "Mask"), (winter_mask, "Mask Winter")):
        texture = editor.get_material_instance_texture_parameter_value(source, name)
        assert texture, name
        expression.set_editor_property("texture", texture)
        if expression != albedo:
            expression.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)

    # The red channel identifies twigs independently of their seasonal leaf cover.
    leaf_only = node("OneMinus", -730, 460)
    connect(winter_mask, "R", leaf_only, "")
    tint_amount = node("ScalarParameter", -730, 620)
    tint_amount.set_editor_property("parameter_name", "AutumnTintAmount")
    tint_weight = node("Multiply", -480, 430)
    connect(leaf_only, "", tint_weight, "A")
    connect(tint_amount, "", tint_weight, "B")
    luminance = node("Desaturation", -710, -80)
    connect(albedo, "", luminance, "")
    tint = node("VectorParameter", -710, 130)
    tint.set_editor_property("parameter_name", "AutumnTint")
    tint.set_editor_property("default_value", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    tinted_color = node("Multiply", -420, -90)
    connect(luminance, "", tinted_color, "A")
    connect(tint, "", tinted_color, "B")
    leaf_color = node("LinearInterpolate", -180, -180)
    connect(albedo, "", leaf_color, "A")
    connect(tinted_color, "", leaf_color, "B")
    connect(tint_weight, "", leaf_color, "Alpha")
    # The summer leaf atlas is pale where the twig silhouette extends beyond it.
    twig_only = node("ScalarParameter", -460, 800)
    twig_only.set_editor_property("parameter_name", "TwigOnly")
    twig_color_weight = node("Max", -150, -450)
    connect(winter_mask, "R", twig_color_weight, "A")
    connect(twig_only, "", twig_color_weight, "B")
    color = node("LinearInterpolate", 65, -320)
    twig_tint = node("Constant3Vector", -1000, -760)
    twig_tint.set_editor_property("constant", unreal.LinearColor(0.42, 0.28, 0.16, 1.0))
    wood = node("Multiply", -640, -560)
    connect(twig_albedo, "", wood, "A")
    connect(twig_tint, "", wood, "B")
    connect(leaf_color, "", color, "A")
    connect(wood, "", color, "B")
    connect(twig_color_weight, "", color, "Alpha")
    snow_amount = node("ScalarParameter", -155, -650)
    snow_amount.set_editor_property("parameter_name", "SnowAmount")
    snow_color = node("Constant3Vector", -155, -800)
    snow_color.set_editor_property("constant", unreal.LinearColor(0.82, 0.89, 0.94, 1.0))
    snow_weight = node("Multiply", 65, -650)
    connect(twig_color_weight, "", snow_weight, "A")
    connect(snow_amount, "", snow_weight, "B")
    snow = node("LinearInterpolate", 300, -320)
    connect(color, "", snow, "A")
    connect(snow_color, "", snow, "B")
    connect(snow_weight, "", snow, "Alpha")
    assert editor.connect_material_property(snow, "", unreal.MaterialProperty.MP_BASE_COLOR)

    opacity = node("LinearInterpolate", -160, 340)
    connect(summer_mask, "R", opacity, "A")
    connect(winter_mask, "R", opacity, "B")
    connect(twig_only, "", opacity, "Alpha")
    assert editor.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY_MASK)
    roughness = node("Constant", -150, 100)
    roughness.set_editor_property("r", 0.85)
    assert editor.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    specular = node("Constant", -150, 210)
    specular.set_editor_property("r", 0.10)
    assert editor.connect_material_property(specular, "", unreal.MaterialProperty.MP_SPECULAR)
    assert not editor.recompile_material(material), "Leaf review material failed to compile."
    return material


def seasonal_materials(component, summer, bark):
    parent = review_material(summer, bark)
    green = unreal.MaterialLibrary.create_dynamic_material_instance(component, parent)
    wood = unreal.MaterialLibrary.create_dynamic_material_instance(component, bark_review_material(bark))
    materials = [green, wood]
    for tint in (*AUTUMN_TINTS, SPRING_TINT):
        instance = unreal.MaterialLibrary.create_dynamic_material_instance(component, parent)
        instance.set_scalar_parameter_value("AutumnTintAmount", 1.0)
        instance.set_vector_parameter_value("AutumnTint", unreal.LinearColor(*tint, 1.0))
        materials.append(instance)
    bare = unreal.MaterialLibrary.create_dynamic_material_instance(component, parent)
    bare.set_scalar_parameter_value("TwigOnly", 1.0)
    materials.insert(MATERIAL_BY_PHASE["bare"], bare)
    return materials


def leaf_cohorts(mesh, foliage_section, extra_cards=()):
    lod = unreal.GeometryScriptMeshReadLOD()
    lod.set_editor_property("lod_type", unreal.GeometryScriptLODType.SOURCE_MODEL)
    dynamic_mesh, outcome = unreal.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(
        mesh, unreal.DynamicMesh(), unreal.GeometryScriptCopyMeshFromAssetOptions(), lod
    )
    assert outcome == unreal.GeometryScriptOutcomePins.SUCCESS, "Could not read the Hainbuche LOD0."
    query = unreal.GeometryScript_MeshQueries
    materials = unreal.GeometryScript_Materials
    for triangle_ids, translation in extra_cards:
        assert all(materials.get_triangle_material_id(dynamic_mesh, triangle) == (foliage_section, True)
                   for triangle in triangle_ids)
        ids = unreal.GeometryScript_List.convert_array_to_index_list(list(triangle_ids), unreal.GeometryScriptIndexType.TRIANGLE)
        _, selection = unreal.GeometryScript_MeshSelection.convert_index_list_to_mesh_selection(
            dynamic_mesh, ids, unreal.GeometryScriptMeshSelectionType.TRIANGLES,
        )
        _, card, _ = unreal.GeometryScript_MeshDecomposition.copy_mesh_selection_to_mesh(
            dynamic_mesh, unreal.DynamicMesh(), selection,
        )
        assert card.get_triangle_count() == len(triangle_ids)
        unreal.GeometryScript_MeshEdits.append_mesh(
            dynamic_mesh, card, unreal.Transform(location=unreal.Vector(*translation)),
        )
    roots = {}
    first_triangle_by_vertex = {}
    source_ids = []

    def root(triangle):
        while roots[triangle] != triangle:
            roots[triangle] = roots[roots[triangle]]
            triangle = roots[triangle]
        return triangle

    for triangle in range(dynamic_mesh.get_triangle_count()):
        material, exists = materials.get_triangle_material_id(dynamic_mesh, triangle)
        assert exists and material in (0, 1), f"Unexpected section for triangle {triangle}: {material}"
        source_ids.append(material)
        if material != foliage_section:
            continue
        indices, valid = query.get_triangle_indices(dynamic_mesh, triangle)
        assert valid
        roots[triangle] = triangle
        for vertex in (indices.x, indices.y, indices.z):
            neighbor = first_triangle_by_vertex.setdefault(vertex, triangle)
            roots[root(triangle)] = root(neighbor)

    cards = sorted({root(triangle) for triangle in roots})
    assert len(cards) >= COHORTS, "Too few connected foliage surfaces to distribute 40 groups."
    random.Random(31).shuffle(cards)
    cohort_by_card = {card: index % COHORTS for index, card in enumerate(cards)}
    cohorts_by_triangle = {triangle: cohort_by_card[root(triangle)] for triangle in roots}
    return dynamic_mesh, source_ids, cohorts_by_triangle, cohort_by_card


MATERIAL_BY_PHASE = dict(zip((*PHASES, "spring-green"), (0, 2, 3, 4, 5, 6)))


def autumn_phase(day, cohort):
    # Day 1 starts the first cohort. Each cohort keeps a phase for one day.
    return PHASES[max(0, min(4, day - cohort))]


def season_phase(calendar, cohort, spring_growth_start=0):
    if calendar.season is Season.AUTUMN:
        return autumn_phase(calendar.day_index + 1, cohort)
    if calendar.season is Season.WINTER:
        return "bare"
    if calendar.season is Season.SPRING:
        emergence_days = calendar.days_in_season - spring_growth_start - SPRING_GREEN_DAYS
        age = calendar.day_index - spring_growth_start - cohort * emergence_days // COHORTS
        if age < 0:
            return "bare"
        if age < SPRING_GREEN_DAYS:
            return "spring-green"
    return "green"


def show_phases(dynamic_mesh, source_ids, cohorts_by_triangle, phases):
    active_ids = source_ids.copy()
    for triangle, cohort in cohorts_by_triangle.items():
        active_ids[triangle] = MATERIAL_BY_PHASE[phases[cohort]]
    indices = unreal.GeometryScript_List.convert_array_to_index_list(active_ids)
    unreal.GeometryScript_Materials.set_all_triangle_material_i_ds(dynamic_mesh, indices)


def show_day(dynamic_mesh, source_ids, cohorts_by_triangle, day):
    phases = [autumn_phase(day, cohort) for cohort in range(COHORTS)]
    show_phases(dynamic_mesh, source_ids, cohorts_by_triangle, phases)


def show_season(dynamic_mesh, source_ids, cohorts_by_triangle, cohort_by_card, calendar, spring_growth_start=0):
    phases = [season_phase(calendar, cohort, spring_growth_start) for cohort in range(COHORTS)]
    show_phases(dynamic_mesh, source_ids, cohorts_by_triangle, phases)
    return dict(Counter(phases[cohort] for cohort in cohort_by_card.values()))


def main():
    output = Path(unreal.Paths.project_saved_dir()).resolve() / "HornbeamSeasons"
    output.mkdir(parents=True, exist_ok=True)
    unreal.log("HORNBEAM_SEASON_CAPTURES_STARTED")
    mesh = unreal.load_asset(TREE)
    assert mesh, "Place the Hainbuche and its material dependencies in the project."

    unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    slots = [str(slot.get_editor_property("material_slot_name")) for slot in mesh.get_editor_property("static_materials")]
    assert slots == ["TwoSided", "Tileable"], slots
    dynamic_mesh, source_ids, cohorts_by_triangle, cohort_by_card = leaf_cohorts(mesh, 0)
    tree = spawn(actors, unreal.DynamicMeshActor, unreal.Vector())
    component = tree.get_dynamic_mesh_component()
    component.configure_material_set(seasonal_materials(component, mesh.get_material(0), mesh.get_material(1)))
    component.set_dynamic_mesh(dynamic_mesh)
    dynamic_mesh = component.get_dynamic_mesh()
    bounds = mesh.get_bounding_box()
    center = (bounds.min + bounds.max) * 0.5
    height = bounds.max.z - bounds.min.z
    assert height > 0

    for pitch, yaw, intensity in ((-42.0, 28.0, 32.0), (-28.0, 155.0, 16.0), (-12.0, -45.0, 9.0)):
        light = spawn(actors, unreal.DirectionalLight, unreal.Vector(), unreal.Rotator(pitch=pitch, yaw=yaw))
        sun = light.get_component_by_class(unreal.DirectionalLightComponent)
        sun.set_mobility(unreal.ComponentMobility.MOVABLE)
        sun.set_editor_property("intensity", intensity)

    capture = spawn(actors, unreal.SceneCapture2D, unreal.Vector())
    camera, target = configure_capture(capture, world, component)
    show_day(dynamic_mesh, source_ids, cohorts_by_triangle, 20)
    camera.capture_scene()
    unreal.AutomationUtilsBlueprintLibrary.finish_all_asset_compilation()
    autumn = calendar_state(date(2026, 10, 15))
    samples = [(0, calendar_state(autumn.day - timedelta(days=1)))]
    for day in CAPTURE_DAYS[1:]:
        # Sample the middle of the target date in the accelerated autumn segment.
        elapsed = 120 + 60 * (day - 0.5) / autumn.days_in_season
        sample = calendar_state(preview_date(elapsed, 2026))
        assert sample.season is Season.AUTUMN and sample.day_index + 1 == day
        samples.append((day, sample))

    results = []
    view_direction = unreal.Vector(-0.88, -0.46, 0.07)
    view_direction = view_direction / view_direction.length()
    for view, distance in (("near", height * 1.55), ("100m", 10000.0)):
        location = center + view_direction * distance
        capture.set_actor_location(location, False, False)
        capture.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(location, center), False)
        for day, sample in samples:
            show_day(dynamic_mesh, source_ids, cohorts_by_triangle, day)
            camera.capture_scene()
            unreal.RenderingLibrary.read_render_target_pixel(world, target, 0, 0)
            camera.capture_scene()
            filename = f"{view}-day-{day:02d}.png"
            unreal.RenderingLibrary.export_render_target(world, target, str(output), filename)
            assert (output / filename).is_file(), filename
            counts = Counter(PHASES[max(0, min(4, day - cohort))] for cohort in cohort_by_card.values())
            results.append({"image": filename, "day": day, "date": sample.day.isoformat(),
                            "distance_cm": distance, "cards": counts})
            unreal.log(f"Hornbeam season captured: {filename}")
    (output / "captures.json").write_text(json.dumps(results, indent=2), encoding="utf-8")
    unreal.log("HORNBEAM_SEASON_CAPTURES_COMPLETE")


if __name__ == "__main__":
    main()
