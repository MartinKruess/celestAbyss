"""One elemental flow that spirals up the body and divides at the shoulders."""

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
if (Element > .5) {
    float along = UV.x;
    float behind = Age - along;
    float sweep = smoothstep(-.024,.045,behind) * (1.-smoothstep(.16,.32,behind));
    float ends = smoothstep(0.,.035,along) * (1.-smoothstep(.95,1.,along));
    float around = UV.y * 6.2831853;
    float ripple = .54+.46*sin(2.*around + 23.*along - 9.*Age);
    float highlights = pow(saturate(.5+.5*cos(3.*around - 43.*along + 11.*Age)), 5.);
    float3 color = lerp(float3(.32,.39,.43), float3(.35,.26,.17), smoothstep(.18,.31,along));
    color = lerp(color, float3(.15,.29,.40), smoothstep(.43,.56,along));
    color = lerp(color, float3(.28,.23,.35), smoothstep(.68,.82,along));
    float ignition = smoothstep(.82,.98,along);
    float flamePhase = 81.*along - 22.*Age + 1.8*sin(2.*around - 34.*along + 7.*Age);
    float tongues = pow(saturate(.5+.5*cos(flamePhase)), 2.5);
    float burning = ignition * lerp(.38, 1., tongues);
    float3 ember = lerp(float3(.43,.14,.07), float3(.91,.43,.17), tongues);
    color = lerp(color*(.66+.38*highlights), ember, burning);
    float density = lerp(.45+.37*ripple, .19+.72*tongues, ignition);
    return float4(color, sweep*ends*Visibility*density);
}
float lift = saturate(UV.y);
float sway = .18*sin(8.*lift - Age*12.)*lift;
float width = max(.02, .48*(1.-lift));
float core = exp(-2.*pow((p.x-sway)/width, 2.));
float tongues = .57 + .43*pow(saturate(.5+.5*cos(21.*lift + 6.*p.x - Age*16.)), 2.);
float border = smoothstep(0.,.14,lift) * (1.-smoothstep(.73,1.,lift));
float3 hot = lerp(float3(.54,.15,.06),float3(.99,.53,.25),core*(1.-lift));
return float4(hot,core*tongues*border*Visibility);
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
    FLOW_SECONDS = 1.65
    ARM_START = .65

    def __init__(self, actors, editor, origin, skill):
        self.editor = editor
        self.origin = origin
        self.cast = skill["castTimeSeconds"]
        self.finish = self.cast + self.FLOW_SECONDS + 1.25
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
        body_frames = self.body_frames()
        branch = body_frames[-1][0] + self.origin
        self.spirals = [self.make_spiral(actors, "Spirale vom Boden zum Kopf", body_frames)]
        self.spirals.extend(self.make_spiral(actors, f"Spirale um Arm {side}", self.arm_frames(side, branch))
                            for side in ("l", "r"))
        self.fire = [self.card(actors, plane, "Feuer an Hand und Unterarm") for _ in range(4)]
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

    def card(self, actors, mesh, name):
        actor = self.mesh(actors, mesh, name)
        material = actor.static_mesh_component.create_dynamic_material_instance(0, self.surface)
        return actor, material

    def body_frames(self):
        shoulder_axis = (self.body.get_socket_location("upperarm_l") - self.body.get_socket_location("upperarm_r"))
        shoulder_axis *= 1. / shoulder_axis.length()
        front = shoulder_axis.cross(u.Vector(0, 0, 1.))
        head = self.body.get_socket_location("head") - self.origin + u.Vector(0, 0, 12.)
        # The larger lower turns wrap both legs, then the radius narrows at the neck and head.
        profiles = ((6., 45., 26.), (48., 45., 32.), (88., 37., 28.),
                    (126., 43., 30.), (head.z - 18., 24., 20.), (head.z, 21., 22.))
        frames = []
        for index in range(121):
            progress = index / 120.
            segment = min(int(progress * 5.), 4)
            t = progress * 5. - segment
            blend = t * t * (3. - 2. * t)
            lower, upper = profiles[segment:segment + 2]
            z = lower[0] + (upper[0] - lower[0]) * t
            radius_side = lower[1] + (upper[1] - lower[1]) * blend
            radius_front = lower[2] + (upper[2] - lower[2]) * blend
            angle = math.tau * (2.45 * progress + .55 * progress**5)
            radial = shoulder_axis * math.sin(angle) + front * math.cos(angle)
            position = (shoulder_axis * (radius_side * math.sin(angle))
                        + front * (radius_front * math.cos(angle)) + u.Vector(head.x * progress**3,
                                                                            head.y * progress**3, z))
            width = 4.25 + .55 * math.sin(progress * 24.)
            frames.append((position, radial, width, width * .58, progress * self.ARM_START))
        return frames

    def arm_frames(self, side, branch):
        shoulder = self.body.get_socket_location(f"upperarm_{side}")
        elbow = self.body.get_socket_location(f"lowerarm_{side}")
        wrist = self.body.get_socket_location(f"hand_{side}")
        palm = self.body.get_socket_location(f"index_01_{side}")
        opposite = self.body.get_socket_location("upperarm_r" if side == "l" else "upperarm_l")
        lateral = shoulder - opposite
        lateral *= 1. / lateral.length()
        guide = lateral.cross(u.Vector(0, 0, 1.))
        points = (
            branch,
            shoulder + u.Vector(0, 0, 8.),
            elbow,
            wrist,
            palm,
        )
        frames = []
        for index in range(81):
            progress = index / 80.
            segment = min(int(progress * 4.), 3)
            t = progress * 4. - segment
            before, start, end, after = (points[max(0, segment - 1)], points[segment],
                                         points[segment + 1], points[min(4, segment + 2)])
            start_tangent, end_tangent = (end - before) * .5, (after - start) * .5
            weight = t * t * (3. - 2. * t)
            position = (start * (1. - weight) + end * weight + start_tangent * (t * (1. - t) ** 2)
                        - end_tangent * (t * t * (1. - t)))
            tangent = ((end - start) * (6. * t * (1. - t))
                       + start_tangent * (1. - 4. * t + 3. * t * t)
                       + end_tangent * (3. * t * t - 2. * t))
            axis = tangent.cross(guide)
            axis *= 1. / axis.length()
            radial_guide = axis.cross(tangent)
            radial_guide *= 1. / radial_guide.length()
            angle = math.tau * 1.95 * progress
            winding_radius = min(progress * 8., 1.) * (13. - 7. * progress)
            radial = radial_guide * math.cos(angle) + axis * math.sin(angle)
            position += radial * winding_radius
            width = (3.6 - 1.12 * progress) * (.9 + .1 * math.sin(progress * 28.))
            time = self.ARM_START + (1. - self.ARM_START) * progress
            frames.append((position - self.origin, radial, width, width * .66, time))
        return frames

    def make_spiral(self, actors, name, frames):
        actor = actors.spawn_actor_from_class(u.DynamicMeshActor, self.origin)
        actor.set_actor_label(f"Herr der Elemente – {name}")
        actor.set_is_temporarily_hidden_in_editor(True)
        component = actor.get_dynamic_mesh_component()
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        u.GeometryScript_MeshEdits.append_buffers_to_mesh(component.get_dynamic_mesh(), water_buffers(frames))
        component.set_material(0, self.surface)
        tint = component.create_dynamic_material_instance(0)
        tint.set_scalar_parameter_value("Element", 1.)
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
        flow = elapsed / self.FLOW_SECONDS
        tail = min(1., max(0., (self.finish - age) / .47))
        for stream, tint in self.spirals:
            stream.set_is_temporarily_hidden_in_editor(not 0. < flow < 1.32)
            if 0. < flow < 1.32:
                tint.set_scalar_parameter_value("Age", flow)
                tint.set_scalar_parameter_value("Visibility", tail * .82)

        torso = self.body.get_socket_location("spine_03")
        rise = min(1., max(0., (flow - .27) / .40))
        earth = tail * min(1., max(0., (flow - .27) / .13)) * min(1., max(0., (1.07 - flow) / .34))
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

        camera, _ = self.editor.get_level_viewport_camera_info()
        for index, side in enumerate(("l", "r")):
            wrist = self.body.get_socket_location(f"hand_{side}")
            elbow = self.body.get_socket_location(f"lowerarm_{side}")
            palm = self.body.get_socket_location(f"index_01_{side}")
            for layer, (at, ignition_point) in enumerate((((wrist + elbow) * .5, .88),
                                                          ((wrist + palm) * .5, .98))):
                flame_age = max(0., flow - ignition_point)
                growth = min(1., flame_age / .17)
                fire = tail * growth * growth * (3. - 2. * growth)
                at += u.Vector(0, 0, 5.)
                rotation = u.MathLibrary.make_rot_from_zx(camera - at, u.Vector(1, 0, .12))
                self.update_card(self.fire[index * 2 + layer], at, rotation,
                                 u.Vector(.28, (.35 if layer else .28) * (.35 + .65 * growth), 1.),
                                 flame_age * self.FLOW_SECONDS + .27 * index + .12 * layer, .84 * fire)
