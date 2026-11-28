"""Compare the same ground approach, torso binding and lift on three silhouettes."""

import math

import unreal as u

from IceVineBindingZones import PROFILES, QUINN_MESH, WOLF_MESH
from LordOfElementsPreview import effect_surface


UP = u.Vector(0., 0., 1.)
SLIME_MESH = "/Game/Creatures/Slimes/Prototype/SM_Slime_Body"
SLIME_MATERIAL = "/Game/Creatures/Slimes/Prototype/MI_Slime_Blue"
WOLF_TEXTURED = "/Game/RigReview/Wolf/SKM_Wolf/SkeletalMeshes/SKM_Wolf"
LIFT_CM = 100.
APPROACH_SECONDS = .34
STREAM_FOOT = u.Vector(0., -55., 4.)


def ease(value):
    t = max(0., min(1., value))
    return t * t * (3. - 2. * t)


def unit(vector):
    return vector * (1. / vector.length())


def bezier(start, control_a, control_b, end, t):
    remaining = 1. - t
    return (start * remaining**3 + control_a * (3. * remaining**2 * t)
            + control_b * (3. * remaining * t**2) + end * t**3)


def stream_buffers(points):
    sides = 12
    vertices, triangles, uvs = [], [], []
    across = unit((points[1][0] - points[0][0]).cross(UP))
    for row, (center, width, depth, progress) in enumerate(points):
        tangent = unit(points[min(row + 1, len(points) - 1)][0] - points[max(row - 1, 0)][0])
        binormal = unit(tangent.cross(across))
        across = binormal.cross(tangent)
        for side in range(sides + 1):
            fraction = side / sides
            angle = math.tau * fraction
            vertices.append(center + across * (width * math.cos(angle)) + binormal * (depth * math.sin(angle)))
            uvs.append(u.Vector2D(progress, fraction))
            if row and side:
                corner = len(vertices) - 1
                previous = corner - sides - 1
                triangles.extend((u.IntVector(previous - 1, previous, corner - 1),
                                  u.IntVector(previous, corner, corner - 1)))
    buffers = u.GeometryScriptSimpleMeshBuffers()
    buffers.vertices, buffers.triangles, buffers.uv0 = vertices, triangles, uvs
    return buffers


def wind_surface(target=None):
    return effect_surface("""
        float along = UV.x;
        float around = UV.y*6.2831853;
        float front = smoothstep(along-.045, along+.08, Age*1.85);
        float feather = smoothstep(0.,.08,along)*(1.-smoothstep(.88,1.,along));
        float flow = along*32.-Age*16.;
        float folds = sin(flow + 1.5*sin(2.*around + .7*flow));
        float grain = sin(4.*around - flow*1.4 + folds);
        float density = .17+.51*smoothstep(-.6,.75,.72*folds+.28*grain);
        float3 air = lerp(float3(.35,.54,.61), float3(.66,.82,.87), smoothstep(.0,.9,folds)*.65);
        return float4(air,density*front*feather*Visibility);
    """, target=target)


def gust_surface(target=None):
    return effect_surface("""
        float2 p = UV*2.-1.;
        float bow = .22-.49*p.y*p.y+.054*sin(12.*p.y-20.*Age);
        float crest = exp(-18.*pow(p.x-bow,2.));
        float wake = exp(-5.2*pow(p.x-bow+.28,2.));
        float crosswind = exp(-2.5*p.y*p.y)*(1.-smoothstep(.75,1.,max(abs(p.x),abs(p.y))));
        float folds = .57+.43*sin(11.*p.y+13.*p.x-19.*Age+1.9*sin(p.y*8.));
        return float4(.49,.61,.66,(.66*crest+.34*wake)*crosswind*folds*Visibility);
    """, target=target)


def intake_surface(target=None):
    return effect_surface("""
        float2 p = UV*2.-1.;
        float radius = length(p);
        float angle = atan2(p.y,p.x);
        float drift = angle*3. + radius*4.8 + .9*sin(angle*2.);
        float direction = pow(saturate(.5+.5*cos(drift)),3.);
        float passing = sin(radius*18.+Age*14.+2.3*sin(angle+radius*2.))*.5+.5;
        float breath = direction*smoothstep(.22,.82,passing);
        float edges = smoothstep(.03,.16,radius)*(1.-smoothstep(.48,.99,radius));
        return float4(.40,.51,.55,breath*edges*Visibility);
    """, target=target)


class GroundAir:
    def __init__(self, actors, name, origin, plane, surface):
        self.actor = actors.spawn_actor_from_class(u.StaticMeshActor, origin)
        self.actor.set_actor_label(name)
        self.actor.set_is_temporarily_hidden_in_editor(True)
        component = self.actor.static_mesh_component
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_static_mesh(plane)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        self.tint = component.create_dynamic_material_instance(0, surface)

    def update(self, position, rotation, scale, elapsed, opacity):
        self.actor.set_is_temporarily_hidden_in_editor(opacity <= 0.)
        if opacity > 0.:
            self.actor.set_actor_location(position, False, False)
            self.actor.set_actor_rotation(rotation, False)
            self.actor.set_actor_scale3d(scale)
            self.tint.set_scalar_parameter_value("Age", elapsed)
            self.tint.set_scalar_parameter_value("Visibility", opacity)


class Target:
    def __init__(self, actors, name, origin, mesh_path, mesh, surface, plane, ground_surfaces, launch):
        self.origin = origin
        self.launch = launch
        self.contact = origin + STREAM_FOOT
        self.approach_rotation = u.MathLibrary.make_rot_from_xz(self.contact - launch, UP)
        gust, intake = ground_surfaces
        self.gust = GroundAir(actors, f"Windfesseln – {name} – Anlaufende Böe", launch, plane, gust)
        self.intake = GroundAir(actors, f"Windfesseln – {name} – Bodenströmung", self.contact, plane, intake)
        slime = self.slime = mesh_path == SLIME_MESH
        wolf = mesh_path == WOLF_MESH
        self.actor = actors.spawn_actor_from_class(u.StaticMeshActor if slime else u.SkeletalMeshActor, origin)
        self.actor.set_actor_label(f"Windfesseln – {name}")
        if slime:
            component = self.actor.static_mesh_component
            component.set_mobility(u.ComponentMobility.MOVABLE)
            component.set_static_mesh(mesh)
            component.set_material(0, u.load_asset(SLIME_MATERIAL))
        else:
            component = self.actor.skeletal_mesh_component
            component.set_skeletal_mesh_asset(mesh)
            if wolf:
                clip = u.load_asset(WOLF_MESH + "_Anim")
                assert clip and clip.get_skeleton() == mesh.get_editor_property("skeleton")
                component.override_animation_data(clip, False, False, 0., 1.)
                component.set_update_animation_in_editor(True)
                u.CelestBreathingEditorLibrary.preview_animation_pose(component, clip, .46)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        _, extent = self.actor.get_actor_bounds(False)
        if slime or wolf:
            target_width = 92. if slime else 153.
            factor = target_width / (2. * max(extent.x, extent.y))
            self.actor.set_actor_scale3d(u.Vector(factor, factor, factor))
        self.yaw = 141. if wolf else 146.
        self.actor.set_actor_rotation(u.Rotator(yaw=self.yaw), False)
        if wolf:
            source = u.load_asset(WOLF_TEXTURED)
            if source:
                material = source.get_editor_property("materials")[0].get_editor_property("material_interface")
                component.set_material(0, material)
        center, extent = self.actor.get_actor_bounds(False)
        self.pivot_to_bottom = center.z - extent.z - origin.z
        self.rest_scale = self.actor.get_actor_scale3d()
        self.base = origin + (origin - center) + UP * (extent.z + 1.)
        self.actor.set_actor_location(self.base, False, False)

        self.normal = UP
        self.side = u.Vector(-1., 0., 0.)
        self.entry_angle = .17
        if wolf:
            shoulder = sum((component.get_socket_location(f"leg_front_{side}_top0")
                            for side in ("left", "right")), u.Vector()) * .5
            hip = component.get_socket_location("tail0")
            spine = shoulder - hip
            self.normal = spine * (1. / spine.length())
            self.side = self.normal.cross(UP)
            self.torso = hip + spine * .65 - UP * 6.
            self.radii = (25., 25.)
            self.entry_angle = -.54
        elif slime:
            center, extent = self.actor.get_actor_bounds(False)
            self.torso = center - UP * (extent.z * .23)
            self.radii = (extent.x * .92, extent.y * .92)
        else:
            zone = next(zone for zone in PROFILES[QUINN_MESH] if zone.name == "Torso")
            start, end = (component.get_socket_location(bone) for bone in (zone.start_bone, zone.end_bone))
            self.torso = start + (end - start) * .61
            self.radii = (zone.radius * 1.17, zone.radius * .88)
        self.torso -= self.base

        self.stream = actors.spawn_actor_from_class(u.DynamicMeshActor, origin)
        self.stream.set_actor_label(f"Windfesseln – {name} – Durchgehende Strömung")
        self.stream.set_is_temporarily_hidden_in_editor(True)
        part = self.stream.get_dynamic_mesh_component()
        self.stream_mesh = part.get_dynamic_mesh()
        part.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        part.set_cast_shadow(False)
        part.set_material(0, surface)
        self.stream_tint = part.create_dynamic_material_instance(0)

    def path(self, root, elapsed, wobble, squeeze):
        gather = ease((elapsed - .10) / .30)
        spread = 1. - ease((elapsed - .21) / .39)
        normal = unit(UP * (1. - gather) + self.normal * gather)
        axis_x = unit(self.side)
        axis_y = normal.cross(axis_x)
        torso = u.Vector(self.torso.x * (1. - .14 * squeeze), self.torso.y * (1. - .14 * squeeze),
                         self.torso.z * (1. + .22 * squeeze))
        center = root + torso - self.origin
        center = UP * 22. + (center - UP * 22.) * gather
        rad_x, rad_y = (radius * (1. + .025 * wobble - .14 * squeeze) + 42. * spread for radius in self.radii)
        angle = self.entry_angle
        join = center + axis_x * (rad_x * math.cos(angle)) + axis_y * (rad_y * math.sin(angle))
        turn = math.tau * 1.18
        pitch = 13.
        join_tangent = unit((-axis_x * (rad_x * math.sin(angle))
                             + axis_y * (rad_y * math.cos(angle))) * turn + normal * pitch)

        outward = unit(u.Vector(axis_x.x, axis_x.y, 0.))
        middle = outward * (rad_x + 31.) + u.Vector(0., -27., max(13., join.z * .43))
        middle_handle = u.Vector(outward.x * 5., outward.y * 5., max(7., join.z * .22))
        control = STREAM_FOOT + outward * 30. + u.Vector(0., 20., 0.)
        points = []
        for index in range(17):
            t = index / 16.
            point = bezier(STREAM_FOOT, control, middle - middle_handle, middle, t)
            points.append((point, 12. + 5. * math.sin(math.pi * t), 1.5 + 3.5 * t, .25 * t))
        for index in range(1, 17):
            t = index / 16.
            point = bezier(middle, middle + middle_handle, join - join_tangent * 29., join, t)
            points.append((point, 12. - 4.5 * t, 5. - 1.3 * t, .25 + .31 * t))
        for index in range(1, 41):
            t = index / 40.
            angle = self.entry_angle + turn * t
            point = (center + axis_x * (rad_x * math.cos(angle)) + axis_y * (rad_y * math.sin(angle))
                     + normal * (pitch * t))
            taper = ease((t - .72) / .28)
            points.append((point, 7.5 - 6. * taper, 3.7 - 2.8 * taper, .56 + .44 * t))
        return points

    def update_ground_air(self, elapsed):
        travel = min(1., max(0., elapsed / APPROACH_SECONDS))
        position = self.launch + (self.contact - self.launch) * travel
        gust = ease(elapsed / .080) * (1. - ease((elapsed - APPROACH_SECONDS + .04) / .165))
        self.gust.update(position, self.approach_rotation, u.Vector(.95, .75, 1.), elapsed, gust * .98)

        bind_age = elapsed - APPROACH_SECONDS
        intake = ease((bind_age + .03) / .22) * (1. - ease((bind_age - 1.72) / .38))
        self.intake.update(self.contact - UP * 1.25, self.approach_rotation, u.Vector(1.34, 1.10, 1.),
                           bind_age, intake * .34)

    def update(self, elapsed):
        self.update_ground_air(elapsed)
        elapsed -= APPROACH_SECONDS
        rise = ease((elapsed - .55) / .35)
        release = ease((elapsed - 1.88) / .34)
        lift = LIFT_CM * rise * (1. - release)
        wobble = rise * (1. - release) * math.sin(elapsed * 10.)
        squeeze = 0.
        if self.slime:
            squeeze = ease((elapsed - .32) / .27) * (1. - ease((elapsed - 1.77) / .42))
            side_scale = 1. - .14 * squeeze
            vertical_scale = 1. + .22 * squeeze
            self.actor.set_actor_scale3d(u.Vector(self.rest_scale.x * side_scale, self.rest_scale.y * side_scale,
                                                  self.rest_scale.z * vertical_scale))
            lift -= self.pivot_to_bottom * (vertical_scale - 1.)
        root = self.base + UP * lift
        self.actor.set_actor_location(root, False, False)
        self.actor.set_actor_rotation(u.Rotator(pitch=wobble * 2.4, yaw=self.yaw, roll=wobble * 1.4), False)

        alpha = ease(elapsed / .10) * (1. - ease((elapsed - 1.79) / .39))
        self.stream.set_is_temporarily_hidden_in_editor(alpha <= 0.)
        if alpha <= 0.:
            return
        catch = math.exp(-((elapsed - .58) / .10)**2)
        buffers = stream_buffers(self.path(root, elapsed, wobble, squeeze))
        self.stream_mesh.reset()
        u.GeometryScript_MeshEdits.append_buffers_to_mesh(self.stream_mesh, buffers)
        self.stream_tint.set_scalar_parameter_value("Age", elapsed)
        self.stream_tint.set_scalar_parameter_value("Visibility", alpha * (.44 + .16 * catch))


class WindShacklesPreview:
    APPROACH = APPROACH_SECONDS

    def __init__(self, actors, origin, skill):
        self.cast = skill["castTimeSeconds"]
        self.finish = self.cast + self.APPROACH + 2.27
        # The wolf rig lives in an external review project on some workstations.
        # A missing optional rig should never stop the rest of the Druid gallery.
        u.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous(
            ["/Game/RigReview/GraywolfWalkTorsoFit", "/Game/RigReview/Wolf"], True)
        surface = wind_surface()
        ground_surfaces = gust_surface(), intake_surface()
        plane = u.load_asset("/Engine/BasicShapes/Plane")
        caster_at = origin + u.Vector(-234., -138., 0.)
        facing_point = origin + u.Vector(0., 42., 0.)
        direction = unit(facing_point - caster_at)
        launch = caster_at + direction * 100. + UP * STREAM_FOOT.z
        caster = actors.spawn_actor_from_class(u.SkeletalMeshActor, caster_at)
        caster.set_actor_label("Windfesseln – Wirker")
        caster.skeletal_mesh_component.set_skeletal_mesh_asset(u.load_asset(QUINN_MESH))
        caster.skeletal_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        caster.set_actor_rotation(u.MathLibrary.find_look_at_rotation(caster_at, facing_point), False)
        caster_center, caster_extent = caster.get_actor_bounds(False)
        caster.set_actor_location(caster_at + UP * (caster_at.z + caster_extent.z - caster_center.z), False, False)
        self.targets = []
        for name, x, mesh_path in (("Grauwolf", -169., WOLF_MESH), ("Blauer Slime", 0., SLIME_MESH),
                                   ("Quinn", 163., QUINN_MESH)):
            if not u.EditorAssetLibrary.does_asset_exist(mesh_path):
                u.log_warning(f"Windfesseln preview missing {name}: {mesh_path}")
                continue
            mesh = u.load_asset(mesh_path)
            center = origin + u.Vector(x, 42., 0.)
            self.targets.append(Target(actors, name, center, mesh_path, mesh, surface, plane, ground_surfaces, launch))

    def update(self, age):
        for target in self.targets:
            target.update(age - self.cast)
