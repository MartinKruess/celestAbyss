"""Compact body accents for the Herr der Elemente self-buff."""

import math

import unreal as u

from HealerIceReviewMaterials import EDIT, connect, expression, output
from WaterPowerPreview import water_buffers


def element_surface():
    material = u.new_object(u.Material)
    material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property("two_sided", True)
    nodes = {"UV": expression(material, u.MaterialExpressionTextureCoordinate, -600, 0)}
    for index, name in enumerate(("Element", "Age", "Visibility"), 1):
        nodes[name] = expression(material, u.MaterialExpressionScalarParameter, -600, index * 100,
                                 parameter_name=name)
    shape = expression(material, u.MaterialExpressionCustom, -260, 0,
                       output_type=u.CustomMaterialOutputType.CMOT_FLOAT4, code="""
float2 p = UV * 2. - 1.;
if (Element > 2.5) {
    float along = UV.x;
    float behind = Age - along;
    float sweep = smoothstep(-.026,.060,behind) * (1.-smoothstep(.27,.51,behind));
    float ends = smoothstep(0.,.12,along) * (1.-smoothstep(.89,1.,along));
    float around = UV.y * 6.2831853;
    float ripple = .54+.46*sin(2.*around + 23.*along - 9.*Age);
    float highlights = pow(saturate(.5+.5*cos(3.*around - 43.*along + 11.*Age)), 5.);
    float3 color = lerp(float3(.055,.42,.94), float3(.64,.17,1.04), smoothstep(.08,.64,along));
    color = lerp(color, float3(1.12,.23,.09), smoothstep(.60,.99,along));
    return float4(color*(.63+.64*highlights), sweep*ends*Visibility*(.52+.35*ripple));
}
if (Element > 1.5) {
    float lift = saturate(UV.y);
    float sway = .18*sin(8.*lift - Age*12.)*lift;
    float width = max(.02, .48*(1.-lift));
    float core = exp(-2.*pow((p.x-sway)/width, 2.));
    float tongues = .57 + .43*pow(saturate(.5+.5*cos(21.*lift + 6.*p.x - Age*16.)), 2.);
    float border = smoothstep(0.,.14,lift) * (1.-smoothstep(.73,1.,lift));
    float3 hot = lerp(float3(.95,.12,.025),float3(1.3,.67,.19),core*(1.-lift));
    return float4(hot,core*tongues*border*Visibility);
}
float angle = atan2(p.y,p.x);
float radius = length(p);
float water = step(.5,Element);
float orbit = radius - (.66 + .033*sin(3.*angle - Age*4.) + .023*cos(6.*angle+Age*3.));
float body = exp(-460.*orbit*orbit);
float lip = exp(-1800.*(orbit-.036)*(orbit-.036));
float segment = pow(saturate(.5+.5*sin(2.*angle - Age*5.)),2.9);
float beads = pow(saturate(.5+.5*cos(9.*angle - Age*11.)),14.);
float alpha = segment*(body*.55 + lip*.31);
alpha = lerp(alpha, body*(.18+.48*segment+.27*beads)+lip*.24*segment, water);
float3 color = lerp(float3(.52,.82,1.0),lerp(float3(.026,.59,.85),float3(.53,1.02,1.11),beads),water);
return float4(color, alpha * (1.-smoothstep(.88,1.,radius)) * Visibility);
""")
    pins = []
    for name in nodes:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    shape.set_editor_property("inputs", pins)
    for name, node in nodes.items():
        connect(node, shape, name)
    color = expression(material, u.MaterialExpressionComponentMask, 45, 0, r=True, g=True, b=True, a=False)
    opacity = expression(material, u.MaterialExpressionComponentMask, 45, 130, r=False, g=False, b=False, a=True)
    connect(shape, color, "")
    connect(shape, opacity, "")
    output(color, u.MaterialProperty.MP_EMISSIVE_COLOR)
    output(opacity, u.MaterialProperty.MP_OPACITY)
    EDIT.recompile_material(material)
    return material


def stone_surface():
    material = u.new_object(u.Material)
    color = expression(material, u.MaterialExpressionConstant3Vector, -300, 0,
                       constant=u.LinearColor(.24, .15, .085, 1.))
    roughness = expression(material, u.MaterialExpressionConstant, -300, 100, r=.88)
    output(color, u.MaterialProperty.MP_BASE_COLOR)
    output(roughness, u.MaterialProperty.MP_ROUGHNESS)
    EDIT.recompile_material(material)
    return material


class LordOfElementsPreview:
    ELEMENT_INTERVAL = .29
    ARM_FLOW_START = 2 * ELEMENT_INTERVAL + .25
    ARM_FLOW_SECONDS = .57

    def __init__(self, actors, editor, origin, skill):
        self.editor = editor
        self.origin = origin
        self.cast = skill["castTimeSeconds"]
        self.finish = self.cast + 3.4
        self.surface = element_surface()
        stone = stone_surface()
        plane = u.load_asset("/Engine/BasicShapes/Plane")
        mannequin = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
        shards = [u.load_asset(f"/Game/Combat/VFX/HealerIce/SM_WaterSphere_Shard{index}") for index in range(4)]
        assert plane and mannequin and all(shards)

        figure = actors.spawn_actor_from_class(u.SkeletalMeshActor, origin)
        figure.set_actor_label("Herr der Elemente – Druide")
        figure.set_actor_rotation(u.Rotator(yaw=146.), False)
        self.body = figure.skeletal_mesh_component
        self.body.set_skeletal_mesh_asset(mannequin)
        self.body.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        self.wind = [self.card(actors, plane, "Wind am Fuß", 0.) for _ in range(2)]
        self.wind_rise = [self.card(actors, plane, "Aufsteigender Wind", 0.) for _ in range(2)]
        self.water = self.card(actors, plane, "Wasser am Kopf", 1.)
        self.arm_water = [self.make_arm_water(actors, side) for side in ("l", "r")]
        self.fire = [self.card(actors, plane, "Feuer an Hand und Unterarm", 2.) for _ in range(4)]
        self.stones = []
        for index in range(5):
            actor = self.mesh(actors, shards[index % len(shards)], "Erdstein am Torso")
            component = actor.static_mesh_component
            component.set_material(0, stone)
            _, extent, _ = u.SystemLibrary.get_component_bounds(component)
            scale = (3.2 + (index % 3) * .85) / max(extent.x, extent.y, extent.z)
            self.stones.append((actor, scale))

    def mesh(self, actors, mesh, name):
        actor = actors.spawn_actor_from_class(u.StaticMeshActor, self.origin)
        actor.set_actor_label(f"Herr der Elemente – {name}")
        actor.set_is_temporarily_hidden_in_editor(True)
        component = actor.static_mesh_component
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_static_mesh(mesh)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        return actor

    def card(self, actors, mesh, name, element):
        actor = self.mesh(actors, mesh, name)
        material = actor.static_mesh_component.create_dynamic_material_instance(0, self.surface)
        material.set_scalar_parameter_value("Element", element)
        return actor, material

    def make_arm_water(self, actors, side):
        shoulder = self.body.get_socket_location(f"upperarm_{side}")
        elbow = self.body.get_socket_location(f"lowerarm_{side}")
        wrist = self.body.get_socket_location(f"hand_{side}")
        opposite = self.body.get_socket_location("upperarm_r" if side == "l" else "upperarm_l")
        lateral = shoulder - opposite
        lateral *= 1. / lateral.length()
        guide = lateral.cross(u.Vector(0, 0, 1.))
        points = (
            shoulder + u.Vector(0, 0, 8.) - lateral * 5.,
            shoulder + lateral * 8. + u.Vector(0, 0, 1.),
            elbow + lateral * 5. + guide * 4.,
            wrist + lateral * 3. + guide * 2.,
        )
        frames = []
        for index in range(49):
            progress = index / 48.
            segment = min(int(progress * 3.), 2)
            t = progress * 3. - segment
            before, start, end, after = (points[max(0, segment - 1)], points[segment],
                                         points[segment + 1], points[min(3, segment + 2)])
            start_tangent, end_tangent = (end - before) * .5, (after - start) * .5
            weight = t * t * (3. - 2. * t)
            position = (start * (1. - weight) + end * weight + start_tangent * (t * (1. - t) ** 2)
                        - end_tangent * (t * t * (1. - t)))
            position += guide * (3.4 * math.sin(progress * math.tau * 1.6))
            width = (4.6 - 1.9 * progress) * (.9 + .1 * math.sin(progress * 28.))
            frames.append((position - self.origin, guide, width, width * .42, progress))
        actor = actors.spawn_actor_from_class(u.DynamicMeshActor, self.origin)
        actor.set_actor_label("Herr der Elemente – Wasser von der Schulter zum Unterarm")
        actor.set_is_temporarily_hidden_in_editor(True)
        component = actor.get_dynamic_mesh_component()
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        u.GeometryScript_MeshEdits.append_buffers_to_mesh(component.get_dynamic_mesh(), water_buffers(frames))
        component.set_material(0, self.surface)
        tint = component.create_dynamic_material_instance(0)
        tint.set_scalar_parameter_value("Element", 3.)
        tint.set_scalar_parameter_value("Visibility", .87)
        return actor, tint

    def update_card(self, card, at, rotation, scale, age, intensity):
        actor, material = card
        actor.set_is_temporarily_hidden_in_editor(intensity <= 0.)
        if intensity <= 0.:
            return
        actor.set_actor_location(at, False, False)
        actor.set_actor_rotation(rotation, False)
        actor.set_actor_scale3d(scale)
        material.set_scalar_parameter_value("Age", age)
        material.set_scalar_parameter_value("Visibility", intensity)

    def update(self, age):
        elapsed = age - self.cast
        tail = min(1., max(0., (self.finish - age) / .47))
        wind, earth, water = (tail * min(1., max(0., (elapsed - index * self.ELEMENT_INTERVAL) / .17))
                             for index in range(3))
        for index, side in enumerate(("l", "r")):
            at = self.body.get_socket_location(f"foot_{side}") + u.Vector(0, 0, 3.)
            self.update_card(self.wind[index], at, u.Rotator(yaw=elapsed * 80. + 110. * index),
                             u.Vector(.43, .56, 1.), elapsed + index * .31, .76 * wind)
            rise = max(0., min((elapsed - .08 - index * .08) / .62, 1.))
            self.update_card(self.wind_rise[index], at + u.Vector(0, 0, 46. * rise),
                             u.Rotator(roll=18., yaw=rise * 175. + index * 65.),
                             u.Vector(.52, .53, 1.), elapsed + index * .21, .47 * wind * math.sin(math.pi * rise))

        torso = self.body.get_socket_location("spine_03")
        rise = min(1., max(0., (elapsed - self.ELEMENT_INTERVAL) / .65))
        for index, (actor, scale) in enumerate(self.stones):
            actor.set_is_temporarily_hidden_in_editor(earth <= 0.)
            if earth <= 0.:
                continue
            angle = math.tau * index / len(self.stones) + elapsed * 2.3
            radius = 24. + 15. * earth
            at = torso + u.Vector(radius * math.cos(angle), radius * math.sin(angle),
                                  6. - 42. * (1. - rise) + 12. * math.sin(angle + .8))
            actor.set_actor_location(at, False, False)
            actor.set_actor_rotation(u.Rotator(pitch=31. * angle, yaw=52. * angle, roll=23. * index), False)
            actor.set_actor_scale3d(u.Vector(scale, scale * .84, scale * .77) * earth)

        head = self.body.get_socket_location("head") + u.Vector(0, 0, 11.)
        head_fade = 1. - .42 * min(1., max(0., (elapsed - self.ARM_FLOW_START + .08) / .25))
        self.update_card(self.water, head, u.Rotator(pitch=17., yaw=elapsed * 45., roll=-13.),
                         u.Vector(.61, .60, 1.), elapsed, .81 * water * head_fade)

        camera, _ = self.editor.get_level_viewport_camera_info()
        for index, side in enumerate(("l", "r")):
            arm_age = elapsed - self.ARM_FLOW_START - .04 * index
            flow = arm_age / self.ARM_FLOW_SECONDS
            stream, tint = self.arm_water[index]
            stream.set_is_temporarily_hidden_in_editor(not -.026 < flow < 1.51)
            if -.026 < flow < 1.51:
                tint.set_scalar_parameter_value("Age", flow)
            wrist = self.body.get_socket_location(f"hand_{side}")
            elbow = self.body.get_socket_location(f"lowerarm_{side}")
            palm = self.body.get_socket_location(f"index_01_{side}")
            for layer, at in enumerate(((wrist + elbow) * .5, (wrist + palm) * .5)):
                fire = tail * min(1., max(0., (flow - (.72 if layer == 0 else .97)) * 4.))
                at += u.Vector(0, 0, 5.)
                rotation = u.MathLibrary.make_rot_from_zx(camera - at, u.Vector(1, 0, .12))
                self.update_card(self.fire[index * 2 + layer], at, rotation,
                                 u.Vector(.28, .35 if layer else .28, 1.),
                                 elapsed + .27 * index + .12 * layer, .84 * fire)
