"""Preview a single light sword descending through a fixed reveal plane."""

import math
from pathlib import Path

import unreal as u

from HealerIceReviewMaterials import REVIEW, connect, expression, material, output
from IceVineBindingZones import QUINN_MESH
from LightSwordMeshPreview import sword_mesh
from SkybreakerPreview import BEAM_HEIGHT_CM


REVEAL = .18
EMERGED = .70
AIM_START = .82
LAUNCH = 1.20
# Preserve the old launch speed and make the old terminal speed the new mean speed.
FLIGHT_SECONDS = .95 / 1.42
FLIGHT_START_SPEED_FRACTION = .58 / 1.42
HIT = LAUNCH + FLIGHT_SECONDS
PLANTED = HIT + .14
FADE = PLANTED + 3.96
FINISH = FADE + .45
TILT_DEGREES = 20.
HIT_HEIGHT = 114.
PLANTED_HEIGHT = -29.
FIELD_RADIUS_CM = 750.
FIELD_SWEEP_SECONDS = .66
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
    target, created = material("M_LightSwordReviewContinuousAtlas", u.BlendMode.BLEND_MASKED, REVIEW)
    if not created:
        return target
    position = expression(target, u.MaterialExpressionWorldPosition, -550, 0)
    local = expression(target, u.MaterialExpressionTransformPosition, -550, 540,
                       transform_source_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD,
                       transform_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    connect(position, local, "")
    atlas = expression(target, u.MaterialExpressionTextureObject, -550, 680, texture=atlas_texture)
    uv = expression(target, u.MaterialExpressionTextureCoordinate, -550, 810)
    piece = expression(target, u.MaterialExpressionVertexColor, -550, 940)
    surface = expression(target, u.MaterialExpressionCustom, -205, 580,
                         output_type=u.CustomMaterialOutputType.CMOT_FLOAT3, code="""
float3 ornament = Texture2DSample(Atlas, AtlasSampler, UV).rgb;
float width = lerp(5., .05, smoothstep(107., 122., Local.z));
float2 bladeUV = float2(423. + 30. * clamp(Local.x / width, -1., 1.),
                       lerp(587., 22., saturate((Local.z - 40.) / 82.)));
float3 blade = Texture2DSample(Atlas, AtlasSampler, bladeUV / float2(1774., 887.)).rgb;
return lerp(ornament, blade, Piece.r * smoothstep(41., 59., Local.z));
""")
    surface_pins = []
    for name in ("UV", "Atlas", "Local", "Piece"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        surface_pins.append(pin)
    surface.set_editor_property("inputs", surface_pins)
    connect(uv, surface, "UV")
    connect(atlas, surface, "Atlas")
    connect(local, surface, "Local")
    connect(piece, surface, "Piece")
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
float halfBlade = 5.1 + 1.2 * (1. - smoothstep(1., 10., abs(z - 109.)));
halfBlade *= lerp(1., .04, saturate((z - 110.) / 12.));
float bevel = smoothstep(.61, .98, x / halfBlade);
float fuller = 1. - smoothstep(.48, .77, x);
fuller *= smoothstep(21., 26., z) * (1. - smoothstep(85., 99., z));
float grip = smoothstep(-15., -11., z) * (1. - smoothstep(9., 12., z));
float blade = Piece.r * smoothstep(41., 59., z);
float ridge = (1. - smoothstep(.11, .29, x)) * (1. - .65 * fuller);
float casting = (.04 + .27 * bevel + .38 * ridge + .16 * Rim);
float hilt = (.04 + Rim * .24) * (1. - .87 * grip);
float3 core = float3{HOLY_GOLD_CORE};
float3 bloom = float3{HOLY_GOLD_HIGHLIGHT};
float3 bladeTint = lerp(core * .08, bloom, casting);
float3 hiltTint = lerp(core * .025, bloom, hilt);
float3 tint = lerp(hiltTint, bladeTint, blade) + Surface * (.66 - .40 * grip) + bloom * revealEdge * .26;
return float4(tint * Strength, step(0., depth));
""")
    inputs = []
    for name in ("Point", "Local", "Rim", "RevealHeight", "Strength", "Surface", "Piece"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        inputs.append(pin)
    look.set_editor_property("inputs", inputs)
    for node, name in zip((position, local, rim, cutoff, strength, surface, piece),
                          ("Point", "Local", "Rim", "RevealHeight", "Strength", "Surface", "Piece")):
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
        self.editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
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

        self.origin = origin
        self.target = target
        self.target_start = target.get_actor_location()
        self.launch_impact = None
        initial_impact = origin + u.Vector(0, 0, HIT_HEIGHT)
        angle = math.radians(TILT_DEGREES)
        self.initial_down = u.Vector(math.sin(angle), 0, -math.cos(angle))
        self.reveal_height = origin.z + BEAM_HEIGHT_CM
        length_scale = 2.5
        asset = sword_mesh()
        bounds = asset.get_bounds()
        self.tip_offset = (bounds.origin.z + bounds.box_extent.z) * length_scale
        self.blade_length = bounds.box_extent.z * 2. * length_scale
        hover_height = self.reveal_height - self.blade_length - 12.
        self.hover_tip = initial_impact + self.initial_down * ((hover_height - initial_impact.z) / self.initial_down.z)
        self.sword = actors.spawn_actor_from_class(u.StaticMeshActor, origin)
        self.sword.set_actor_label("Schwert des Lichts – Fallende Klinge")
        self.sword.set_actor_scale3d(u.Vector(3.1, 2.5, length_scale))
        mesh = self.sword.static_mesh_component
        mesh.set_mobility(u.ComponentMobility.MOVABLE)
        mesh.set_static_mesh(asset)
        mesh.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        mesh.set_cast_shadow(False)
        self.look = u.MaterialLibrary.create_dynamic_material_instance(self.sword, sword_material())
        assert self.look
        self.look.set_scalar_parameter_value("RevealHeight", self.reveal_height)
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
        spark = u.load_asset("/Game/Combat/Healing/Drafts/M_HealingSpark")
        assert spark
        self.spell_spark = u.MaterialLibrary.create_dynamic_material_instance(self.sword, spark)
        assert self.spell_spark
        self.spell_spark.set_vector_parameter_value("Tint", u.LinearColor(2.65, 1.61, .52, 1))
        self.embers = [spawn_spark(actors, plane, self.spell_spark, "Feiner Klingenfunke", origin)
                       for _ in range(40)]
        self.field = GoldField(actors, origin, field_scale, plane, self.spell_spark)

    def sword_pose(self, age, impact):
        aimed = u.MathLibrary.get_direction_unit_vector(self.hover_tip, impact)
        if age < LAUNCH:
            emerge = max(0., min(1., (age - REVEAL) / (EMERGED - REVEAL)))
            emerge = emerge * emerge * (3. - 2. * emerge)
            amount = max(0., (age - AIM_START) / (LAUNCH - AIM_START))
            amount = amount * amount * (3. - 2. * amount)
            down = u.MathLibrary.normal(self.initial_down + (aimed - self.initial_down) * amount)
            tip = u.Vector(self.hover_tip.x, self.hover_tip.y,
                           self.reveal_height + 2. + (self.hover_tip.z - self.reveal_height - 2.) * emerge)
            return tip, down
        if age < HIT:
            t = (age - LAUNCH) / FLIGHT_SECONDS
            start = FLIGHT_START_SPEED_FRACTION
            progress = t * (start + (1. - start) * t)
            return self.hover_tip + (impact - self.hover_tip) * progress, aimed
        plunge = min(1., (age - HIT) / (PLANTED - HIT))
        drop = (HIT_HEIGHT - PLANTED_HEIGHT) * (1. - (1. - plunge) ** 2)
        return impact + aimed * (-drop / aimed.z), aimed

    def update(self, age):
        camera, _ = self.editor.get_level_viewport_camera_info()
        ground = self.origin + self.target.get_actor_location() - self.target_start
        impact = ground + u.Vector(0, 0, HIT_HEIGHT)
        if age < LAUNCH:
            self.launch_impact = None
        elif self.launch_impact is None:
            self.launch_impact = impact
            down = u.MathLibrary.get_direction_unit_vector(self.hover_tip, impact)
            self.field.move_to(impact + down * (-HIT_HEIGHT / down.z))
        if self.launch_impact is not None:
            impact = self.launch_impact
            ground = impact - u.Vector(0, 0, HIT_HEIGHT)
        self.field.update(age, camera)
        visible = REVEAL <= age < FINISH
        self.sword.set_is_temporarily_hidden_in_editor(not visible)
        marked = age < PLANTED + .20
        self.marker.set_is_temporarily_hidden_in_editor(not marked)
        if marked:
            self.marker.set_actor_location(ground + u.Vector(0, 0, 1.8), False, False)
            flash = max(0., 1. - (age - HIT) / .34) if age >= HIT else 0.
            size = 1.08 + .62 * (1 - flash) if age >= HIT else 1.08
            self.marker.set_actor_scale3d(u.Vector(size, size, 1))
            self.mark_look.set_scalar_parameter_value("Brightness", 2.85 * flash if age >= HIT else .55)
        if visible:
            tip, down = self.sword_pose(age, impact)
            rotation = u.MathLibrary.make_rot_from_zy(down, u.Vector(0, 1, 0))
            self.sword.set_actor_rotation(rotation, False)
            self.sword.set_actor_location(tip - down * self.tip_offset, False, False)
            strength = 1. - max(0., (age - FADE) / (FINISH - FADE))
            self.look.set_scalar_parameter_value("Strength", strength)
            self.update_embers(age, tip, down, ground.z, strength, camera)
        else:
            for ember in self.embers:
                ember.set_is_temporarily_hidden_in_editor(True)

    def update_embers(self, age, tip, down, ground, strength, camera):
        airborne = age < PLANTED
        cross_axis = u.MathLibrary.normal(u.MathLibrary.cross_vector_vector(down, u.Vector(0, 1, 0)))
        side = u.MathLibrary.cross_vector_vector(cross_axis, down)
        envelope = min(1., (age - REVEAL) / .15) * strength
        if not airborne:
            envelope *= .83
        self.spell_spark.set_scalar_parameter_value("Fade", envelope * .74)
        for i, ember in enumerate(self.embers):
            phase = (age * (.18 + .03 * (i % 5)) + i * .61803399) % 1.
            azimuth = i * 2.39996 + age * (1.25 + .07 * (i % 7)) + .24 * math.sin(age * 2.9 + i)
            radius = 16. + 5. * (i % 7) + 4. * math.sin(age * 2.1 + i)
            distance = self.blade_length * phase
            point = tip - down * distance + cross_axis * (math.cos(azimuth) * radius)
            point += side * (math.sin(azimuth) * radius)
            active = ground + 8. < point.z <= self.reveal_height
            ember.set_is_temporarily_hidden_in_editor(not active)
            if active:
                size = (.012 + .005 * (i % 5)) * math.sin(math.pi * phase) ** .5
                place_spark(ember, point, camera, size)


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


def spawn_mesh(actors, asset, name, point):
    actor = actors.spawn_actor_from_class(u.StaticMeshActor, point)
    actor.set_actor_label(f"Schwert des Lichts – {name}")
    mesh = actor.static_mesh_component
    mesh.set_mobility(u.ComponentMobility.MOVABLE)
    mesh.set_static_mesh(asset)
    mesh.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    mesh.set_cast_shadow(False)
    return actor


def spawn_spark(actors, plane, material_instance, label, origin):
    actor = spawn_mesh(actors, plane, label, origin)
    actor.static_mesh_component.set_material(0, material_instance)
    return actor


def place_spark(actor, point, camera, size):
    normal = camera - point
    tangent = u.Vector(-normal.y, normal.x, 0)
    actor.set_actor_rotation(u.MathLibrary.make_rot_from_zx(normal, tangent), False)
    actor.set_actor_location(point, False, False)
    actor.set_actor_scale3d(u.Vector(size, size, 1.))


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
    def __init__(self, actors, origin, display_scale, plane, spark):
        self.origin = origin
        self.radius = FIELD_RADIUS_CM * display_scale
        self.floor = spawn_mesh(actors, plane, "Goldenes Bufffeld", origin + u.Vector(0, 0, 1.5))
        width = 2.10 * self.radius / 100.
        self.floor.set_actor_scale3d(u.Vector(width, width, 1))
        self.look = self.floor.static_mesh_component.create_dynamic_material_instance(0, field_material())
        assert self.look
        self.holy = holy_ring(actors, origin, self.radius * .985)
        self.motes = []
        for i, fraction in enumerate((.66, .94, .43, .82, .71, .52, .88, .62)):
            angle = i * 2.39996
            offset = u.Vector(math.cos(angle), math.sin(angle), 0) * (self.radius * fraction)
            mote = spawn_spark(actors, plane, spark, "Feiner Feldfunke", origin + offset)
            self.motes.append((mote, offset, fraction))

    def move_to(self, origin):
        self.origin = origin
        self.floor.set_actor_location(origin + u.Vector(0, 0, 1.5), False, False)
        if self.holy:
            self.holy.set_actor_location(origin, False, False)

    def update(self, age, camera):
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
        for i, (mote, offset, fraction) in enumerate(self.motes):
            active = visible and sweep >= fraction
            mote.set_is_temporarily_hidden_in_editor(not active)
            if active:
                phase = (field_age * (.55 + .06 * i) + .24 * i) % 1.
                size = (.025 + .005 * (i % 3)) * math.sin(math.pi * phase)
                drift = u.Vector(5. * math.sin(i + phase * math.tau), 4. * math.cos(i + phase * math.tau), 8 + 38 * phase)
                place_spark(mote, self.origin + offset + drift, camera, size)
