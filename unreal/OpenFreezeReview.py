"""Compare a shared ice overlay in a FrontendApiHost preview with the local RigReview wolf assets."""

import json
from pathlib import Path
from random import Random
import sys
import time

import unreal as u

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "unreal"))
from IceVineBindingZones import QUINN_MESH, WOLF_MESH

REPORT = ROOT / "tmp/freeze-review"
FREEZE_START = .55
FREEZE_SECONDS = 2.5
RELEASE = FREEZE_START + FREEZE_SECONDS
BURN_MARGIN = .25
BURN_PULSES = (.55, 1.55)
BREAK_SECONDS = .32
LOOP = 5.0
CAMERA = (15, -510, 158)


def smooth(value):
    t = min(1.0, max(0.0, value))
    return t * t * (3.0 - 2.0 * t)


def ice_overlay(folder="/Game/Combat/Previews/LocalFreeze", name="M_FreezeReview_ClearIce"):
    edit = u.MaterialEditingLibrary
    material = u.find_object(None, f"{folder}/{name}.{name}")
    if material is None:
        material = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    else:
        edit.delete_all_material_expressions(material)
    assert material
    material.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)

    def node(kind, x, y, **props):
        expression = edit.create_material_expression(material, kind, x, y)
        assert expression
        for key, value in props.items():
            expression.set_editor_property(key, value)
        return expression

    def wire(source, target, pin="", output=""):
        assert edit.connect_material_expressions(source, output, target, pin), pin

    def material_output(source, prop):
        assert edit.connect_material_property(source, "", prop), prop

    position = node(u.MaterialExpressionPreSkinnedPosition, -890, -140)
    rest_space = node(u.MaterialExpressionVertexInterpolator, -690, -140)
    wire(position, rest_space, "VS")
    rim = node(u.MaterialExpressionFresnel, -689, 100, exponent=3.3, base_reflect_fraction=.035)
    coverage = node(u.MaterialExpressionScalarParameter, -689, 220, parameter_name="FreezeCoverage", default_value=1.)
    detail = node(u.MaterialExpressionScalarParameter, -689, 340, parameter_name="RestToCentimeters", default_value=1.)
    world_position = node(u.MaterialExpressionWorldPosition, -890, 440)
    burn_strength = node(u.MaterialExpressionScalarParameter, -890, 540, parameter_name="BurnStrength")
    burn_spots = [node(u.MaterialExpressionVectorParameter, -890, 670 + index * 120,
                       parameter_name=f"BurnSpot{index}") for index in range(3)]
    pattern = node(u.MaterialExpressionCustom, -290, 0, output_type=u.CustomMaterialOutputType.CMOT_FLOAT4,
                   code="""
float3 p = Rest * Scale * .041;
float3 warped = p + .16 * sin(p.zxy * 2.4 + sin(p.yzx * 1.7));
float3 cell = floor(warped);
float closest = 8;
float nextClosest = 8;
[unroll] for (int z=-1; z<=1; ++z)
[unroll] for (int y=-1; y<=1; ++y)
[unroll] for (int x=-1; x<=1; ++x)
{
    float3 key = cell + float3(x,y,z);
    float3 hash = frac(sin(float3(dot(key,float3(127.1,311.7,74.7)),
                                 dot(key,float3(269.5,183.3,246.1)),
                                 dot(key,float3(113.5,271.9,124.6)))) * 43758.5453);
    float3 delta = key + .20 + hash * .60 - warped;
    float distance = dot(delta, delta);
    nextClosest = min(nextClosest, max(distance, closest));
    closest = min(closest, distance);
}
float seam = nextClosest - closest;
float crack = 1-smoothstep(.016,.080,seam);
float feather = 1-smoothstep(.028,.23,seam);
float frostNoise = .5 + .5*sin(dot(p,float3(2.2,-1.3,3.6)) + 1.8*sin(dot(p,float3(-1.4,2.5,.82))));
float frost = saturate(smoothstep(.57,.94,frostNoise)*.61 + Rim*.34 + feather*.38);
float grain = .5+.5*sin(dot(p,float3(43.2,39.7,-37.1)) + sin(dot(p,float3(11.,-9.6,13.7))));
frost *= lerp(.84,1,grain);
float progress = smoothstep(0,.36,Coverage - .20*(1-frostNoise));
float3 clearTint = float3(.18,.39,.56);
float3 frostTint = float3(.68,.87,.99);
float3 color = lerp(lerp(clearTint,frostTint,frost), float3(.72,.91,1.), crack*.85);
float opacity = saturate(.26+frost*.48+crack*.42+Rim*.15)*progress;
float spotDistance = min(length(BurnPosition - Spot0.xyz) / max(Spot0.w, .001),
                     min(length(BurnPosition - Spot1.xyz) / max(Spot1.w, .001),
                         length(BurnPosition - Spot2.xyz) / max(Spot2.w, .001)));
float burnShape = spotDistance + .25*(frostNoise - .5) + .11*(grain - .5);
float burn = (1 - smoothstep(.55, 1., burnShape))*BurnStrength;
float3 deepBlue = lerp(float3(.01,.045,.20), float3(.03,.16,.52), feather);
color = lerp(color, deepBlue, burn*(1 - .54*crack));
opacity = lerp(opacity, max(opacity, .84), burn*progress);
return float4(color,opacity);
""")
    inputs = []
    for label in ("Rest", "Rim", "Coverage", "Scale", "BurnPosition", "BurnStrength", "Spot0", "Spot1", "Spot2"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name", label)
        inputs.append(pin)
    pattern.set_editor_property("inputs", inputs)
    for source, label in zip((rest_space, rim, coverage, detail), ("Rest", "Rim", "Coverage", "Scale")):
        wire(source, pattern, label)
    wire(world_position, pattern, "BurnPosition")
    wire(burn_strength, pattern, "BurnStrength")
    for index, spot in enumerate(burn_spots):
        wire(spot, pattern, f"Spot{index}", "RGBA")

    color = node(u.MaterialExpressionComponentMask, 20, -70, r=True, g=True, b=True, a=False)
    opacity = node(u.MaterialExpressionComponentMask, 20, 80, r=False, g=False, b=False, a=True)
    wire(pattern, color)
    wire(pattern, opacity)
    material_output(color, u.MaterialProperty.MP_BASE_COLOR)
    material_output(opacity, u.MaterialProperty.MP_OPACITY)
    glow = node(u.MaterialExpressionMultiply, 190, -100, const_b=.37)
    wire(color, glow, "A")
    material_output(glow, u.MaterialProperty.MP_EMISSIVE_COLOR)
    roughness = node(u.MaterialExpressionConstant, 170, 160, r=.29)
    material_output(roughness, u.MaterialProperty.MP_ROUGHNESS)
    normal = node(u.MaterialExpressionVertexNormalWS, -680, 520)
    offset = node(u.MaterialExpressionMultiply, -300, 520, const_b=.20)
    wire(normal, offset, "A")
    material_output(offset, u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    material.set_editor_property("translucency_lighting_mode", u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    edit.set_base_material_usage(material, u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    return material


class Figure:
    def __init__(self, actors, name, origin, yaw, mesh_path, clip_path, freeze_pose, bones, ice):
        mesh, self.clip = u.load_asset(mesh_path), u.load_asset(clip_path)
        assert mesh and self.clip, (mesh_path, clip_path)
        assert self.clip.get_skeleton() == mesh.get_editor_property("skeleton")
        self.freeze_pose = freeze_pose
        self.actor = actors.spawn_actor_from_class(u.SkeletalMeshActor, origin, u.Rotator(yaw=yaw))
        self.actor.set_actor_label(name)
        self.component = self.actor.skeletal_mesh_component
        self.component.set_skeletal_mesh_asset(mesh)
        self.component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        self.component.override_animation_data(self.clip, False, False, 0, 1)
        self.component.set_update_animation_in_editor(True)
        self.pose(freeze_pose)
        center, extent = self.actor.get_actor_bounds(False)
        scale = 1.0
        if mesh_path == WOLF_MESH:
            scale = 147 / (2 * max(extent.x, extent.y))
            self.actor.set_actor_scale3d(u.Vector(1, 1, 1) * scale)
            source = u.load_asset("/Game/RigReview/Wolf/SKM_Wolf/SkeletalMeshes/SKM_Wolf")
            assert source, "Missing textured wolf source mesh"
            self.component.set_material(0, source.get_editor_property("materials")[0].get_editor_property("material_interface"))
        ground_offset = u.Vector(0, 0, extent.z * scale - 7)
        self.actor.set_actor_location(origin + (origin - center) * scale + ground_offset, False, False)
        self.ice = u.MaterialLibrary.create_dynamic_material_instance(self.actor, ice)
        self.ice.set_scalar_parameter_value("RestToCentimeters", scale)
        self.configure_burn_spots(mesh_path)
        self.visible = False
        self.center = origin + ground_offset

        shard_mesh = u.load_asset("/Game/Combat/VFX/HealerIce/SM_WaterSphere_Shard0")
        assert shard_mesh
        rng = Random(64)
        self.fragments = []
        for bone in bones:
            assert self.component.does_socket_exist(bone), bone
            point = self.component.get_socket_location(bone)
            outward = point - self.center
            outward = outward * (1.0 / max(1.0, outward.length()))
            shard = actors.spawn_actor_from_class(u.StaticMeshActor, point)
            shard.set_actor_label(f"{name} – Tau-Splitter")
            part = shard.static_mesh_component
            part.set_mobility(u.ComponentMobility.MOVABLE)
            part.set_static_mesh(shard_mesh)
            part.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            part.set_cast_shadow(False)
            velocity = outward * rng.uniform(65, 108) + u.Vector(0, 0, 24)
            self.fragments.append((shard, point + outward * 6, velocity, rng.uniform(.28, .51)))

    def pose(self, seconds):
        u.CelestBreathingEditorLibrary.preview_animation_pose(self.component, self.clip, seconds)

    def configure_burn_spots(self, mesh_path):
        bone = self.component.get_socket_location
        if mesh_path == WOLF_MESH:
            shoulder = min((bone(f"leg_front_{side}_top0") for side in ("left", "right")), key=lambda point: point.y)
            foreleg = min(((bone(f"leg_front_{side}_bot0") + bone(f"leg_front_{side}_ankle")) * .5
                           for side in ("left", "right")), key=lambda point: point.y)
            flank = shoulder * .43 + bone("tail0") * .57 + u.Vector(0, 0, -7)
            spots = ((shoulder, 13), (flank, 16), (foreleg, 9))
        else:
            upperarm = (bone("upperarm_l") + bone("lowerarm_l")) * .5
            lower_torso = bone("spine_01") + u.Vector(0, 0, 3)
            spots = ((bone("spine_04"), 15), (lower_torso, 11), (upperarm, 9))
        camera = u.Vector(*CAMERA)
        for index, (center, radius) in enumerate(spots):
            toward_camera = camera - center
            center += toward_camera * (.65 * radius / toward_camera.length())
            self.ice.set_vector_parameter_value(f"BurnSpot{index}", u.LinearColor(center.x, center.y, center.z, radius))

    def update(self, age):
        pose_time = self.freeze_pose * min(1., age / FREEZE_START) + max(0., age - RELEASE) * .52
        self.pose(min(self.clip.get_play_length() - .001, pose_time))
        thaw = age - RELEASE
        frozen = FREEZE_START <= age < RELEASE + .13
        if frozen != self.visible:
            self.component.set_overlay_material(self.ice if frozen else None)
            self.visible = frozen
        if frozen:
            freeze_age = age - FREEZE_START
            amount = smooth(freeze_age / .17) * (1 - smooth(thaw / .13))
            self.ice.set_scalar_parameter_value("FreezeCoverage", amount)
            burn_window = smooth((freeze_age - BURN_MARGIN) / .12) * smooth((FREEZE_SECONDS - BURN_MARGIN - freeze_age) / .12)
            pulse = max(1 - smooth(abs(freeze_age - tick) / .18) for tick in BURN_PULSES)
            self.ice.set_scalar_parameter_value("BurnStrength", burn_window * (.72 + .28 * pulse))
        for index, (shard, origin, velocity, size) in enumerate(self.fragments):
            visible = 0 <= thaw < BREAK_SECONDS
            shard.set_is_temporarily_hidden_in_editor(not visible)
            if visible:
                shard.set_actor_location(origin + velocity * thaw + u.Vector(0, 0, -190 * thaw * thaw), False, False)
                shard.set_actor_rotation(u.Rotator(pitch=index * 24 + 290 * thaw, yaw=index * 47, roll=-210 * thaw), False)
                shard.set_actor_scale3d(u.Vector(1, 1, 1) * (size * (1 - smooth((thaw - .13) / .19))))


def open_review():
    assert Path(u.Paths.project_dir()).name == "FrontendApiHost"
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert not editor.get_game_world()
    world = u.EditorLoadingAndSavingUtils.new_blank_map(False)
    assert world
    floor = actors.spawn_actor_from_class(u.StaticMeshActor, u.Vector(0, 60, -6))
    floor.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Cube"))
    floor.set_actor_scale3d(u.Vector(17, 16, .12))
    for yaw, pitch, power in ((-44, -51, 4.0), (138, -31, 2.8)):
        light = actors.spawn_actor_from_class(u.DirectionalLight, u.Vector(0, 0, 400))
        light.set_actor_rotation(u.Rotator(yaw=yaw, pitch=pitch), False)
        light.light_component.set_mobility(u.ComponentMobility.MOVABLE)
        light.light_component.set_editor_property("intensity", power)
        light.light_component.set_editor_property("forward_shading_priority", int(yaw < 0))
        light.light_component.set_editor_property("cast_shadows", yaw < 0)

    ice = ice_overlay()
    figures = [
        Figure(actors, "Mensch – Quinn", u.Vector(-114, 0, 0), -132, QUINN_MESH,
               "/Game/Combat/Animations/Shield/A_Knight_019_Ruestungsbrecher_Quinn", 32 / 60,
               ("head", "spine_04", "lowerarm_r", "lowerarm_l", "calf_l", "calf_r"), ice),
        Figure(actors, "Grauwolf", u.Vector(114, 0, 0), 111, WOLF_MESH, WOLF_MESH + "_Anim", .46,
               ("tail0", "tail2", "leg_hind_left_ankle", "leg_hind_right_ankle"), ice),
    ]
    camera = u.Vector(*CAMERA)
    editor.set_level_viewport_camera_info(camera, u.MathLibrary.find_look_at_rotation(camera, u.Vector(0, 0, 91)))
    viewport = levels.get_active_viewport_config_key()
    levels.editor_set_game_view(True, viewport)
    levels.set_level_viewport_fov(57, viewport)
    for command in ("r.EyeAdaptationQuality 0", "r.MotionBlurQuality 0", "ShowFlag.Grid 0", "ShowFlag.Billboard 0"):
        u.SystemLibrary.execute_console_command(world, command)
    actors.clear_actor_selection_set()
    REPORT.mkdir(parents=True, exist_ok=True)
    (REPORT / "scene.json").write_text(json.dumps({"figures": [f.actor.get_actor_label() for f in figures],
        "freezeSeconds": FREEZE_SECONDS, "burnWindowSeconds": [BURN_MARGIN, FREEZE_SECONDS - BURN_MARGIN],
        "burnPulseSeconds": BURN_PULSES, "overlay": ice.get_path_name(), "offsetCm": .20},
        ensure_ascii=False, indent=2), encoding="utf-8")

    started = time.monotonic()
    next_update = 0.
    samples = [("normal", FREEZE_START - .02), ("frozen", FREEZE_START + .21),
               ("burn", FREEZE_START + BURN_PULSES[0]), ("thaw", RELEASE + .12)]
    capture_wait_until = 0.
    awaiting_frame = None

    def tick(_):
        nonlocal next_update, capture_wait_until, awaiting_frame
        if editor.get_editor_world() != world:
            u.unregister_slate_post_tick_callback(handle)
            return
        elapsed = time.monotonic() - started
        if elapsed < max(next_update, capture_wait_until):
            return
        if awaiting_frame:
            u.AutomationLibrary.take_high_res_screenshot(1440, 900, str(REPORT / f"{awaiting_frame}.png"))
            awaiting_frame = None
            capture_wait_until = elapsed + .6
            return
        next_update = elapsed + 1 / 30
        age = elapsed % LOOP
        if elapsed >= 8 and samples:
            awaiting_frame, age = samples.pop(0)
            capture_wait_until = elapsed + .23
        for figure in figures:
            figure.update(age)

    handle = u.register_slate_post_tick_callback(tick)
    u.log("Freeze review ready: shared skeletal overlay and three pulsing freezer-burn spots per figure.")


if __name__ == "__main__":
    open_review()
