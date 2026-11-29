"""Stage three gold light spears for the Holy Destruction gallery station."""

import unreal as u

from EnergyStrikePreview import COMET


LENGTH_CM = 60.
WIDTH_CM = 4.
FLIGHT_SECONDS = .15
CONTACT_HOLD_SECONDS = .12
FADE_SECONDS = .12
# Summon order and release offsets are independent. Offsets are from cast end.
SPEARS = (
    ("Mitte", 0, 244, 1, .00, "spine_04"),
    ("Links", -58, 215, 0, .30, "upperarm_r"),
    ("Rechts", 58, 227, 2, .35, "upperarm_l"),
)


class HolyDestructionPreview:
    def __init__(self, actors, origin, skill):
        self.cast = skill["castTimeSeconds"]
        self.fade_start = self.cast + SPEARS[-1][4] + FLIGHT_SECONDS + CONTACT_HOLD_SECONDS
        self.finish = self.fade_start + FADE_SECONDS

        caster = origin + u.Vector(-141, -33, 0)
        target = origin + u.Vector(141, 33, 0)
        forward = u.MathLibrary.get_direction_unit_vector(caster, target)
        right = u.Vector(-forward.y, forward.x, 0)
        yaw = u.MathLibrary.find_look_at_rotation(caster, target).yaw
        self.figure(actors, caster, yaw, "Wirker")
        target_mesh = self.figure(actors, target, yaw + 180, "Ziel")

        mesh = u.load_asset("/Engine/BasicShapes/Sphere.Sphere")
        material = u.load_asset(COMET + "Core")
        assert mesh and material
        self.spears = []
        for label, lateral, height, summon_order, release_offset, bone in SPEARS:
            center = caster + right * lateral + u.Vector(0, 0, height)
            assert target_mesh.does_socket_exist(bone), bone
            contact = target_mesh.get_socket_location(bone)
            if bone == "upperarm_l":
                elbow = target_mesh.get_socket_location("lowerarm_l")
                contact += (elbow - contact) * .55
            direction = u.MathLibrary.get_direction_unit_vector(center, contact)
            tip = center + direction * (LENGTH_CM / 2)
            rotation = u.MathLibrary.make_rot_from_z(direction)
            actor = actors.spawn_actor_from_class(u.StaticMeshActor, center, rotation)
            actor.set_actor_label(f"Heilige Vernichtung – Lichtspeer {label}")
            part = actor.static_mesh_component
            part.set_static_mesh(mesh)
            part.set_mobility(u.ComponentMobility.MOVABLE)
            part.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            part.set_cast_shadow(False)
            tint = part.create_dynamic_material_instance(0, material)
            assert tint
            self.spears.append((actor, tint, center, tip, contact, direction,
                                self.cast * summon_order / 3, self.cast + release_offset))

    @staticmethod
    def figure(actors, at, yaw, label):
        actor = actors.spawn_actor_from_class(u.SkeletalMeshActor, at, u.Rotator(yaw=yaw - 90))
        actor.set_actor_label(f"Heilige Vernichtung – {label}")
        component = actor.skeletal_mesh_component
        component.set_skeletal_mesh_asset(u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"))
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        return component

    def update(self, age):
        for actor, tint, center, tip, contact, direction, summon, release in self.spears:
            visible = summon < age < self.finish
            actor.set_is_temporarily_hidden_in_editor(not visible)
            if not visible:
                continue
            buildup = min(1., (age - summon) / (self.cast / 4))
            fade = 1. - max(0., (age - self.fade_start) / FADE_SECONDS)
            flight = max(0., min(1., (age - release) / FLIGHT_SECONDS))
            length = LENGTH_CM * buildup * fade
            width = WIDTH_CM * buildup * fade
            point = center
            if age >= release:
                front = tip + (contact - tip) * flight
                point = front - direction * (length / 2)
            actor.set_actor_location(point, False, False)
            actor.set_actor_scale3d(u.Vector(width / 100, width / 100, length / 100))
            intensity = buildup * fade
            tint.set_vector_parameter_value("EnergyColor", u.LinearColor(1.10 * intensity, .47 * intensity, .045 * intensity, 1.))
            tint.set_vector_parameter_value("HotColor", u.LinearColor(.62 * intensity, .25 * intensity, .020 * intensity, 1.))
