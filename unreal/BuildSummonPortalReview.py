"""Build a first material-based summon portal review with a single 30 cm mist volume."""
from pathlib import Path
import unreal as u

folder = '/Game/Combat/VFX/SummonPortal'
flags = u.SystemLibrary.get_command_line().split()
recall = '-CelestRecallPortal' in flags
materials_only = '-CelestPortalMaterialsOnly' in flags
variant = 'Recall' if recall else 'Summon'
map_path = folder + '/L_' + variant + 'PortalReview'
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
library = u.MaterialEditingLibrary
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
V = u.Vector

def load(path):
    item = assets.load_asset(path)
    assert item, path
    return item

texture_path = folder + '/T_SummonPortal_Reference'
if not assets.does_asset_exist(texture_path):
    task = u.AssetImportTask()
    task.filename = 'D:/Projects/celestAbyss/tmp/T_SummonPortal_Reference.png'
    task.destination_path = folder
    task.automated = True
    task.save = True
    tools.import_asset_tasks([task])
texture = load(texture_path)
if not recall and not materials_only:
    texture.set_editor_property('address_x', u.TextureAddress.TA_CLAMP)
    texture.set_editor_property('address_y', u.TextureAddress.TA_CLAMP)
    assert assets.save_loaded_asset(texture, False)

def material(name, volume, beam=False):
    path = folder + '/' + name
    m = load(path) if assets.does_asset_exist(path) else tools.create_asset(
        name, folder, u.Material, u.MaterialFactoryNew())
    library.delete_all_material_expressions(m)
    m.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property('two_sided', not (volume or beam))

    def node(cls, x, y):
        return library.create_material_expression(m, getattr(u, 'MaterialExpression' + cls), x, y)
    uv = node('TextureCoordinate', -800, 0)
    time = node('Time', -800, 130)
    tex = node('TextureObject', -800, -170)
    tex.set_editor_property('texture', texture)
    world = node('ObjectPositionWS', -800, 270)
    view = node('CameraVectorWS', -800, 340)
    surface = node('WorldPosition', -800, 425)
    def to_local(position, y):
        transform = node('TransformPosition', -590, y)
        transform.set_editor_property('transform_source_type', u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
        transform.set_editor_property('transform_type', u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
        assert library.connect_material_expressions(position, '', transform, '')
        return transform

    if volume or beam:
        local_surface = to_local(surface, 425)
        camera = to_local(node('CameraPositionWS', -800, 525), 525) if volume else view
    else:
        local_surface, camera = surface, view
    custom = node('Custom', -390, 0)
    custom.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT4)
    pins = []
    for pin_name in ('UV', 'Clock', 'Portal', 'CenterWS', 'View', 'SurfaceWS', 'LocalSurface'):
        pin = u.CustomInput()
        pin.set_editor_property('input_name', pin_name)
        pins.append(pin)
    custom.set_editor_property('inputs', pins)
    volume_code = """
// Trace in the mesh's own axes, including the actor rotation and nonuniform scale.
float3 halfSize = float3(88,15,125);
float3 entry = clamp(LocalSurface * halfSize / 50., -halfSize, halfSize);
float3 ray = normalize((LocalSurface-View) * (halfSize/50.));
float3 denom = sign(ray + 1e-7) * max(abs(ray), 1e-5);
float3 exitDistances = max((halfSize-entry)/denom, (-halfSize-entry)/denom);
float travel = max(0.0, min(exitDistances.x,min(exitDistances.y,exitDistances.z)));
float stepLength = travel/36.0;
float opacity = 0.0;
float3 light = 0.0;
[loop] for (int i=0; i<36; ++i) {
    float3 samplePoint = entry + ray*((i+.5)*stepLength);
    float2 p = float2(samplePoint.x/176.0,-samplePoint.z/250.0);
    float depth = samplePoint.y/15.0;
    float phase = depth*1.9;
    float2 warp = p+.5+.010*float2(
        sin(25*p.y+Clock*1.42+phase)+.55*sin(43*p.y-Clock*1.6),
        sin(21*p.x-Clock*1.10-phase)+.42*sin(39*p.x+Clock*1.5));
    float3 source = Texture2DSampleLevel(Portal, PortalSampler, saturate(warp), 0).rgb;
    float value = dot(source,float3(.23,.58,.19));
    float radius = length(float2(p.x*2.57,p.y*2.21));
    float outer = smoothstep(.45,.82,radius);
    float taper = pow(saturate(1-abs(p.y)*2),.26);
    float drift = .105*sin(p.y*16+Clock*.78)+.040*sin(p.y*34-Clock*.62);
    float thickness = abs(depth-drift) / max(.19,taper);
    float falloff = (1-smoothstep(.14,.96,thickness))*(1-smoothstep(.85,1.,abs(depth)));
    float grain = .68+.19*sin(21*p.y+depth*5.3-Clock*1.05)+.13*sin(51*p.y-depth*7.8+Clock*1.47);
    float rim = outer*smoothstep(.014,.23,value);
    float bounds = (1-smoothstep(.37,.49,abs(p.x)))*(1-smoothstep(.36,.49,abs(p.y)));
    float density = rim*falloff*grain*bounds;
    float a = 1-exp(-density*stepLength*.072);
    float3 tint = float3(.032,.058,.105)+source*float3(.32,.42,.59);
    float contribution = (1-opacity)*a;
    light += tint*contribution;
    opacity += contribution;
}
return float4(light/max(.001,opacity),opacity);
"""
    beam_code = """
float3 d = SurfaceWS-CenterWS;
float2 flatView = normalize(View.xy+float2(.0001,0));
float radial = abs(d.x*flatView.y-d.y*flatView.x)/18.0;
float cloud = 1-smoothstep(.15,1.0,radial);
float core = exp(-radial*radial*19);
float flow = .60+.20*sin(SurfaceWS.z*.16-Clock*9)
                 +.13*sin(SurfaceWS.z*.33-Clock*14+d.x*.16);
float3 tint = lerp(float3(.043,.19,.46),float3(.34,.72,1.14),core*.76);
float endFade = 1-smoothstep(.62,.99,abs(LocalSurface.z)/50.);
return float4(tint*(.8+.5*flow), cloud*(.24+.42*core)*flow*endFade);
"""
    custom.set_editor_property('code', beam_code if beam else volume_code if volume else """
float t = Clock;
float phase = CenterWS.y * 0.16;
float2 p = UV - float2(.5,.5);
float2 warp = UV + .008 * float2(
    sin(27*p.y + t*1.45 + phase) + .55*sin(54*p.y - t*1.9),
    sin(22*p.x - t*1.13 - phase) + .44*sin(42*p.x + t*1.65));
float3 source = Texture2DSample(Portal, PortalSampler, saturate(warp)).rgb;
float v = dot(source, float3(.23,.58,.19));
float radius = length(float2(p.x*2.57, p.y*2.21));
float maskBounds = (1-smoothstep(.35,.49,abs(p.x)))*(1-smoothstep(.37,.49,abs(p.y)));
float wave = .78 + .22*sin(28*p.y + 10*p.x - t*2.0 + phase);
float body = (1-smoothstep(.70,1.08,radius))*.59;
float nebula = smoothstep(.004,.22,v)*.77;
float pulse = pow(saturate(.5+.5*sin(t*2.55)),7);
float core = exp(-abs(p.x+.012)*53 - abs(p.y+.007)*9);
float3 dark = float3(.003,.009,.017);
float3 color = dark + source*float3(.75,.91,1.11)*(.47+.10*wave);
color += float3(.11,.27,.40) * core * smoothstep(.027,.29,v) * (.20+.48*pulse);
return float4(color, saturate(max(body,nebula)) * maskBounds);
""")
    for value, pin in zip((uv, time, tex, world, camera, surface, local_surface),
                          ('UV', 'Clock', 'Portal', 'CenterWS', 'View', 'SurfaceWS', 'LocalSurface')):
        assert library.connect_material_expressions(value, '', custom, pin)
    color = node('ComponentMask', -60, -60)
    alpha = node('ComponentMask', -60, 175)
    for mask, rgb in ((color, True), (alpha, False)):
        for channel in 'rgba':
            mask.set_editor_property(channel, rgb if channel != 'a' else not rgb)
        assert library.connect_material_expressions(custom, '', mask, '')
    assert library.connect_material_property(color, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    fade = node('ScalarParameter', -300, 310)
    fade.set_editor_property('parameter_name', 'Portal Opacity')
    fade.set_editor_property('default_value', 1.)
    opacity = node('Multiply', 155, 175)
    assert library.connect_material_expressions(alpha, '', opacity, 'A')
    assert library.connect_material_expressions(fade, '', opacity, 'B')
    assert library.connect_material_property(opacity, '', u.MaterialProperty.MP_OPACITY)
    library.recompile_material(m)
    assert assets.save_loaded_asset(m, False)
    return m

if materials_only:
    for name, volume, beam in (
        ('M_SummonPortal_Membrane', False, False),
        ('M_SummonPortal_Volume', True, False),
        ('M_RecallPortal_HorizontalVolume', True, False),
        ('M_RecallPortal_Beam', False, True),
    ):
        material(name, volume, beam)
        u.log('PORTAL_MATERIAL_SAVED ' + name)
    raise SystemExit(0)

core = load(folder + '/M_SummonPortal_Membrane') if recall else material('M_SummonPortal_Membrane', False)
rim = material('M_RecallPortal_HorizontalVolume' if recall else 'M_SummonPortal_Volume', True)

if assets.does_asset_exist(map_path):
    assert levels.load_level(map_path)
    for actor in actors.get_all_level_actors():
        if actor.get_actor_label().startswith('Summon Preview '):
            assert actors.destroy_actor(actor)
else:
    assert levels.new_level(map_path)
editor.get_editor_world().get_world_settings().set_editor_property('default_game_mode', u.GameModeBase)

def spawn(cls, label, position, rotation=None):
    actor = actors.spawn_actor_from_class(cls, V(*position), rotation or u.Rotator())
    assert actor
    actor.set_actor_label('Summon Preview ' + label)
    return actor

plane = load('/Engine/BasicShapes/Plane')
cube = load('/Engine/BasicShapes/Cube')

def mesh(name, asset, pos, scale, rotation=None, mat=None):
    actor = spawn(u.StaticMeshActor, name, pos, rotation)
    component = actor.static_mesh_component
    component.set_static_mesh(asset)
    actor.set_actor_scale3d(V(*scale))
    if mat:
        component.set_material(0, mat)
        component.set_cast_shadow(False)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_editor_property('translucency_sort_priority', 0)
    return actor

mesh('Floor', plane, (0,0,0), (22,24,1))
mesh('Wall', cube, (0,510,320), (24,.2,7))
light = spawn(u.DirectionalLight, 'Key', (0,0,320), u.Rotator(pitch=-38, yaw=-62))
light.light_component.set_editor_property('intensity', .30)
light.light_component.set_editor_property('cast_shadows', False)
roll = u.Rotator(roll=90)
# Preview proxy is 88.5 cm high before scaling. Use the top of the actual
# creature bounds when connecting this effect to the companion system.
pet_scale = 1.55 if recall else 1.
portal_height = max(200.,88.5*pet_scale+100.) if recall else 127.
membrane = mesh('Membrane', plane, (0,0,portal_height), (1.65,2.47,1),
                u.Rotator() if recall else roll, core)
volume = mesh('Rim volume 30 cm', cube, (0,0,portal_height), (1.76,.30,2.50),
              roll if recall else None, mat=rim)
volume.static_mesh_component.set_editor_property('translucency_sort_priority', 1)

# One fixed-size portal, with a simple preview creature crossing its plane.
sequence_name = 'LS_' + variant + 'PortalReview'
sequence_path = folder + '/' + sequence_name
sequence = load(sequence_path) if assets.does_asset_exist(sequence_path) else tools.create_asset(
    sequence_name, folder, u.LevelSequence, u.LevelSequenceFactoryNew())
for binding in sequence.get_bindings():
    binding.remove()
sequence.set_display_rate(u.FrameRate(60, 1))
sequence.set_playback_start(0)
sequence.set_playback_end(190)

def track(actor, keys):
    actor.static_mesh_component.set_mobility(u.ComponentMobility.MOVABLE)
    binding = sequence.add_possessable(actor)
    section = binding.add_track(u.MovieScene3DTransformTrack).add_section()
    section.set_range(0, 190)
    for frame, location, rotation, scale in keys:
        values = (*location, *rotation, *scale)
        for channel, value in zip(section.get_all_channels(), values, strict=True):
            channel.add_key(u.FrameNumber(frame), float(value), 0.,
                u.MovieSceneTimeUnit.DISPLAY_RATE, u.MovieSceneKeyInterpolation.LINEAR)
    return binding

# Frame 60 is the end of the one-second cast. The pet clears the rim
# at frame 102. Closing starts at 132, exactly half a second later.
portal_keys = ((0,.002),(3,.002),(7,.75),(19,.75),(32,.80),
               (44,.90),(54,.99),(60,1),(132,1),(140,.51),(147,.002),(189,.002))
opacity_keys = ((0,0.),(3,0.),(7,1.),(10,1.),(15,.63),(21,.49),(29,.53),
                (41,.73),(51,.91),(60,1.),(132,1.),(141,.72),(147,0.),(189,0.))
tick_rate = sequence.get_tick_resolution()

def material_fade(actor, binding, keys):
    component = sequence.add_possessable(actor.static_mesh_component)
    component.set_parent(binding)
    material_track = component.add_track(u.MovieSceneComponentMaterialTrack)
    material_track.set_material_index(0)
    opacity = material_track.add_section()
    opacity.set_range(0,190)
    parameter = u.MaterialParameterInfo(name='Portal Opacity')
    for frame, value in keys:
        time = u.FrameNumber(round(frame*tick_rate.numerator/(60*tick_rate.denominator)))
        opacity.add_scalar_parameter_key(parameter, time, value, '', '', u.MovieSceneKeyInterpolation.LINEAR)

if recall:
    portal_keys = ((0,.002),(21,.002),(29,1.),(98,1.),(111,.002),(189,.002))
    opacity_keys = ((0,0.),(21,0.),(29,1.),(98,1.),(111,0.),(189,0.))
for actor, units, rotation in (
    (membrane, (1.65,2.47,1.), (0,0,0) if recall else (90,0,0)),
    (volume, (1.76,.30,2.50), (90,0,0) if recall else (0,0,0)),
):
    binding = track(actor, [(frame, (0,0,portal_height), rotation, tuple(x*value for x in units))
                            for frame, value in portal_keys])
    material_fade(actor, binding, opacity_keys)

sphere = load('/Engine/BasicShapes/Sphere')
pet_name = 'M_' + variant + 'Portal_PetProxy'
pet_path = folder + '/' + pet_name
pet_material = load(pet_path) if assets.does_asset_exist(pet_path) else tools.create_asset(
    pet_name, folder, u.Material, u.MaterialFactoryNew())
library.delete_all_material_expressions(pet_material)
pet_material.set_editor_property('blend_mode', u.BlendMode.BLEND_MASKED)
position = library.create_material_expression(pet_material, u.MaterialExpressionWorldPosition, -500, 0)
mask = library.create_material_expression(pet_material, u.MaterialExpressionCustom, -240, 0)
mask.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT1)
position_input = u.CustomInput()
position_input.set_editor_property('input_name', 'Position')
mask.set_editor_property('inputs', [position_input])
mask.set_editor_property('code', f'return saturate(.34 + ({portal_height:g} - Position.z)*.12);'
                         if recall else 'return saturate(.34 - Position.y * .12);')
assert library.connect_material_expressions(position, '', mask, 'Position')
assert library.connect_material_property(mask, '', u.MaterialProperty.MP_OPACITY_MASK)
tint = library.create_material_expression(pet_material, u.MaterialExpressionConstant3Vector, -240, 160)
tint.set_editor_property('constant', u.LinearColor(.22,.115,.06,1))
assert library.connect_material_property(tint, '', u.MaterialProperty.MP_BASE_COLOR)
if recall:
    rim_light = library.create_material_expression(pet_material, u.MaterialExpressionConstant3Vector, -240, 290)
    rim_light.set_editor_property('constant', u.LinearColor(.016,.025,.048,1))
    assert library.connect_material_property(rim_light, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
library.recompile_material(pet_material)
assert assets.save_loaded_asset(pet_material, False)
pet_parts = (
    ('Body',(0,7,34),(.49,.64,.44),0),
    ('Head',(0,-28,44),(.34,.39,.33),0),
    ('Ear L',(-12,-29,70),(.11,.15,.37),-14),
    ('Ear R',(12,-29,70),(.11,.15,.37),14),
    ('Paw L',(-16,-13,13),(.14,.24,.16),0),
    ('Paw R',(16,-13,13),(.14,.24,.16),0),
    ('Hind L',(-19,16,14),(.19,.25,.18),0),
    ('Hind R',(19,16,14),(.19,.25,.18),0),
    ('Tail',(0,39,42),(.20,.22,.21),0),
)
pet_keys = ((0,120,-120,0),(59,120,-120,0),(60,90,0,0),(69,35,0,8),
            (79,-18,0,3),(92,-48,0,7),(102,-65.1,0,0),(115,-101,0,3),
            (126,-121,0,0),(189,-121,0,0))
lift = ((0,0,1),(42,0,1),(55,13,1),(68,58,.94),
        (80,127,.76),(91,portal_height-20,.34),(97,portal_height+8,.03),
        (117,portal_height+25,.002),(189,portal_height+25,.002))
for name, (x,y,z), scale, angle in pet_parts:
    origin = (x*pet_scale,y*pet_scale,z*pet_scale)
    pet = mesh('Pet proxy '+name, sphere, origin if recall else (x,y+120,z-120),
               tuple(v*pet_scale for v in scale), mat=pet_material)
    pet.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    if recall:
        track(pet, [(frame,(origin[0]*factor,origin[1]*factor,height+origin[2]*factor),
                     (0,angle,0),tuple(v*pet_scale*factor for v in scale))
                    for frame,height,factor in lift])
    else:
        track(pet, [(frame,(x,y+travel,z+height+bob),(0,angle,0),scale)
                     for frame,travel,height,bob in pet_keys])
if recall:
    beam_material = material('M_RecallPortal_Beam', False, beam=True)
    beam = mesh('Recall beam', load('/Engine/BasicShapes/Cylinder'), (0,0,0), (.36,.36,.01),
                mat=beam_material)
    beam_keys = []
    for frame, height, factor in lift:
        bottom = min(portal_height-1, height+36*pet_scale*factor)
        beam_keys.append((frame,(0,0,(portal_height+bottom)/2),(0,0,0),
                           (.36,.36,(portal_height-bottom)/100)))
    material_fade(beam, track(beam, beam_keys),
                  ((0,0.),(27,0.),(34,1.),(90,1.),(98,0.),(189,0.)))
assert assets.save_loaded_asset(sequence, False)
player = spawn(u.LevelSequenceActor, 'Summon animation', (0,0,0))
player.set_sequence(sequence)
settings = player.get_editor_property('playback_settings')
settings.set_editor_property('auto_play', True)
loop = settings.get_editor_property('loop_count')
loop.set_editor_property('value', -1)
settings.set_editor_property('loop_count', loop)
player.set_editor_property('playback_settings', settings)
eye = V(18,-505,156)
editor.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,V(0,0,129)))
assert levels.save_current_level()
size = volume.get_actor_bounds(False)[1] * 2
depth = size.z if recall else size.y
assert abs(depth-30) < .001, size
if recall:
    assert portal_height >= 200 and portal_height-88.5*pet_scale >= 100.-.001
    u.log(f'RECALL_PORTAL_SAVED height_cm={portal_height:g} depth_cm={depth:g} pet_scale={pet_scale:g}')
else:
    u.log('SUMMON_PORTAL_FADE_SAVED fps=60 flash=.75 dip=.49 open=60 clear=102 close=132 closed=147')
