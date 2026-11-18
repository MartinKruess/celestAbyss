"""Author only /Game/Creatures/Slimes/Prototype assets and an isolated review."""
import json
import math
import runpy
from pathlib import Path
import unreal as u

ROOT = Path(__file__).resolve().parents[1]
MOTION = runpy.run_path(str(ROOT/'unreal/SlimeMotion.py'))
DEST = '/Game/Creatures/Slimes/Prototype'
A = u.EditorAssetLibrary
E = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not editor.get_game_world(), 'Build in an editor without a running game'


def asset(name, cls, factory):
    return u.load_asset(DEST+'/'+name) or tools.create_asset(name, DEST, cls, factory)


def node(m, kind, x=0, y=0):
    return E.create_material_expression(m, getattr(u, 'MaterialExpression'+kind), x, y)


def parameter(m, name, value, y):
    p = node(m, 'ScalarParameter', -550, y)
    p.set_editor_property('parameter_name', name)
    p.set_editor_property('default_value', value)
    return p


def wire(a, out, b, pin):
    assert E.connect_material_expressions(a, out, b, pin), (out, pin)


def output(a, pin):
    assert E.connect_material_property(a, '', getattr(u.MaterialProperty, 'MP_'+pin)), pin


body = asset('M_Slime_Jelly', u.Material, u.MaterialFactoryNew())
E.delete_all_material_expressions(body)
body.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT)
body.set_editor_property('two_sided', False)
body.set_editor_property('translucency_lighting_mode', u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
fresnel = node(body, 'Fresnel', -550, 0)
fresnel.set_editor_property('exponent', 3.)
fresnel.set_editor_property('base_reflect_fraction', 0.)
tint = node(body, 'VectorParameter', -550, -200)
tint.set_editor_property('parameter_name', 'JellyColor')
tint.set_editor_property('default_value', u.LinearColor(.025, .27, .62, 1))
assert E.connect_material_property(tint, 'RGB', u.MaterialProperty.MP_BASE_COLOR)
opacity = node(body, 'LinearInterpolate', -180, 0)
wire(parameter(body, 'CenterOpacity', .8, 180), '', opacity, 'A')
wire(parameter(body, 'RimOpacity', .97, 260), '', opacity, 'B')
wire(fresnel, '', opacity, 'Alpha')
output(opacity, 'OPACITY')
output(parameter(body, 'Roughness', .16, 340), 'ROUGHNESS')
output(parameter(body, 'Specular', .5, 420), 'SPECULAR')
output(parameter(body, 'Metallic', 0., 500), 'METALLIC')
position = node(body, 'WorldPosition', -1000, 720)
local = node(body, 'TransformPosition', -780, 720)
local.set_editor_property('transform_source_type', u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
local.set_editor_property('transform_type', u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
wire(position, '', local, '')
clock = node(body, 'Time', -780, 900)
wobble = node(body, 'Custom', -350, 720)
inputs = []
for name in ['P', 'T', 'Amplitude', 'Dent']:
    item = u.CustomInput(); item.set_editor_property('input_name', name); inputs.append(item)
wobble.set_editor_property('inputs', inputs)
wobble.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT3)
wobble.set_editor_property('code', MOTION['WOBBLE_CODE'])
wire(local, '', wobble, 'P'); wire(clock, '', wobble, 'T')
wire(parameter(body, 'WobbleCm', .9, 1000), '', wobble, 'Amplitude')
wire(parameter(body, 'ImpactDent', 0., 1150), '', wobble, 'Dent')
world_offset = node(body, 'Transform', -80, 720)
world_offset.set_editor_property('transform_source_type', u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL)
world_offset.set_editor_property('transform_type', u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
wire(wobble, '', world_offset, '')
output(world_offset, 'WORLD_POSITION_OFFSET')
E.recompile_material(body)
assert A.save_loaded_asset(body, False)

blue = asset('MI_Slime_Blue', u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
E.set_material_instance_parent(blue, body)
E.update_material_instance(blue)
assert blue.get_editor_property('parent') == body
assert A.save_loaded_asset(blue, False)

options = u.FbxImportUI()
options.automated_import_should_detect_type = False
options.import_as_skeletal = False
options.import_mesh = True
options.import_animations = options.import_materials = options.import_textures = False
options.mesh_type_to_import = u.FBXImportType.FBXIT_STATIC_MESH
options.static_mesh_import_data.combine_meshes = True
options.static_mesh_import_data.auto_generate_collision = False
options.static_mesh_import_data.normal_import_method = u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
task = u.AssetImportTask()
task.filename = str(ROOT/'unreal/ArtSource/Creatures/Slime/SM_Slime_Body.obj')
task.destination_path = DEST; task.destination_name = 'SM_Slime_Body'
task.automated = task.save = task.replace_existing = True
task.options = options; task.factory = u.FbxFactory()
tools.import_asset_tasks([task])
mesh = u.load_asset(DEST+'/SM_Slime_Body')
assert isinstance(mesh, u.StaticMesh), task.imported_object_paths
mesh.set_material(0, blue)
bounds = mesh.get_bounds()
assert abs(bounds.box_extent.z*2-76) < .1, str(bounds)
assert abs(bounds.origin.z-bounds.box_extent.z) < .1, 'Ground pivot'
assert A.save_loaded_asset(mesh, False)

MAP = DEST+'/L_SlimeReview'
if A.does_asset_exist(MAP):
    assert levels.load_level(MAP)
    for actor in actors.get_all_level_actors():
        if actor.get_actor_label().startswith('Slime Review '):
            assert actors.destroy_actor(actor)
else:
    assert levels.new_level(MAP)
world = editor.get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode', u.GameModeBase)


def spawn(cls, label, xyz, rotation=None):
    actor = actors.spawn_actor_from_class(cls, u.Vector(*xyz), rotation or u.Rotator())
    actor.set_actor_label('Slime Review '+label)
    return actor


def solid(name, color, rough):
    m = asset(name, u.Material, u.MaterialFactoryNew()); E.delete_all_material_expressions(m)
    c = node(m, 'Constant3Vector'); c.set_editor_property('constant', u.LinearColor(*color,1))
    output(c, 'BASE_COLOR'); output(parameter(m,'Roughness',rough,180), 'ROUGHNESS')
    E.recompile_material(m); assert A.save_loaded_asset(m,False)
    return m


floor_material = solid('M_SlimeReview_Floor', (.105,.135,.17), .6)
stripe_material = solid('M_SlimeReview_Stripe', (.22,.28,.33), .55)
plane = spawn(u.StaticMeshActor, 'Floor', (0,0,-.6))
plane.static_mesh_component.set_static_mesh(u.load_asset('/Engine/BasicShapes/Plane'))
plane.static_mesh_component.set_material(0, floor_material)
plane.set_actor_scale3d(u.Vector(18,18,1))
for x in range(-600,601,60):
    stripe=spawn(u.StaticMeshActor,'Floor grid '+str(x),(x,0,-.2))
    stripe.static_mesh_component.set_static_mesh(u.load_asset('/Engine/BasicShapes/Cube'))
    stripe.static_mesh_component.set_material(0,stripe_material)
    stripe.set_actor_scale3d(u.Vector(.018,18,.004))

key=spawn(u.DirectionalLight,'Key',(0,0,400),u.Rotator(pitch=-48,yaw=-35))
key.light_component.set_editor_property('intensity',.7)
fill=spawn(u.SkyLight,'Ambient',(0,0,400))
fill.light_component.set_editor_property('intensity',.4)
for name,loc,color,intensity in [('Softbox',(-60,-180,220),(0.65,.85,1),60),('Rim',(80,100,180),(.35,.65,1),100)]:
    light=spawn(u.RectLight,name,loc)
    light.set_actor_rotation(u.MathLibrary.find_look_at_rotation(u.Vector(*loc),u.Vector(0,0,40)),False)
    light.light_component.set_editor_property('intensity',intensity)
    light.light_component.set_editor_property('source_width',150.)
    light.light_component.set_editor_property('source_height',150.)
    light.light_component.set_light_color(u.LinearColor(*color,1))

slime=spawn(u.StaticMeshActor,'Blue wild slime',(0,0,.25))
slime.static_mesh_component.set_mobility(u.ComponentMobility.MOVABLE)
slime.static_mesh_component.set_static_mesh(mesh)
slime.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
slime.static_mesh_component.set_editor_property('bounds_scale',2.)

sequence=asset('LS_SlimeReview',u.LevelSequence,u.LevelSequenceFactoryNew())
for old_binding in sequence.get_bindings():
    old_binding.remove()
sequence.set_display_rate(u.FrameRate(60,1)); sequence.set_playback_start(0); sequence.set_playback_end(480)
binding=sequence.add_possessable(slime)
section=binding.add_track(u.MovieScene3DTransformTrack).add_section(); section.set_range(0,480)


pose=MOTION['pose']


for frame in sorted(set(range(0,481,3)) | set(range(210,319))):
    xyz,scale=pose(min(frame/60,7.9999))
    for channel,value in zip(section.get_all_channels(),(*xyz,0,0,0,*scale),strict=True):
        channel.add_key(u.FrameNumber(frame),float(value),0.,u.MovieSceneTimeUnit.DISPLAY_RATE,u.MovieSceneKeyInterpolation.LINEAR)
component=sequence.add_possessable(slime.static_mesh_component)
component.set_name('Slime Impact Material');component.set_parent(binding)
material_track=component.add_track(u.MovieSceneComponentMaterialTrack);material_track.set_material_index(0)
material_section=material_track.add_section();material_section.set_range(0,480)
parameter_info=u.MaterialParameterInfo(name='ImpactDent')
rate=sequence.get_tick_resolution()
for frame in [0,*range(210,319),479]:
    tick=u.FrameNumber(round(frame*rate.numerator/(60*rate.denominator)))
    material_section.add_scalar_parameter_key(parameter_info,tick,MOTION['dent'](frame/60.),'','',u.MovieSceneKeyInterpolation.LINEAR)
assert A.save_loaded_asset(sequence,False)
player=spawn(u.LevelSequenceActor,'Preview loop',(0,0,0)); player.set_sequence(sequence)
settings=player.get_editor_property('playback_settings'); settings.set_editor_property('auto_play',True)
loop=settings.get_editor_property('loop_count'); loop.set_editor_property('value',-1)
settings.set_editor_property('loop_count',loop); player.set_editor_property('playback_settings',settings)
eye=u.Vector(245,-340,170)
editor.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,u.Vector(0,0,40)))
assert levels.save_current_level()
report={'map':MAP,'mesh':mesh.get_path_name(),'boundsCm':[bounds.box_extent.x*2,bounds.box_extent.y*2,bounds.box_extent.z*2],
        'opacity':[.8,.97],'sequenceFrames':480,'fps':60,'assets':[str(p) for p in A.list_assets(DEST,True,False)],
        'gameplayBound':False,'blenderSource':task.filename,'substrate':u.SystemLibrary.get_console_variable_int_value('r.Substrate')}
(ROOT/'tmp/slime-build-result.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
u.log('SLIME_PROTOTYPE_SAVED '+json.dumps(report))
