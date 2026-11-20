"""Render the actual blue surface behind, across and beyond its portal plane.

Run in the rendering FrontendApiHost. Exports paired empty/full/clipped frames
from front, side and rear for independent pixel comparison; saves no level.
"""
from pathlib import Path
import json,os
import unreal as u

ROOT=Path(__file__).resolve().parents[1]
previous_shader=os.environ.get('CELEST_PORTAL_COMPARE_PREVIOUS')=='1'
OUT=ROOT/('tmp/blue-portal-surface-review'+('-before' if previous_shader else ''))
OUT.mkdir(parents=True,exist_ok=True)
assert Path(u.Paths.project_dir()).resolve()==ROOT/'unreal/FrontendApiHost'
assert u.SystemLibrary.get_console_variable_int_value('r.Substrate')==1
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
mesh=u.load_asset('/Game/Creatures/Slimes/Prototype/SM_Slime_Body')
surface=u.load_asset('/Game/Creatures/Slimes/Pets/MI_Pet_Blue')
assert mesh and surface
if previous_shader:
 # Compare the previous constant-valued Custom output in memory only. Both
 # versions may pass: a passing comparison rules out this shader hypothesis.
 # Never save the temporary historical graph.
 master=u.load_asset('/Game/Creatures/Slimes/Pets/M_Pet_Blue')
 gate=next(n for n in u.MaterialEditingLibrary.get_material_expressions(master)
           if isinstance(n,u.MaterialExpressionCustom) and str(n.get_editor_property('description'))=='Per-pet portal clipping')
 gate.set_editor_property('code','''
if (Enabled < .5) return 1.;
float3 n=normalize(Normal.xyz);
float3 side=normalize(cross(float3(0,0,1),n));
float3 d=Position-Center.xyz;
clip(dot(d,n));
float2 aperture=float2(dot(d,side),d.z)/max(Opening.xy*.5,float2(1,1));
clip(1.-dot(aperture,aperture));
return 1.;
''')
 assert not u.MaterialEditingLibrary.recompile_material(master)
body=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(0,0,-40))
comp=body.static_mesh_component
comp.set_mobility(u.ComponentMobility.MOVABLE)
comp.set_static_mesh(mesh)
mat=comp.create_dynamic_material_instance(0,surface)
assert mat
mat.set_vector_parameter_value('PortalPosition',u.LinearColor(0,0,0,0))
mat.set_vector_parameter_value('PortalForwardVector',u.LinearColor(1,0,0,0))
mat.set_vector_parameter_value('PortalOpening',u.LinearColor(300,300,0,0))
for rotation in [u.Rotator(pitch=-45,yaw=-45),u.Rotator(pitch=-35,yaw=140)]:
 light=actors.spawn_actor_from_class(u.DirectionalLight,u.Vector(0,0,200),rotation)
 light.get_component_by_class(u.DirectionalLightComponent).set_editor_property('intensity',5.)
capture=actors.spawn_actor_from_class(u.SceneCapture2D,u.Vector(260,-260,150))
c=capture.get_component_by_class(u.SceneCaptureComponent2D)
c.set_editor_property('capture_every_frame',False)
c.set_editor_property('capture_on_movement',False)
c.set_editor_property('capture_source',u.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
c.set_editor_property('primitive_render_mode',u.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST)
c.set_editor_property('fov_angle',60.)
c.show_only_component(comp)
settings=c.get_editor_property('post_process_settings')
for key,value in [('override_auto_exposure_min_brightness',True),('auto_exposure_min_brightness',1.),
                  ('override_auto_exposure_max_brightness',True),('auto_exposure_max_brightness',1.),
                  ('override_bloom_intensity',True),('bloom_intensity',0.),
                  ('override_vignette_intensity',True),('vignette_intensity',0.)]:
 settings.set_editor_property(key,value)
c.set_editor_property('post_process_settings',settings)
target=u.RenderingLibrary.create_render_target2d(world,256,256,u.TextureRenderTargetFormat.RTF_RGBA8,u.LinearColor(0,0,0,0))
c.set_editor_property('texture_target',target)
def frame(name):
 c.capture_scene()
 u.RenderingLibrary.read_render_target_pixel(world,target,0,0)
 c.capture_scene()
 u.RenderingLibrary.export_render_target(world,target,str(OUT),name+'.png')
 assert (OUT/(name+'.png')).exists(),name
minimum,maximum=comp.get_local_bounds()
center=(minimum+maximum)*.5
distance=(maximum.x-minimum.x)*.8
rows=[]
for view,location in [('front',u.Vector(260,-260,150)),('side',u.Vector(0,-360,130)),('rear',u.Vector(-260,-260,150))]:
 capture.set_actor_location(location,False,False)
 capture.set_actor_rotation(u.MathLibrary.find_look_at_rotation(location,u.Vector(0,0,0)),False)
 comp.set_visibility(False)
 frame(view+'-empty')
 comp.set_visibility(True)
 for phase,x in [('behind',-distance),('crossing',0.),('outside',distance)]:
  body.set_actor_location(u.Vector(x,0,0)-center,False,False)
  for enabled,label in [(0.,'full'),(1.,'clipped')]:
   mat.set_scalar_parameter_value('PortalMaskEnabled',enabled)
   name=view+'-'+phase+'-'+label
   frame(name)
   rows.append(dict(view=view,phase=phase,mask=enabled,image=name+'.png',bounds=str((minimum,maximum)),location=str(body.get_actor_location())))
(OUT/'captures.json').write_text(json.dumps(rows,indent=2))
u.log('BLUE_PORTAL_SURFACE_CAPTURES_SAVED '+str(OUT))
