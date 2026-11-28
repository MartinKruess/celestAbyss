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


def ease(value):
    t = max(0., min(1., value))
    return t * t * (3. - 2. * t)


def shell_buffers(profile):
    """An open surface with circumferential U and bottom-to-top V."""
    sides = 64
    vertices, triangles, uvs = [], [], []
    for row, (radius, height) in enumerate(profile):
        for side in range(sides + 1):
            fraction = side / sides
            angle = math.tau * fraction
            vertices.append(u.Vector(radius * math.cos(angle), radius * math.sin(angle), height))
            uvs.append(u.Vector2D(fraction, row / (len(profile) - 1)))
            if row and side:
                corner = len(vertices) - 1
                previous = corner - sides - 1
                triangles.extend((u.IntVector(previous - 1, previous, corner - 1),
                                  u.IntVector(previous, corner, corner - 1)))
    buffers = u.GeometryScriptSimpleMeshBuffers()
    buffers.vertices, buffers.triangles, buffers.uv0 = vertices, triangles, uvs
    return buffers


def wind_surfaces():
    approach = effect_surface("""
        float2 p = UV*2.-1.;
        float sweep = p.x - .28*p.y*p.y;
        float body = exp(-8.5*sweep*sweep - 2.5*p.y*p.y);
        float feather = 1.-smoothstep(.72,1.,max(abs(p.x),abs(p.y)));
        float flow = .67+.33*sin(14.*p.y+6.*p.x-17.*Age+1.8*sin(p.y*8.+p.x*9.));
        return float4(.54,.73,.81,body*feather*flow*Visibility);
    """)
    binding = effect_surface("""
        float a = UV.x*6.2831853;
        float moving = 3.*a-10.*Age;
        float folds = sin(moving + 1.4*sin(2.*a+16.*UV.y-4.*Age));
        float width = .32+.065*sin(2.*a-6.*Age);
        float body = 1.-smoothstep(.12,width,abs(UV.y-.5+.09*folds));
        float streaks = .56+.26*sin(a*5.+UV.y*18.-12.*Age)+.18*folds;
        float crest = pow(saturate(.5+.5*sin(moving-UV.y*12.)),3.);
        float3 air = lerp(float3(.33,.55,.65), float3(.70,.87,.93), crest*.72);
        return float4(air,body*(.34+.66*streaks)*Visibility);
    """)
    updraft = effect_surface("""
        float angle = UV.x*6.2831853;
        float height = UV.y;
        float twist = angle*3. - height*5.1 - Age*8.;
        float folds = pow(saturate(.5+.5*sin(twist+sin(height*10.-2.*Age))),2.);
        float air = smoothstep(.10,.82,folds);
        float feather = smoothstep(0.,.15,height)*(1.-smoothstep(.67,1.,height));
        float grain = .65+.35*sin(6.*angle+14.*height-Age*22.);
        return float4(.46,.66,.74,air*feather*grain*Visibility);
    """)
    return approach, binding, updraft


class Target:
    def __init__(self, actors, name, origin, mesh_path, mesh, surfaces, geometry, plane):
        self.origin = origin
        slime = mesh_path == SLIME_MESH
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
        self.base = origin + (origin - center) + UP * (extent.z + 1.)
        self.actor.set_actor_location(self.base, False, False)

        self.normal = UP
        self.side = u.Vector(1., 0., 0.)
        if wolf:
            shoulder = sum((component.get_socket_location(f"leg_front_{side}_top0")
                            for side in ("left", "right")), u.Vector()) * .5
            hip = component.get_socket_location("tail0")
            spine = shoulder - hip
            self.normal = spine * (1. / spine.length())
            self.side = UP.cross(self.normal)
            self.torso = hip + spine * .65 - UP * 6.
            self.radii = (25., 25.)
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

        approach, binding, updraft = surfaces
        collar, column = geometry
        self.gust = self.visual(actors, "Bodenwind", approach, plane=plane)
        self.collar = self.visual(actors, "Torsofessel", binding, buffers=collar)
        self.column = self.visual(actors, "Aufwind", updraft, buffers=column)

    def visual(self, actors, label, surface, *, plane=None, buffers=None):
        actor = actors.spawn_actor_from_class(u.StaticMeshActor if plane else u.DynamicMeshActor, self.origin)
        actor.set_actor_label(f"{self.actor.get_actor_label()} – {label}")
        actor.set_is_temporarily_hidden_in_editor(True)
        if plane:
            component = actor.static_mesh_component
            component.set_mobility(u.ComponentMobility.MOVABLE)
            component.set_static_mesh(plane)
        else:
            component = actor.get_dynamic_mesh_component()
            u.GeometryScript_MeshEdits.append_buffers_to_mesh(component.get_dynamic_mesh(), buffers)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        component.set_material(0, surface)
        return actor, component.create_dynamic_material_instance(0)

    @staticmethod
    def place(visual, position, rotation, scale, elapsed, opacity):
        actor, tint = visual
        actor.set_is_temporarily_hidden_in_editor(opacity <= 0.)
        if opacity > 0.:
            actor.set_actor_location(position, False, False)
            actor.set_actor_rotation(rotation, False)
            actor.set_actor_scale3d(scale)
            tint.set_scalar_parameter_value("Age", elapsed)
            tint.set_scalar_parameter_value("Visibility", opacity)

    def update(self, elapsed):
        rise = ease((elapsed - .55) / .35)
        release = ease((elapsed - 1.88) / .34)
        lift = LIFT_CM * rise * (1. - release)
        wobble = rise * (1. - release) * math.sin(elapsed * 10.)
        root = self.base + UP * lift
        self.actor.set_actor_location(root, False, False)
        self.actor.set_actor_rotation(u.Rotator(pitch=wobble * 2.4, yaw=self.yaw, roll=wobble * 1.4), False)

        travel = ease(elapsed / .35)
        approach_alpha = ease(elapsed / .08) * (1. - ease((elapsed - .23) / .25))
        self.place(self.gust, self.origin + u.Vector(0., -122. * (1. - travel), 3.),
                   u.Rotator(yaw=90.), u.Vector(1.9, 1.05, 1.), elapsed, approach_alpha * .95)

        close = ease((elapsed - .21) / .39)
        gather = ease((elapsed - .19) / .33)
        center = self.origin + UP * 6. + (root + self.torso - self.origin - UP * 6.) * gather
        normal = UP * (1. - gather) + self.normal * gather
        basis = u.MathLibrary.make_rot_from_zx(normal, self.side)
        # Start broad, then ease into the target's oval cross-section.
        spread = 1. - close
        fit = 1. + .025 * wobble
        radius_x, radius_y = (radius * fit + spread * 75. for radius in self.radii)
        bind_alpha = ease((elapsed - .16) / .18) * (1. - ease((elapsed - 1.77) / .30))
        catch = math.exp(-((elapsed - .58) / .10)**2)
        self.place(self.collar, center, basis, u.Vector(radius_x / 100., radius_y / 100., .78 + spread * .40),
                   elapsed, bind_alpha * (.49 + .26 * catch))

        column_alpha = ease((elapsed - .40) / .32) * (1. - ease((elapsed - 1.78) / .34))
        width = max(23., min(40., max(self.radii) * .86))
        self.place(self.column, self.origin, u.Rotator(),
                   u.Vector(width / 100., width / 100., (lift + 15.) / 100.), elapsed, column_alpha * .37)


class WindShacklesPreview:
    def __init__(self, actors, origin, skill):
        self.cast = skill["castTimeSeconds"]
        self.finish = self.cast + 2.27
        # The wolf rig lives in an external review project on some workstations.
        # A missing optional rig should never stop the rest of the Druid gallery.
        u.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous(
            ["/Game/RigReview/GraywolfWalkTorsoFit", "/Game/RigReview/Wolf"], True)
        surfaces = wind_surfaces()
        collar = shell_buffers(((.98 * 100., -13.), (100., -7.), (100., 0.), (100., 7.), (98., 13.)))
        column = shell_buffers(((125., 0.), (103., 16.), (79., 38.), (71., 61.), (75., 84.), (86., 100.)))
        plane = u.load_asset("/Engine/BasicShapes/Plane")
        self.targets = []
        for name, x, mesh_path in (("Grauwolf", -169., WOLF_MESH), ("Blauer Slime", 0., SLIME_MESH),
                                   ("Quinn", 163., QUINN_MESH)):
            if not u.EditorAssetLibrary.does_asset_exist(mesh_path):
                u.log_warning(f"Windfesseln preview missing {name}: {mesh_path}")
                continue
            mesh = u.load_asset(mesh_path)
            center = origin + u.Vector(x, 42., 0.)
            self.targets.append(Target(actors, name, center, mesh_path, mesh, surfaces, (collar, column), plane))

    def update(self, age):
        for target in self.targets:
            target.update(age - self.cast)
