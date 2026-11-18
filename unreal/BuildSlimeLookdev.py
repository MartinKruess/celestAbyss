"""Isolated idle look-development board. Never changes production slime assets.

Run with -ExecutePythonScript in an owned rendering editor. -SlimeLookdevCapture
captures the saved board and exits. The poison shading is an artistic draft;
its layered inclusions approximate depth, rather than simulating fluid.
"""
from pathlib import Path
import json
import time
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


master = u.load_asset(DEST + '/M_Slime_Lookdev') or A.duplicate_asset(
    SOURCE + '/M_Slime_Jelly', DEST + '/M_Slime_Lookdev')
assert master
# Rebuilding from the source keeps the approved WPO/idle motion intact.
expressions = E.get_material_expressions(master)
for expression in expressions:
    if expression.get_editor_property('desc') == 'SlimeLookdevGenerated' or (isinstance(expression, u.MaterialExpressionCustom) and expression.get_editor_property('description') == 'Lookdev inclusions'):
        E.delete_material_expression(master, expression)
position = node(master, 'WorldPosition')
local = node(master, 'TransformPosition',
             transform_source_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD,
             transform_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
wire(position, local, '')
camera = node(master, 'CameraVectorWS')
direction = node(master, 'Transform',
                 transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,
                 transform_type=u.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
wire(camera, direction, '')
color = node(master, 'VectorParameter', parameter_name='ReviewColor',
             default_value=u.LinearColor(.025, .27, .62, 1))
custom = node(master, 'Custom', description='Lookdev inclusions',
              output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
inputs = []
for name in ['P', 'V', 'Tint', 'Progress']:
    value = u.CustomInput()
    value.set_editor_property('input_name', name)
    inputs.append(value)
custom.set_editor_property('inputs', inputs)
custom.set_editor_property('code', '''
float progress = saturate(Progress);
float3 base = lerp(Tint, float3(0.16, 0.43, 0.018), progress);
float filaments = 0.0;
float bubbles = 0.0;
// Three view-offset strata suggest inclusions beneath the wet outer skin.
// Stable local coordinates avoid swimming as the actor moves.
[unroll] for (int layer = 0; layer < 3; ++layer) {
    float3 q = (P - normalize(V) * (4.0 + layer * 7.0)) * 0.055;
    float warp = sin(q.z * 1.8 + layer * 1.9) * 0.8;
    float vein = abs(sin(q.x * 2.7 + warp + sin(q.y * 2.0) * 0.65));
    float strand = 1.0 - smoothstep(0.035, 0.17, vein);
    float spread = sin(q.z * 1.15 + q.y + layer * 2.3) * 0.5 + 0.5;
    filaments += strand * smoothstep(1.0 - progress, 1.18 - progress, spread) * 0.43;
    float3 cell = q * 2.3 + float3(layer * 0.31, layer * 0.73, layer * 0.19);
    float3 id = floor(cell);
    float seed = frac(sin(dot(id, float3(17.1, 113.5, 27.3))) * 43758.5453);
    float2 f = frac(cell.xy) - 0.5;
    float radius = 0.10 + seed * 0.10;
    float ring = 1.0 - smoothstep(0.018, 0.05, abs(length(f) - radius));
    bubbles += ring * step(seed, progress * 0.65) * 0.22;
}
base = lerp(base, float3(0.018, 0.10, 0.003), saturate(filaments) * 0.68);
base += float3(0.29, 0.40, 0.10) * saturate(bubbles) * progress;
return saturate(base);
''')
wire(local, custom, 'P')
wire(direction, custom, 'V')
wire(color, custom, 'Tint', 'RGB')
wire(param(master, 'PoisonProgress', 0.), custom, 'Progress')
assert E.connect_material_property(custom, '', u.MaterialProperty.MP_BASE_COLOR)
emission = node(master, 'Multiply')
wire(custom, emission, 'A')
wire(param(master, 'InnerLight', .10), emission, 'B')
assert E.connect_material_property(emission, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
E.recompile_material(master)
assert A.save_loaded_asset(master, False)


def instance(name, parent, tint, progress=0., rough=.16):
    mi = asset(name, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    E.set_material_instance_parent(mi, parent)
    # UE 5.8's vector setter returns false unconditionally; verify read-back.
    E.set_material_instance_vector_parameter_value(mi, 'ReviewColor', u.LinearColor(*tint, 1))
    actual = E.get_material_instance_vector_parameter_value(mi, 'ReviewColor')
    assert max(abs(actual.r - tint[0]), abs(actual.g - tint[1]), abs(actual.b - tint[2])) < .0001
    for key, value in [('PoisonProgress', progress), ('Roughness', rough), ('WobbleCm', .9)]:
        E.set_material_instance_scalar_parameter_value(mi, key, value)
        assert abs(E.get_material_instance_scalar_parameter_value(mi, key) - value) < .0001, key
    E.update_material_instance(mi)
    assert A.save_loaded_asset(mi, False)
    return mi


blue = u.load_asset(SOURCE + '/MI_Slime_Blue')
poison = instance('MI_Review_Poison25', master, (.025, .27, .62), 1.)
iron = instance('MI_Review_Iron', master, (.27, .30, .34), rough=.55)
berry = instance('MI_Review_Berry', master, (.11, .42, .75))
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


floor = asset('M_Lookdev_Floor', u.Material, u.MaterialFactoryNew())
E.delete_all_material_expressions(floor)
floor_color = node(floor, 'Constant3Vector', constant=u.LinearColor(.025, .032, .045, 1))
assert E.connect_material_property(floor_color, '', u.MaterialProperty.MP_BASE_COLOR)
assert E.connect_material_property(param(floor, 'Roughness', .8), '', u.MaterialProperty.MP_ROUGHNESS)
E.recompile_material(floor)
assert A.save_loaded_asset(floor, False)
backdrop = asset('M_Lookdev_Backdrop', u.Material, u.MaterialFactoryNew())
E.delete_all_material_expressions(backdrop)
backdrop.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
backdrop.set_editor_property('two_sided', True)
bg_color = node(backdrop, 'Constant3Vector', constant=u.LinearColor(.025, .032, .045, 1))
assert E.connect_material_property(bg_color, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
E.recompile_material(backdrop)
assert A.save_loaded_asset(backdrop, False)
mesh('Floor', '/Engine/BasicShapes/Plane', floor, (0, 60, -2), (16, 12, 1))
mesh('Backdrop', '/Engine/BasicShapes/Cube', backdrop, (0, 520, 230), (24, .1, 12))
for index, (name, material) in enumerate([
        ('Original Blue', blue), ('Gift - Entwurf', poison),
        ('Eisen - Farbreferenz', iron), ('Beeren - Farbreferenz', berry)]):
    x = 255 - index * 170
    mesh('Main ' + name, SOURCE + '/SM_Slime_Body', material, (x, 150, 0))
    text('Label ' + name, name, (x, 94, 2), 13)
for index, (count, material) in enumerate(stages):
    x = 260 - index * 130
    mesh('Stage %02d' % count, SOURCE + '/SM_Slime_Body', material, (x, -80, 0), (.8, .8, .8))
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
labels = [a.get_actor_label() for a in actors.get_all_level_actors()]
main_count = sum(label.startswith('Slime Lookdev Main ') for label in labels)
stage_count = sum(label.startswith('Slime Lookdev Stage ') for label in labels)
assert (main_count, stage_count) == (4, 5), (main_count, stage_count)
report = {'map': MAP, 'mainSlimes': main_count, 'stageSlimes': stage_count, 'foodStages': [5, 10, 15, 20, 25],
          'substrate': u.SystemLibrary.get_console_variable_int_value('r.Substrate'),
          'materialStats': str(stats), 'productionAssetsChanged': False,
          'gameplayBound': False, 'poisonDesignApproved': False,
          'depthTechnique': 'Three local-position shader strata; approximate inclusions, not fluid simulation',
          'assets': [str(path) for path in A.list_assets(DEST, True, False)]}
(OUT / 'build.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
u.log('SLIME_LOOKDEV_SAVED ' + json.dumps(report))

if '-SlimeLookdevCapture' in u.SystemLibrary.get_command_line():
    u.EditorPythonScripting.set_keep_python_script_alive(True)
    views = [('01-overview', (0, -530, 310), (0, 30, 45)),
             ('02-poison', (85, -35, 105), (85, 150, 38)),
             ('03-progression', (0, -630, 290), (0, -80, 32))]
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
