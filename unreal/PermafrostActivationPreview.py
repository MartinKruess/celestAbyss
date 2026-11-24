"""Present the Permafrost activation material on a plane in front of a review character."""

import unreal as u

from HealerIceReviewMaterials import connect, expression, material


FINISH = .55
PLANE_CM = 36.
ASSET_DIR = "/Game/Combat/VFX/HealerIce"
ASSET_NAME = "M_PermafrostActivationSnowflake"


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
float fade = step(0., Age) * (1. - smoothstep(.36, {FINISH}, Age));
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

        anchor = body.get_actor_location() + u.Vector(0, -33, 133)
        self.symbol = actors.spawn_actor_from_class(u.StaticMeshActor, anchor, u.Rotator(roll=90))
        self.symbol.set_actor_label("Permafrost – Aktivierungskristall")
        self.symbol.set_actor_location(anchor, False, False)
        self.symbol.set_actor_rotation(u.Rotator(roll=90), False)
        self.symbol.set_actor_scale3d(u.Vector(PLANE_CM / 100, PLANE_CM / 100, 1))
        plane = self.symbol.static_mesh_component
        plane.set_static_mesh(u.load_asset("/Engine/BasicShapes/Plane"))
        plane.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        plane.set_cast_shadow(False)
        self.effect = u.MaterialLibrary.create_dynamic_material_instance(self.symbol, activation_material())
        plane.set_material(0, self.effect)

    def update(self, age):
        self.symbol.set_is_temporarily_hidden_in_editor(not 0 <= age < FINISH)
        self.effect.set_scalar_parameter_value("ActivationAge", age)
