"""Recipient-side preview for Macht des Wassers (193)."""

import math
import random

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
    name = "M_WaterPower_TsunamiLiquid" if has_pack else "M_WaterPower_Liquid"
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
        "DropOpacity": expression(target, u.MaterialExpressionScalarParameter, -600, 550,
                                  parameter_name="DropOpacity", default_value=-1.),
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
float life = head*tail*smoothstep(0.,.024,along)*(1.-smoothstep(.976,1.,along));
float drop = step(0.,DropOpacity);
life = lerp(life,DropOpacity,drop);

// Periodic angular coordinates keep the texture continuous around the cross-section.
float angle = UV.y * 6.2831853;
float clock = along*109. - Age*42.;
float roll = sin(4.*angle + clock*.73 + 1.2*sin(2.*angle-clock*.64));
float ripple = sin(clock*1.56 - 6.*angle + 1.8*roll);
float eddy = cos(clock*2.73 + 9.*angle + 1.4*ripple);
float chop = lerp(.22,.045,drop);
float grain = saturate((.53+.30*roll+.17*eddy)*(.83+.27*PackFlow));
float3 normal = normalize(N + chop * float3(ripple*.65+eddy*.28,roll*.73-ripple*.26,eddy*.79));
normal *= dot(normal,Eye) < 0. ? -1. : 1.;
float facing = saturate(dot(normal, Eye));
float3 reflection = reflect(-Eye,normal);
float mainLight = pow(saturate(dot(reflection,float3(-.38,-.52,.765))),23.);
float bounce = pow(saturate(dot(reflection,float3(.72,-.39,.575))),36.);
float fresnel = pow(1.-facing,4.);
float reflectionMask = .30+.70*smoothstep(.24,.80,grain);
float silver = saturate(mainLight*.94 + bounce*.63 + fresnel*.65*reflectionMask);
float3 water = lerp(float3(.022,.12,.16),float3(.13,.37,.40),grain);
float3 color = lerp(water,float3(.95,1.10,1.13),silver);
float opacity = lerp(.12,.86,silver) * lerp(.79,1.16,grain);
opacity = lerp(opacity,max(opacity,.28),max(spray,drop));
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


def water_buffers(stream=None):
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

    def finish_buffers():
        buffers = u.GeometryScriptSimpleMeshBuffers()
        buffers.vertices, buffers.triangles = vertices, triangles
        buffers.normals = [n * (1. / n.length()) for n in normals]
        buffers.uv0, buffers.vertex_colors = uvs, layers
        return buffers

    if stream is not None:
        tube(stream, 8, 0.)
        return finish_buffers()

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
            drift = (11. + 4. * (index % 4)) * travel**1.5
            point = center + radial * drift + u.Vector(0, 0, height)
            size = (.09 + 1.32 * math.sin(math.pi * travel)**.85) * (1. - .40 * travel)
            spray.append((point, radial, size, size * .73, time))
        tube(spray, 6, 1.)

    return finish_buffers()


class WaterDroplet:
    def __init__(self, actors, feet, sphere, surface, rng, index):
        self.actor = actors.spawn_actor_from_class(u.StaticMeshActor, feet)
        self.actor.set_actor_label("Macht des Wassers – schwebender Tropfen")
        component = self.actor.static_mesh_component
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_static_mesh(sphere)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        self.tint = component.create_dynamic_material_instance(0, surface)
        self.start = .43 + index * .031 + rng.uniform(-.016, .014)
        self.release = CREST * (self.start + .026)
        self.lifetime = rng.uniform(.26, .44)
        self.size = rng.uniform(1.0, 2.0) if index % 3 else rng.uniform(1.9, 2.8)
        self.carry = rng.uniform(.055, .105)
        self.drift = rng.uniform(15., 42.)
        self.lift = rng.uniform(12., 32.)
        self.feet = feet
        self.actor.set_is_temporarily_hidden_in_editor(True)

    def update(self, age):
        t = (age - self.release) / self.lifetime
        visible = 0. < t < 1.
        self.actor.set_is_temporarily_hidden_in_editor(not visible)
        if not visible:
            return
        center, radial, _ = flow_frame(min(.995, self.start + self.carry * t))
        height = self.lift * t - (.70 * self.lift + 9.) * t * t
        position = self.feet + center + radial * (3. + self.drift * t) + u.Vector(0, 0, height)
        self.actor.set_actor_location(position, False, False)
        tangent = u.Vector(-radial.y, radial.x, .45) + radial * t
        self.actor.set_actor_rotation(u.MathLibrary.make_rot_from_z(tangent), False)
        size = self.size * .02
        self.actor.set_actor_scale3d(u.Vector(size, size, size * (1.45 - .38 * t)))
        opacity = min(1., 7. * t) * min(1., (1. - t) * 4.5)
        self.tint.set_scalar_parameter_value("DropOpacity", opacity)


class WaterPowerPreview:
    def __init__(self, actors, origin):
        self.recipients = []
        surface = water_material()
        buffers = water_buffers()
        rng = random.Random(193)
        sphere = u.load_asset("/Engine/BasicShapes/Sphere")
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
                drops = [WaterDroplet(actors, feet, sphere, surface, rng, i) for i in range(16)]
                self.recipients.append((actor, component.create_dynamic_material_instance(0), drops))

    def update(self, age):
        active = 0. < age < FINISH
        for actor, tint, drops in self.recipients:
            actor.set_is_temporarily_hidden_in_editor(not active)
            if active:
                tint.set_scalar_parameter_value("Age", age / CREST)
            for drop in drops:
                drop.update(age)
