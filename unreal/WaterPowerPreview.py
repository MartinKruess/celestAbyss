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
    name = "M_WaterPower_TsunamiClearFlow" if has_pack else "M_WaterPower_ClearFlow"
    target, created = material(name, u.BlendMode.BLEND_TRANSLUCENT, DIRECTORY)
    if not created:
        return target
    target.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    target.set_editor_property("refraction_method", u.RefractionMode.RM_INDEX_OF_REFRACTION)
    nodes = {
        "UV": expression(target, u.MaterialExpressionTextureCoordinate, -600, 0),
        "Age": expression(target, u.MaterialExpressionScalarParameter, -600, 110, parameter_name="Age"),
        "N": expression(target, u.MaterialExpressionPixelNormalWS, -600, 220),
        "Eye": expression(target, u.MaterialExpressionCameraVectorWS, -600, 330),
        "Layer": expression(target, u.MaterialExpressionVertexColor, -600, 440),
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
float spray = Layer.r;
float behind = Age - along;
float head = smoothstep(-.01,.055,behind);
float tail = 1. - smoothstep(lerp(.29,.045,spray),lerp(.48,.16,spray),behind);
float life = head*tail*(1.-smoothstep(.982,1.005,along))*smoothstep(0.,.07,Age);

float phase = along*114. - Age*49.;
float angle = UV.y * 6.2831853;
float folds = sin(phase + 3.*sin(angle)) * .16;
float noise = saturate(.68*PackFlow + .32*(.5+.5*sin(phase*1.83+angle*3.)));
float3 normal = normalize(N + float3(folds,folds*.41,(noise-.5)*.35));
normal *= dot(normal,Eye) < 0. ? -1. : 1.;
float facing = saturate(dot(normal, Eye));
float rim = pow(1.-facing,4.8);
float3 sky = normalize(float3(-.38,-.52,.77));
float specular = pow(saturate(dot(reflect(-Eye,normal),sky)),24.);
float thread = pow(saturate(.5+.5*sin(3.*angle + .49*sin(phase*1.9) + .24*sin(phase*4.5))),16.);
float silver = saturate(specular*.88+rim*(.19+.27*noise)+thread*(.10+.38*noise));
float3 water = lerp(float3(.029,.13,.18),float3(.12,.35,.40),noise);
float3 color = lerp(water,float3(.92,1.08,1.12),silver);
float opacity = lerp(.10,.82,silver)*lerp(.76,1.27,noise);
opacity = lerp(opacity,max(opacity,.32),spray);
return float4(color,saturate(opacity)*life);
""")
    pins = []
    for name in nodes:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    shape.set_editor_property("inputs", pins)
    for name, node in nodes.items():
        connect(node, shape, name)
    color = expression(target, u.MaterialExpressionComponentMask, 125, 0, r=True, g=True, b=True, a=False)
    opacity = expression(target, u.MaterialExpressionComponentMask, 125, 180, r=False, g=False, b=False, a=True)
    connect(shape, color, "")
    connect(shape, opacity, "")
    output(color, u.MaterialProperty.MP_EMISSIVE_COLOR)
    output(opacity, u.MaterialProperty.MP_OPACITY)
    refraction = expression(target, u.MaterialExpressionMultiply, 330, 180, const_b=.085)
    connect(opacity, refraction, "A")
    index = expression(target, u.MaterialExpressionAdd, 500, 180, const_b=1.)
    connect(refraction, index, "A")
    output(index, u.MaterialProperty.MP_REFRACTION)
    u.MaterialEditingLibrary.recompile_material(target)
    return target


def flow_frame(t):
    ground = min(t / GROUND_FRACTION, 1.)
    rise = max(0., (t - GROUND_FRACTION) / (1. - GROUND_FRACTION))
    # Match the rotation speed across the transition off the ground.
    angle = math.tau * (.29 + .91 * ground + 1.77 * rise)
    radial = u.Vector(math.cos(angle), math.sin(angle), 0)
    lift = rise * rise * (3. - 2. * rise)
    radius = 49. + 10. * math.sin(math.pi * rise) - 15. * rise**4
    center = radial * radius + u.Vector(0, 0, 5. + 193. * lift + .9 * math.sin(angle * 3.))
    return center, radial, rise


def water_buffers():
    """Build one oval water stream and a few tapered offshoots along the climb."""
    vertices, triangles, normals, uvs, layers = [], [], [], [], []

    def tube(frames, sides, spray):
        first = len(vertices)
        for row, (center, guide, width, depth, time) in enumerate(frames):
            tangent = frames[min(row + 1, len(frames) - 1)][0] - frames[max(row - 1, 0)][0]
            tangent *= 1. / tangent.length()
            binormal = tangent.cross(guide)
            binormal *= 1. / binormal.length()
            across = binormal.cross(tangent)
            for side in range(sides + 1):
                v = side / sides
                theta = math.tau * v
                a, b = math.cos(theta), math.sin(theta)
                ripple = 1. + .10 * math.sin(3. * theta + 93. * time) + .07 * math.sin(5. * theta - 63. * time)
                vertices.append(center + (across * (a * width) + binormal * (b * depth)) * ripple)
                normals.append(across * (a / width) + binormal * (b / depth))
                uvs.append(u.Vector2D(time, v))
                layers.append(u.LinearColor(spray, 0, 0, 1))
                if row and side:
                    corner = first + row * (sides + 1) + side
                    previous = corner - sides - 1
                    triangles.extend((u.IntVector(previous - 1, previous, corner - 1),
                                      u.IntVector(previous, corner, corner - 1)))

    stream = []
    for row in range(161):
        t = row / 160.
        center, radial, rise = flow_frame(t)
        tilt = min(rise / .23, 1.) * 1.26
        guide = radial * math.cos(tilt) + u.Vector(0, 0, math.sin(tilt))
        taper = 1. - .72 * max(0., (t - .94) / .06)**2
        width = (7.6 + 1.65 * math.sin(t * 71.) + .65 * math.sin(t * 134.)) * taper
        depth = (2.8 + 1.4 * rise + .72 * math.sin(t * 91.)) * taper
        stream.append((center, guide, width, depth, t))
    tube(stream, 12, 0.)

    for index, start in enumerate((.45, .51, .57, .64, .72, .79, .86, .91)):
        spray = []
        for row in range(13):
            travel = row / 12.
            time = start + .055 * travel
            center, radial, _ = flow_frame(time)
            height = (13. + 4. * (index % 3)) * travel - (17. + index % 4 * 3.) * travel**2
            drift = (15. + 5. * (index % 4)) * travel**1.5
            point = center + radial * drift + u.Vector(0, 0, height)
            size = (.09 + 1.32 * math.sin(math.pi * travel)**.85) * (1. - .40 * travel)
            spray.append((point, radial, size, size * .73, time))
        tube(spray, 6, 1.)

    buffers = u.GeometryScriptSimpleMeshBuffers()
    buffers.vertices, buffers.triangles = vertices, triangles
    buffers.normals = [n * (1. / n.length()) for n in normals]
    buffers.uv0, buffers.vertex_colors = uvs, layers
    return buffers


class WaterPowerPreview:
    def __init__(self, actors, origin):
        self.recipients = []
        surface = water_material()
        buffers = water_buffers()
        mannequin = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
        for role, offset, receives_buff in (("Anwender", u.Vector(164, 74, 0), True),
                                             ("Empfänger", u.Vector(-164, 74, 0), True),
                                             ("Ohne Buff", u.Vector(0, 150, 0), False)):
            feet = origin + offset
            model = actors.spawn_actor_from_class(u.SkeletalMeshActor, feet)
            model.set_actor_label(f"Macht des Wassers – {role}")
            model.set_actor_rotation(u.Rotator(yaw=180), False)
            model.skeletal_mesh_component.set_skeletal_mesh_asset(mannequin)
            model.skeletal_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            if receives_buff:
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
