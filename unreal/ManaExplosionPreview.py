"""Editor study for Manaexplosion (219), from mana discharge to an elevated ring burst."""

import math
from random import Random

import unreal as u

from HealerIceReviewMaterials import EDIT, connect, expression, output


def mana_surface(target=None):
    material = target if target is not None else u.new_object(u.Material)
    material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property("two_sided", True)
    material.set_editor_property("used_with_instanced_static_meshes", True)
    nodes = {"UV": expression(material, u.MaterialExpressionTextureCoordinate, -600, -100)}
    for index, name in enumerate(("Mode", "Phase", "Visibility"), 1):
        nodes[name] = expression(material, u.MaterialExpressionScalarParameter, -600, index * 100,
                                 parameter_name=name)
    shape = expression(material, u.MaterialExpressionCustom, -210, 0,
                       output_type=u.CustomMaterialOutputType.CMOT_FLOAT4, code="""
if (Mode < .5) {
    float3 mana = lerp(float3(.028,.057,.46), float3(.26,.061,.70), Phase);
    return float4(mana, Visibility);
}
float2 p = UV * 2. - 1.;
float radius = length(p);
if (Mode > 1.5 && Mode < 2.5) {
    float core = exp(-dot(p,p)*7.) * (1.-smoothstep(.65,1.,radius));
    return float4(1.18,.32,1.90,core*Visibility);
}
float angle = atan2(p.y,p.x);
float edge = radius - (.71 + .013*sin(8.*angle + Phase*5.) + .009*cos(17.*angle - Phase*8.));
float grain = .65 + .21*sin(12.*angle + Phase*9.) + .14*cos(29.*angle - Phase*7.);
float band = .66*exp(-330.*edge*edge) * grain;
float crest = exp(-2300.*(edge-.035)*(edge-.035));
float inner = exp(-1600.*(edge+.068)*(edge+.068)) * (.31 + .24*cos(angle*11.));
float outerFade = 1. - smoothstep(.91,1.,radius);
if (Mode > 2.5) {
    return float4(.042,.095,.62,(band*.52 + inner*.25)*outerFade*Visibility);
}
float3 color = lerp(float3(.039,.093,.53), float3(.65,.19,1.34), saturate(crest + inner));
return float4(color, saturate(band + crest*.78 + inner) * outerFade * Visibility);
""")
    pins = []
    for name in nodes:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    shape.set_editor_property("inputs", pins)
    for name, node in nodes.items():
        connect(node, shape, name)
    rgb = expression(material, u.MaterialExpressionComponentMask, 70, 0, r=True, g=True, b=True, a=False)
    alpha = expression(material, u.MaterialExpressionComponentMask, 70, 125, r=False, g=False, b=False, a=True)
    connect(shape, rgb, "")
    connect(shape, alpha, "")
    output(rgb, u.MaterialProperty.MP_EMISSIVE_COLOR)
    output(alpha, u.MaterialProperty.MP_OPACITY)
    EDIT.recompile_material(material)
    return material


class ManaExplosionPreview:
    BURST_SECONDS = .62
    HIP_HEIGHT = 92.
    DISPLAY_RADIUS = 235.

    def __init__(self, actors, editor, origin, skill):
        self.editor = editor
        self.origin = origin
        self.hips = origin + u.Vector(0, 0, self.HIP_HEIGHT)
        self.cast = skill["castTimeSeconds"]
        self.finish = self.cast + self.BURST_SECONDS
        self.surface = mana_surface()
        mannequin = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
        plane = u.load_asset("/Engine/BasicShapes/Plane")
        sphere = u.load_asset("/Engine/BasicShapes/Sphere")
        assert mannequin and plane and sphere
        subject = actors.spawn_actor_from_class(u.SkeletalMeshActor, origin)
        subject.set_actor_label("Manaexplosion – Druide")
        subject.set_actor_rotation(u.Rotator(yaw=-100.), False)
        subject.skeletal_mesh_component.set_skeletal_mesh_asset(mannequin)
        subject.skeletal_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        self.rings = [self.card(actors, plane, "Saturnring", 1.) for _ in range(3)]
        self.flash = self.card(actors, plane, "Ausbruch", 2.)
        self.gather = self.card(actors, plane, "Mana auf Hüfthöhe", 3.)

        self.particles = actors.spawn_actor_from_class(u.Actor, self.hips)
        self.particles.set_actor_label("Manaexplosion – Manapartikel")
        subsystem = u.get_engine_subsystem(u.SubobjectDataSubsystem)
        parent = subsystem.k2_gather_subobject_data_for_instance(self.particles)[0]
        subsystem.add_new_subobject(u.AddNewSubobjectParams(parent_handle=parent,
                                                           new_class=u.InstancedStaticMeshComponent))
        self.sparks = self.particles.get_components_by_class(u.InstancedStaticMeshComponent)[0]
        self.sparks.set_mobility(u.ComponentMobility.MOVABLE)
        self.sparks.set_static_mesh(sphere)
        self.sparks.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        self.sparks.set_cast_shadow(False)
        self.spark_tint = u.MaterialLibrary.create_dynamic_material_instance(self.particles, self.surface)
        self.sparks.set_material(0, self.spark_tint)
        rng = Random(219)
        self.seeds = self.particle_seeds(rng, 54, (-42., 55.), start_radius=15., travel=.44, vertical_lag=0.)
        self.seeds += self.particle_seeds(rng, 54, (45., 66.), start_radius=24., travel=.66, vertical_lag=.75)
        self.seeds += self.particle_seeds(rng, 32, (-47., -23.), start_radius=22., travel=.59, vertical_lag=.65)
        self.sparks.add_instances([u.Transform()] * len(self.seeds), False, True)

    def particle_seeds(self, rng, count, height_range, start_radius, travel, vertical_lag):
        return [(rng.uniform(0., .85) * self.cast, rng.uniform(0., math.tau),
                 rng.uniform(*height_range), rng.uniform(60., 105.), rng.uniform(1.15, 2.65),
                 rng.uniform(-.9, 1.2), start_radius, travel, vertical_lag) for _ in range(count)]

    def card(self, actors, mesh, name, mode):
        actor = actors.spawn_actor_from_class(u.StaticMeshActor, self.hips)
        actor.set_actor_label(f"Manaexplosion – {name}")
        component = actor.static_mesh_component
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_static_mesh(mesh)
        component.set_cast_shadow(False)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        material = component.create_dynamic_material_instance(0, self.surface)
        material.set_scalar_parameter_value("Mode", mode)
        return actor, material

    def update(self, age):
        casting = age < self.cast
        burst_age = age - self.cast
        burst = max(0., min(burst_age / self.BURST_SECONDS, 1.))
        outward = 1. - (1. - burst) ** 2.15
        self.particles.set_is_temporarily_hidden_in_editor(age >= self.finish)
        if age < self.finish:
            self.update_particles(age, burst, outward)

        gather, tint = self.gather
        gathering = casting and age >= self.cast * .62
        gather.set_is_temporarily_hidden_in_editor(not gathering)
        if gathering:
            progress = (age / self.cast - .62) / .38
            scale = (69. + progress * 11.) / 35.5
            gather.set_actor_scale3d(u.Vector(scale, scale, scale))
            gather.set_actor_rotation(u.Rotator(roll=4., yaw=age * 65.), False)
            tint.set_scalar_parameter_value("Phase", age * .65)
            tint.set_scalar_parameter_value("Visibility", .52 * progress)

        for index, (ring, material) in enumerate(self.rings):
            ring_age = burst_age - index * .041
            active = 0. <= ring_age < self.BURST_SECONDS - index * .041
            ring.set_is_temporarily_hidden_in_editor(not active)
            if not active:
                continue
            progress = ring_age / self.BURST_SECONDS
            radius = 68. + (self.DISPLAY_RADIUS - 68.) * (1. - (1. - progress) ** 2.15)
            radius *= 1. - index * .14
            ring.set_actor_location(self.hips + u.Vector(0, 0, (index - 1) * 8.), False, False)
            ring.set_actor_rotation(u.Rotator(pitch=(5., -6., 11.)[index], yaw=-16. + index * 13.,
                                               roll=(-7., 2., 6.)[index]), False)
            scale = radius / 35.5
            ring.set_actor_scale3d(u.Vector(scale, scale, scale))
            material.set_scalar_parameter_value("Visibility", (.95 - index * .18) * (1. - progress) ** 1.53)
            material.set_scalar_parameter_value("Phase", progress + index * .79)

        flash, tint = self.flash
        flash_visible = not casting and burst_age < .19
        flash.set_is_temporarily_hidden_in_editor(not flash_visible)
        if flash_visible:
            camera, _ = self.editor.get_level_viewport_camera_info()
            flash.set_actor_rotation(u.MathLibrary.make_rot_from_zx(camera - self.hips, u.Vector(0, 0, 1)), False)
            scale = 1.20 + 3.4 * burst_age
            flash.set_actor_scale3d(u.Vector(scale, scale, scale))
            tint.set_scalar_parameter_value("Visibility", .86 * (1. - burst_age / .19) ** 1.45)

    def update_particles(self, age, burst, outward):
        transforms = []
        cast_age = min(age, self.cast)
        for delay, angle, height, outer_radius, size, lift, start_radius, travel, vertical_lag in self.seeds:
            progress = min(max((cast_age - delay) / min(travel, self.cast - delay), 0.), 1.)
            curve = progress * progress * (3. - 2. * progress)
            radius = start_radius + (outer_radius - start_radius) * curve + (self.DISPLAY_RADIUS - outer_radius) * outward
            heading = angle + 1.6 * progress + .9 * min(max(0., cast_age - delay - .32), .6) + .27 * outward
            height_progress = curve * (1. - vertical_lag + vertical_lag * curve)
            z = height * (1. - height_progress) + lift * (7. + outward * 31.)
            size = .01 * size * min(progress * 5., 1.) * (1. - burst) ** 1.2
            transforms.append(u.Transform(
                location=self.hips + u.Vector(radius * math.cos(heading), radius * math.sin(heading), z),
                scale=u.Vector(size * (1. + .8 * (1. - curve) + 2.5 * outward), size, size),
                rotation=u.Rotator(yaw=math.degrees(heading)),
            ))
        self.spark_tint.set_scalar_parameter_value("Visibility", .86 * (1. - burst))
        self.spark_tint.set_scalar_parameter_value("Phase", min(.28, burst * 2.5))
        assert self.sparks.batch_update_instances_transforms(0, transforms, True, True, True)
