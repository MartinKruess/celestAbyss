"""One elemental flow that spirals up the body and divides at the shoulders."""

import math

import unreal as u

from HealerIceReviewMaterials import EDIT, connect, expression, output
from WaterPowerPreview import water_buffers, water_material
from WindSlasherPreview import WIND_TEXTURE


SIDES = ("l", "r")
UP = u.Vector(0., 0., 1.)


def unit(vector):
    return vector * (1. / vector.length())


def effect_surface(code, texture=None, target=None):
    material = target if target is not None else u.new_object(u.Material)
    material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property("two_sided", True)
    nodes = {"UV": expression(material, u.MaterialExpressionTextureCoordinate, -600, 0)}
    for index, name in enumerate(("Age", "Visibility"), 1):
        nodes[name] = expression(material, u.MaterialExpressionScalarParameter, -600, index * 100,
                                 parameter_name=name)
    if texture:
        nodes["WindTex"] = expression(material, u.MaterialExpressionTextureObject, -600, 300, texture=texture)
    shape = expression(material, u.MaterialExpressionCustom, -260, 0,
                       output_type=u.CustomMaterialOutputType.CMOT_FLOAT4, code=code)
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


def element_surface(target=None):
    return effect_surface("""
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
    color = lerp(color, float3(.46,.24,.17), smoothstep(.85,.99,along));
    // Let the gust and droplets carry the silhouette at the feet and head.
    float footGuide = lerp(.40,1.,smoothstep(.08,.23,along));
    float headGuide = 1.-.90*smoothstep(.46,.55,along)*(1.-smoothstep(.65,.72,along));
    return float4(color*(.66+.38*highlights), sweep*ends*Visibility*(.45+.37*ripple)*footGuide*headGuide);
""", target=target)


def gust_surface(texture, target=None):
    grain = ("Texture2DSample(WindTex, WindTexSampler, UV * float2(1.2, 1.) - float2(Age*.36, 0.)).r"
             if texture else ".52+.26*sin(14.*UV.x+7.*UV.y-6.*Age)")
    return effect_surface("""
    float2 p = UV * 2. - 1.;
    float curve = .37*p.y*p.y - .18*p.y;
    float front = (p.x - curve - lerp(-.86,.76,Age)) / .50;
    float body = exp(-front*front*1.55 - 2.2*p.y*p.y);
    float edge = 1.-smoothstep(.72,1.,max(abs(p.x),abs(p.y)));
    float grain = """ + grain + """;
    return float4(.46,.64,.71,body*edge*(.35+.65*grain)*Visibility);
    """, texture, target)


def fire_aura_surface(target=None):
    return effect_surface("""
    float along = UV.x;
    float around = UV.y * 6.2831853;
    float heat = sin(around*3. + 16.*along - Age*9. + 1.2*sin(around*2. - 19.*along));
    float detail = sin(around*7. - 36.*along + Age*13. + heat);
    float tongues = smoothstep(-.42,.83,.72*heat+.28*detail);
    float front = smoothstep(along-.25,along-.04,Age*1.85);
    float edges = smoothstep(0.,.18,along) * (1.-smoothstep(.79,1.,along));
    float3 color = lerp(float3(.49,.11,.035),float3(.91,.36,.105),tongues);
    return float4(color, (.10+.68*tongues)*front*edges*Visibility);
    """, target=target)


def stone_surface(target=None):
    material = target if target is not None else u.new_object(u.Material)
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

    def __init__(self, actors, origin, skill):
        self.origin = origin
        self.cast = skill["castTimeSeconds"]
        self.finish = self.cast + 2.30
        self.surface = element_surface()
        stone = stone_surface()
        plane = u.load_asset("/Engine/BasicShapes/Plane")
        sphere = u.load_asset("/Engine/BasicShapes/Sphere")
        mannequin = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
        shards = [u.load_asset(f"/Game/Combat/VFX/HealerIce/SM_WaterSphere_Shard{index}") for index in range(4)]
        assert plane and sphere and mannequin and all(shards)

        figure = actors.spawn_actor_from_class(u.SkeletalMeshActor, origin)
        figure.set_actor_label("Herr der Elemente – Druide")
        figure.set_actor_rotation(u.Rotator(yaw=146.), False)
        self.body = figure.skeletal_mesh_component
        self.body.set_skeletal_mesh_asset(mannequin)
        self.body.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        body_frames = self.body_frames()
        branch = body_frames[-1][0] + self.origin
        self.spirals = [self.make_spiral(actors, "Spirale vom Boden zum Kopf", body_frames, self.surface)]
        self.spirals.extend(self.make_spiral(actors, f"Spirale um Arm {side}", self.arm_frames(side, branch),
                                             self.surface) for side in SIDES)
        water = water_material()
        self.water = [(self.effect_mesh(actors, sphere, "Tropfen am Kopf", water),
                       [self.effect_mesh(actors, sphere, "Spritzer am Kopf", water) for _ in range(2)])
                      for _ in range(9)]
        air = gust_surface(u.load_asset(WIND_TEXTURE))
        self.wind = self.effect_mesh(actors, plane, "Windstoß an den Füßen", air)
        fire = fire_aura_surface()
        self.fire = [self.make_spiral(actors, f"Feueraura um Unterarm und Hand {side}", self.fire_frames(side), fire)
                     for side in SIDES]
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

    def effect_mesh(self, actors, mesh, name, surface):
        actor = self.mesh(actors, mesh, name)
        material = actor.static_mesh_component.create_dynamic_material_instance(0, surface)
        return actor, material

    def fire_frames(self, side):
        elbow, wrist, palm, finger = (self.body.get_socket_location(f"{bone}_{side}")
                                      for bone in ("lowerarm", "hand", "middle_01", "middle_03"))
        guide = unit((wrist - elbow).cross(UP))
        # An oval cross-section wraps the limb from just below the elbow to the fingertips.
        points = (elbow + (wrist - elbow) * .06, wrist, palm, finger + unit(finger - palm) * 2.5)
        sizes = ((7.6, 7.2), (5.7, 6.), (6.5, 5.5), (3.8, 3.8))
        frames = []
        for index in range(37):
            segment = min(index // 12, 2)
            t = index / 12. - segment
            center = points[segment] + (points[segment + 1] - points[segment]) * t
            width, depth = (a + (b - a) * t for a, b in zip(sizes[segment], sizes[segment + 1]))
            frames.append((center - self.origin, guide, width, depth, index / 36.))
        return frames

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

    def make_spiral(self, actors, name, frames, surface):
        actor = actors.spawn_actor_from_class(u.DynamicMeshActor, self.origin)
        actor.set_actor_label(f"Herr der Elemente – {name}")
        actor.set_is_temporarily_hidden_in_editor(True)
        component = actor.get_dynamic_mesh_component()
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        u.GeometryScript_MeshEdits.append_buffers_to_mesh(component.get_dynamic_mesh(), water_buffers(frames))
        component.set_material(0, surface)
        tint = component.create_dynamic_material_instance(0)
        return actor, tint

    def update_effect_mesh(self, mesh, at, rotation, scale, intensity, opacity_parameter):
        actor, material = mesh
        actor.set_is_temporarily_hidden_in_editor(intensity <= 0.)
        if intensity <= 0.:
            return
        actor.set_actor_location(at, False, False)
        actor.set_actor_rotation(rotation, False)
        actor.set_actor_scale3d(scale)
        material.set_scalar_parameter_value(opacity_parameter, intensity)

    def update_wind(self, elapsed):
        t = elapsed / .47
        strength = max(0., min(1., t * 6., (1. - t) * 3.3))
        left, right = (self.body.get_socket_location(f"foot_{side}") for side in SIDES)
        across = unit(left - right)
        center = (left + right) * .5 + UP * 5.
        rotation = u.MathLibrary.make_rot_from_xz(across + UP * .15, UP)
        self.wind[1].set_scalar_parameter_value("Age", t)
        self.update_effect_mesh(self.wind, center, rotation, u.Vector(1.45, .91, 1.), strength, "Visibility")

    def update_water(self, elapsed):
        head = self.body.get_socket_location("head")
        for index, (drop, drops_after_burst) in enumerate(self.water):
            orbit = (elapsed - .85 - .016 * (index % 3)) / .54
            turn = min(1., max(0., orbit))
            angle = math.tau * (turn + index / len(self.water))
            radial = u.Vector(math.cos(angle), math.sin(angle), 0.)
            tangent = UP.cross(radial)
            radius = 23. + 3. * (index % 3)
            height = 8. + 6. * math.sin(angle + .7) + (index % 3) * 2.7
            position = head + radial * radius + UP * height
            size = .028 + .007 * (index % 3)
            opacity = max(0., min(1., orbit * 10., (1. - orbit) * 25.))
            self.update_effect_mesh(drop, position, u.MathLibrary.make_rot_from_z(tangent),
                                    u.Vector(size, size, size * 1.4), opacity, "DropOpacity")
            burst = (orbit - 1.) * .54 / .18
            for fragment, direction in zip(drops_after_burst, (-1., 1.)):
                drift = radial * 13. + tangent * (direction * 12.)
                offset = (drift + UP * (3. - 12. * burst)) * burst
                fade = max(0., min(1., burst * 15., (1. - burst) * 2.8))
                fragment_size = size * (.44 + .10 * direction) * max(.35, 1. - burst * .66)
                self.update_effect_mesh(fragment, position + offset, u.MathLibrary.make_rot_from_z(drift),
                                        u.Vector(fragment_size, fragment_size, fragment_size * 1.6),
                                        fade, "DropOpacity")

    def update_fire(self, elapsed):
        t = (elapsed - 1.41) / .42
        strength = max(0., min(1., t * 5., (1. - t) * 2.3))
        for actor, tint in self.fire:
            actor.set_is_temporarily_hidden_in_editor(strength <= 0.)
            if strength > 0.:
                tint.set_scalar_parameter_value("Age", t)
                tint.set_scalar_parameter_value("Visibility", strength * .63)

    def update(self, age):
        elapsed = age - self.cast
        flow = elapsed / self.FLOW_SECONDS
        tail = min(1., max(0., (self.finish - age) / .47))
        for stream, tint in self.spirals:
            stream.set_is_temporarily_hidden_in_editor(not 0. < flow < 1.32)
            if 0. < flow < 1.32:
                tint.set_scalar_parameter_value("Age", flow)
                tint.set_scalar_parameter_value("Visibility", tail * .15)

        self.update_wind(elapsed)
        self.update_water(elapsed)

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

        self.update_fire(elapsed)
