"""Stage the appearance, forward flight and explosion of Holy Cross in the gallery."""
import unreal as u

from BuildHolyCrossPreviewAssets import MATERIAL


# Pixel rectangles in the 1024-square atlas made from the supplied art.
CROSS = (8, 8, 640, 720)
FLASH = (672, 8, 336, 292)
RING = (672, 326, 216, 228)


class HolyCrossPreview:
    def __init__(self, actors, origin, skill):
        self.cast = skill["castTimeSeconds"]
        # Staging distance and flight time are visual choices for this station.
        self.hit = self.cast + .40
        self.finish = self.cast + skill["animationDurationSeconds"]
        self.start = origin + u.Vector(-89, -49, 98)
        self.end = origin + u.Vector(136, 78, 109)
        self.ground = u.Vector(self.end.x, self.end.y, origin.z + 4)
        aim = u.MathLibrary.find_look_at_rotation(self.start, self.end).yaw
        self.figure(actors, origin + u.Vector(-157, -88, 0), aim, "Wirker")
        self.figure(actors, origin + u.Vector(151, 86, 0), aim + 180, "Ziel")

        plane = u.load_asset("/Engine/BasicShapes/Plane.Plane")
        material = u.load_asset(MATERIAL)
        assert plane and material, "Run BuildHolyCrossPreviewAssets.py before opening the Holy Cross preview."
        face = u.MathLibrary.make_rot_from_xy(u.Vector(.94, .34, 0), u.Vector(0, 0, -1))
        self.cross = self.card(actors, plane, material, "Lichtkreuz", CROSS, face)
        self.flash = self.card(actors, plane, material, "Lichtblitz", FLASH, face)
        self.ring = self.card(actors, plane, material, "Explosionsring", RING, u.Rotator())

    @staticmethod
    def figure(actors, at, yaw, label):
        actor = actors.spawn_actor_from_class(u.SkeletalMeshActor, at, u.Rotator(yaw=yaw))
        actor.set_actor_label(f"Heiliges Kreuz – {label}")
        actor.skeletal_mesh_component.set_skeletal_mesh_asset(
            u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"))
        actor.skeletal_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)

    @staticmethod
    def card(actors, mesh, material, label, tile, rotation):
        actor = actors.spawn_actor_from_class(u.StaticMeshActor, u.Vector(), rotation)
        actor.set_actor_label(f"Heiliges Kreuz – {label}")
        component = actor.static_mesh_component
        component.set_static_mesh(mesh)
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        instance = component.create_dynamic_material_instance(0, material)
        assert instance
        x, y, width, height = tile
        instance.set_vector_parameter_value("AtlasTile", u.LinearColor(
            (width - 2) / 1024, (height - 2) / 1024, (x + 1) / 1024, (y + 1) / 1024))
        return actor, instance

    @staticmethod
    def place(card, point, width, height, brightness):
        actor, material = card
        actor.set_is_temporarily_hidden_in_editor(brightness < .01)
        if brightness >= .01:
            actor.set_actor_location(point, False, False)
            actor.set_actor_scale3d(u.Vector(width, height, 1.))
            material.set_scalar_parameter_value("Brightness", brightness)

    def update(self, age):
        if age < self.hit:
            cast_alpha = min(1., age / self.cast)
            flight_alpha = max(0., (age - self.cast) / (self.hit - self.cast))
            point = self.start + (self.end - self.start) * flight_alpha
            size = .20 + 1.28 * cast_alpha + .08 * flight_alpha
            brightness = 1.45 * cast_alpha ** .7
            self.place(self.cross, point, size, size * 1.125, brightness)
        else:
            self.cross[0].set_is_temporarily_hidden_in_editor(True)

        if self.hit <= age < self.finish:
            phase = (age - self.hit) / (self.finish - self.hit)
            expand = 1. - (1. - phase) ** 3
            self.place(self.flash, self.end, .65 + 1.55 * expand, .58 + 1.36 * expand,
                       2.15 * (1. - phase) ** 5)
            diameter = .52 + 2.0 * expand
            self.place(self.ring, self.ground, diameter, diameter, 1.2 * (1. - phase) ** 2)
        else:
            self.flash[0].set_is_temporarily_hidden_in_editor(True)
            self.ring[0].set_is_temporarily_hidden_in_editor(True)
