"""Build and play the Aurora Waves light curtain in the class gallery."""
from math import sin, tau

import unreal as u


FOLDER = "/Game/Combat/VFX/LightmageSkills"
MATERIAL = FOLDER + "/M_AuroraWavesPreview"
MESH = FOLDER + "/SM_AuroraWavesPreview"
LENGTH = 600.
WIDTH = 400.
DEPTH = 185.
PULSES = (1.5, 2.25, 3.)
SWEEP = .64

# U follows the attack width, V follows the height of the curtain.
LIGHT = """
float side = abs(UV.x * 2.0 - 1.0);
float height = UV.y;
float3 violet = float3(.51, .075, 1.0);
float3 blue = float3(.045, .28, 1.0);
float3 green = float3(.065, .91, .39);
float3 gold = float3(1.0, .66, .075);
float3 color = lerp(violet, blue, smoothstep(.33, .54, side));
color = lerp(color, green, smoothstep(.54, .77, side));
color = lerp(color, gold, smoothstep(.81, .95, side));

float fold = sin(UV.x * 34.0 - Phase * 7.0 + height * 2.0);
float fiber = pow(.5 + .5 * sin(UV.x * 334.0 + fold * 1.5 + height * 2.5), 7.0);
float body = smoothstep(.015, .18, height) * (1.0 - smoothstep(.61, 1.0, height));
float crestHeight = .76 + .105 * sin(UV.x * 19.0 - Phase * 4.0);
float crest = 1.0 - smoothstep(.006, .075, abs(height - crestHeight));
float lowerGlint = 1.0 - smoothstep(.012, .145, height);
float edge = 1.0 - smoothstep(.969, 1.0, side);
float inner = 1.0 - .41 * smoothstep(.37, .48, side);
float density = (.083 + .34 * fiber + .08 * fold * fold) * body;
float ribbons = .57 * crest + .27 * lowerGlint;
return Gain * edge * inner * (color * (density + ribbons) + ribbons * .14);
"""


def build_material():
    assets = u.EditorAssetLibrary
    edit = u.MaterialEditingLibrary
    material = u.load_asset(MATERIAL) if assets.does_asset_exist(MATERIAL) else None
    if material and edit.get_material_property_input_node(material, u.MaterialProperty.MP_EMISSIVE_COLOR):
        return material
    material = material or u.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_AuroraWavesPreview", FOLDER, u.Material, u.MaterialFactoryNew())
    material.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)

    shader = edit.create_material_expression(material, u.MaterialExpressionCustom, -160, 0)
    shader.set_editor_property("code", LIGHT)
    shader.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
    pins = []
    for name in ("UV", "Phase", "Gain"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    shader.set_editor_property("inputs", pins)
    uv = edit.create_material_expression(material, u.MaterialExpressionTextureCoordinate, -500, 0)
    assert edit.connect_material_expressions(uv, "", shader, "UV")
    for index, name in enumerate(("Phase", "Gain"), start=1):
        parameter = edit.create_material_expression(material, u.MaterialExpressionScalarParameter, -500, index * 130)
        parameter.set_editor_property("parameter_name", name)
        parameter.set_editor_property("default_value", float(index - 1))
        assert edit.connect_material_expressions(parameter, "", shader, name)
    assert edit.connect_material_property(shader, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.recompile_material(material)
    assert assets.save_loaded_asset(material, False)
    return material


def build_mesh(material):
    assets = u.EditorAssetLibrary
    if assets.does_asset_exist(MESH):
        return u.load_asset(MESH)
    vertices, uv, triangles = [], [], []
    columns, rows = 48, 12
    for column in range(columns + 1):
        across = column / columns
        side = 2. * across - 1.
        height = 153. + 24. * sin(tau * across * 1.45 + .7) + 18. * (1. - side * side)
        for row in range(rows + 1):
            up = row / rows
            retreat = 40. * side * side + 121. * up ** 1.8
            folds = (24. + 12. * sin(tau * across * 3.2 + up * 1.7)) * sin(tau * across * 1.75 + up) ** 2
            vertices.append(u.Vector(-retreat - folds * up, side * WIDTH / 2., 4. + height * up))
            uv.append(u.Vector2D(across, up))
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
    options = u.GeometryScriptCreateNewStaticMeshAssetOptions()
    options.enable_collision = False
    asset, result = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dynamic_mesh, MESH, options)
    assert asset and result == u.GeometryScriptOutcomePins.SUCCESS
    assert abs(asset.get_bounds().box_extent.y * 2 - WIDTH) < .01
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
        self.sample = self.cast + PULSES[0] + .42
        self.finish = self.cast + PULSES[-1] + SWEEP
        self.caster = origin - u.Vector(LENGTH * scale * .5, 0, 0)
        self.figure(actors, self.caster, -90., "Wirker")
        self.figure(actors, self.caster + u.Vector(450. * scale, 0, 0), 90., "Ziel")

        material = build_material()
        mesh = build_mesh(material)
        self.curtains = []
        for name in ("Wellenfront", "Nachlauf"):
            actor = actors.spawn_actor_from_class(u.StaticMeshActor, self.caster)
            actor.set_actor_label(f"Aurora Wellen – {name}")
            component = actor.static_mesh_component
            component.set_static_mesh(mesh)
            component.set_mobility(u.ComponentMobility.MOVABLE)
            component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            component.set_cast_shadow(False)
            instance = component.create_dynamic_material_instance(0, material)
            assert instance
            self.curtains.append((actor, instance))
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
        for (actor, material), delay, brightness, height in zip(
                self.curtains, (0., .075), (1.9, .68), (1., .73)):
            progress = (elapsed - delay) / (SWEEP - delay)
            visible = 0. < progress < 1.
            actor.set_is_temporarily_hidden_in_editor(not visible)
            if not visible:
                continue
            travel = LENGTH * progress
            actor.set_actor_location(self.caster + u.Vector(travel * self.scale, 0, 0), False, False)
            actor.set_actor_scale3d(u.Vector(self.scale * min(1., travel / DEPTH), self.scale,
                                            height * (.54 + .46 * ease(progress / .28))))
            envelope = ease(progress / .12) * (1. - ease((progress - .78) / .22))
            material.set_scalar_parameter_value("Gain", brightness * envelope)
            material.set_scalar_parameter_value("Phase", elapsed * 2. + delay * 12.)
