"""Preview Divine Nova at the original target location."""

import unreal as u

from EnergyStrikePreview import COMET
from LightSwordPreview import target_material


def ease(value):
    t = max(0., min(1., value))
    return t * t * (3. - 2. * t)


class DivineNovaPreview:
    def __init__(self, actors, origin, skill, display_scale=1.):
        self.origin = origin
        self.scale = display_scale
        self.cast = skill["castTimeSeconds"]
        self.delay = skill["attackExecution"]["explosionDelayAfterCreationSeconds"]
        self.hit = self.cast + self.delay
        self.finish = self.cast + skill["animationDurationSeconds"]
        self.radius = skill["attackArea"]["radiusMeters"] * 100.
        profile = skill["visualSphereProfile"]
        self.initial = profile["initialDiameterMeters"]
        self.contracted = profile["contractedDiameterMeters"]
        self.center = origin + u.Vector(0, 0, 123 * self.scale)
        sphere = u.load_asset("/Engine/BasicShapes/Sphere.Sphere")
        plane = u.load_asset("/Engine/BasicShapes/Plane.Plane")
        core = u.load_asset(COMET + "Core")
        glow = u.load_asset(COMET + "Glow")
        self.cast_light, self.cast_tint = self.piece(actors, sphere, core, "Sammellicht",
                                                   self.center + u.Vector(-176 * self.scale, 0, -13 * self.scale))
        self.orb, self.orb_tint = self.piece(actors, sphere, glow, "Lichtkugel", self.center)
        self.flash, self.flash_tint = self.piece(actors, sphere, glow, "Lichtstoß", self.center)
        self.ring, self.ring_tint = self.piece(actors, plane, target_material(), "Druckring",
                                             origin + u.Vector(0, 0, 2))

    @staticmethod
    def piece(actors, mesh, material, name, position):
        assert mesh and material
        actor = actors.spawn_actor_from_class(u.StaticMeshActor, position)
        actor.set_actor_label(f"Göttliche Nova – {name}")
        part = actor.static_mesh_component
        part.set_static_mesh(mesh)
        part.set_mobility(u.ComponentMobility.MOVABLE)
        part.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        part.set_cast_shadow(False)
        part.set_material(0, material)
        tint = part.create_dynamic_material_instance(0)
        assert tint
        tint.set_vector_parameter_value("EnergyColor", u.LinearColor(.79, .43, .085, 1.))
        return actor, tint

    def update(self, age):
        casting = 0. <= age < self.cast
        buildup = self.cast <= age < self.hit
        bursting = self.hit <= age < self.finish
        self.cast_light.set_is_temporarily_hidden_in_editor(not casting)
        self.orb.set_is_temporarily_hidden_in_editor(not buildup)
        self.flash.set_is_temporarily_hidden_in_editor(not bursting)
        self.ring.set_is_temporarily_hidden_in_editor(not bursting)
        if casting:
            t = ease(age / self.cast)
            size = (.025 + .16 * t) * self.scale
            self.cast_light.set_actor_scale3d(u.Vector(size, size, size))
            self.cast_tint.set_vector_parameter_value("HotColor", u.LinearColor(t, .71 * t, .27 * t, 1.))
        if buildup:
            time_in_field = age - self.cast
            contraction = ease((time_in_field - (self.delay - .46)) / .46)
            size = (self.initial + (self.contracted - self.initial) * contraction) * self.scale
            self.orb.set_actor_scale3d(u.Vector(size, size, size))
            glow = ease(time_in_field / .22) * (.65 + 1.45 * contraction)
            self.orb_tint.set_vector_parameter_value("HotColor", u.LinearColor(glow, .72 * glow, .28 * glow, 1.))
        if bursting:
            t = (age - self.hit) / (self.finish - self.hit)
            radius = (25. + (self.radius - 25.) * ease(t / .82)) * self.scale
            diameter = radius / 50.
            self.flash.set_actor_scale3d(u.Vector(diameter, diameter, diameter * .54))
            fade = (1. - t) ** 3
            self.flash_tint.set_vector_parameter_value("HotColor", u.LinearColor(2.5 * fade, 1.65 * fade, .56 * fade, 1.))
            ring_scale = radius / 40.  # Existing material draws its ring at 40 cm on the default plane.
            self.ring.set_actor_scale3d(u.Vector(ring_scale, ring_scale, 1.))
            self.ring_tint.set_scalar_parameter_value("Brightness", 1.7 * (1. - t))
