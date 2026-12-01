"""Volume and lightning studies for Tobender Sturm (112)."""

import random

import unreal as u


FOLDER = "/Game/Combat/VFX/HerbalistSkills"
HALF_EXTENT_RATIO = (1.08, 1.08, .35)

CLOUD = """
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
    float density = storm.density(p, Age);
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
    inputs = []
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
    for name, _, _ in sources:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        inputs.append(pin)
    shader = expression(asset, u.MaterialExpressionCustom, -100, 0, code=CLOUD,
                        output_type=u.CustomMaterialOutputType.CMOT_FLOAT4, inputs=inputs)
    for index, (name, kind, properties) in enumerate(sources):
        source = expression(asset, kind, -490, index * 110, **properties)
        assert edit.connect_material_expressions(source, "", shader, name)
    for alpha, prop in ((False, u.MaterialProperty.MP_EMISSIVE_COLOR), (True, u.MaterialProperty.MP_OPACITY)):
        mask = expression(asset, u.MaterialExpressionComponentMask, 150, 150 if alpha else 0,
                          r=not alpha, g=not alpha, b=not alpha, a=alpha)
        assert edit.connect_material_expressions(shader, "", mask, "")
        assert edit.connect_material_property(mask, "", prop)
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
    def __init__(self, pool, origin, skill, scale=1.):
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
        self.half = u.Vector(*(fraction * self.radius * scale for fraction in HALF_EXTENT_RATIO))

        cube = u.load_asset("/Engine/BasicShapes/Cube")
        cylinder = u.load_asset("/Engine/BasicShapes/Cylinder")
        cloud_center = self.at(0., 0., 620.)
        self.cloud = static_mesh(pool, cube, cloud_center, "Tobender Sturm – Gewitterwolke")
        self.cloud.set_actor_scale3d(self.half / 50.)
        self.cloud_surface = self.cloud.static_mesh_component.create_dynamic_material_instance(0, cloud_material())
        self.cloud_surface.set_vector_parameter_value("Extents", u.LinearColor(self.half.x, self.half.y, self.half.z, 0))

        self.bolt_surface = u.MaterialLibrary.create_dynamic_material_instance(self.cloud, bolt_material())
        points = ((-.47, -.24), (.32, -.38), (-.18, .24), (.49, .21), (.03, .06), (-.04, -.49))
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
            for _ in range(13):
                segment = static_mesh(pool, cylinder, origin, "Tobender Sturm – Blitz")
                segment.static_mesh_component.set_material(0, self.bolt_surface)
                segment.set_is_temporarily_hidden_in_editor(True)
                bolt.append(segment)
            self.bolts.append(bolt)
        self.wave = -1
        self.visible = False

    def at(self, x, y, z):
        return self.origin + u.Vector(x, y, z) * self.scale

    def place_segment(self, actor, start, end, radius):
        direction = end - start
        actor.set_actor_location((start + end) / 2., False, False)
        actor.set_actor_rotation(u.MathLibrary.make_rot_from_z(direction), False)
        width = radius * self.scale / 50.
        actor.set_actor_scale3d(u.Vector(width, width, direction.length() / 100.))

    def strike(self, wave):
        rng = random.Random(112 + wave)
        for segments, (x, y) in zip(self.bolts, rng.sample(self.points, len(self.bolts))):
            x *= self.radius
            y *= self.radius
            path = [self.at(x + rng.uniform(-130., 130.), y + rng.uniform(-110., 110.), 525.)]
            for index in range(1, 10):
                progress = index / 9.
                wild = 1. - .5 * progress
                offset_x = rng.uniform(-82., 82.) * wild if index < 9 else 0.
                offset_y = rng.uniform(-70., 70.) * wild if index < 9 else 0.
                path.append(self.at(x + offset_x, y + offset_y, 525. - 394. * progress))
            main_count = len(path) - 1
            for index, (start, end) in enumerate(zip(path, path[1:])):
                self.place_segment(segments[index], start, end, max(1.3, 3.2 - .18 * index))
            for branch, path_index in enumerate((2, 5)):
                start = path[path_index]
                dx = rng.choice((-1, 1)) * rng.uniform(62., 109.) * self.scale
                dy = rng.uniform(-67., 67.) * self.scale
                bend = start + u.Vector(dx * .47, dy * .54, -32. * self.scale)
                end = start + u.Vector(dx, dy, -69. * self.scale)
                self.place_segment(segments[main_count + branch * 2], start, bend, 1.55)
                self.place_segment(segments[main_count + branch * 2 + 1], bend, end, .78)

    def update(self, age):
        elapsed = age - self.cast
        precharge = max(0., min(1., (age / self.cast - .38) / .62))
        after = max(0., min(1., (self.duration - elapsed) / .55))
        opening = precharge * precharge * after
        self.cloud_surface.set_scalar_parameter_value("Age", age)
        self.cloud_surface.set_scalar_parameter_value("Openness", opening)
        since_first = elapsed - self.first
        wave = int(since_first // self.interval) if since_first >= 0. else -1
        phase = since_first - wave * self.interval
        active = wave >= 0 and elapsed < self.duration and phase < .14
        if active and (not self.visible or wave != self.wave):
            self.strike(wave)
        if active != self.visible:
            for bolt in self.bolts:
                for segment in bolt:
                    segment.set_is_temporarily_hidden_in_editor(not active)
        self.wave = wave
        self.visible = active
        flash = max(0., 1. - phase / .22) if wave >= 0 and elapsed < self.duration else 0.
        self.cloud_surface.set_scalar_parameter_value("Flash", flash)
        if active:
            brightness = .33 + .67 * flash
            self.bolt_surface.set_vector_parameter_value(
                "LightningColor", u.LinearColor(4.2 * brightness, 7.8 * brightness, 18. * brightness, 1.))
