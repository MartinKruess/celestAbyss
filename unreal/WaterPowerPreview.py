"""Recipient-side preview for Macht des Wassers (193)."""

import math

import unreal as u

from HealerIceReviewMaterials import connect, expression, material, output


CREST = 1.12
FINISH = 1.60
GROUND_FRACTION = .34
DIRECTORY = "/Game/Combat/Previews/LocalDruidMaterials"
PACK = "/Game/MegaMagicVFXBundle/VFX/MagicalExplosionsVFX/Essentials"


def water_material():
    function_path = f"{PACK}/Materials/MF_MotionMaterial"
    texture_path = f"{PACK}/Textures/T_TilingNoise"
    has_pack = all(u.EditorAssetLibrary.does_asset_exist(path) for path in (function_path, texture_path))
    name = "M_WaterPower_TsunamiSpiral" if has_pack else "M_WaterPower_Spiral"
    target, created = material(name, u.BlendMode.BLEND_TRANSLUCENT, DIRECTORY)
    if not created:
        return target
    target.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    target.set_editor_property("two_sided", True)
    nodes = {
        "UV": expression(target, u.MaterialExpressionTextureCoordinate, -600, 0),
        "Age": expression(target, u.MaterialExpressionScalarParameter, -600, 110, parameter_name="Age"),
    }
    if has_pack:
        motion = expression(target, u.MaterialExpressionMaterialFunctionCall, -570, 510)
        assert motion.set_material_function(u.load_asset(function_path))
        texture = expression(target, u.MaterialExpressionTextureObject, -890, 510,
                             texture=u.load_asset(texture_path))
        connect(texture, motion, "Texture")
        connect(nodes["UV"], motion, "Coordinates")
        nodes["PackFlow"] = expression(target, u.MaterialExpressionComponentMask, -375, 475,
                                       r=True, g=False, b=False, a=False)
        connect(motion, nodes["PackFlow"], "", "Result")
    else:
        nodes["PackFlow"] = expression(target, u.MaterialExpressionConstant, -600, 510, r=.5)
    shape = expression(target, u.MaterialExpressionCustom, -230, 0,
                       output_type=u.CustomMaterialOutputType.CMOT_FLOAT4, code="""
float along = UV.x;
float across = UV.y * 2. - 1.;
float front = Age;
float head = 1. - smoothstep(front-.035,front+.008,along);
float tail = smoothstep(front-.48,front-.32,along);
float endFade = 1. - smoothstep(.985,1.001,along);
float opening = smoothstep(0.,.08,front);
float ripple = .10*sin(along*114. - Age*36.) + .07*sin(along*233. - Age*48.);
float profile = 1. - smoothstep(.26,.98,abs(across-ripple));
float streak = exp(-pow((across-.48-ripple)*6.,2.));
float fine = exp(-pow((across+.44-ripple*.72)*9.,2.));
float surface = .46 + .54*saturate(.64*PackFlow + .36*sin(along*190. - Age*62.)*.5 + .18);
float shine = saturate((.86*streak+.51*fine)*surface + .27*profile);
float3 color = lerp(float3(.025,.29,.59),float3(.51,.98,1.27),shine);
float opacity = (profile*(.36+.28*surface) + .36*streak*surface + .18*fine) * opening;
return float4(color,saturate(opacity)*head*tail*endFade);
""")
    pins = []
    for name in nodes:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    shape.set_editor_property("inputs", pins)
    for name, node in nodes.items():
        connect(node, shape, name)
    for index, (rgb, prop) in enumerate(((True, u.MaterialProperty.MP_EMISSIVE_COLOR),
                                         (False, u.MaterialProperty.MP_OPACITY))):
        channel = expression(target, u.MaterialExpressionComponentMask, 125, index * 100,
                             r=rgb, g=rgb, b=rgb, a=not rgb)
        connect(shape, channel, "")
        output(channel, prop)
    u.MaterialEditingLibrary.recompile_material(target)
    return target


def ribbon_buffers():
    """One strip with a flat first turn and a continuous rise from ankle to crown."""
    vertices, triangles, uvs = [], [], []
    rows, columns = 160, 5
    for row in range(rows + 1):
        t = row / rows
        ground = min(t / GROUND_FRACTION, 1.)
        rise = max(0., (t - GROUND_FRACTION) / (1. - GROUND_FRACTION))
        # Match the angular speed either side of the ankle transition.
        angle = math.tau * (.29 + .91 * ground + 1.77 * rise)
        radial = u.Vector(math.cos(angle), math.sin(angle), 0)
        lift = rise * rise * (3. - 2. * rise)
        radius = 49. + 10. * math.sin(math.pi * rise) - 15. * rise**4
        center = radial * radius + u.Vector(0, 0, 5. + 193. * lift + .9 * math.sin(angle * 3.))
        uprighting = min(rise / .23, 1.) * 1.28
        axis = radial * math.cos(uprighting) + u.Vector(0, 0, math.sin(uprighting))
        width = (6.8 + 1.1 * math.sin(angle * 2.7) + .7 * math.sin(angle * 6.)) * (1. - .42 * rise**3)
        for column in range(columns):
            v = column / (columns - 1)
            side = v * 2. - 1.
            ridge = radial * (1.7 * (1. - side * side) * math.sin(uprighting))
            vertices.append(center + axis * (side * width) + ridge)
            uvs.append(u.Vector2D(t, v))
            if row and column:
                corner = row * columns + column
                triangles.extend((u.IntVector(corner - columns - 1, corner - 1, corner - columns),
                                  u.IntVector(corner - columns, corner - 1, corner)))
    buffers = u.GeometryScriptSimpleMeshBuffers()
    buffers.vertices, buffers.triangles, buffers.uv0 = vertices, triangles, uvs
    return buffers


class WaterPowerPreview:
    def __init__(self, actors, origin):
        self.recipients = []
        surface = water_material()
        buffers = ribbon_buffers()
        mannequin = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
        for index, offset in enumerate((u.Vector(164, 74, 0), u.Vector(-164, 74, 0), u.Vector(0, 150, 0))):
            feet = origin + offset
            model = actors.spawn_actor_from_class(u.SkeletalMeshActor, feet)
            model.set_actor_label("Macht des Wassers – " + ("Empfänger" if index < 2 else "ohne Buff"))
            model.set_actor_rotation(u.Rotator(yaw=180), False)
            model.skeletal_mesh_component.set_skeletal_mesh_asset(mannequin)
            model.skeletal_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            if index < 2:
                actor = actors.spawn_actor_from_class(u.DynamicMeshActor, feet)
                actor.set_actor_label("Macht des Wassers – Wasserspur")
                component = actor.get_dynamic_mesh_component()
                component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
                component.set_cast_shadow(False)
                u.GeometryScript_MeshEdits.append_buffers_to_mesh(component.get_dynamic_mesh(), buffers)
                component.set_material(0, surface)
                self.recipients.append((actor, component.create_dynamic_material_instance(0)))

    def update(self, age):
        active = 0. < age < FINISH
        for actor, tint in self.recipients:
            actor.set_is_temporarily_hidden_in_editor(not active)
            if active:
                tint.set_scalar_parameter_value("Age", age / CREST)
