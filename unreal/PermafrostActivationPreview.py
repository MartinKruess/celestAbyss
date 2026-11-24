"""Preview a short fall of Permafrost snowflakes around the caster."""

import unreal as u

from HealerIceReviewMaterials import connect, expression, material


FADE_START = .36
MATERIAL_FINISH = .55
FLAKE_LIFETIME = .54
GRAVITY = 490.  # Half of Unreal's default gravity, in cm/s².
FLAKE_CM = 5.
PLANE_CM = 36.
ASSET_DIR = "/Game/Combat/VFX/HealerIce"
ASSET_NAME = "M_PermafrostActivationSnowflake"
FLAKES = (
    (.00, (-17, -35, 209), -11),
    (.05, (10, -47, 215), 9),
    (.10, (-7, -26, 222), 4),
    (.13, (25, -36, 208), 11),
    (.17, (-30, -46, 206), -8),
    (.22, (1, -55, 202), -3),
)
FINISH = FLAKES[-1][0] + FLAKE_LIFETIME


def activation_material():
    target, created = material(ASSET_NAME, u.BlendMode.BLEND_TRANSLUCENT, ASSET_DIR)
    if not created:
        return target
    uv = expression(target, u.MaterialExpressionTextureCoordinate, -520, 0)
    age = expression(target, u.MaterialExpressionScalarParameter, -520, 175,
                     parameter_name="ActivationAge", default_value=-1.)
    shape = expression(target, u.MaterialExpressionCustom, -195, 0,
                       output_type=u.CustomMaterialOutputType.CMOT_FLOAT4, code=f"""
float growth = smoothstep(0., .34, Age);
float diameter = lerp(4., 30., growth);
float2 p = (UV - .5) * (2. * {PLANE_CM} / diameter);
float radius = length(p);
float angle = atan2(p.x, p.y + 1.e-6);
float folded = angle - round(angle * .95492966) * 1.04719755;
float2 q = float2(abs(sin(folded)) * radius, cos(folded) * radius);
float stem = length(q - float2(0., clamp(q.y, .12, .956))) - .044;
float2 lower = q - float2(0., .43);
float2 upper = q - float2(0., .69);
float2 branch = float2(.65, .76);
float tines = min(length(lower - branch * clamp(dot(lower, branch), 0., .266)),
                  length(upper - branch * clamp(dot(upper, branch), 0., .179))) - .033;
float core = max(q.y, abs(p.x) * .866 + abs(p.y) * .5) - .18;
float ink = min(min(stem, tines), core);
float aa = max(fwidth(ink), .002);
float flake = 1. - smoothstep(-aa, aa, ink);
float frost = 1. - smoothstep(-aa, .105, ink);
float flash = 1. - smoothstep(.01, .18, abs(Age - .32));
float fade = step(0., Age) * (1. - smoothstep({FADE_START}, {MATERIAL_FINISH}, Age));
float3 blue = float3(.095, .49, .91);
float3 white = float3(.65, .91, 1.);
float fine = 1. - smoothstep(.007, .024, abs(q.x - .025));
float3 tint = lerp(blue, white, flake * (.58 + .42 * fine));
return float4(tint * (1.10 + flash * .72), saturate(flake + frost * (.16 + flash * .17)) * fade);
""")
    inputs = []
    for name in ("UV", "Age"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        inputs.append(pin)
    shape.set_editor_property("inputs", inputs)
    connect(uv, shape, "UV")
    connect(age, shape, "Age")
    tint = expression(target, u.MaterialExpressionComponentMask, 115, 0, r=True, g=True, b=True, a=False)
    opacity = expression(target, u.MaterialExpressionComponentMask, 115, 145, r=False, g=False, b=False, a=True)
    connect(shape, tint, "")
    connect(shape, opacity, "")
    edit = u.MaterialEditingLibrary
    assert edit.connect_material_property(tint, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert edit.connect_material_property(opacity, "", u.MaterialProperty.MP_OPACITY)
    target.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    target.set_editor_property("two_sided", True)
    assert u.EditorAssetLibrary.save_loaded_asset(target)
    return target


class PermafrostActivationPreview:
    def __init__(self, actors, origin):
        body = actors.spawn_actor_from_class(u.SkeletalMeshActor, origin, u.Rotator(yaw=-161))
        body.set_actor_label("Permafrost – Zaubernde")
        component = body.skeletal_mesh_component
        component.set_skeletal_mesh_asset(u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"))
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        idle = u.load_asset("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle")
        component.override_animation_data(idle, True, False, 0, 1)
        u.CelestBreathingEditorLibrary.preview_animation_pose(component, idle, .55)
        center, extent = body.get_actor_bounds(False)
        body.set_actor_location(origin + (origin - center) + u.Vector(0, 0, extent.z), False, False)

        plane_mesh = u.load_asset("/Engine/BasicShapes/Plane")
        parent_material = activation_material()
        scale = PLANE_CM * (FLAKE_CM / 30.) / 100.
        self.flakes = []
        for index, (delay, offset, drift) in enumerate(FLAKES, start=1):
            anchor = body.get_actor_location() + u.Vector(*offset)
            symbol = actors.spawn_actor_from_class(u.StaticMeshActor, anchor)
            symbol.set_actor_label(f"Permafrost – Schneeflocke {index}")
            symbol.set_actor_scale3d(u.Vector(scale, scale, 1))
            plane = symbol.static_mesh_component
            plane.set_mobility(u.ComponentMobility.MOVABLE)
            plane.set_static_mesh(plane_mesh)
            plane.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            plane.set_cast_shadow(False)
            effect = u.MaterialLibrary.create_dynamic_material_instance(symbol, parent_material)
            plane.set_material(0, effect)
            self.flakes.append((symbol, effect, delay, anchor, drift))

    def update(self, age):
        for symbol, effect, delay, anchor, drift in self.flakes:
            fall_age = age - delay
            visible = 0 <= fall_age < FLAKE_LIFETIME
            symbol.set_is_temporarily_hidden_in_editor(not visible)
            if not visible:
                continue
            fall_distance = 9. * fall_age + .5 * GRAVITY * fall_age ** 2
            symbol.set_actor_location(anchor + u.Vector(drift * fall_age, 0, -fall_distance), False, False)
            symbol.set_actor_rotation(u.Rotator(pitch=drift * (4. + fall_age * 3.), roll=90), False)
            # Use the already fully open part of the material so falling flakes keep a fixed size.
            fade = max(0., (fall_age - .29) / (FLAKE_LIFETIME - .29))
            effect.set_scalar_parameter_value("ActivationAge", FADE_START + (MATERIAL_FINISH - FADE_START) * fade)
