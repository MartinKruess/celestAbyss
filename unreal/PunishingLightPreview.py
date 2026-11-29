"""Editor-only descending ray and single ground flash for Strafendes Licht."""

import unreal as u


RAY_LENGTH_CM = 155.
RAY_START_HEIGHT_CM = 280.
RAY_DESCENT_SECONDS = .16
LIGHT_LEAD_SECONDS = .04
LIGHT_PEAK_AFTER_HIT = .04
AFTERGLOW_SECONDS = .27
HALO_MATERIAL = "/Game/Combat/Healing/Drafts/M_HealingFog_Draft"
RAY_MATERIAL = "/Game/Combat/Projectiles/Arrow/SkillEffects/M_ArrowFilament"


def ease(value):
    t = max(0., min(1., value))
    return t * t * (3. - 2. * t)


class PunishingLightPreview:
    def __init__(self, actors, editor, origin, skill):
        self.editor = editor
        self.cast = skill["castTimeSeconds"]
        self.release = self.cast + skill["animationDurationSeconds"]
        self.hit = self.release + RAY_DESCENT_SECONDS
        self.light_on = self.hit - LIGHT_LEAD_SECONDS
        self.light_peak = self.hit + LIGHT_PEAK_AFTER_HIT
        self.finish = self.hit + AFTERGLOW_SECONDS
        caster = origin + u.Vector(-173, 31, 0)
        target = origin + u.Vector(70, 25, 0)
        yaw = u.MathLibrary.find_look_at_rotation(caster, target).yaw
        mannequin = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
        for name, at, facing in (("Wirker", caster, yaw), ("Ziel", target, yaw + 180)):
            actor = actors.spawn_actor_from_class(u.SkeletalMeshActor, at, u.Rotator(yaw=facing - 90))
            actor.set_actor_label(f"Strafendes Licht – {name}")
            actor.skeletal_mesh_component.set_skeletal_mesh_asset(mannequin)
            actor.skeletal_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        self.ground = target + u.Vector(-16, 0, 2)

        plane = u.load_asset("/Engine/BasicShapes/Plane.Plane")
        halo_material = u.load_asset(HALO_MATERIAL)
        core_mesh = u.load_asset("/Engine/BasicShapes/Cylinder.Cylinder")
        core_material = u.load_asset(RAY_MATERIAL)
        assert mannequin and plane and halo_material and core_mesh and core_material
        self.ray, self.ray_tint = self.mesh(actors, "Lichtstrahl", core_mesh, core_material)
        self.ray_tint.set_vector_parameter_value("Tint", u.LinearColor(3.8, 1.93, .52, 1.))
        self.ray_halo, self.ray_halo_tint = self.mesh(actors, "Strahlensaum", plane, halo_material)
        self.ray_halo_tint.set_vector_parameter_value("Tint", u.LinearColor(2.4, .92, .18, 1.))

        light = actors.spawn_actor_from_class(u.PointLight, self.ground + u.Vector(0, 0, 52))
        light.set_actor_label("Strafendes Licht – Aufpralllicht")
        self.lamp = light.get_component_by_class(u.PointLightComponent)
        self.lamp.set_mobility(u.ComponentMobility.MOVABLE)
        self.lamp.set_cast_shadows(False)
        self.lamp.set_attenuation_radius(230.)
        self.lamp.set_light_color(u.LinearColor(1., .64, .23, 1.))
        self.lamp.set_intensity(0.)
        self.lamp.set_visibility(False)

    def mesh(self, actors, name, mesh, material):
        actor = actors.spawn_actor_from_class(u.StaticMeshActor, self.ground)
        actor.set_actor_label(f"Strafendes Licht – {name}")
        part = actor.static_mesh_component
        part.set_static_mesh(mesh)
        part.set_mobility(u.ComponentMobility.MOVABLE)
        part.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        part.set_cast_shadow(False)
        tint = part.create_dynamic_material_instance(0, material)
        assert tint
        actor.set_is_temporarily_hidden_in_editor(True)
        return actor, tint

    def impact_light(self, age):
        rise = ease((age - self.light_on) / (self.light_peak - self.light_on))
        fall = 1. - ease((age - self.light_peak) / (self.finish - self.light_peak))
        return rise * fall

    def update(self, age):
        buildup = ease(age / self.cast)
        afterglow = 1. - ease((age - self.hit) / AFTERGLOW_SECONDS)
        pulse = self.impact_light(age)
        self.lamp.set_visibility(pulse > .001)
        self.lamp.set_intensity(9. * pulse)

        descent = ease((age - self.release) / RAY_DESCENT_SECONDS)
        bottom = RAY_START_HEIGHT_CM * (1. - descent)
        length = RAY_LENGTH_CM * (.62 + .38 * buildup)
        ray_center = self.ground + u.Vector(0, 0, bottom + length / 2)
        ray_opacity = (.27 * buildup + .71 * descent) * afterglow
        visible = ray_opacity > .001
        self.ray.set_is_temporarily_hidden_in_editor(not visible)
        self.ray_halo.set_is_temporarily_hidden_in_editor(not visible)
        if not visible:
            return
        self.ray.set_actor_location(ray_center, False, False)
        self.ray.set_actor_scale3d(u.Vector(.022, .022, length / 100))
        self.ray_tint.set_scalar_parameter_value("Opacity", ray_opacity)

        camera, _ = self.editor.get_level_viewport_camera_info()
        vertical = u.Vector(0, 0, 1)
        halo_side = u.MathLibrary.cross_vector_vector(camera - ray_center, vertical)
        halo_facing = u.MathLibrary.make_rot_from_xy(vertical, halo_side)
        self.ray_halo.set_actor_location(ray_center, False, False)
        self.ray_halo.set_actor_rotation(halo_facing, False)
        self.ray_halo.set_actor_scale3d(u.Vector(length / 90, .22, 1.))
        self.ray_halo_tint.set_scalar_parameter_value("Fade", ray_opacity * .66)
