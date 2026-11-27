"""Recipient-side preview for Macht des Wassers (193)."""

import math

import unreal as u

from HealerIceReviewMaterials import connect, expression, material, output


MERGE = .24
SPLASH = .48
CREST = .92
FINISH = 1.38
DIRECTORY = "/Game/Combat/Previews/LocalDruidMaterials"
PACK = "/Game/MegaMagicVFXBundle/VFX/MagicalExplosionsVFX/Essentials"


def clamp(value):
    return max(0., min(1., value))


def water_material():
    function_path = f"{PACK}/Materials/MF_MotionMaterial"
    texture_path = f"{PACK}/Textures/T_TilingNoise"
    has_pack = all(u.EditorAssetLibrary.does_asset_exist(path) for path in (function_path, texture_path))
    name = "M_WaterPower_TsunamiArc" if has_pack else "M_WaterPower_SplashArc"
    target, created = material(name, u.BlendMode.BLEND_TRANSLUCENT, DIRECTORY)
    if not created:
        return target
    target.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    target.set_editor_property("two_sided", True)
    nodes = {"UV": expression(target, u.MaterialExpressionTextureCoordinate, -600, 0)}
    for index, name in enumerate(("Mode", "Phase", "Visibility", "HeightSign"), 1):
        nodes[name] = expression(target, u.MaterialExpressionScalarParameter, -600, index * 100,
                                 parameter_name=name)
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
float2 p = UV * 2. - 1.;
float opacity;
float shine;
if (Mode < .5) {
    // A widening, rounded drop with a small reflection near its shoulder.
    p.y *= HeightSign;
    float width = lerp(.76,.19,smoothstep(-.4,.95,p.y));
    float skin = length(float2(p.x/width, (p.y+.12)/.86));
    opacity = (1. - smoothstep(.84,1.,skin)) * (.38 + .54*saturate(skin));
    shine = exp(-25.*dot(p-float2(-.27,.04),p-float2(-.27,.04)));
} else if (Mode < 1.5) {
    float turn = atan2(p.y,p.x);
    float join = smoothstep(.03,.95,Phase);
    float radius = .73 + .019*sin(turn*7.+Phase*8.) + .015*sin(turn*13.-Phase*6.);
    float distanceToRing = abs(length(p)-radius);
    float seam = pow(abs(sin(turn*5.)),8.) * (1.-join);
    opacity = exp(-pow(distanceToRing/(.026+.046*join),2.)) * (1.-seam*.97) * (.70+.23*sin(turn*8.+Phase*9.));
    shine = .67*exp(-pow((distanceToRing-.026)/.021,2.)) * (.43+.40*PackFlow+.17*sin(turn*12.-Phase*9.));
} else {
    float height = (p.y*HeightSign + 1.)*.5;
    float crest = smoothstep(.66,.96,height);
    float root = -.62 + 1.37*height - .75*smoothstep(.69,1.,height);
    float edge = p.x - root - .028*sin(height*42.-Phase*13.);
    float width = (.095 + .12*sin(height*3.14159)) * (1.-.50*crest);
    float stream = edge/width;
    float head = Phase * .97;
    float tail = max(0.,Phase-.56);
    float sweep = smoothstep(tail-.055,tail+.055,height) * (1.-smoothstep(head-.04,head+.026,height));
    float contour = exp(-1.8*stream*stream);
    float side = exp(-70.*pow(stream-.53,2.)) + .64*exp(-60.*pow(stream+.51,2.));
    float strands = .51 + .33*PackFlow + .16*sin(stream*11.-height*37.+Phase*11.);
    opacity = (.62*contour*strands + .31*side)*sweep;
    shine = .70*side + .20*strands;
}
float3 color = lerp(float3(.032,.35,.67),float3(.68,1.13,1.35),saturate(.18+shine));
return float4(color,saturate(opacity)*Visibility);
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


class WaterPowerPreview:
    def __init__(self, actors, origin, editor):
        self.editor = editor
        self.plane = u.load_asset("/Engine/BasicShapes/Plane")
        self.surface = water_material()
        self.recipients = []
        mannequin = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
        for index, offset in enumerate((u.Vector(164, 74, 0), u.Vector(-164, 74, 0), u.Vector(0, 150, 0))):
            feet = origin + offset
            model = actors.spawn_actor_from_class(u.SkeletalMeshActor, feet)
            model.set_actor_label("Macht des Wassers – " + ("Empfänger" if index < 2 else "ohne Buff"))
            model.set_actor_rotation(u.Rotator(yaw=180), False)
            model.skeletal_mesh_component.set_skeletal_mesh_asset(mannequin)
            model.skeletal_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            if index < 2:
                ring = self.card(actors, feet, "Wasserring", 1, 134, 134)
                arc = self.card(actors, feet, "Spritzbogen", 2, 143, 208)
                drops = [self.card(actors, feet, "Wassertropfen", 0, 4 + i % 3, 7 + i % 3)
                         for i in range(12)]
                self.recipients.append((feet, ring, arc, drops))

    def card(self, actors, position, name, mode, width, height):
        actor = actors.spawn_actor_from_class(u.StaticMeshActor, position)
        actor.set_actor_label(f"Macht des Wassers – {name}")
        component = actor.static_mesh_component
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_static_mesh(self.plane)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        tint = component.create_dynamic_material_instance(0, self.surface)
        tint.set_scalar_parameter_value("Mode", mode)
        actor.set_actor_scale3d(u.Vector(width / 100., height / 100., 1))
        actor.set_is_temporarily_hidden_in_editor(True)
        return actor, tint

    def place(self, card, position, normal, axis, opacity, phase=0.):
        actor, tint = card
        actor.set_is_temporarily_hidden_in_editor(opacity <= .006)
        if opacity <= .006:
            return
        rotation = u.MathLibrary.make_rot_from_zx(normal, axis)
        actor.set_actor_location(position, False, False)
        actor.set_actor_rotation(rotation, False)
        tint.set_scalar_parameter_value("Visibility", opacity)
        tint.set_scalar_parameter_value("Phase", phase)
        # Keep texture height aligned with world up on both camera-facing planes.
        y_axis = u.MathLibrary.get_right_vector(rotation)
        tint.set_scalar_parameter_value("HeightSign", 1. if y_axis.z > 0 else -1.)

    def update(self, age):
        camera, _ = self.editor.get_level_viewport_camera_info()
        rise = clamp((age - SPLASH) / (CREST - SPLASH))
        merge = clamp((age - MERGE) / (SPLASH - MERGE))
        ring_opacity = .88 * merge * (1. - clamp((age - SPLASH) / .26))
        spray_opacity = min(1., rise * 8.) * (1. - clamp((age - CREST) / (FINISH - CREST)))
        for feet, ring, arc, drops in self.recipients:
            normal = u.Vector(camera.x - feet.x, camera.y - feet.y, 0)
            normal = normal * (1. / max(1., normal.length()))
            right = u.Vector(-normal.y, normal.x, 0)
            self.place(ring, feet + u.Vector(0, 0, 4), u.Vector(0, 0, 1), right, ring_opacity, merge)
            self.place(arc, feet + normal * 37 + u.Vector(0, 0, 105), normal, right, spray_opacity,
                       rise + .17 * clamp((age - CREST) / .24))
            for index, drop in enumerate(drops):
                turn = index * math.tau / len(drops) + .20 * merge
                radius = 54. + (index % 3 - 1) * 5 * (1. - merge)
                point = feet + u.Vector(radius * math.cos(turn), radius * math.sin(turn),
                                        8. + (index % 3) * 4 * (1. - merge))
                alpha = clamp((age - .012 * index) / .11) * (1. - merge)
                if age >= SPLASH:
                    t = max(0., age - SPLASH - .009 * index)
                    lift = clamp(t / (.43 + .009 * index))
                    height = (172. + index % 5 * 9.) * 1.92 * lift * (1. - lift * .52)
                    lateral = -48 + 81 * lift - 31 * lift**4 + (index % 4 - 1.5) * 21 * lift
                    point = (feet + normal * (36 + (index % 3 - 1) * 12 * lift)
                             + right * lateral
                             + u.Vector(0, 0, height - 330. * max(0., t-.43)**2))
                    alpha = spray_opacity * clamp(t / .13) * (.38 + .11 * (index % 5))
                direction = camera - point
                axis = right + u.Vector(0, 0, math.sin(index * 2.) * .23)
                self.place(drop, point, direction, axis, alpha)
