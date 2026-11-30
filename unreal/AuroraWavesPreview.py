"""Build and play the rolling Aurora Waves preview in the class gallery."""
from math import pi, sin, tau

import unreal as u


FOLDER = "/Game/Combat/VFX/LightmageSkills"
MATERIAL = FOLDER + "/M_AuroraWavesPreview"
MESH = FOLDER + "/SM_AuroraWavesPreview"
LENGTH = 600.
WIDTH = 400.
DEPTH = 58.
TARGET_DISTANCE = 450.
PULSES = (1.5, 2.25, 3.)
SWEEP = .70

# U follows the attack width, V runs from the leading foot over the crest to the wake.
LIGHT = """
float side = abs(UV.x * 2.0 - 1.0);
float flow = UV.y;
float3 violet = float3(.51, .075, 1.0);
float3 blue = float3(.045, .28, 1.0);
float3 green = float3(.065, .91, .39);
float3 gold = float3(1.0, .66, .075);
float3 color = lerp(violet, blue, smoothstep(.33, .54, side));
color = lerp(color, green, smoothstep(.54, .77, side));
color = lerp(color, gold, smoothstep(.81, .95, side));

float swell = sin(UV.x * 13.0 + Phase * 3.0);
float current = .5 + .5 * sin(flow * 17.0 + swell * 1.1 + Phase * 9.0);
float body = smoothstep(0.0, .26, flow) * (1.0 - smoothstep(.69, 1.0, flow));
float lip = .49 + .045 * sin(UV.x * 17.0 - Phase * 4.0);
float crest = 1.0 - smoothstep(.013, .145, abs(flow - lip));
float glint = 1.0 - smoothstep(.004, .031, abs(flow - lip - .085));
float edge = 1.0 - smoothstep(.96, 1.0, side);
float inner = 1.0 - .27 * smoothstep(.36, .51, side);
float density = (.21 + .12 * current) * body;
float broken = smoothstep(.38, .78, current + .11 * swell);
float highlights = .43 * crest + .12 * glint;
highlights *= lerp(1.0, broken, Collapse);
return Gain * edge * inner * (color * (density + highlights) + highlights * .11);
"""


def build_material(rebuild=False):
    assets = u.EditorAssetLibrary
    edit = u.MaterialEditingLibrary
    material = u.load_asset(MATERIAL) if assets.does_asset_exist(MATERIAL) else None
    if material and not rebuild and edit.get_material_property_input_node(material, u.MaterialProperty.MP_EMISSIVE_COLOR):
        return material
    material = material or u.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_AuroraWavesPreview", FOLDER, u.Material, u.MaterialFactoryNew())
    edit.delete_all_material_expressions(material)
    material.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)

    shader = edit.create_material_expression(material, u.MaterialExpressionCustom, -160, 0)
    shader.set_editor_property("code", LIGHT)
    shader.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
    pins = []
    for name in ("UV", "Phase", "Gain", "Collapse"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    shader.set_editor_property("inputs", pins)
    uv = edit.create_material_expression(material, u.MaterialExpressionTextureCoordinate, -500, 0)
    assert edit.connect_material_expressions(uv, "", shader, "UV")
    for index, (name, default) in enumerate((("Phase", 0.), ("Gain", 1.), ("Collapse", 0.)), start=1):
        parameter = edit.create_material_expression(material, u.MaterialExpressionScalarParameter, -500, index * 130)
        parameter.set_editor_property("parameter_name", name)
        parameter.set_editor_property("default_value", default)
        assert edit.connect_material_expressions(parameter, "", shader, name)
    assert edit.connect_material_property(shader, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.recompile_material(material)
    assert assets.save_loaded_asset(material, False)
    return material


def build_mesh(material, rebuild=False):
    assets = u.EditorAssetLibrary
    asset = u.load_asset(MESH) if assets.does_asset_exist(MESH) else None
    if asset and not rebuild:
        return asset
    vertices, uv, triangles = [], [], []
    columns, rows = 48, 28
    for column in range(columns + 1):
        across = column / columns
        side = 2. * across - 1.
        height = (151. + 13. * sin(tau * across * 1.4 + .7)) * (1. - .31 * side * side)
        for row in range(rows + 1):
            profile = row / rows
            swell = max(0., sin(pi * profile))
            # The face rolls forward near the crest, then continues down into the wake.
            depth = profile - .40 * swell ** 6
            tip = 10. * side * side
            vertices.append(u.Vector(-tip - (DEPTH - tip) * depth, side * WIDTH / 2.,
                                     height * swell ** .84))
            uv.append(u.Vector2D(across, profile))
            if column < columns and row < rows:
                a = column * (rows + 1) + row
                b = a + rows + 1
                triangles.extend((u.IntVector(a, b, a + 1), u.IntVector(a + 1, b, b + 1)))

    buffers = u.GeometryScriptSimpleMeshBuffers()
    buffers.set_editor_property("vertices", vertices)
    buffers.set_editor_property("triangles", triangles)
    buffers.set_editor_property("uv0", uv)
    dynamic_mesh = u.DynamicMesh()
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(dynamic_mesh, buffers)
    if asset:
        options = u.GeometryScriptCopyMeshToAssetOptions()
        _, result = u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(
            dynamic_mesh, asset, options, u.GeometryScriptMeshWriteLOD())
    else:
        options = u.GeometryScriptCreateNewStaticMeshAssetOptions()
        options.enable_collision = False
        asset, result = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dynamic_mesh, MESH, options)
    assert asset and result == u.GeometryScriptOutcomePins.SUCCESS
    extent = asset.get_bounds().box_extent
    assert abs(extent.x * 2 - DEPTH) < .01 and abs(extent.y * 2 - WIDTH) < .01
    asset.set_material(0, material)
    assert assets.save_loaded_asset(asset, False)
    return asset


def ease(value):
    t = min(1., max(0., value))
    return t * t * (3. - 2. * t)


class AuroraWavesPreview:
    def __init__(self, actors, origin, skill, scale=1.):
        self.scale = scale
        self.cast = skill["castTimeSeconds"]
        self.sample = self.cast + PULSES[0] + .50
        self.finish = self.cast + PULSES[-1] + SWEEP
        self.caster = origin - u.Vector(LENGTH * scale * .5, 0, 0)
        self.figure(actors, self.caster, -90., "Wirker")
        self.figure(actors, self.caster + u.Vector(TARGET_DISTANCE * scale, 0, 0), 90., "Ziel")

        material = build_material()
        mesh = build_mesh(material)
        self.wave = actors.spawn_actor_from_class(u.StaticMeshActor, self.caster)
        self.wave.set_actor_label("Aurora Wellen – Lichtwelle")
        component = self.wave.static_mesh_component
        component.set_static_mesh(mesh)
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        self.material = component.create_dynamic_material_instance(0, material)
        assert self.material
        self.update(0.)

    @staticmethod
    def figure(actors, at, yaw, label):
        actor = actors.spawn_actor_from_class(u.SkeletalMeshActor, at, u.Rotator(yaw=yaw))
        actor.set_actor_label(f"Aurora Wellen – {label}")
        component = actor.skeletal_mesh_component
        component.set_skeletal_mesh_asset(u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"))
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)

    def update(self, age):
        released = age - self.cast
        elapsed = next((released - pulse for pulse in reversed(PULSES) if released >= pulse), 0.)
        progress = elapsed / SWEEP
        visible = 0. < progress < 1.
        self.wave.set_is_temporarily_hidden_in_editor(not visible)
        if not visible:
            return

        travel = LENGTH * progress
        growth = ease(travel / TARGET_DISTANCE)
        collapse = ease((travel - TARGET_DISTANCE) / (LENGTH - TARGET_DISTANCE))
        depth = (.32 + .68 * growth) * (1. + .24 * collapse)
        height = (.23 + .87 * growth) * (1. - .87 * collapse)
        self.wave.set_actor_location(self.caster + u.Vector(travel * self.scale, 0, 4.), False, False)
        self.wave.set_actor_scale3d(u.Vector(self.scale * min(depth, travel / DEPTH), self.scale,
                                             self.scale * height))
        self.wave.set_actor_rotation(u.Rotator(pitch=-22. * collapse), False)
        envelope = ease(progress / .13) * (1. - collapse)
        self.material.set_scalar_parameter_value("Gain", 1.65 * envelope)
        self.material.set_scalar_parameter_value("Phase", elapsed * 2.)
        self.material.set_scalar_parameter_value("Collapse", collapse)


if __name__ == "__main__":
    build_mesh(build_material(rebuild=True), rebuild=True)
