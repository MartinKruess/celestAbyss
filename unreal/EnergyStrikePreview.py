"""Preview the Healer's warm-white comet and two sizes of its impact wave."""

import math

import unreal as u


CAST = .20
HIT = CAST + .36
SHOT_FINISH = HIT + .40
CRIT_START = SHOT_FINISH + .60
FINISH = CRIT_START + SHOT_FINISH
COMET = "/Game/Combat/Materials/M_AutoAttackComet"


class EnergyStrikePreview:
    def __init__(self, actors, origin):
        self.start = origin + u.Vector(-135, 0, 115)
        self.target = origin + u.Vector(123, 0, 115)
        sphere = u.load_asset("/Engine/BasicShapes/Sphere.Sphere")
        cone = u.load_asset("/Engine/BasicShapes/Cone.Cone")
        core, glow, tail = [u.load_asset(COMET + name) for name in ("Core", "Glow", "Tail")]
        assert sphere and cone and core and glow and tail
        white = u.LinearColor(1.36, 1.14, .78, 1)
        gold = u.LinearColor(.59, .28, .026, 1)
        self.core = self.spawn(actors, sphere, core, "Kern", u.LinearColor(.88, .70, .28, 1), white)
        self.halo = self.spawn(actors, sphere, glow, "Lichthülle", gold, u.LinearColor(.96, .54, .09, 1))
        self.tail = self.spawn(actors, cone, tail, "Schweif", gold, u.LinearColor(.43, .23, .022, 1))
        self.tail.set_actor_rotation(u.MathLibrary.make_rot_from_z(u.Vector(-1, 0, 0)), False)
        self.flash = self.spawn(actors, sphere, core, "Trefferlicht", u.LinearColor(.75, .52, .18, 1), white)
        self.flash.set_actor_location(self.target, False, False)
        self.wave_color = u.LinearColor(2.0, 1.20, .29, 1)
        self.wave = self.spawn(actors, sphere, glow, "Trefferwelle", gold, self.wave_color)
        self.wave.set_actor_location(self.target, False, False)
        self.wave_tint = self.wave.static_mesh_component.get_material(0)
        self.sparks = []
        for i, length in enumerate((1.7, 2.8, 1.8, 2.4, 1.4, 2.1, 1.6, 2.2)):
            angle = i * 2.39996
            velocity = u.Vector(-40 + (i % 4) * 30, math.cos(angle) * (70 + i * 5),
                                math.sin(angle) * (64 + i * 7))
            spark = self.spawn(actors, sphere, glow, "Trefferpartikel", gold, white)
            spark.set_actor_rotation(u.MathLibrary.make_rot_from_x(velocity), False)
            self.sparks.append((spark, velocity, length))

    def spawn(self, actors, mesh, material, label, color, hot):
        actor = actors.spawn_actor_from_class(u.StaticMeshActor, self.start)
        actor.set_actor_label(f"Energieschlag – {label}")
        part = actor.static_mesh_component
        part.set_mobility(u.ComponentMobility.MOVABLE)
        part.set_static_mesh(mesh)
        part.set_material(0, material)
        part.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        part.set_cast_shadow(False)
        tint = part.create_dynamic_material_instance(0)
        assert tint
        tint.set_vector_parameter_value("EnergyColor", color)
        tint.set_vector_parameter_value("HotColor", hot)
        return actor

    def update(self, age):
        critical = age >= CRIT_START
        if critical:
            age -= CRIT_START
        forming = .015 < age < HIT
        self.core.set_is_temporarily_hidden_in_editor(not forming)
        self.halo.set_is_temporarily_hidden_in_editor(not forming)
        flying = CAST < age < HIT
        self.tail.set_is_temporarily_hidden_in_editor(not flying)
        if forming:
            travel = max(0., (age - CAST) / (HIT - CAST))
            origin = self.start + (self.target - self.start) * travel
            size = .12 * min(1., (age / CAST) ** .65)
            self.core.set_actor_location(origin, False, False)
            self.core.set_actor_scale3d(u.Vector(size * (1 + .35 * travel), size, size))
            self.halo.set_actor_location(origin, False, False)
            self.halo.set_actor_scale3d(u.Vector(size * 1.65, size * 1.33, size * 1.33))
            self.tail.set_actor_location(origin - u.Vector(4, 0, 0), False, False)
            self.tail.set_actor_scale3d(u.Vector(.064, .064, .29 * min(1., travel * 5)))

        elapsed = age - HIT
        self.flash.set_is_temporarily_hidden_in_editor(not 0 <= elapsed < .07)
        if 0 <= elapsed < .07:
            size = .16 * (1 - elapsed / .07)
            self.flash.set_actor_scale3d(u.Vector(size * .56, size, size))
        self.wave.set_is_temporarily_hidden_in_editor(not 0 <= elapsed < .15)
        if 0 <= elapsed < .15:
            progress = elapsed / .15
            radius = (.15 + .46 * progress) * (1.60 if critical else 1)
            self.wave.set_actor_scale3d(u.Vector(.065 + .045 * progress, radius, radius))
            color = self.wave_color
            fade = (1 - progress) ** 2
            self.wave_tint.set_vector_parameter_value("HotColor", u.LinearColor(color.r * fade, color.g * fade,
                                                                               color.b * fade, 1))
        for spark, velocity, length in self.sparks:
            bursting = 0 <= elapsed < .24
            spark.set_is_temporarily_hidden_in_editor(not bursting)
            if bursting:
                fade = 1 - elapsed / .24
                spark.set_actor_location(self.target + velocity * elapsed, False, False)
                spark.set_actor_scale3d(u.Vector(.038 * length * fade, .023 * fade, .023 * fade))
