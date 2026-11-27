"""Editor preview for Windschlitzer (221). Only the crescent marks the hit."""

import math
from random import Random

import unreal as u

from HealerIceReviewMaterials import connect, expression, material, output


CAST = .20
FLIGHT_SPEED_CM_PER_SECOND = 800.
CAST_WIND_LINGER = .08
AFTER_HIT = .34
WIND_TEXTURE = "/Game/MegaMagicVFXBundle/VFX/MagicShieldsVFX/Essentials/Textures/T_Wind"
DIRECTORY = "/Game/Combat/Previews/LocalDruidMaterials"


def wind_material(texture):
    target, new = material("M_WindSlasher_CompactCrescent", u.BlendMode.BLEND_TRANSLUCENT, DIRECTORY)
    if not new:
        return target
    target.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    target.set_editor_property("two_sided", True)
    inputs = {
        "UV": expression(target, u.MaterialExpressionTextureCoordinate, -650, 0),
        "WindTex": expression(target, u.MaterialExpressionTextureObject, -650, 105, texture=texture),
    }
    for index, name in enumerate(("Mode", "Phase", "Visibility", "Wrap"), 2):
        inputs[name] = expression(target, u.MaterialExpressionScalarParameter, -650, 105 * index,
                                  parameter_name=name)
    shape = expression(target, u.MaterialExpressionCustom, -225, 0,
                       output_type=u.CustomMaterialOutputType.CMOT_FLOAT4, code="""
float2 p = UV * 2. - 1.;
float wind = Texture2DSample(WindTex, WindTexSampler, frac(UV * float2(1.35,1.) + float2(-Phase, .17))).r;
float grain = .48 + .52 * wind;
if (Mode < .5) {
    float y = p.y / .89;
    float edge = -.34 + 1.06 * y*y;
    float bevel = (.24 - .17*y*y) * saturate(1. - abs(y));
    float cut = -p.x - edge;
    float shape = (1. - smoothstep(-.055,.027,cut)) * smoothstep(-bevel-.036,-bevel,cut);
    float tip = 1. - smoothstep(.80,1.01,abs(y));
    float crest = 1. - smoothstep(.005,.045,abs(cut));
    float inner = exp(-48.*abs(cut+bevel*.68)) * .22;
    float3 color = lerp(float3(.20,.63,.65), float3(.90,1.24,1.32), saturate(crest+inner));
    return float4(color, saturate((shape*grain*.81 + crest*.46)*tip) * Visibility);
}
if (Mode < 1.5) {
    float ripple = .16*sin(p.x*4.6 - Phase*4.8) + .055*sin(p.x*9.1 + Phase*3.2);
    float curveDistance = p.y - (-.15 + .40*p.x*p.x + ripple);
    float spread = .21 + .055*sin(p.x*3. + Phase*3.7);
    float softFlow = exp(-abs(curveDistance)/spread)*.64;
    float filaments = exp(-15.*abs(curveDistance-spread*.72))*.24
                    + exp(-19.*abs(curveDistance+spread*.9))*.12;
    float envelope = smoothstep(0., .44, 1. - abs(p.x)) * smoothstep(0., .26, 1. - abs(p.y));
    return float4(.53,.98,.82,(softFlow+filaments)*envelope*grain*Visibility);
}
if (Mode < 2.5) {
    float y = (p.y + .9) / 1.8;
    float vein = .13*sin(y*3.14);
    float x = p.x - vein;
    float width = .66 * pow(saturate(sin(saturate(y)*3.14159)), .92);
    float contour = (1. - smoothstep(width-.05,width+.05,abs(x))) * step(0.,y) * step(y,1.);
    float ribs = exp(-42.*abs(x)) + .28 * pow(saturate(cos(y*43. - abs(x)*13.)), 5.);
    float3 tint = lerp(float3(.06,.19,.025), float3(.41,.56,.12), saturate(.40+.42*x+.38*ribs));
    return float4(tint, contour * Visibility);
}
if (Mode > 3.5) {
    float front = .935 - .367*p.y*p.y;
    float surfaceDistance = (UV.x - front + .012) / .056;
    float frontEnvelope = 1. - smoothstep(.62,.82,abs(p.y));
    float air = .48 * exp(-surfaceDistance*surfaceDistance) * frontEnvelope * Wrap;
    for (int band = 0; band < 2; ++band) {
        float side = band == 0 ? -1. : 1.;
        float distanceBack = (.825 - UV.x) / .77;
        float trail = saturate(distanceBack);
        float sway = sin(trail*9.8 - Phase*6. + band*1.9)*.085*trail;
        float merge = smoothstep(.24,.88,trail);
        float center = side*lerp(.55,.37,merge) + sway*(1. - .55*merge);
        float width = lerp(.19,.032,trail);
        float section = (p.y - center) / width;
        float fold = exp(-9.*abs(section - .28*sin(trail*8. - Phase*5. + band)));
        float taper = smoothstep(-.075,.065,distanceBack) * (1. - smoothstep(.69,1.,distanceBack));
        air += (.43*exp(-1.65*section*section) + .095*fold)*taper;

        // Two wider, almost straight streams fill the space inside the outer contour.
        float innerBack = (.91 - UV.x) / (.69 - .055*band);
        float innerTrail = saturate(innerBack);
        float innerCenter = side*lerp(.21,.355,smoothstep(.26,.88,innerTrail))
                          + .040*sin(innerTrail*6.5 - Phase*5.1 + band*2.6)*innerTrail;
        float innerWidth = lerp(.174,.096,innerTrail);
        float inner = (p.y - innerCenter) / innerWidth;
        float innerTaper = smoothstep(-.075,.16,innerBack) * (1. - smoothstep(.60,1.,innerBack));
        air += .33 * exp(-1.55*inner*inner) * innerTaper;
    }
    float boundsFade = (1. - smoothstep(.95,1.,UV.x)) * (1. - smoothstep(.88,1.,abs(p.y)));
    return float4(.56,.90,1.04,saturate(air*(.63+.37*wind))*Visibility*boundsFade);
}
float diagonal = p.x - .42*p.y;
float stroke = exp(-22.*abs(diagonal)) * pow(saturate(1.-abs(p.y)), .7);
float splinter = exp(-27.*abs(diagonal+.22))*saturate(1.-length(p*float2(.6,1.4)));
return float4(.91,1.23,1.04,saturate(stroke+.39*splinter)*Visibility);
""")
    pins = []
    for name in inputs:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    shape.set_editor_property("inputs", pins)
    for name, node in inputs.items():
        connect(node, shape, name)
    rgb = expression(target, u.MaterialExpressionComponentMask, 120, 0, r=True, g=True, b=True, a=False)
    opacity = expression(target, u.MaterialExpressionComponentMask, 120, 110, r=False, g=False, b=False, a=True)
    connect(shape, rgb, "")
    connect(shape, opacity, "")
    output(rgb, u.MaterialProperty.MP_EMISSIVE_COLOR)
    output(opacity, u.MaterialProperty.MP_OPACITY)
    u.MaterialEditingLibrary.recompile_material(target)
    return target


class WindSlasherPreview:
    def __init__(self, actors, origin, editor, texture):
        self.editor = editor
        self.caster = origin + u.Vector(188, 26, 0)
        self.target = origin + u.Vector(-181, 26, 0)
        self.start = self.caster + u.Vector(-49, 0, 112)
        self.end = self.target + u.Vector(14, 0, 112)
        path = self.end - self.start
        self.flight_seconds = path.length() / FLIGHT_SPEED_CM_PER_SECOND
        self.hit = CAST + self.flight_seconds
        self.finish = self.hit + AFTER_HIT
        self.direction = path * (1. / path.length())
        self.plane = u.load_asset("/Engine/BasicShapes/Plane")
        self.surface = wind_material(texture)
        subject = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
        for name, position, yaw in (("Caster", self.caster, 180), ("Ziel", self.target, 0)):
            model = actors.spawn_actor_from_class(u.SkeletalMeshActor, position)
            model.set_actor_label(f"Windschlitzer – {name}")
            model.set_actor_rotation(u.Rotator(yaw=yaw), False)
            model.skeletal_mesh_component.set_skeletal_mesh_asset(subject)
            model.skeletal_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)

        self.blade = self.card(actors, "Sichel", 0, 3)
        self.cast_wind = [self.card(actors, "Sammelwind", 1, 0) for _ in range(5)]
        self.wake = self.card(actors, "Windbänder an der Sichel", 4, 0)
        self.impact = self.card(actors, "Sichelkontakt", 3, 4)
        rng = Random(221)
        self.leaves = [(self.card(actors, "Blatt", 2, 1), rng.uniform(0., math.tau), rng.uniform(.74, 1.22))
                       for _ in range(13)]

    def card(self, actors, name, mode, order):
        actor = actors.spawn_actor_from_class(u.StaticMeshActor, self.start)
        actor.set_actor_label(f"Windschlitzer – {name}")
        component = actor.static_mesh_component
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_static_mesh(self.plane)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        component.set_editor_property("translucency_sort_priority", order)
        tint = component.create_dynamic_material_instance(0, self.surface)
        tint.set_scalar_parameter_value("Mode", mode)
        actor.set_is_temporarily_hidden_in_editor(True)
        return actor, tint

    def place(self, card, position, width, height, opacity, age, axis=None):
        actor, tint = card
        actor.set_is_temporarily_hidden_in_editor(opacity <= .005)
        if opacity <= .005:
            return
        actor.set_actor_location(position, False, False)
        actor.set_actor_rotation(u.MathLibrary.make_rot_from_zx(self.view - position, axis or self.direction), False)
        actor.set_actor_scale3d(u.Vector(width / 100., height / 100., 1.))
        tint.set_scalar_parameter_value("Phase", age)
        tint.set_scalar_parameter_value("Visibility", opacity)

    def update(self, age):
        self.view, _ = self.editor.get_level_viewport_camera_info()
        cast = min(age / CAST, 1.)
        flight_age = age - CAST
        velocity = self.direction * FLIGHT_SPEED_CM_PER_SECOND
        position = self.start + velocity * max(0., min(flight_age, self.flight_seconds))
        released = max(0., min(1., flight_age / .07))
        blade_opacity = min(1., .38 + released) if CAST <= age < self.hit else 0.
        self.place(self.blade, position, 44, 74 * (.8 + .2 * released), blade_opacity, age)
        cast_wind_opacity = .76 * cast * max(0., 1. - max(0., flight_age) / CAST_WIND_LINGER)
        for index, card in enumerate(self.cast_wind):
            angle = index * math.tau / len(self.cast_wind) + min(age, CAST + CAST_WIND_LINGER) * 3.5
            radius = 71 - 24*cast
            offset = u.Vector(radius*math.cos(angle), radius*math.sin(angle), 30+82*cast+index*10)
            axis = u.Vector(-math.sin(angle), math.cos(angle), .12)
            self.place(card, self.caster + offset, 85, 32, cast_wind_opacity, age+index, axis)

        tail = max(0., min((self.finish - age) / AFTER_HIT, 1.))
        wake_front = self.start + velocity * max(0., flight_age)
        wake_center = wake_front - self.direction * 56.
        self.wake[1].set_scalar_parameter_value("Wrap", max(0., 1. - max(0., age - self.hit) / .12))
        self.place(self.wake, wake_center, 146, 100, .85 * tail * released, age)

        for index, (card, angle, size) in enumerate(self.leaves):
            turn = angle + 5*age
            drift = (index % 5 - 2) * 16
            radius = 90 - cast*40
            leaf = self.caster + u.Vector(math.cos(turn)*radius, math.sin(turn)*radius, 11+cast*85+index*5)
            opacity = min(1., cast * 2.6)
            if index % 4 == 0 and age >= CAST:
                travel = max(0., flight_age - .03 - (index // 4) * .034)
                flying = self.start + velocity * travel + u.Vector(
                    0, math.sin(turn)*33+drift, math.cos(turn)*39+drift/2)
                leaf += (flying - leaf) * released
                opacity *= tail
            elif age >= CAST:
                leaf.z += (age - CAST) * 45
                opacity *= max(0., 1. - (age - CAST) / .17)
            axis = u.Vector(math.cos(turn), math.sin(turn), .52+math.sin(turn*2)*.35)
            self.place(card, leaf, size*8, size*14, opacity, age, axis)

        contact = (age - self.hit) / .12
        self.place(self.impact, self.end, 42, 76, max(0., 1.-contact) if contact >= 0. else 0., age)
