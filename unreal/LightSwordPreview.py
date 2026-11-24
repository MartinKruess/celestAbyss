"""Preview a single light sword descending through a fixed reveal plane."""

import math
from pathlib import Path

import unreal as u

from HealerIceReviewMaterials import REVIEW, connect, expression, material, output
from IceVineBindingZones import QUINN_MESH


REVEAL = .18
HIT = .70
PLANTED = .84
FADE = 4.8
FINISH = 5.25
TILT_DEGREES = 20.
HIT_HEIGHT = 114.
PLANTED_HEIGHT = -29.
FIELD_RADIUS_CM = 750.
FIELD_SWEEP_SECONDS = .66
SWORD_MESH = "/Game/Combat/Weapons/Adventurer/Draft/SM_AdventurerGreatsword"
HOLY_SPLINE = "/Game/_SplineVFX/_GenericSource/BP/BP_SplineVFX_Holy"
HOLY_GOLD_CORE = (1.58, .69, .12)
HOLY_GOLD_HIGHLIGHT = (2.65, 1.56, .48)


def sword_atlas():
    name = "T_LightSwordAtlas"
    path = f"{REVIEW}/{name}"
    if u.EditorAssetLibrary.does_asset_exist(path):
        atlas = u.load_asset(path)
        assert isinstance(atlas, u.Texture2D)
        assert u.EditorAssetLibrary.save_loaded_asset(atlas, True)
        return atlas
    source = Path(__file__).resolve().parent / "ArtSource/Weapons/LightSword" / f"{name}.png"
    assert source.is_file(), source
    task = u.AssetImportTask()
    task.set_editor_property("filename", str(source))
    task.set_editor_property("destination_path", REVIEW)
    task.set_editor_property("automated", True)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    atlas = next((asset for asset in task.get_objects() if isinstance(asset, u.Texture2D)), None)
    assert atlas, source
    atlas.set_editor_property("srgb", True)
    assert u.EditorAssetLibrary.save_loaded_asset(atlas)
    return atlas


def sword_material():
    atlas_texture = sword_atlas()
    target, created = material("M_LightSwordReviewAtlasBlade", u.BlendMode.BLEND_MASKED, REVIEW)
    if not created:
        return target
    position = expression(target, u.MaterialExpressionWorldPosition, -550, 0)
    local = expression(target, u.MaterialExpressionTransformPosition, -550, 540,
                       transform_source_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD,
                       transform_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    connect(position, local, "")
    atlas = expression(target, u.MaterialExpressionTextureObject, -550, 680, texture=atlas_texture)
    surface = expression(target, u.MaterialExpressionCustom, -205, 580,
                         output_type=u.CustomMaterialOutputType.CMOT_FLOAT3, code="""
float z = Local.z;
float halfWidth = lerp(4.1, 3., saturate((z - 19.) / 75.));
halfWidth *= lerp(1., .08, saturate((z - 93.) / 29.));
float4 grain = float4(385., 751., 450., 88.);
float2 blade = lerp(grain.xy, grain.zw, float2(saturate(.5 + Local.x / (2. * halfWidth)), saturate((z - 19.) / 103.)));
float wrap = frac(atan2(Local.y, Local.x) * .15915494 + .5);
float2 grip = lerp(float2(587., 601.), float2(677., 386.), float2(wrap, saturate((z + 14.) / 28.)));
float2 fittings = lerp(float2(922., 42.), float2(1147., 23.),
                       float2(saturate(.5 + Local.x / 30.), saturate((z - 9.) / 12.)));
float2 pommel = lerp(float2(980., 482.), float2(1040., 430.),
                     float2(saturate(.5 + Local.x / 5.2), saturate((z + 23.) / 10.)));
float2 mapUV = z >= 19. ? blade : (z >= 10. ? fittings : (z >= -13. ? grip : pommel));
return Texture2DSample(Atlas, AtlasSampler, mapUV / float2(1774., 887.)).rgb;
""")
    surface_pins = []
    for name in ("Local", "Atlas"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        surface_pins.append(pin)
    surface.set_editor_property("inputs", surface_pins)
    connect(local, surface, "Local")
    connect(atlas, surface, "Atlas")
    rim = expression(target, u.MaterialExpressionFresnel, -550, 135, exponent=2.5)
    cutoff = expression(target, u.MaterialExpressionScalarParameter, -550, 270,
                        parameter_name="RevealHeight", default_value=690.)
    strength = expression(target, u.MaterialExpressionScalarParameter, -550, 405,
                          parameter_name="Strength", default_value=1.)
    look = expression(target, u.MaterialExpressionCustom, -200, 0,
                      output_type=u.CustomMaterialOutputType.CMOT_FLOAT4, code=f"""
float depth = RevealHeight - Point.z;
float revealEdge = 1. - smoothstep(0., 20., depth);
float z = Local.z;
float x = abs(Local.x);
float halfBlade = lerp(4.1, 3., saturate((z - 19.) / 75.));
halfBlade *= lerp(1., .08, saturate((z - 93.) / 29.));
float bevel = smoothstep(.61, .98, x / halfBlade);
float fuller = 1. - smoothstep(.48, .77, x);
fuller *= smoothstep(21., 26., z) * (1. - smoothstep(85., 99., z));
float inscription = 1. - smoothstep(.13, .29, abs(x - .34 - abs(frac((z - .8) / 7.) - .5) * 2.45));
inscription *= smoothstep(24., 27., z) * (1. - smoothstep(48., 52., z)) * (1. - bevel);
float grip = smoothstep(-15., -11., z) * (1. - smoothstep(9., 12., z));
float winding = .14 * pow(.5 + .5 * cos((z + Local.x * .56) * 2.09), 5.);
float blade = smoothstep(16.5, 19.5, z);
float ridge = (1. - smoothstep(.11, .29, x)) * (1. - .65 * fuller);
float casting = (.08 + .58 * bevel + .28 * ridge + .32 * inscription + .20 * Rim);
float hilt = (.19 + Rim * .23) * (1. - .83 * grip) + winding * grip * .25;
float3 core = float3{HOLY_GOLD_CORE};
float3 bloom = float3{HOLY_GOLD_HIGHLIGHT};
float3 bladeTint = lerp(core * .08, bloom, casting);
float3 hiltTint = lerp(core * .025, bloom, hilt);
float3 tint = lerp(hiltTint, bladeTint, blade) + Surface * (.18 + .16 * blade) + bloom * revealEdge * .26;
return float4(tint * Strength, step(0., depth));
""")
    inputs = []
    for name in ("Point", "Local", "Rim", "RevealHeight", "Strength", "Surface"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        inputs.append(pin)
    look.set_editor_property("inputs", inputs)
    for node, name in zip((position, local, rim, cutoff, strength, surface),
                          ("Point", "Local", "Rim", "RevealHeight", "Strength", "Surface")):
        connect(node, look, name)
    for alpha, prop in ((False, u.MaterialProperty.MP_EMISSIVE_COLOR), (True, u.MaterialProperty.MP_OPACITY_MASK)):
        mask = expression(target, u.MaterialExpressionComponentMask, 120, 160 * int(alpha),
                          r=not alpha, g=not alpha, b=not alpha, a=alpha)
        connect(look, mask, "")
        output(mask, prop)
    base = expression(target, u.MaterialExpressionMultiply, 85, 700)
    connect(surface, base, "A")
    connect(strength, base, "B")
    output(base, u.MaterialProperty.MP_BASE_COLOR)
    for value, prop, y in ((.46, u.MaterialProperty.MP_ROUGHNESS, 510),
                           (.37, u.MaterialProperty.MP_METALLIC, 640)):
        output(expression(target, u.MaterialExpressionConstant, 110, y, r=value), prop)
    target.set_editor_property("shading_model", u.MaterialShadingModel.MSM_DEFAULT_LIT)
    return target


class LightSwordPreview:
    def __init__(self, actors, origin, field_scale=1.):
        target = actors.spawn_actor_from_class(u.SkeletalMeshActor, origin, u.Rotator(yaw=-90))
        target.set_actor_label("Schwert des Lichts – Markiertes Ziel")
        mannequin = target.skeletal_mesh_component
        mannequin.set_skeletal_mesh_asset(u.load_asset(QUINN_MESH))
        mannequin.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        idle = u.load_asset("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle")
        assert idle
        mannequin.override_animation_data(idle, False, False, 0, 1)
        mannequin.set_update_animation_in_editor(True)
        u.CelestBreathingEditorLibrary.preview_animation_pose(mannequin, idle, .35)
        center, extent = target.get_actor_bounds(False)
        target.set_actor_location(origin + u.Vector(0, 0, origin.z - (center.z - extent.z)), False, False)

        self.impact_point = origin + u.Vector(0, 0, HIT_HEIGHT)
        angle = math.radians(TILT_DEGREES)
        self.down = u.Vector(math.sin(angle), 0, -math.cos(angle))
        self.cross_axis = u.Vector(math.cos(angle), 0, math.sin(angle))
        field_center = self.impact_point + self.down * (-HIT_HEIGHT / self.down.z)
        self.reveal_height = 670.
        length_scale = 2.5
        asset = u.load_asset(SWORD_MESH)
        assert asset
        bounds = asset.get_bounds()
        self.tip_offset = self.down * ((bounds.origin.z + bounds.box_extent.z) * length_scale)
        self.blade_length = bounds.box_extent.z * 2. * length_scale
        self.sword = actors.spawn_actor_from_class(u.StaticMeshActor, origin)
        self.sword.set_actor_label("Schwert des Lichts – Fallende Klinge")
        self.sword.set_actor_rotation(u.MathLibrary.make_rot_from_zy(self.down, u.Vector(0, 1, 0)), False)
        self.sword.set_actor_scale3d(u.Vector(3.1, 2.5, length_scale))
        mesh = self.sword.static_mesh_component
        mesh.set_mobility(u.ComponentMobility.MOVABLE)
        mesh.set_static_mesh(asset)
        mesh.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        mesh.set_cast_shadow(False)
        self.look = u.MaterialLibrary.create_dynamic_material_instance(self.sword, sword_material())
        assert self.look
        self.look.set_scalar_parameter_value("RevealHeight", origin.z + self.reveal_height)
        for slot in range(mesh.get_num_materials()):
            mesh.set_material(slot, self.look)

        plane = u.load_asset("/Engine/BasicShapes/Plane")
        self.marker = actors.spawn_actor_from_class(u.StaticMeshActor, origin + u.Vector(0, 0, 1.8))
        self.marker.set_actor_label("Schwert des Lichts – Zielmarkierung")
        ring = self.marker.static_mesh_component
        ring.set_mobility(u.ComponentMobility.MOVABLE)
        ring.set_static_mesh(plane)
        ring.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        ring.set_cast_shadow(False)
        self.mark_look = ring.create_dynamic_material_instance(0, target_material())
        assert self.mark_look
        sphere = u.load_asset("/Engine/BasicShapes/Sphere")
        core = u.load_asset("/Game/Combat/Materials/M_AutoAttackCometCore")
        glow = u.load_asset("/Game/Combat/Materials/M_AutoAttackCometGlow")
        self.embers = [
            gold_mote(actors, sphere, glow if i % 3 == 0 else core, "Funke an der Klinge", origin,
                      u.LinearColor(2.9, 1.58, .38, 1))
            for i in range(24)
        ]
        self.field = GoldField(actors, field_center, field_scale)

    def update(self, age):
        self.field.update(age)
        visible = REVEAL <= age < FINISH
        self.sword.set_is_temporarily_hidden_in_editor(not visible)
        marked = age < PLANTED + .20
        self.marker.set_is_temporarily_hidden_in_editor(not marked)
        if marked:
            flash = max(0., 1. - (age - HIT) / .34) if age >= HIT else 0.
            size = 1.08 + .62 * (1 - flash) if age >= HIT else 1.08
            self.marker.set_actor_scale3d(u.Vector(size, size, 1))
            self.mark_look.set_scalar_parameter_value("Brightness", 2.85 * flash if age >= HIT else .55)
        if visible:
            if age < HIT:
                progress = (age - REVEAL) / (HIT - REVEAL)
                start_height = self.reveal_height + 2.
                height = start_height + (HIT_HEIGHT - start_height) * progress ** 1.36
            else:
                plunge = min(1., (age - HIT) / (PLANTED - HIT))
                height = PLANTED_HEIGHT + (HIT_HEIGHT - PLANTED_HEIGHT) * (1. - plunge) ** 2
            travel_from_hit = (height - HIT_HEIGHT) / self.down.z
            tip = self.impact_point + self.down * travel_from_hit
            self.sword.set_actor_location(tip - self.tip_offset, False, False)
            strength = 1. - max(0., (age - FADE) / (FINISH - FADE))
            self.look.set_scalar_parameter_value("Strength", strength)
            self.update_embers(age, tip, strength)
        else:
            for ember in self.embers:
                ember.set_is_temporarily_hidden_in_editor(True)

    def update_embers(self, age, tip, strength):
        airborne = age < PLANTED
        ground = self.impact_point.z - HIT_HEIGHT
        envelope = min(1., (age - REVEAL) / .15) * strength
        if not airborne:
            envelope *= .70
        for i, ember in enumerate(self.embers):
            phase = (age * (.47 + .04 * (i % 4)) + i * .61803399) % 1.
            azimuth = i * 2.39996 + phase * math.tau * 1.8 + age * 1.15
            radius = (18. + 5. * (i % 5)) * (.68 + .45 * phase)
            distance = self.blade_length * phase
            point = tip - self.down * distance + self.cross_axis * (math.cos(azimuth) * radius)
            point += u.Vector(0, math.sin(azimuth) * radius, 0)
            active = ground + 8. < point.z <= ground + self.reveal_height
            ember.set_is_temporarily_hidden_in_editor(not active)
            if active:
                size = (.034 + .009 * (i % 5)) * math.sin(math.pi * phase) * envelope
                ember.set_actor_location(point, False, False)
                ember.set_actor_scale3d(u.Vector(size, size, size * 1.2))


def target_material():
    target, created = material("M_LightSwordReviewTarget", u.BlendMode.BLEND_MASKED, REVIEW)
    if not created:
        return target
    uv = expression(target, u.MaterialExpressionTextureCoordinate, -500, 0)
    strength = expression(target, u.MaterialExpressionScalarParameter, -500, 145,
                          parameter_name="Brightness", default_value=1.)
    ring = expression(target, u.MaterialExpressionCustom, -200, 0,
                      output_type=u.CustomMaterialOutputType.CMOT_FLOAT1,
                      code="return step(abs(length(UV - .5) - .40), .012);")
    pin = u.CustomInput()
    pin.set_editor_property("input_name", "UV")
    ring.set_editor_property("inputs", [pin])
    connect(uv, ring, "UV")
    tint = expression(target, u.MaterialExpressionConstant3Vector, -500, 290,
                      constant=u.LinearColor(1.55, .83, .25, 1))
    emissive = expression(target, u.MaterialExpressionMultiply, -180, 155)
    connect(tint, emissive, "A")
    connect(strength, emissive, "B")
    output(emissive, u.MaterialProperty.MP_EMISSIVE_COLOR)
    output(ring, u.MaterialProperty.MP_OPACITY_MASK)
    target.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    return target


def field_material():
    target, created = material("M_LightSwordReviewRuneField", u.BlendMode.BLEND_TRANSLUCENT, REVIEW)
    if not created:
        return target
    uv = expression(target, u.MaterialExpressionTextureCoordinate, -510, 0)
    sweep = expression(target, u.MaterialExpressionScalarParameter, -510, 150, parameter_name="Sweep")
    strength = expression(target, u.MaterialExpressionScalarParameter, -510, 300, parameter_name="Strength")
    clock = expression(target, u.MaterialExpressionScalarParameter, -510, 450, parameter_name="FieldAge")
    light = expression(target, u.MaterialExpressionCustom, -190, 90,
                       output_type=u.CustomMaterialOutputType.CMOT_FLOAT4, code="""
float2 p = (UV - .5) * 2.10;
float radius = length(p);
float angle = atan2(p.y, p.x + 1.e-6);
float fade = 1. - smoothstep(.99, 1.015, radius);
float covered = 1. - smoothstep(Sweep - .035, Sweep + .015, radius);
float wave = (1. - smoothstep(.004, .038, abs(radius - Sweep))) * (1. - smoothstep(.88, 1., Sweep));
float mainLine = 1. - smoothstep(.0015, .007, abs(radius - .99));
float innerLine = 1. - smoothstep(.001, .006, abs(radius - .89));
float2 starOffset = float2(min(abs(p.x), abs(p.y)), abs(max(abs(p.x), abs(p.y)) - .941));
float starDistance = min(starOffset.x / .032 + pow(starOffset.y / .065, .52),
                         starOffset.y / .035 + pow(starOffset.x / .071, .52));
float star = 1. - smoothstep(.79, 1.02, starDistance);
float phase = angle * 3. - FieldAge * 1.4;
float filamentRadius = .965 + .015 * sin(angle * 5. + FieldAge * 1.8);
float filament = (1. - smoothstep(.001, .012, abs(radius - filamentRadius)))
                 * (.18 + .82 * pow(saturate(cos(phase)), 5.));
float halo = (1. - smoothstep(.004, .066, abs(radius - .976))) * (.32 + .68 * pow(saturate(cos(phase + 1.)), 3.));
float ground = lerp(.01, .05, smoothstep(.47, 1., radius));
float detail = mainLine * .55 + innerLine * .30 + filament * .47 + halo * .23 + star * .82;
float opacity = fade * saturate(covered * (ground + detail) + wave * .84) * Strength;
float ivory = saturate(max(wave, mainLine * .69 + innerLine * .34 + filament * .60 + star));
float3 tint = lerp(float3(1.22, .51, .14), float3(2.24, 2.08, 1.65), ivory);
return float4(tint, opacity);
""")
    inputs = []
    for name in ("UV", "Sweep", "Strength", "FieldAge"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        inputs.append(pin)
    light.set_editor_property("inputs", inputs)
    for node, name in zip((uv, sweep, strength, clock), ("UV", "Sweep", "Strength", "FieldAge")):
        connect(node, light, name)
    for alpha, prop in ((False, u.MaterialProperty.MP_EMISSIVE_COLOR), (True, u.MaterialProperty.MP_OPACITY)):
        mask = expression(target, u.MaterialExpressionComponentMask, 120, 160 * int(alpha),
                          r=not alpha, g=not alpha, b=not alpha, a=alpha)
        connect(light, mask, "")
        output(mask, prop)
    target.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    return target


def floating_rune(actors, origin):
    actor = actors.spawn_actor_from_class(u.DynamicMeshActor, origin)
    actor.set_actor_label("Schwert des Lichts – Schwebende Lichtrune")
    component = actor.get_dynamic_mesh_component()
    component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    component.set_cast_shadow(False)

    # Contour traced from the reference, including the recurved end points.
    outline = ((655, 189), (646, 338), (632, 254), (463, 420), (674, 512),
               (431, 751), (443, 576), (457, 664), (607, 526), (394, 428))
    face = ((0, 1, 2), (9, 0, 2), (9, 2, 3), (9, 3, 4), (5, 6, 7), (4, 5, 7), (4, 7, 8), (4, 8, 9))
    span = len(outline)
    levels = (19., 9., -7.)
    vertices = [u.Vector((535 - x) * .56, (470 - y) * .56, depth) for depth in levels for x, y in outline]
    colors = [u.LinearColor(level, 0, 0, 1) for level in (.94, .46, .10) for _ in outline]
    # Raised face, narrow gold shoulder, and lower cap form one closed mesh.
    for i in range(span):
        vertices[i] = u.Vector(vertices[i].x * .93, vertices[i].y * .93, vertices[i].z)
    bottom = span * (len(levels) - 1)
    triangles = [u.IntVector(a, c, b) for a, b, c in face]
    triangles.extend(u.IntVector(bottom + a, bottom + b, bottom + c) for a, b, c in face)
    for layer in range(len(levels) - 1):
        for i in range(span):
            a = layer * span + i
            b = layer * span + (i + 1) % span
            triangles.extend((u.IntVector(a, b, a + span), u.IntVector(b, b + span, a + span)))
    buffers = u.GeometryScriptSimpleMeshBuffers()
    buffers.set_editor_property("vertices", vertices)
    buffers.set_editor_property("triangles", triangles)
    buffers.set_editor_property("vertex_colors", colors)
    mesh = component.get_dynamic_mesh()
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh, buffers)
    assert u.GeometryScript_MeshQueries.get_is_closed_mesh(mesh)
    u.GeometryScript_Normals.set_per_face_normals(mesh)

    parent, created = material("M_LightSwordReviewFloatingGoldRune", u.BlendMode.BLEND_OPAQUE, REVIEW)
    if created:
        colors = expression(parent, u.MaterialExpressionVertexColor, -440, 0)
        strength = expression(parent, u.MaterialExpressionScalarParameter, -440, 170, parameter_name="Strength")
        glow = expression(parent, u.MaterialExpressionCustom, -135, 0,
                          output_type=u.CustomMaterialOutputType.CMOT_FLOAT3, code=f"""
float3 amber = float3{HOLY_GOLD_CORE} * .36;
float3 gold = float3{HOLY_GOLD_HIGHLIGHT};
return lerp(amber, gold, pow(Facet.r, 1.6)) * Strength;
""")
        inputs = []
        for name in ("Facet", "Strength"):
            pin = u.CustomInput()
            pin.set_editor_property("input_name", name)
            inputs.append(pin)
        glow.set_editor_property("inputs", inputs)
        connect(colors, glow, "Facet")
        connect(strength, glow, "Strength")
        output(glow, u.MaterialProperty.MP_EMISSIVE_COLOR)
        parent.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
        parent.set_editor_property("two_sided", True)
    component.set_material(0, parent)
    return actor, component.create_dynamic_material_instance(0)


def spawn_mesh(actors, asset, name, point):
    actor = actors.spawn_actor_from_class(u.StaticMeshActor, point)
    actor.set_actor_label(f"Schwert des Lichts – {name}")
    mesh = actor.static_mesh_component
    mesh.set_mobility(u.ComponentMobility.MOVABLE)
    mesh.set_static_mesh(asset)
    mesh.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    mesh.set_cast_shadow(False)
    return actor


def gold_mote(actors, sphere, glow, label, point, hot):
    mote = spawn_mesh(actors, sphere, label, point)
    tint = mote.static_mesh_component.create_dynamic_material_instance(0, glow)
    assert tint
    tint.set_vector_parameter_value("EnergyColor", u.LinearColor(.65, .29, .055, 1))
    tint.set_vector_parameter_value("HotColor", hot)
    return mote


def holy_ring(actors, origin, radius):
    if not u.EditorAssetLibrary.does_asset_exist(HOLY_SPLINE):
        return None
    blueprint = u.EditorAssetLibrary.load_blueprint_class(HOLY_SPLINE)
    ring = actors.spawn_actor_from_class(blueprint, origin)
    ring.set_actor_label("Schwert des Lichts – Holy-Spline")
    spline = ring.get_component_by_class(u.SplineComponent)
    steps = 24
    points = [u.Vector(radius * math.cos(math.tau * i / steps), radius * math.sin(math.tau * i / steps), 3.)
              for i in range(steps)]
    spline.set_spline_points(points, u.SplineCoordinateSpace.LOCAL, False)
    spline.set_closed_loop(True, True)
    return ring


class GoldField:
    def __init__(self, actors, origin, display_scale):
        self.origin = origin
        self.radius = FIELD_RADIUS_CM * display_scale
        plane = u.load_asset("/Engine/BasicShapes/Plane")
        self.floor = spawn_mesh(actors, plane, "Goldenes Bufffeld", origin + u.Vector(0, 0, 1.5))
        width = 2.10 * self.radius / 100.
        self.floor.set_actor_scale3d(u.Vector(width, width, 1))
        self.look = self.floor.static_mesh_component.create_dynamic_material_instance(0, field_material())
        assert self.look
        self.holy = holy_ring(actors, origin, self.radius * .985)
        sphere = u.load_asset("/Engine/BasicShapes/Sphere")
        glow = u.load_asset("/Game/Combat/Materials/M_AutoAttackCometGlow")
        core = u.load_asset("/Game/Combat/Materials/M_AutoAttackCometCore")
        rune_scale = .41 if display_scale == 1. else .21
        self.rune_height = 103. if display_scale == 1. else 53.
        self.links = []
        for x, y in ((1, 0), (0, 1), (-1, 0), (0, -1)):
            offset = u.Vector(x, y, 0) * (self.radius * .941)
            rune, look = floating_rune(actors, origin + offset)
            assert look
            rune.set_actor_scale3d(u.Vector(rune_scale, rune_scale, rune_scale))
            rune.set_actor_rotation(u.Rotator(roll=-44), False)
            lights = [gold_mote(actors, sphere, core, "Wandernder Lichtpunkt", origin,
                                u.LinearColor(2.7, 1.64, .54, 1)) for _ in range(5)]
            self.links.append((offset, rune, look, lights))
        self.motes = []
        for i, fraction in enumerate((.66, .94, .43, .82, .71, .52, .88, .62)):
            angle = i * 2.39996
            offset = u.Vector(math.cos(angle), math.sin(angle), 0) * (self.radius * fraction)
            mote = gold_mote(actors, sphere, glow, "Goldpartikel", origin + offset, u.LinearColor(1.8, 1.0, .22, 1))
            self.motes.append((mote, offset, fraction))

    def update(self, age):
        visible = PLANTED <= age < FINISH
        self.floor.set_is_temporarily_hidden_in_editor(not visible)
        field_age = age - PLANTED
        strength = max(0., min(1., (FINISH - age) / (FINISH - FADE)))
        sweep = min(1.02, field_age * 1.02 / FIELD_SWEEP_SECONDS)
        if self.holy:
            self.holy.set_is_temporarily_hidden_in_editor(not (visible and field_age >= FIELD_SWEEP_SECONDS))
        if visible:
            self.look.set_scalar_parameter_value("Sweep", sweep)
            self.look.set_scalar_parameter_value("Strength", strength)
            self.look.set_scalar_parameter_value("FieldAge", field_age)
        for index, (offset, rune, look, lights) in enumerate(self.links):
            linked = visible and sweep >= .90
            rune.set_is_temporarily_hidden_in_editor(not linked)
            hover = self.rune_height + 6. * math.sin(field_age * 2.7 + index * .55)
            if linked:
                rune.set_actor_location(self.origin + offset + u.Vector(0, 0, hover), False, False)
                look.set_scalar_parameter_value("Strength", strength * min(1., (field_age - .56) / .16))
            for point, light in enumerate(lights):
                phase = (field_age * .92 + point / len(lights) + index * .105) % 1.
                active = visible and phase < sweep
                light.set_is_temporarily_hidden_in_editor(not active)
                if active:
                    # Keep the linked dots slightly above the width of the ground wash.
                    height = 34. + (hover - 34.) * phase ** 2 - 20. * math.sin(math.pi * phase)
                    light.set_actor_location(self.origin + offset * phase + u.Vector(0, 0, height), False, False)
                    size = .063 * math.sin(math.pi * phase) ** .6 * strength
                    light.set_actor_scale3d(u.Vector(size * 1.22, size, size))
        for i, (mote, offset, fraction) in enumerate(self.motes):
            active = visible and sweep >= fraction
            mote.set_is_temporarily_hidden_in_editor(not active)
            if active:
                phase = (field_age * (.55 + .06 * i) + .24 * i) % 1.
                size = .075 * math.sin(math.pi * phase) * strength
                mote.set_actor_location(self.origin + offset + u.Vector(0, 0, 8 + 38 * phase), False, False)
                mote.set_actor_scale3d(u.Vector(size, size, size * 1.35))
