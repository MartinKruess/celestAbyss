"""Volume and lightning studies for Tobender Sturm (112)."""

import random

import unreal as u


FOLDER = "/Game/Combat/VFX/HerbalistSkills"
CLOUD_HALF_WIDTH = 1340.
SHADOW_HALF_WIDTH_RATIO = 1.08
CLOUD_HALF_HEIGHT = 280.
CLOUD_HEIGHT = 1245.
BOLT_START_HEIGHT = 1185.
DESCENT_SECONDS = .16
MAIN_SEGMENTS = 18

STORM_FIELD = """
struct StormField
{
    float hash(float3 p)
    {
        p = frac(p * .3183099 + float3(.17, .27, .39)) * 17.0;
        return frac(p.x * p.y * p.z * (p.x + p.y + p.z));
    }

    float noise(float3 p)
    {
        float3 i = floor(p);
        float3 f = frac(p);
        f = f * f * (3.0 - 2.0 * f);
        float a = lerp(hash(i), hash(i + float3(1,0,0)), f.x);
        float b = lerp(hash(i + float3(0,1,0)), hash(i + float3(1,1,0)), f.x);
        float c = lerp(hash(i + float3(0,0,1)), hash(i + float3(1,0,1)), f.x);
        float d = lerp(hash(i + float3(0,1,1)), hash(i + float3(1,1,1)), f.x);
        return lerp(lerp(a, b, f.y), lerp(c, d, f.y), f.z);
    }

    float lobe(float3 p, float3 center, float3 radius)
    {
        return 1.0 - length((p - center) / radius);
    }

    float field(float3 p)
    {
        float base = lobe(p, float3(.01,.03,-.26), float3(.85,.82,.32));
        float left = lobe(p, float3(-.53,-.17,.09), float3(.38,.43,.52));
        float right = lobe(p, float3(.47,-.15,.12), float3(.36,.44,.53));
        float tower = lobe(p, float3(-.16,.16,.28), float3(.40,.41,.62));
        float back = lobe(p, float3(.31,.43,.17), float3(.44,.40,.48));
        float front = lobe(p, float3(.03,-.46,-.08), float3(.43,.39,.37));
        float tail = lobe(p, float3(-.38,.42,-.03), float3(.44,.40,.47));
        return max(max(max(left, right), max(tower, back)), max(max(base, front), tail));
    }

    float density(float3 p, float age)
    {
        float shape = field(p);
        float3 drift = float3(age * .055, -age * .031, 0);
        float3 q = p * float3(5.2, 5.2, 2.8) + drift;
        float erosion = .41 * (noise(q) - .46) + .19 * (noise(q * 2.3 + 4.) - .5)
                      + .09 * (noise(q * 5.1 + 17.) - .5);
        return smoothstep(-.055, .38, shape + erosion);
    }
};
"""

CLOUD = STORM_FIELD + """
StormField storm;
float3 rayStart = (float3(SurfaceWS) - float3(CenterWS)) / Extents;
float3 ray = normalize((float3(SurfaceWS) - float3(EyeWS)) / Extents);
float3 safeRay = sign(ray + .000001) * max(abs(ray), .00001);
float3 intersections = (sign(safeRay) - rayStart) / safeRay;
float travel = max(0., min(intersections.x, min(intersections.y, intersections.z)));
const int steps = 42;
float stride = travel / steps;
float alpha = 0.;
float3 integrated = 0.;
[loop] for (int i = 0; i < steps; ++i)
{
    float3 p = rayStart + ray * (i + .5) * stride;
    float edgeFade = 1.0 - .78 * smoothstep(.72, .94, length(p.xy));
    float density = storm.density(p, Age) * edgeFade;
    if (density < .005) continue;
    float shadow = storm.density(p + float3(-.14,-.12,.23), Age);
    float overhang = saturate(storm.field(p + float3(-.24,-.19,.47)) * 2.);
    float light = saturate(.27 + (density - shadow) * 1.24 + p.z * .52 - overhang * .32);
    float3 shadowColor = float3(.012,.017,.027);
    float3 slate = float3(.068,.086,.117);
    float3 shade = lerp(shadowColor, slate, light * light);
    shade += Flash * float3(.055,.105,.23) * saturate(1.0 - length(p * float3(1.1,1.1,.64)));
    float weight = (1.0 - alpha) * (1.0 - exp(-density * stride * 10.));
    integrated += shade * weight;
    alpha += weight;
    if (alpha > .985) break;
}
return float4(integrated / max(alpha, .001), alpha * Openness);
"""

SHADOW = STORM_FIELD + """
StormField storm;
float3 receiver = float3(SurfaceWS);
float3 center = float3(CloudCenter);
float3 ray = -float3(SunDirection);
float travel = (center.z - receiver.z) / ray.z;
if (travel < 0.0) return 1.0;
float3 p = (receiver + ray * travel - center) / Extents;
if (abs(p.x) > 1.5 || abs(p.y) > 1.5) return 1.0;
float3 step = ray * (Extents.z / ray.z) / Extents;
float shape = max(storm.field(p - step * .32), storm.field(p + step * .19));
shape = max(shape, storm.field(p + step * .55));
shape += .095 * (storm.noise(p * 4. + float3(Age * .05, 0, 0)) - .5);
return 1.0 - .79 * Openness * smoothstep(-.19, .40, shape);
"""

GROUND_SHADE = STORM_FIELD + """
StormField storm;
float2 p = (UV - .5) * 2. / max(.05, Growth.xy);
float shape = max(storm.field(float3(p,-.32)), storm.field(float3(p,.19)));
shape = max(shape, storm.field(float3(p,.55)));
shape += .095 * (storm.noise(float3(p * 4., Age * .05)) - .5);
return .65 * Openness * smoothstep(-.19, .40, shape);
"""


def material(name, blend):
    path = f"{FOLDER}/{name}"
    existing = u.EditorAssetLibrary.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else None
    if existing:
        return existing, False
    asset = u.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, u.Material, u.MaterialFactoryNew())
    assert asset, path
    asset.set_editor_property("blend_mode", blend)
    asset.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    return asset, True


def expression(asset, kind, x, y, **properties):
    node = u.MaterialEditingLibrary.create_material_expression(asset, kind, x, y)
    for key, value in properties.items():
        node.set_editor_property(key, value)
    return node


def custom_expression(asset, code, output_type, sources):
    edit = u.MaterialEditingLibrary
    inputs = []
    for name, _, _ in sources:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        inputs.append(pin)
    shader = expression(asset, u.MaterialExpressionCustom, -100, 0, code=code,
                        output_type=output_type, inputs=inputs)
    for index, (name, kind, properties) in enumerate(sources):
        source = expression(asset, kind, -490, index * 110, **properties)
        assert edit.connect_material_expressions(source, "", shader, name)
    return shader


def save_material(asset):
    u.MaterialEditingLibrary.recompile_material(asset)
    assert u.EditorAssetLibrary.save_loaded_asset(asset, False)


def cloud_material():
    asset, created = material("M_RagingStormCloudPreview", u.BlendMode.BLEND_TRANSLUCENT)
    edit = u.MaterialEditingLibrary
    if not created:
        opacity = edit.get_material_property_input_node(asset, u.MaterialProperty.MP_OPACITY)
        shader = edit.get_inputs_for_material_expression(asset, opacity)[0]
        if shader.get_editor_property("code") != CLOUD:
            asset.modify()
            shader.set_editor_property("code", CLOUD)
            save_material(asset)
        return asset
    sources = (
        ("SurfaceWS", u.MaterialExpressionWorldPosition, {}),
        ("EyeWS", u.MaterialExpressionCameraPositionWS, {}),
        ("CenterWS", u.MaterialExpressionObjectPositionWS, {}),
        ("Extents", u.MaterialExpressionVectorParameter, {
            "parameter_name": "Extents", "default_value": u.LinearColor(864, 864, 280, 0)}),
        ("Age", u.MaterialExpressionScalarParameter, {"parameter_name": "Age"}),
        ("Openness", u.MaterialExpressionScalarParameter, {"parameter_name": "Openness", "default_value": 1.}),
        ("Flash", u.MaterialExpressionScalarParameter, {"parameter_name": "Flash"}),
    )
    shader = custom_expression(asset, CLOUD, u.CustomMaterialOutputType.CMOT_FLOAT4, sources)
    for alpha, prop in ((False, u.MaterialProperty.MP_EMISSIVE_COLOR), (True, u.MaterialProperty.MP_OPACITY)):
        mask = expression(asset, u.MaterialExpressionComponentMask, 150, 150 if alpha else 0,
                          r=not alpha, g=not alpha, b=not alpha, a=alpha)
        assert edit.connect_material_expressions(shader, "", mask, "")
        assert edit.connect_material_property(mask, "", prop)
    save_material(asset)
    return asset


def shadow_material():
    asset, created = material("M_RagingStormShadowPreview", u.BlendMode.BLEND_OPAQUE)
    if not created:
        return asset
    asset.set_editor_property("material_domain", u.MaterialDomain.MD_LIGHT_FUNCTION)
    sources = (
        ("SurfaceWS", u.MaterialExpressionWorldPosition, {}),
        ("CloudCenter", u.MaterialExpressionVectorParameter, {"parameter_name": "CloudCenter"}),
        ("SunDirection", u.MaterialExpressionVectorParameter, {
            "parameter_name": "SunDirection", "default_value": u.LinearColor(.12, -.06, -.99, 0)}),
        ("Extents", u.MaterialExpressionVectorParameter, {
            "parameter_name": "Extents", "default_value": u.LinearColor(864, 864, 280, 0)}),
        ("Age", u.MaterialExpressionScalarParameter, {"parameter_name": "Age"}),
        ("Openness", u.MaterialExpressionScalarParameter, {"parameter_name": "Openness"}),
    )
    shader = custom_expression(asset, SHADOW, u.CustomMaterialOutputType.CMOT_FLOAT1, sources)
    assert u.MaterialEditingLibrary.connect_material_property(shader, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    save_material(asset)
    return asset


def ground_shade_material():
    asset, created = material("M_RagingStormGroundShade", u.BlendMode.BLEND_TRANSLUCENT)
    edit = u.MaterialEditingLibrary
    if not created:
        shader = edit.get_material_property_input_node(asset, u.MaterialProperty.MP_OPACITY)
        if shader.get_editor_property("code") != GROUND_SHADE:
            asset.modify()
            asset.set_editor_property("shading_model", u.MaterialShadingModel.MSM_DEFAULT_LIT)
            growth = u.CustomInput()
            growth.set_editor_property("input_name", "Growth")
            shader.set_editor_property("inputs", list(shader.get_editor_property("inputs")) + [growth])
            parameter = expression(asset, u.MaterialExpressionVectorParameter, -490, 340,
                                   parameter_name="Growth", default_value=u.LinearColor(1., 1., 0., 0.))
            assert edit.connect_material_expressions(parameter, "", shader, "Growth")
            shader.set_editor_property("code", GROUND_SHADE)
            save_material(asset)
        return asset
    asset.set_editor_property("material_domain", u.MaterialDomain.MD_DEFERRED_DECAL)
    asset.set_editor_property("shading_model", u.MaterialShadingModel.MSM_DEFAULT_LIT)
    sources = (
        ("UV", u.MaterialExpressionTextureCoordinate, {}),
        ("Age", u.MaterialExpressionScalarParameter, {"parameter_name": "Age"}),
        ("Openness", u.MaterialExpressionScalarParameter, {"parameter_name": "Openness"}),
        ("Growth", u.MaterialExpressionVectorParameter, {
            "parameter_name": "Growth", "default_value": u.LinearColor(1., 1., 0., 0.)}),
    )
    shader = custom_expression(asset, GROUND_SHADE, u.CustomMaterialOutputType.CMOT_FLOAT1, sources)
    tone = expression(asset, u.MaterialExpressionConstant3Vector, 100, -130,
                      constant=u.LinearColor(.018, .023, .034, 1.))
    assert edit.connect_material_property(shader, "", u.MaterialProperty.MP_OPACITY)
    assert edit.connect_material_property(tone, "", u.MaterialProperty.MP_BASE_COLOR)
    save_material(asset)
    return asset


def bolt_material():
    asset, created = material("M_RagingStormLightningPreview", u.BlendMode.BLEND_OPAQUE)
    if not created:
        return asset
    tint = expression(asset, u.MaterialExpressionVectorParameter, -350, 0, parameter_name="LightningColor",
                      default_value=u.LinearColor(1.3, 2.5, 8., 1.))
    assert u.MaterialEditingLibrary.connect_material_property(tint, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    save_material(asset)
    return asset


def static_mesh(pool, mesh, origin, label):
    actor = pool.spawn_actor_from_class(u.StaticMeshActor, origin)
    actor.set_actor_label(label)
    component = actor.static_mesh_component
    component.set_static_mesh(mesh)
    component.set_editor_property("cast_shadow", False)
    component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    return actor


class RagingStormPreview:
    def __init__(self, pool, origin, skill, scale=1., sun=None):
        self.origin = origin
        self.scale = scale
        self.radius = 100. * skill["attackArea"]["radiusMeters"]
        effect = next(effect for effect in skill["effects"] if effect["type"] == "periodicDamage")
        self.cast = skill["castTimeSeconds"]
        self.first = effect["firstTickAfterSeconds"]
        self.interval = effect["intervalSeconds"]
        self.duration = effect["durationSeconds"]
        self.finish = self.cast + self.duration
        self.sample = self.cast + self.first + .045
        self.half = u.Vector(CLOUD_HALF_WIDTH, CLOUD_HALF_WIDTH, CLOUD_HALF_HEIGHT) * scale

        cube = u.load_asset("/Engine/BasicShapes/Cube")
        cylinder = u.load_asset("/Engine/BasicShapes/Cylinder")
        cloud_center = self.at(0., 0., CLOUD_HEIGHT)
        self.cloud = static_mesh(pool, cube, cloud_center, "Tobender Sturm – Gewitterwolke")
        self.cloud.set_actor_scale3d(self.half / 50.)
        self.cloud_surface = self.cloud.static_mesh_component.create_dynamic_material_instance(0, cloud_material())
        self.shadow_surface = None
        if sun:
            self.shadow_surface = u.MaterialLibrary.create_dynamic_material_instance(sun, shadow_material())
            sun.light_component.set_light_function_material(self.shadow_surface)
            sun.light_component.set_light_function_fade_distance(15000.)
            self.shadow_surface.set_vector_parameter_value("SunDirection", vector_parameter(sun.get_actor_forward_vector()))

        self.bolt_surface = u.MaterialLibrary.create_dynamic_material_instance(self.cloud, bolt_material())
        points = ((-.86, -.24), (.38, -.40), (-.24, .28), (.86, .23), (.10, .12), (-.05, -.53))
        mannequin = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
        for index, (x, y) in enumerate(points):
            target = pool.spawn_actor_from_class(u.SkeletalMeshActor, self.at(x * self.radius, y * self.radius, 0.))
            target.set_actor_label(f"Tobender Sturm – Ziel {index + 1}")
            target.skeletal_mesh_component.set_skeletal_mesh_asset(mannequin)
            target.set_actor_scale3d(u.Vector(scale, scale, scale))
        self.points = points
        self.bolts = []
        for _ in range(skill["attackArea"]["maxTargets"]):
            bolt = []
            for _ in range(MAIN_SEGMENTS + 4):
                segment = static_mesh(pool, cylinder, origin, "Tobender Sturm – Blitz")
                segment.static_mesh_component.set_material(0, self.bolt_surface)
                segment.set_is_temporarily_hidden_in_editor(True)
                bolt.append(segment)
            self.bolts.append(bolt)
        self.wave = -1
        self.segments = []
        self.last_reveal = 0.

    def at(self, x, y, z):
        return self.origin + u.Vector(x, y, z) * self.scale

    def place_segment(self, actor, start, end, radius):
        direction = end - start
        actor.set_actor_location((start + end) / 2., False, False)
        actor.set_actor_rotation(u.MathLibrary.make_rot_from_z(direction), False)
        width = radius * self.scale / 50.
        actor.set_actor_scale3d(u.Vector(width, width, direction.length() / 100.))

    def prepare_strike(self, wave):
        self.segments.clear()
        rng = random.Random(112 + wave)
        for segments, (x, y) in zip(self.bolts, rng.sample(self.points, len(self.bolts))):
            x *= self.radius
            y *= self.radius
            origin_x = x * 1.16 + rng.uniform(-90., 90.)
            origin_y = y * 1.16 + rng.uniform(-75., 75.)
            path = [self.at(origin_x, origin_y, BOLT_START_HEIGHT)]
            for index in range(1, MAIN_SEGMENTS + 1):
                progress = index / MAIN_SEGMENTS
                wild = 1. - .5 * progress
                offset_x = rng.uniform(-98., 98.) * wild if index < MAIN_SEGMENTS else 0.
                offset_y = rng.uniform(-84., 84.) * wild if index < MAIN_SEGMENTS else 0.
                bend_x = origin_x + (x - origin_x) * progress + offset_x
                bend_y = origin_y + (y - origin_y) * progress + offset_y
                path.append(self.at(bend_x, bend_y, BOLT_START_HEIGHT - (BOLT_START_HEIGHT - 131.) * progress))
            for index, (start, end) in enumerate(zip(path, path[1:])):
                self.segments.append((segments[index], start, end, 3.5 - .11 * index,
                                      index / MAIN_SEGMENTS, (index + 1) / MAIN_SEGMENTS))
            for branch, path_index in enumerate((4, 10)):
                start = path[path_index]
                dx = rng.choice((-1, 1)) * rng.uniform(87., 147.) * self.scale
                dy = rng.uniform(-87., 87.) * self.scale
                bend = start + u.Vector(dx * .47, dy * .54, -45. * self.scale)
                end = start + u.Vector(dx, dy, -106. * self.scale)
                index = MAIN_SEGMENTS + branch * 2
                first = path_index / MAIN_SEGMENTS
                self.segments.append((segments[index], start, bend, 1.55, first, first + .048))
                self.segments.append((segments[index + 1], bend, end, .78, first + .048, first + .11))

    def reveal_strike(self, reveal):
        for actor, start, end, width, begins, finishes in self.segments:
            if reveal <= begins:
                if self.last_reveal > begins:
                    actor.set_is_temporarily_hidden_in_editor(True)
                continue
            if self.last_reveal >= finishes:
                continue
            section = min(1., (reveal - begins) / (finishes - begins))
            self.place_segment(actor, start, start + (end - start) * section, width)
            if self.last_reveal <= begins:
                actor.set_is_temporarily_hidden_in_editor(False)
        self.last_reveal = reveal

    def update_cloud(self, age, elapsed, flash):
        growth = max(0., min(1., (age - self.cast * .43) / (self.cast * .57 + .60)))
        growth = growth * growth * (3. - 2. * growth)
        center = self.at(0., 0., CLOUD_HEIGHT - 105. * (1. - growth))
        half = u.Vector(self.half.x * (.22 + .78 * growth), self.half.y * (.40 + .60 * growth),
                        self.half.z * (.64 + .36 * growth))
        self.cloud.set_actor_location(center, False, False)
        self.cloud.set_actor_scale3d(half / 50.)

        opening = min(1., growth * 3.) * max(0., min(1., (self.duration - elapsed) / .55))
        self.cloud_surface.set_vector_parameter_value("Extents", vector_parameter(half))
        self.cloud_surface.set_scalar_parameter_value("Age", age)
        self.cloud_surface.set_scalar_parameter_value("Openness", opening)
        self.cloud_surface.set_scalar_parameter_value("Flash", flash)
        if self.shadow_surface:
            shadow_scale = self.radius * SHADOW_HALF_WIDTH_RATIO / CLOUD_HALF_WIDTH
            shadow_half = u.Vector(half.x * shadow_scale, half.y * shadow_scale, half.z)
            self.shadow_surface.set_vector_parameter_value("Extents", vector_parameter(shadow_half))
            self.shadow_surface.set_vector_parameter_value("CloudCenter", vector_parameter(center))
            self.shadow_surface.set_scalar_parameter_value("Age", age)
            self.shadow_surface.set_scalar_parameter_value("Openness", opening)

    def update(self, age):
        elapsed = age - self.cast
        since_first = elapsed - self.first
        wave = int((since_first + DESCENT_SECONDS) // self.interval)
        phase = since_first - wave * self.interval
        active = wave >= 0 and elapsed < self.duration and -DESCENT_SECONDS <= phase < .14
        if active and wave != self.wave:
            self.reveal_strike(0.)
            self.prepare_strike(wave)
        self.wave = wave if active else -1
        reveal = min(1., 1. + phase / DESCENT_SECONDS) if active else 0.
        if reveal != self.last_reveal:
            self.reveal_strike(reveal)
        flash = max(0., 1. - phase / .22) if wave >= 0 and 0. <= phase and elapsed < self.duration else 0.
        self.update_cloud(age, elapsed, flash)
        if active:
            brightness = (.27 + .44 * reveal) if phase < 0. else (.33 + .67 * flash)
            self.bolt_surface.set_vector_parameter_value(
                "LightningColor", u.LinearColor(4.2 * brightness, 7.8 * brightness, 18. * brightness, 1.))


def vector_parameter(vector):
    return u.LinearColor(vector.x, vector.y, vector.z, 0.)
