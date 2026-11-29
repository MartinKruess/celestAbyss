"""Stage three gold light spears for the Holy Destruction gallery station."""

from dataclasses import dataclass
from math import cos, sin

import unreal as u

LENGTH_CM = 60.
FLIGHT_SECONDS = .15
CONTACT_HOLD_SECONDS = .12
FADE_SECONDS = .12
PENETRATION_CM = 5.
CONTACT_RADIUS_CM = 1.6  # ArrowTip radius plus contact padding in ACelestArrowProjectile.
FILAMENT = "/Game/Combat/Projectiles/Arrow/SkillEffects/M_ArrowFilament"
SOFT_GLOW = "/Game/Combat/Healing/Drafts/M_HealingFog_Draft"
# Summon order and release offsets are independent. Offsets are from cast end.
SPEARS = (
    ("Mitte", 0, 244, 1, .00),
    ("Links", -58, 215, 0, .30),
    ("Rechts", 58, 227, 2, .35),
)


def arrow_aim(center, extent, start, sequence):
    # Editor equivalent of ACelestArrowProjectile::ChooseAim, using the dummy's bounds.
    forward = u.MathLibrary.get_direction_unit_vector(start, center)
    side = u.MathLibrary.normal(u.MathLibrary.cross_vector_vector(forward, u.Vector(0, 0, 1)))
    if side.length() < 1.e-6:
        side = u.Vector(0, 1, 0)
    up = u.MathLibrary.normal(u.MathLibrary.cross_vector_vector(side, forward))
    radius = min(25., max(1., min(extent.x, extent.y, extent.z) * .42))
    angle = sequence * 2.399963229728653
    distance = radius * (.35 + .65 * (sequence * .61803398875 % 1.))
    return center + side * (cos(angle) * distance) + up * (sin(angle) * distance)


@dataclass
class Spear:
    core: u.DynamicMeshActor
    core_material: u.MaterialInstanceDynamic
    halo: u.StaticMeshActor
    halo_material: u.MaterialInstanceDynamic
    light: u.PointLight
    lamp: u.PointLightComponent
    center: u.Vector
    summon: float
    release: float
    direction: u.Vector = None
    contact: u.Vector = None


class HolyDestructionPreview:
    def __init__(self, actors, editor, origin, skill):
        self.editor = editor
        self.cast = skill["castTimeSeconds"]
        self.fade_start = self.cast + SPEARS[-1][4] + FLIGHT_SECONDS + CONTACT_HOLD_SECONDS
        self.finish = self.fade_start + FADE_SECONDS
        self.last_age = 0.
        self.first_sequence = 0

        caster = origin + u.Vector(-141, -33, 0)
        target = origin + u.Vector(141, 33, 0)
        forward = u.MathLibrary.get_direction_unit_vector(caster, target)
        right = u.Vector(-forward.y, forward.x, 0)
        yaw = u.MathLibrary.find_look_at_rotation(caster, target).yaw
        self.caster = self.figure(actors, caster, yaw, "Wirker")
        self.target = self.figure(actors, target, yaw + 180, "Ziel")
        target_mesh = self.target.skeletal_mesh_component
        target_mesh.set_collision_enabled(u.CollisionEnabled.QUERY_ONLY)
        target_mesh.set_collision_response_to_all_channels(u.CollisionResponseType.ECR_IGNORE)
        target_mesh.set_collision_response_to_channel(u.CollisionChannel.ECC_VISIBILITY, u.CollisionResponseType.ECR_BLOCK)
        self.target_center, self.target_extent, _ = u.SystemLibrary.get_component_bounds(target_mesh)

        halo_mesh = u.load_asset("/Engine/BasicShapes/Plane.Plane")
        halo_material = u.load_asset(SOFT_GLOW)
        core_material = u.load_asset(FILAMENT)
        assert halo_mesh and halo_material and core_material
        self.spears = []
        for label, lateral, height, summon_order, release_offset in SPEARS:
            center = caster + right * lateral + u.Vector(0, 0, height)
            core = actors.spawn_actor_from_class(u.DynamicMeshActor, center)
            core.set_actor_label(f"Heilige Vernichtung – Lichtkern {label}")
            part = core.get_dynamic_mesh_component()
            self.build_core(part.get_dynamic_mesh())
            part.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            part.set_cast_shadow(False)
            filament = u.MaterialLibrary.create_dynamic_material_instance(core, core_material)
            part.set_material(0, filament)
            filament.set_vector_parameter_value("Tint", u.LinearColor(4.2, 1.75, .36, 1))

            halo = actors.spawn_actor_from_class(u.StaticMeshActor, center)
            halo.set_actor_label(f"Heilige Vernichtung – Lichtsaum {label}")
            part = halo.static_mesh_component
            part.set_static_mesh(halo_mesh)
            part.set_mobility(u.ComponentMobility.MOVABLE)
            part.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            part.set_cast_shadow(False)
            glow = part.create_dynamic_material_instance(0, halo_material)
            glow.set_vector_parameter_value("Tint", u.LinearColor(2.4, .78, .12, 1.))

            light = actors.spawn_actor_from_class(u.PointLight, center)
            light.set_actor_label(f"Heilige Vernichtung – Goldlicht {label}")
            lamp = light.get_component_by_class(u.PointLightComponent)
            lamp.set_mobility(u.ComponentMobility.MOVABLE)
            lamp.set_cast_shadows(False)
            lamp.set_attenuation_radius(115.)
            lamp.set_light_color(u.LinearColor(1., .56, .15, 1.))
            self.spears.append(Spear(core, filament, halo, glow, light, lamp, center,
                                    self.cast * summon_order / 3, self.cast + release_offset))
        self.retarget()

    @staticmethod
    def build_core(mesh):
        # The front converges to a geometric point. The much longer rear taper leaves a thin wake.
        options = u.GeometryScriptPrimitiveOptions()
        base = u.GeometryScriptPrimitiveOriginMode.BASE
        for z, radius, end_radius, length in ((-30., .16, 1.65, 39.), (9., 1.65, 0., 21.)):
            transform = u.Transform(location=u.Vector(0, 0, z))
            u.GeometryScript_Primitives.append_cone(mesh, options, transform, radius, end_radius,
                                                    length, 8, 0, False, base)

    @staticmethod
    def figure(actors, at, yaw, label):
        actor = actors.spawn_actor_from_class(u.SkeletalMeshActor, at, u.Rotator(yaw=yaw - 90))
        actor.set_actor_label(f"Heilige Vernichtung – {label}")
        component = actor.skeletal_mesh_component
        component.set_skeletal_mesh_asset(u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"))
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        return actor

    def trace_contact(self, start, aim, direction):
        hit = u.SystemLibrary.sphere_trace_single(
            self.target, start, aim + direction * 45., CONTACT_RADIUS_CM, u.TraceTypeQuery.TRACE_TYPE_QUERY1,
            False, [self.caster], u.DrawDebugTrace.NONE, False)
        if hit is not None:
            hit = hit.to_dict()
            if hit["hit_actor"] == self.target and not hit["initial_overlap"]:
                return hit["impact_point"] - hit["impact_normal"] * PENETRATION_CM
        return None

    def retarget(self):
        for index, spear in enumerate(self.spears):
            aim = arrow_aim(self.target_center, self.target_extent, spear.center, self.first_sequence + index)
            direction = u.MathLibrary.get_direction_unit_vector(spear.center, aim)
            spear.contact = self.trace_contact(spear.center, aim, direction)
            if spear.contact is None:
                # An aim near the edge can fall outside the dummy's physics shapes.
                aim = self.target.skeletal_mesh_component.get_socket_location("spine_04")
                direction = u.MathLibrary.get_direction_unit_vector(spear.center, aim)
                spear.contact = self.trace_contact(spear.center, aim, direction)
                if spear.contact is None:
                    spear.contact = aim
            spear.direction = u.MathLibrary.get_direction_unit_vector(spear.center, spear.contact)
            rotation = u.MathLibrary.make_rot_from_z(spear.direction)
            spear.core.set_actor_rotation(rotation, False)

    def update(self, age):
        if age < self.last_age:
            self.first_sequence += len(self.spears)
            self.retarget()
        self.last_age = age
        camera, _ = self.editor.get_level_viewport_camera_info()
        for spear in self.spears:
            visible = spear.summon < age < self.finish
            spear.core.set_is_temporarily_hidden_in_editor(not visible)
            spear.halo.set_is_temporarily_hidden_in_editor(not visible)
            spear.lamp.set_visibility(visible)
            if not visible:
                continue
            buildup = min(1., (age - spear.summon) / (self.cast / 4))
            fade = 1. - max(0., (age - self.fade_start) / FADE_SECONDS)
            flight = max(0., min(1., (age - spear.release) / FLIGHT_SECONDS))
            direction = spear.direction
            front = spear.center + direction * (LENGTH_CM / 2)
            if age >= spear.release:
                front += (spear.contact - front) * flight
            else:
                front = spear.center + direction * (LENGTH_CM * buildup / 2)
            point = front - direction * (LENGTH_CM * buildup / 2)
            spear.core.set_actor_location(point, False, False)
            spear.core.set_actor_scale3d(u.Vector(buildup, buildup, buildup))
            spear.core_material.set_scalar_parameter_value("Opacity", .93 * buildup * fade)

            facing = u.MathLibrary.get_direction_unit_vector(point, camera)
            halo_side = u.MathLibrary.cross_vector_vector(facing, direction)
            spear.halo.set_actor_location(point - direction * 3., False, False)
            spear.halo.set_actor_rotation(u.MathLibrary.make_rot_from_xy(direction, halo_side), False)
            spear.halo.set_actor_scale3d(u.Vector(.82 * buildup, .19 * buildup, 1.))
            intensity = buildup * fade
            spear.halo_material.set_scalar_parameter_value("Fade", .52 * intensity)
            spear.light.set_actor_location(front - direction * 23., False, False)
            spear.lamp.set_intensity(2.2 * intensity)
