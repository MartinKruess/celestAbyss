"""Isolated idle look-development board. Never changes production slime assets.

Run with -ExecutePythonScript in an owned rendering editor. -SlimeLookdevCapture
captures the saved board and exits. The poison shading is an artistic draft;
its mesh inclusions provide real depth without simulating fluid.
"""
from pathlib import Path
import json
import time
import math
import runpy
import re
import unreal as u

ROOT = Path(__file__).resolve().parents[1]
DEST = '/Game/Creatures/Slimes/Lookdev'
SOURCE = '/Game/Creatures/Slimes/Prototype'
MAP = DEST + '/L_SlimeLookdev'
OUT = ROOT / 'output/slime-lookdev'
OUT.mkdir(parents=True, exist_ok=True)
E = u.MaterialEditingLibrary
A = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not editor.get_game_world(), 'Use an idle, isolated authoring editor'


def asset(name, cls, factory):
    return u.load_asset(DEST + '/' + name) or tools.create_asset(name, DEST, cls, factory)


def node(m, kind, **properties):
    result = E.create_material_expression(m, getattr(u, 'MaterialExpression' + kind))
    result.set_editor_property('desc', 'SlimeLookdevGenerated')
    for key, value in properties.items():
        result.set_editor_property(key, value)
    return result


def wire(a, b, pin, output=''):
    assert E.connect_material_expressions(a, output, b, pin), pin


def param(m, name, value):
    return node(m, 'ScalarParameter', parameter_name=name, default_value=value)


def clear_material(material):
    # UE 5.8 DeleteAllMaterialExpressions iterates the same array it removes
    # entries from and can leave disconnected nodes behind. Use a snapshot.
    for expression in list(E.get_material_expressions(material)):
        E.delete_material_expression(material, expression)
    assert E.get_num_material_expressions(material) == 0


INDEPENDENT_FORM = r"""
float finalWeight = saturate(FinalForm)*anchor;
float phase = T*0.55;
float3 organic = finalWeight*float3(
    2.9*sin(P.y*.065 + P.z*.04 + phase) + 1.8*h,
    2.3*sin(P.x*.07 - P.z*.03 - phase*.78) - 1.2*h,
    1.9*sin(P.x*.055 + P.y*.065 + phase*.66)*h);
"""

master = u.load_asset(DEST + '/M_Slime_Lookdev') or A.duplicate_asset(
    SOURCE + '/M_Slime_Jelly', DEST + '/M_Slime_Lookdev')
assert master
# Rebuild the isolated master to avoid stale Custom pin layouts after edits.
clear_material(master)
master.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT)
master.set_editor_property('shading_model', u.MaterialShadingModel.MSM_THIN_TRANSLUCENT)
master.set_editor_property('two_sided', False)
master.set_editor_property('translucency_lighting_mode', u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
fresnel = node(master, 'Fresnel', exponent=3., base_reflect_fraction=0.)
opacity = node(master, 'LinearInterpolate')
wire(param(master, 'CenterOpacity', .8), opacity, 'A')
wire(param(master, 'RimOpacity', .97), opacity, 'B')
wire(fresnel, opacity, 'Alpha')
assert E.connect_material_property(opacity, '', u.MaterialProperty.MP_OPACITY)
for key, value, output in [('Roughness', .16, u.MaterialProperty.MP_ROUGHNESS),
                           ('Specular', .5, u.MaterialProperty.MP_SPECULAR),
                           ('Metallic', 0., u.MaterialProperty.MP_METALLIC)]:
    assert E.connect_material_property(param(master, key, value), '', output)
position = node(master, 'WorldPosition')
local = node(master, 'TransformPosition',
             transform_source_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD,
             transform_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
wire(position, local, '')
color = node(master, 'VectorParameter', parameter_name='ReviewColor',
             default_value=u.LinearColor(.025, .27, .62, 1))
custom = node(master, 'Custom', description='Lookdev inclusions',
              output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
inputs = []
for name in ['Tint', 'Progress']:
    value = u.CustomInput()
    value.set_editor_property('input_name', name)
    inputs.append(value)
custom.set_editor_property('inputs', inputs)
# No spatial cell masks: all inclusions below are actual mesh instances.
colour_code=runpy.run_path(str(ROOT/'unreal/SlimePoisonColor.py'))
custom.set_editor_property('code', colour_code['BODY_CODE'])
chroma=param(master,'TransitionChroma',1.)
chroma_input=u.CustomInput();chroma_input.set_editor_property('input_name','Chroma')
custom.set_editor_property('inputs',list(custom.get_editor_property('inputs'))+[chroma_input])
wire(chroma,custom,'Chroma')
wire(color, custom, 'Tint', 'RGB')
wire(param(master, 'PoisonProgress', 0.), custom, 'Progress')
assert E.connect_material_property(custom, '', u.MaterialProperty.MP_BASE_COLOR)
transmission = node(master, 'Custom', output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
transmission_input = u.CustomInput()
transmission_input.set_editor_property('input_name', 'Progress')
transmission.set_editor_property('inputs', [transmission_input])
transmission.set_editor_property('code', colour_code['TRANSMISSION_CODE'])
chroma_input=u.CustomInput();chroma_input.set_editor_property('input_name','Chroma')
transmission.set_editor_property('inputs',list(transmission.get_editor_property('inputs'))+[chroma_input])
wire(chroma,transmission,'Chroma')
wire(param(master, 'PoisonTransmission', 0.), transmission, 'Progress')
thin = node(master, 'ThinTranslucentMaterialOutput')
thin_inputs = E.get_material_expression_input_names(thin)
wire(transmission, thin, str(thin_inputs[0]))
wire(opacity, thin, str(thin_inputs[1]))
emission = node(master, 'Multiply')
wire(custom, emission, 'A')
wire(param(master, 'InnerLight', .035), emission, 'B')
assert E.connect_material_property(emission, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
# The approved Blue WPO is unchanged when FinalForm=0.
wobble = node(master, 'Custom', output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
wobble_inputs = []
for name in ['P', 'T', 'Amplitude', 'Dent', 'FinalForm']:
    entry = u.CustomInput()
    entry.set_editor_property('input_name', name)
    wobble_inputs.append(entry)
wobble.set_editor_property('inputs', wobble_inputs)
source_motion = runpy.run_path(str(ROOT / 'unreal/SlimeMotion.py'))['WOBBLE_CODE']
source_motion = source_motion.replace('return wobble+', INDEPENDENT_FORM + '\nreturn wobble+organic+')
wobble.set_editor_property('code', source_motion)
wire(local, wobble, 'P')
wire(node(master, 'Time'), wobble, 'T')
wire(param(master, 'WobbleCm', .9), wobble, 'Amplitude')
wire(param(master, 'ImpactDent', 0.), wobble, 'Dent')
wire(param(master, 'FinalForm', 0.), wobble, 'FinalForm')
world_offset = node(master, 'Transform',
                    transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
                    transform_type=u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
wire(wobble, world_offset, '')
assert E.connect_material_property(world_offset, '', u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
E.recompile_material(master)
assert A.save_loaded_asset(master, False)


def instance(name, parent, tint, progress=0., rough=.16):
    mi = asset(name, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    E.set_material_instance_parent(mi, parent)
    # UE 5.8's vector setter returns false unconditionally; verify read-back.
    color_name = 'ReviewColor' if parent == master else 'JellyColor'
    E.set_material_instance_vector_parameter_value(mi, color_name, u.LinearColor(*tint, 1))
    actual = E.get_material_instance_vector_parameter_value(mi, color_name)
    assert max(abs(actual.r - tint[0]), abs(actual.g - tint[1]), abs(actual.b - tint[2])) < .0001
    for key, value in [('PoisonProgress', progress), ('PoisonTransmission', progress), ('InnerLight', .25+.25*progress if progress > 0. else 0.), ('Roughness', rough), ('WobbleCm', .9), ('FinalForm', 1. if progress >= 1. else 0.),
                       ('CenterOpacity', .50 if progress > 0. else .8),
                       ('RimOpacity', .86 if progress > 0. else .97)]:
        E.set_material_instance_scalar_parameter_value(mi, key, value)
        assert abs(E.get_material_instance_scalar_parameter_value(mi, key) - value) < .0001, key
    E.update_material_instance(mi)
    assert A.save_loaded_asset(mi, False)
    return mi


blue = u.load_asset(SOURCE + '/MI_Slime_Blue')
poison = instance('MI_Review_Poison25', master, (.025, .27, .62), 1.)
iron = instance('MI_Review_Iron', u.load_asset(SOURCE + '/M_Slime_Jelly'), (.27, .30, .34), rough=.55)
berry = instance('MI_Review_Berry', u.load_asset(SOURCE + '/M_Slime_Jelly'), (.11, .42, .75))
stages = [(count, instance('MI_Review_Poison%02d' % count, master,
                          (.025, .27, .62), .15 + .85 * (count - 5) / 20.))
          for count in [5, 10, 15, 20]] + [(25, poison)]

if A.does_asset_exist(MAP):
    assert levels.load_level(MAP)
    for actor in actors.get_all_level_actors():
        if actor.get_actor_label().startswith('Slime Lookdev '):
            assert actors.destroy_actor(actor)
else:
    assert levels.new_level(MAP)
world = editor.get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode', u.GameModeBase)


def spawn(cls, label, xyz, rotation=None):
    actor = actors.spawn_actor_from_class(cls, u.Vector(*xyz), rotation or u.Rotator())
    actor.set_actor_label('Slime Lookdev ' + label)
    return actor


def mesh(label, path, material, xyz, scale=(1, 1, 1)):
    actor = spawn(u.StaticMeshActor, label, xyz)
    component = actor.static_mesh_component
    component.set_mobility(u.ComponentMobility.MOVABLE)
    assert component.set_static_mesh(u.load_asset(path))
    component.set_material(0, material)
    component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    actor.set_actor_scale3d(u.Vector(*scale))
    return actor


def text(label, content, xyz, size=15):
    actor = spawn(u.TextRenderActor, label, xyz, u.Rotator(yaw=-90))
    component = actor.text_render
    component.set_text(content)
    component.set_world_size(size)
    component.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
    component.set_text_render_color(u.Color(205, 221, 230, 255))
    return actor


def inner_material(name, tint, bubble=False, dark=False):
    material = asset(name, u.Material, u.MaterialFactoryNew())
    clear_material(material)
    material.set_editor_property('used_with_instanced_static_meshes', True)
    material.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT if dark else u.MaterialShadingModel.MSM_DEFAULT_LIT)
    if not dark:
        material.set_editor_property('translucency_lighting_mode', u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    pigment = node(material, 'Constant3Vector', constant=u.LinearColor(*tint, 1))
    assert E.connect_material_property(pigment, '', u.MaterialProperty.MP_BASE_COLOR)
    assert E.connect_material_property(param(material, 'Roughness', .85 if dark else .065), '', u.MaterialProperty.MP_ROUGHNESS)
    assert E.connect_material_property(param(material, 'Specular', 0. if dark else .5), '', u.MaterialProperty.MP_SPECULAR)
    glow = node(material, 'Multiply')
    wire(pigment, glow, 'A')
    wire(param(material, 'InnerLight', 1. if dark else .06), glow, 'B')
    assert E.connect_material_property(glow, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    if bubble or dark:
        fresnel = node(material, 'Fresnel', exponent=1.3 if dark else 2.5, base_reflect_fraction=0.)
        opacity = node(material, 'LinearInterpolate')
        wire(param(material, 'CenterOpacity', .48 if dark else .035), opacity, 'A')
        wire(param(material, 'RimOpacity', .025 if dark else .75), opacity, 'B')
        wire(fresnel, opacity, 'Alpha')
        assert E.connect_material_property(opacity, '', u.MaterialProperty.MP_OPACITY)
    clock = node(material, 'Time')
    seed = node(material, 'PerInstanceRandom')
    normal = node(material, 'VertexNormalWS')
    movement = node(material, 'Custom', output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
    inputs = []
    for name in ['T', 'Seed', 'N', 'MotionScale']:
        entry = u.CustomInput()
        entry.set_editor_property('input_name', name)
        inputs.append(entry)
    movement.set_editor_property('inputs', inputs)
    movement.set_editor_property('code', '''
float phase = Seed*31.7;
// Bounded slow drift, with no wrapping, respawn plane or cell transition.
return (float3(1.6*sin(T*.37+phase), 1.2*sin(T*.29+phase*1.31),
              2.2*sin(T*.25+phase*.87))
       + N*(.70*sin(T*.61+phase+N.x*1.8+N.z*2.4)))*MotionScale;
''')
    wire(clock, movement, 'T')
    wire(seed, movement, 'Seed')
    wire(normal, movement, 'N')
    wire(param(material, 'MotionScale', 1.), movement, 'MotionScale')
    assert E.connect_material_property(movement, '', u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    E.recompile_material(material)
    assert A.save_loaded_asset(material, False)
    return material


droplets = inner_material('M_Poison_Droplets', (.003, .016, .001), dark=True)
bubbles = inner_material('M_Jelly_AirBubbles', (.34, .53, .19), True)
inclusion_audit = []


def inside_shape(x, y, z, rx, ry, rz):
    # Conservative ellipsoid bounds, including up to 3 cm WPO per axis.
    # Original mesh has a 2.7% radial modulation: reserve that margin too.
    for height in [z-rz-3., z+rz+3.]:
        if not 0. < height < 76.:
            return False
        h = (height / 76.) ** (1. / 1.65)
        radius = math.sin(math.acos(2.*h-1.))*(1.+.25*(1.-h))*.95
        if ((abs(x)+rx+3.)/(52.*radius))**2 + ((abs(y)+ry+3.)/(46.*radius))**2 >= .90:
            return False
    return True


def inner_instances(owner, material, count, seed, is_bubble=False):
    subsystem = u.get_engine_subsystem(u.SubobjectDataSubsystem)
    handles = subsystem.k2_gather_subobject_data_for_instance(owner)
    before = set(owner.get_components_by_class(u.InstancedStaticMeshComponent))
    params = u.AddNewSubobjectParams(parent_handle=handles[0], new_class=u.InstancedStaticMeshComponent, blueprint_context=None)
    subsystem.add_new_subobject(params)
    component = next(c for c in owner.get_components_by_class(u.InstancedStaticMeshComponent) if c not in before)
    component.set_mobility(u.ComponentMobility.MOVABLE)
    assert component.set_static_mesh(u.load_asset('/Engine/BasicShapes/Sphere'))
    component.set_material(0, material)
    component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    component.set_editor_property('cast_shadow', False)
    component.set_editor_property('translucency_sort_priority', 0)
    component.set_editor_property('bounds_scale', 1.3)
    # Make the ISM follow the owner's scale/location, including the .8 specimens.
    component.set_relative_transform(u.Transform(), False, False)
    layout = json.loads((ROOT / 'unreal/ArtSource/Creatures/Slime/poison-inclusions.json').read_text())
    transforms = []
    for x, y, z, rx, ry, rz in layout['air' if is_bubble else 'pigments'][:count]:
        assert inside_shape(x, y, z, rx, ry, rz)
        transforms.append(u.Transform(location=u.Vector(x, y, z), scale=u.Vector(rx/50., ry/50., rz/50.)))
    component.add_instances(transforms, False, False)
    assert component.get_instance_count() == count
    positions = [t.translation for t in transforms]
    occupied_octants = sorted(set((1 if p.x > 0 else 0) | (2 if p.y > 0 else 0) | (4 if p.z >= 38 else 0) for p in positions))
    assert count < 8 or len(occupied_octants) == 8
    inclusion_audit.append({'owner': owner.get_actor_label(), 'kind': 'air' if is_bubble else 'darkPigment',
                            'count': component.get_instance_count(), 'enclosedWith3cmMotionMargin': True,
                            'occupiedOctants': occupied_octants,
                            'xyzMin': [min(getattr(p, axis) for p in positions) for axis in ['x', 'y', 'z']],
                            'xyzMax': [max(getattr(p, axis) for p in positions) for axis in ['x', 'y', 'z']]})


def add_inclusions(owner, count):
    progress = .15 + .85 * (count-5) / 20.
    inner_instances(owner, droplets, max(1, round(8*progress)), 731)
    inner_instances(owner, bubbles, round(5+25*progress), 191, True)
    owner.static_mesh_component.set_editor_property('translucency_sort_priority', 1)
    owner.static_mesh_component.set_editor_property('bounds_scale', 1.2)


floor = asset('M_Lookdev_Floor', u.Material, u.MaterialFactoryNew())
clear_material(floor)
floor_color = node(floor, 'Constant3Vector', constant=u.LinearColor(.025, .032, .045, 1))
assert E.connect_material_property(floor_color, '', u.MaterialProperty.MP_BASE_COLOR)
assert E.connect_material_property(param(floor, 'Roughness', .8), '', u.MaterialProperty.MP_ROUGHNESS)
E.recompile_material(floor)
assert A.save_loaded_asset(floor, False)
backdrop = asset('M_Lookdev_Backdrop', u.Material, u.MaterialFactoryNew())
clear_material(backdrop)
backdrop.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
backdrop.set_editor_property('two_sided', True)
bg_color = node(backdrop, 'Constant3Vector', constant=u.LinearColor(.025, .032, .045, 1))
assert E.connect_material_property(bg_color, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
E.recompile_material(backdrop)
assert A.save_loaded_asset(backdrop, False)
mesh('Floor', '/Engine/BasicShapes/Plane', floor, (0, 60, -2), (200, 200, 1))
for index, (name, material) in enumerate([
        ('Original Blue', blue), ('Gift - Entwurf', poison),
        ('Eisen - Farbreferenz', iron), ('Beeren - Farbreferenz', berry)]):
    x = 255 - index * 170
    specimen = mesh('Main ' + name, SOURCE + '/SM_Slime_Body', material, (x, 150, 0))
    if index == 1:
        add_inclusions(specimen, 25)
    text('Label ' + name, name, (x, 94, 2), 13)
for index, (count, material) in enumerate(stages):
    x = 260 - index * 130
    specimen = mesh('Stage %02d' % count, SOURCE + '/SM_Slime_Body', material, (x, -80, 0), (.8, .8, .8))
    add_inclusions(specimen, count)
    text('Label stage %02d' % count, '%d Giftpilze' % count, (x, -126, 2), 12)
text('Board title', 'SLIME / IDLE LOOKDEV', (0, 235, 120), 22)

key = spawn(u.DirectionalLight, 'Key', (0, 0, 350), u.Rotator(pitch=-50, yaw=-35))
key.light_component.set_editor_property('intensity', .7)
sky = spawn(u.SkyLight, 'Ambient', (0, 0, 350))
sky.light_component.set_editor_property('intensity', .4)
for name, xyz, intensity in [('Softbox', (-100, -200, 280), 24.), ('Rim', (50, 300, 260), 35.)]:
    light = spawn(u.RectLight, name, xyz)
    light.set_actor_rotation(u.MathLibrary.find_look_at_rotation(u.Vector(*xyz), u.Vector(0, 50, 35)), False)
    light.light_component.set_editor_property('intensity', intensity)
    light.light_component.set_editor_property('source_width', 500.)
    light.light_component.set_editor_property('source_height', 200.)

exposure = spawn(u.PostProcessVolume, 'Fixed exposure', (0, 0, 0))
exposure.set_editor_property('unbound', True)
settings = exposure.get_editor_property('settings')
for key, value in [('override_auto_exposure_method', True),
                   ('auto_exposure_method', u.AutoExposureMethod.AEM_MANUAL),
                   ('override_auto_exposure_apply_physical_camera_exposure', True),
                   ('auto_exposure_apply_physical_camera_exposure', False),
                   ('override_auto_exposure_bias', True), ('auto_exposure_bias', 0.)]:
    settings.set_editor_property(key, value)
exposure.set_editor_property('settings', settings)
eye = u.Vector(0, -530, 310)
target = u.Vector(0, 30, 45)
editor.set_level_viewport_camera_info(eye, u.MathLibrary.find_look_at_rotation(eye, target))
levels.editor_set_game_view(True)
actors.clear_actor_selection_set()
assert levels.save_current_level()
stats = E.get_statistics(master)
log_match = re.search(r'-abslog=(?:"([^"]+)"|(\S+))', u.SystemLibrary.get_command_line(), re.IGNORECASE)
compile_log = Path(log_match.group(1) or log_match.group(2)) if log_match else ROOT / 'tmp/slime-volume-build.log'
compile_start = compile_log.stat().st_size if compile_log.exists() else 0
for material in [master, droplets, bubbles]:
    E.recompile_material(material)
compile_tail = compile_log.read_bytes()[compile_start:].decode('utf-8', errors='replace') if compile_log.exists() else ''
assert 'Failed to compile Material' not in compile_tail and 'error X' not in compile_tail, compile_tail
labels = [a.get_actor_label() for a in actors.get_all_level_actors()]
main_count = sum(label.startswith('Slime Lookdev Main ') for label in labels)
stage_count = sum(label.startswith('Slime Lookdev Stage ') for label in labels)
assert (main_count, stage_count) == (4, 5), (main_count, stage_count)
report = {'map': MAP, 'mainSlimes': main_count, 'stageSlimes': stage_count, 'foodStages': [5, 10, 15, 20, 25],
          'substrate': u.SystemLibrary.get_console_variable_int_value('r.Substrate'),
          'materialStats': str(stats), 'productionAssetsChanged': False,
          'gameplayBound': False, 'poisonDesignApproved': False,
          'inclusionAudit': inclusion_audit,
          'finalSilhouetteStartsAt': 25,
          'finalCompileErrors': [],
          'depthTechnique': 'Soft dark pigment volumes and air bubbles distributed through all octants; no opaque bright beans',
          'assets': [str(path) for path in A.list_assets(DEST, True, False)]}
(OUT / 'build.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
u.log('SLIME_LOOKDEV_SAVED ' + json.dumps(report))

if '-ExportSlimePoisonRuntime' in u.SystemLibrary.get_command_line():
    runtime = '/Game/Creatures/Slimes/Poison'
    exported = []
    for source, name in [(master, 'M_Slime_Poison'), (droplets, 'M_Poison_Pigments'),
                         (bubbles, 'M_Poison_Air'), (poison, 'MI_Slime_Poison')]:
        target = runtime + '/' + name
        assert not A.does_asset_exist(target), 'Runtime export requires a fresh target or reviewed backup'
        result = A.duplicate_asset(source.get_path_name(), target)
        assert result
        if name == 'MI_Slime_Poison':
            E.set_material_instance_parent(result, u.load_asset(runtime + '/M_Slime_Poison'))
            E.update_material_instance(result)
        assert A.save_loaded_asset(result, False)
        exported.append(result.get_path_name())
    (ROOT / 'output/slime-lookdev/runtime-export.json').write_text(json.dumps(exported, indent=2), encoding='utf-8')
    u.log('SLIME_POISON_RUNTIME_EXPORTED ' + json.dumps(exported))

if '-SlimeLookdevCapture' in u.SystemLibrary.get_command_line():
    u.EditorPythonScripting.set_keep_python_script_alive(True)
    views = [('01-overview', (0, -530, 310), (0, 30, 45)),
             ('02-poison', (85, -35, 105), (85, 150, 38)),
             ('03-progression', (0, -480, 235), (0, -80, 32)),
             ('04-poison-side', (-80, 5, 100), (85, 150, 38)),
             ('05-poison-motion', (85, -35, 105), (85, 150, 38))]
    state = {'index': 0, 'at': time.monotonic(), 'shot': False, 'images': [], 'busy': False}

    def focus():
        name, xyz, aim = views[state['index']]
        location = u.Vector(*xyz)
        editor.set_level_viewport_camera_info(location, u.MathLibrary.find_look_at_rotation(location, u.Vector(*aim)))

    def capture_tick(delta):
        elapsed = time.monotonic() - state['at']
        if not state['shot'] and elapsed > 10:
            path = OUT / (views[state['index']][0] + '.png')
            state.update(shot=True, at=time.monotonic())
            state['images'].append(str(path))
            u.AutomationLibrary.take_high_res_screenshot(1600, 1000, str(path))
        elif state['shot'] and elapsed > 2:
            state['index'] += 1
            if state['index'] == len(views):
                (OUT / 'captures.json').write_text(json.dumps(state['images'], indent=2), encoding='utf-8')
                u.unregister_slate_post_tick_callback(u._slime_lookdev_capture)
                u.SystemLibrary.quit_editor()
                return
            state.update(shot=False, at=time.monotonic())
            focus()

    def tick(delta):
        # Screenshot compilation may pump Slate ticks recursively.
        if state['busy']:
            return
        state['busy'] = True
        try:
            capture_tick(delta)
        finally:
            state['busy'] = False

    focus()
    u._slime_lookdev_capture = u.register_slate_post_tick_callback(tick)
