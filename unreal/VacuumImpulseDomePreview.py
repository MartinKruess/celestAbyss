"""Second editor study for Vakuumimpuls: hollow vortex and refractive pressure front."""

import math

import unreal as u

from HealerIceReviewMaterials import EDIT, connect, expression, output
from VacuumImpulsePreview import VacuumImpulsePreview


def shell_surface(target=None):
    surface = target if target is not None else u.new_object(u.Material)
    surface.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    surface.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
    surface.set_editor_property("refraction_method", u.RefractionMode.RM_INDEX_OF_REFRACTION)
    surface.set_editor_property("two_sided", True)
    nodes = {
        "UV": expression(surface, u.MaterialExpressionTextureCoordinate, -620, -120),
        "Rim": expression(surface, u.MaterialExpressionFresnel, -620, 0, exponent=3.4,
                          base_reflect_fraction=0.),
        "PositionWS": expression(surface, u.MaterialExpressionWorldPosition, -620, 120),
    }
    for index, name in enumerate(("Turn", "Visibility", "Burst", "FloorZ", "Energy"), 2):
        nodes[name] = expression(surface, u.MaterialExpressionScalarParameter, -620, index * 100,
                                 parameter_name=name)
    shape = expression(surface, u.MaterialExpressionCustom, -260, 60,
                       output_type=u.CustomMaterialOutputType.CMOT_FLOAT4, code="""
float theta = UV.x * 6.2831853;
float latitude = UV.y * 3.1415927;
float pole = sin(latitude);
float roll = 3.*theta + 7.*latitude - Turn + .66*sin(5.*latitude + 2.*theta + .31*Turn);
float grain = .55 + .23*sin(17.*theta + 13.*latitude - .52*Turn)
                   + .22*sin(29.*theta - 19.*latitude + .82*Turn);
float billow = pow(saturate(.5 + .5*sin(roll)), 7.) * saturate(pole*3.);
float fold = pow(saturate(.5 + .5*sin(roll * 2. - 3.*latitude)), 17.) * pole;
float shimmer = saturate(grain * .58 + .42*billow);
float silver = Rim * (.62 + .38*shimmer) + billow*.19 + fold*.12;
float3 blue = lerp(float3(.007,.016,.038), float3(.51,.78,1.17), saturate(silver));
blue += float3(.46,.70,.99) * Energy * (billow*.26 + fold*.55 + Rim*.25);
float alpha = saturate(.23 + Rim*.34 + billow*.22 + fold*.08) * Visibility;
if (Burst > 1.5) {
    float2 p = UV * 2. - 1.;
    float r = length(p);
    float angle = atan2(p.y, p.x);
    float bend = angle + 2.65*log(max(.05,r)) - .13*Turn;
    float wave = 5.*bend + .8*sin(13.*r + angle*3. + .25*Turn);
    float current = pow(saturate(.5 + .5*sin(wave)), 6.);
    float filaments = pow(saturate(.5 + .5*sin(2.*wave + 3.*r + 1.1*cos(angle*7.))), 18.);
    float flow = .55+.45*pow(saturate(.5+.5*sin(25.*r + Turn*1.9 + angle*4.)), 3.);
    float envelope = smoothstep(.046,.14,r) * (1.-smoothstep(.68,1.,r))
                     * smoothstep(0., 14., PositionWS.z - FloorZ);
    float3 wind = lerp(float3(.31,.55,.87), float3(.78,1.02,1.24), filaments);
    return float4(wind, envelope * flow * (current*.63 + filaments*.22) * Visibility);
}
if (Burst > .5) {
    float aboveGround = smoothstep(0., 8., PositionWS.z - FloorZ);
    float fracture = pow(saturate(.5 + .5*cos(14.*theta + 11.*latitude + 1.8*sin(11.*latitude - 6.*theta))), 13.);
    float ripple = Rim * (.57 + .43*grain);
    float3 crest = lerp(float3(.23,.43,.74), float3(.92,1.16,1.4), saturate(ripple + fracture*.45));
    return float4(crest, saturate(ripple*.78 + fracture*.11 + billow*.055) * aboveGround * Visibility);
}
return float4(blue, alpha);
""")
    pins = []
    for name in nodes:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    shape.set_editor_property("inputs", pins)
    for name, node in nodes.items():
        connect(node, shape, name)
    rgb = expression(surface, u.MaterialExpressionComponentMask, 40, 0, r=True, g=True, b=True, a=False)
    alpha = expression(surface, u.MaterialExpressionComponentMask, 40, 140, r=False, g=False, b=False, a=True)
    connect(shape, rgb, "")
    connect(shape, alpha, "")
    output(rgb, u.MaterialProperty.MP_EMISSIVE_COLOR)
    output(alpha, u.MaterialProperty.MP_OPACITY)
    refraction_amount = expression(surface, u.MaterialExpressionMultiply, 290, 160, const_b=.11)
    refraction_index = expression(surface, u.MaterialExpressionAdd, 480, 160, const_b=1.)
    connect(alpha, refraction_amount, "A")
    connect(refraction_amount, refraction_index, "A")
    output(refraction_index, u.MaterialProperty.MP_REFRACTION)
    EDIT.recompile_material(surface)
    return surface


class VacuumImpulseDomePreview(VacuumImpulsePreview):
    def __init__(self, actors, editor, origin, skill, display_scale):
        super().__init__(actors, editor, origin, skill, display_scale)
        self.front = self.shell(actors, "Druckkuppel", burst=True)
        self.inner_front = self.shell(actors, "Innere Druckfront", burst=True)

    def shell(self, actors, name, burst=False):
        actor, material = self.card(actors, name, self.surface)
        actor.static_mesh_component.set_static_mesh(self.sphere)
        material.set_scalar_parameter_value("Burst", float(burst))
        material.set_scalar_parameter_value("FloorZ", self.origin.z)
        return actor, material

    def build_core(self, actors):
        self.surface = shell_surface()
        self.sphere = u.load_asset("/Engine/BasicShapes/Sphere")
        assert self.sphere
        self.vortex = self.shell(actors, "Durchscheinender Windwirbel")
        self.spiral = self.card(actors, "Einwärts laufende Windspirale", self.surface)
        self.spiral[1].set_scalar_parameter_value("Burst", 2.)
        self.spiral[1].set_scalar_parameter_value("FloorZ", self.origin.z)
        self.glow = self.card(actors, "Licht im Wirbel", self.fog)
        self.orb_wind = [self.wind_arc(actors, "Umlaufender Sturm", arc)
                         for arc in (.52, .42, .46)] if self.wind else []
        return [self.vortex, self.spiral, self.glow] + self.orb_wind

    def update(self, age):
        was_visible = self.wave_was_visible
        super().update(age)
        if self.wave_was_visible != was_visible:
            for actor, _ in (self.front, self.inner_front):
                actor.set_is_temporarily_hidden_in_editor(not self.wave_was_visible)

    def update_ground(self, age):
        elapsed = age - self.cast
        strength = min(elapsed / .45, (self.field_end - age) / .22, 1.)
        for actor, material, angle, offset, lifetime, start, height, length, width, opacity in self.wisps:
            phase = (elapsed / lifetime + offset) % 1.
            heading = angle + 1.85 * phase ** 1.4
            radius = start * (1. - .84 * phase)
            z = height + 54. * phase ** 3
            actor.set_actor_location(self.origin + u.Vector(radius*math.cos(heading), radius*math.sin(heading), z)
                                     * self.display_scale, False, False)
            actor.set_actor_rotation(u.Rotator(yaw=math.degrees(heading) - 37., roll=14. * phase), False)
            actor.set_actor_scale3d(u.Vector(length*1.26, width, 1.) * self.display_scale)
            fade = min(phase / .18, (1. - phase) / .36, 1.)
            material.set_scalar_parameter_value("Fade", opacity * 1.4 * fade * strength)

    def update_orb(self, elapsed):
        phase = elapsed / self.duration
        compression, _ = self.pressure(elapsed - self.PRESSURE_DELAY)
        radius = 104. * (.16 ** (.65 * phase + .35 * compression))
        center = self.origin + u.Vector(0, 0, 111) * self.display_scale
        reveal = min(elapsed / .63, 1.)
        flash = max(0., 1. - (self.duration - elapsed) / self.ORB_FLASH_SECONDS) ** 2
        actor, material = self.vortex
        actor.set_actor_location(center, False, False)
        scale = radius / 50. * self.display_scale
        actor.set_actor_scale3d(u.Vector(scale, scale, scale))
        actor.set_actor_rotation(u.Rotator(yaw=90. * phase + 145. * phase**2, roll=19.), False)
        material.set_scalar_parameter_value("Turn", elapsed * 1.4 + phase**2 * 7.)
        material.set_scalar_parameter_value("Visibility", reveal)
        material.set_scalar_parameter_value("Energy", .13 * phase + .87 * flash)
        self.update_orbit(elapsed, center, reveal, .65 * phase + .35 * flash)
        light, tint = self.glow
        camera, _ = self.editor.get_level_viewport_camera_info()
        stream, spiral = self.spiral
        stream.set_actor_location(center, False, False)
        stream.set_actor_rotation(u.MathLibrary.make_rot_from_zx(camera - center, u.Vector(0, 0, 1)), False)
        span = (radius * 1.55 + 44.) * .02 * self.display_scale
        stream.set_actor_scale3d(u.Vector(span, span, span))
        spiral.set_scalar_parameter_value("Turn", elapsed * 1.9 + phase**2 * 7.)
        spiral.set_scalar_parameter_value("Visibility", reveal * (.52 + .22 * phase))
        light.set_actor_location(center, False, False)
        light.set_actor_rotation(u.MathLibrary.make_rot_from_zx(camera - center, u.Vector(0, 0, 1)), False)
        scale = (.34 + .61 * flash) * self.display_scale
        light.set_actor_scale3d(u.Vector(scale, scale, scale))
        tint.set_vector_parameter_value("Tint", u.LinearColor(.55, .88, 1.55, 1.))
        tint.set_scalar_parameter_value("Fade", reveal * (.14 * phase + .72 * flash))

    def update_wave(self, progress):
        super().update_wave(progress)
        travel = 1. - (1. - progress) ** 1.65
        radius = 17. + (self.wave_radius - 17.) * travel
        fade = min(.30 + progress * 8., 1.) * (1. - progress) ** 1.05
        for (actor, material), ratio, visibility in ((self.front, 1., 1.), (self.inner_front, .56, .65)):
            actor.set_actor_location(self.origin + u.Vector(0, 0, 3.5) * self.display_scale, False, False)
            scale = radius * ratio / 50. * self.display_scale
            actor.set_actor_scale3d(u.Vector(scale, scale, scale * .88))
            material.set_scalar_parameter_value("Turn", progress * 8. + ratio)
            material.set_scalar_parameter_value("Visibility", fade * visibility)
