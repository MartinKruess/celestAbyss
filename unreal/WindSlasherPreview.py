"""Editor preview for Windschlitzer (221). Only the crescent marks the hit."""

import math

import unreal as u

from HealerIceReviewMaterials import connect, expression, material, output


CAST = .20
FLIGHT_SPEED_CM_PER_SECOND = 800.
CAST_WIND_LINGER = .08
AFTER_HIT = .34
GROUND_END = .32
WIND_TEXTURE = "/Game/MegaMagicVFXBundle/VFX/MagicShieldsVFX/Essentials/Textures/T_Wind"
DIRECTORY = "/Game/Combat/Previews/LocalDruidMaterials"


def wind_material(texture):
    target, new = material("M_WindSlasher_GroundToShoulder", u.BlendMode.BLEND_TRANSLUCENT, DIRECTORY)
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
    float bend = .20*p.x*p.x + .12*sin(p.x*3. + Phase*9.);
    float span = p.y - bend;
    float ribbon = .56*exp(-5.*abs(span)) + .38*exp(-12.*abs(span-.12));
    float ends = smoothstep(0.,.42,1.-abs(p.x));
    return float4(.72,1.08,1.20,ribbon*ends*grain*Visibility);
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
if (Mode > 4.5) {
    float radius = length(p);
    float currentTurn = frac((atan2(-p.y,p.x) - .76) / 6.2831853);
    float reveal = smoothstep(0.,.045,currentTurn) * (1. - smoothstep(Phase-.065,Phase,currentTurn));
    float track = radius - (.73 + .035*sin(currentTurn*18. - Phase*6.));
    float stream = .52*exp(-abs(track)*18.) + .33*exp(-abs(track-.028)*43.);
    return float4(.72,1.08,1.20,stream*reveal*Visibility*grain);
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
        self.start = self.caster + u.Vector(-49, 0, 144)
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
        self.ground_wind = self.card(actors, "Windkreis am Boden", 5, 0)
        self.cast_wind = [self.card(actors, "Aufsteigender Wind", 1, 0) for _ in range(6)]
        self.wake = self.card(actors, "Windbänder an der Sichel", 4, 0)
        self.impact = self.card(actors, "Sichelkontakt", 3, 4)
        self.leaves = [self.card(actors, f"Blatt {index}", 2, 1) for index in range(1, 4)]
        self.ascent = [self.caster + u.Vector(*point) for point in
                       ((43, 15, 5), (44, 9, 48), (-39, -17, 86), (-51, -9, 132), (-49, 0, 144))]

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

    def place(self, card, position, width, height, opacity, age, axis=None, normal=None):
        actor, tint = card
        actor.set_is_temporarily_hidden_in_editor(opacity <= .005)
        if opacity <= .005:
            return
        actor.set_actor_location(position, False, False)
        actor.set_actor_rotation(u.MathLibrary.make_rot_from_zx(normal or self.view - position,
                                                               axis or self.direction), False)
        actor.set_actor_scale3d(u.Vector(width / 100., height / 100., 1.))
        tint.set_scalar_parameter_value("Phase", age)
        tint.set_scalar_parameter_value("Visibility", opacity)

    def cast_position(self, progress):
        if progress <= GROUND_END:
            angle = .34 - math.tau * .93 * (1. - max(0., progress) / GROUND_END)
            return self.caster + u.Vector(45 * math.cos(angle), 45 * math.sin(angle), 5)
        phase = min(1., (progress - GROUND_END) / (1. - GROUND_END)) * (len(self.ascent) - 1)
        segment = min(int(phase), len(self.ascent) - 2)
        fraction = phase - segment
        before, start, end, after = (self.ascent[index] for index in
                                     (max(0, segment - 1), segment, segment + 1, min(segment + 2, len(self.ascent) - 1)))
        tangent_start = (end - before) * .5 if segment else u.Vector(0, 13, 15)
        tangent_end = (after - start) * .5
        f2, f3 = fraction * fraction, fraction ** 3
        return (start * (2*f3 - 3*f2 + 1) + tangent_start * (f3 - 2*f2 + fraction)
                + end * (-2*f3 + 3*f2) + tangent_end * (f3 - f2))

    def update_cast_wind(self, progress, flight_age, age):
        sweep = min(1., progress / GROUND_END)
        ground_alpha = min(1., sweep * 4.) * max(0., 1. - (max(0., progress - GROUND_END) / .29))
        self.place(self.ground_wind, self.caster + u.Vector(0, 0, 4), 123, 123, ground_alpha, sweep * .93,
                   u.Vector(1, 0, 0), u.Vector(0, 0, 1))
        linger = max(0., 1. - max(0., flight_age) / CAST_WIND_LINGER)
        for index, card in enumerate(self.cast_wind):
            along = progress - index * .053
            alpha = .88 * linger * min(1., max(0., (along - GROUND_END + .022) / .095))
            position = self.cast_position(along)
            axis = self.cast_position(along + .025) - self.cast_position(along - .025)
            self.place(card, position, 40 - 2 * index, 13 - index * .6, alpha, age + index * .09, axis)

    def update_leaves(self, progress, flight_age, tail, age, velocity):
        for index, card in enumerate(self.leaves):
            pickup = (.10, .21, .66)[index]
            lag = min(.09, pickup * .45) * (1. - progress ** 4)
            along = max(pickup, progress - lag)
            turn = 10 * age + 2.1 * index
            offset = u.Vector(5 * math.cos(turn), (index - 1) * 12, 5 + 9 * index)
            point = self.cast_position(along) + offset * min(1., max(0., (progress - pickup) * 18))
            opacity = min(1., max(0., (progress - pickup + .012) * 22))
            if flight_age >= 0.:
                drift = u.Vector(0, math.sin(turn) * 22 + (index - 1) * 24, math.cos(turn) * 24 + (index - 1) * 18)
                flight = self.start + velocity * max(0., flight_age - .018 - index * .033) + drift
                point += (flight - point) * min(1., flight_age / .085)
                opacity *= tail
            axis = u.Vector(math.cos(turn), math.sin(turn), .46 + .33 * math.sin(turn * 1.7))
            self.place(card, point, 8 + index * .42, 14 + index * .54, opacity, age, axis)

    def update(self, age):
        self.view, _ = self.editor.get_level_viewport_camera_info()
        cast = min(age / CAST, 1.)
        flight_age = age - CAST
        velocity = self.direction * FLIGHT_SPEED_CM_PER_SECOND
        position = self.start + velocity * max(0., min(flight_age, self.flight_seconds))
        released = max(0., min(1., flight_age / .07))
        forming = max(0., (cast - .90) / .10)
        blade_opacity = min(1., .38 * forming + released) if age < self.hit else 0.
        blade_height = 74 * (.53 + .27 * forming + .20 * released)
        self.place(self.blade, position, 44 * (.65 + .35 * forming), blade_height, blade_opacity, age)
        self.update_cast_wind(cast, flight_age, age)

        tail = max(0., min((self.finish - age) / AFTER_HIT, 1.))
        wake_front = self.start + velocity * max(0., flight_age)
        wake_center = wake_front - self.direction * 56.
        self.wake[1].set_scalar_parameter_value("Wrap", max(0., 1. - max(0., age - self.hit) / .12))
        self.place(self.wake, wake_center, 146, 100, .85 * tail * released, age)

        self.update_leaves(cast, flight_age, tail, age, velocity)

        contact = (age - self.hit) / .12
        self.place(self.impact, self.end, 42, 76, max(0., 1.-contact) if contact >= 0. else 0., age)
