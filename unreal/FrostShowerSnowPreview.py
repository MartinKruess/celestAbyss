"""Show windblown snow throughout the Frost Shower field in the Unreal editor."""

from math import sin, sqrt
from random import Random

import unreal as u

from FrostShowerFieldPreview import ASSET_DIR, RADIUS_CM
from HealerIceReviewMaterials import connect, expression, material


HEIGHT_CM = 400.
FLAKE_COUNT = 470
GUST_COUNT = 24


def snow_material():
    target, created = material("M_FrostShowerSnow", u.BlendMode.BLEND_TRANSLUCENT, ASSET_DIR)
    if not created:
        return target
    uv = expression(target, u.MaterialExpressionTextureCoordinate, -490, 0)
    weight = expression(target, u.MaterialExpressionScalarParameter, -490, 140,
                        parameter_name="SnowOpacity", default_value=.72)
    profile = expression(target, u.MaterialExpressionCustom, -200, 0,
                         output_type=u.CustomMaterialOutputType.CMOT_FLOAT1, code="""
float2 q = UV * 2. - 1.;
q.y += .16 * q.x * q.x;
float form = q.x * q.x + q.y * q.y * (1. + .9 * q.x);
return pow(1. - smoothstep(.035, 1., form), 1.5) * Weight;
""")
    inputs = []
    for name in ("UV", "Weight"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        inputs.append(pin)
    profile.set_editor_property("inputs", inputs)
    connect(uv, profile, "UV")
    connect(weight, profile, "Weight")
    tint = expression(target, u.MaterialExpressionConstant3Vector, -130, -165,
                      constant=u.LinearColor(.67, .84, .93, 1.))
    edit = u.MaterialEditingLibrary
    assert edit.connect_material_property(tint, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert edit.connect_material_property(profile, "", u.MaterialProperty.MP_OPACITY)
    target.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    target.set_editor_property("two_sided", True)
    edit.set_base_material_usage(target, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    assert u.EditorAssetLibrary.save_loaded_asset(target)
    return target


class FrostShowerSnowPreview:
    def __init__(self, actors, origin, editor, display_scale=1.):
        self.origin = origin
        self.editor = editor
        self.display_scale = display_scale
        owner = actors.spawn_actor_from_class(u.Actor, origin)
        owner.set_actor_label("Frostschauer – Schneetreiben")
        subsystem = u.get_engine_subsystem(u.SubobjectDataSubsystem)
        parent = subsystem.k2_gather_subobject_data_for_instance(owner)[0]
        parent_material = snow_material()
        mesh = u.load_asset("/Engine/BasicShapes/Plane")
        rng = Random(239)
        self.layers = []
        for full_count, opacity, drifting_frost in ((FLAKE_COUNT, .64, False), (GUST_COUNT, .075, True)):
            count = max(1, round(full_count * display_scale))
            previous = set(owner.get_components_by_class(u.InstancedStaticMeshComponent))
            params = u.AddNewSubobjectParams(parent_handle=parent, new_class=u.InstancedStaticMeshComponent)
            subsystem.add_new_subobject(params)
            layer = next(c for c in owner.get_components_by_class(u.InstancedStaticMeshComponent) if c not in previous)
            layer.set_mobility(u.ComponentMobility.MOVABLE)
            layer.set_static_mesh(mesh)
            layer.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            layer.set_cast_shadow(False)
            instance = u.MaterialLibrary.create_dynamic_material_instance(owner, parent_material)
            instance.set_scalar_parameter_value("SnowOpacity", opacity)
            layer.set_material(0, instance)
            layer.add_instances([u.Transform()] * count, False, True)
            assert layer.get_instance_count() == count
            particles = [(rng.uniform(-.985, .985), rng.random(), rng.random(), rng.uniform(.72, 1.32),
                          .55 + .82 * rng.random() ** 2) for _ in range(count)]
            self.layers.append((layer, particles, drifting_frost))

    def update(self, age):
        camera, _ = self.editor.get_level_viewport_camera_info()
        for layer, particles, drifting_frost in self.layers:
            transforms = []
            for lane, across, fall, speed, size in particles:
                y = lane * RADIUS_CM * .97 + 12. * sin(age * 2.6 + across * 15.)
                span = sqrt(RADIUS_CM ** 2 - y ** 2)
                progress = (across + age * speed * 425. / (2. * span)) % 1.
                x = (2. * progress - 1.) * span
                across_fade = min(progress * 12., (1. - progress) * 12., 1.)
                if drifting_frost:
                    z = 22. + 45. * fall + 7. * sin(age * 1.8 + fall * 20.)
                    width, height = 135., 23.
                    direction = u.Vector(1, .14, .012)
                    fade = across_fade
                else:
                    falling = (fall + age * speed * .33) % 1.
                    z = HEIGHT_CM * (1. - falling)
                    fade = min(across_fade, falling * 14., (1. - falling) * 14.)
                    width, height = 9. + 10. * fall ** 2, 4.4 - 1.2 * fall
                    direction = u.Vector(1, .13 * sin(across * 21. + age * 2.), -.31 - .28 * fall)
                position = self.origin + u.Vector(x, y, z) * self.display_scale
                rotation = u.MathLibrary.make_rot_from_zx(camera - position, direction)
                scale = size * fade * self.display_scale / 100.
                transforms.append(u.Transform(location=position, rotation=rotation, scale=u.Vector(width * scale, height * scale, 1)))
            assert layer.batch_update_instances_transforms(0, transforms, True, True, True)
