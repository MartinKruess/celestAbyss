"""Build an original, reusable 80 cm +X arrow; no external DCC or downloads."""
import json
import math
from pathlib import Path
import unreal
import runpy

ROOT = Path(__file__).resolve().parents[1]
REFINED = globals().get('ARROW_REFINED', False)
SOURCE = ROOT / ('unreal/ArtSource/Arrow/Refined' if REFINED else 'unreal/ArtSource/Arrow')
DEST = '/Game/Combat/Projectiles/Arrow'+('/Refined' if REFINED else '')
NAME = 'SM_Arrow_Refined' if REFINED else 'SM_Arrow_Base'
SOURCE.mkdir(parents=True, exist_ok=True)
lines = ['# Celest Abyss original arrow. Centimeters. Tail origin, tip at +X 80.', 'mtllib '+NAME+'.mtl']
vertex_count = 0
triangles = 0

def face(points, material, normals=None, uvs=None):
    global vertex_count, triangles
    a, b, c = points[:3]
    u = [b[i]-a[i] for i in range(3)]
    v = [c[i]-a[i] for i in range(3)]
    n = [u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0]]
    length = math.sqrt(sum(x*x for x in n))
    if length < 1e-9:
        raise RuntimeError('Degenerate arrow face')
    n = tuple(x/length for x in n)
    base = vertex_count+1
    lines.append('usemtl '+material)
    for i, p in enumerate(points):
        lines.append('v '+' '.join(f'{x:.7f}' for x in p))
        uv = uvs[i] if uvs else [(0,0),(1,0),(1,1),(0,1)][i]
        lines.append(f'vt {uv[0]:.7f} {uv[1]:.7f}')
        lines.append('vn '+' '.join(f'{x:.7f}' for x in (normals[i] if normals else n)))
    lines.append('f '+' '.join(f'{base+i}/{base+i}/{base+i}' for i in range(len(points))))
    vertex_count += len(points)
    triangles += len(points)-2

def cylinder(start, end, radius, material, segments=16, end_radius=None):
    end_radius = radius if end_radius is None else end_radius
    for i in range(segments):
        a, b = 2*math.pi*i/segments, 2*math.pi*(i+1)/segments
        ca, sa, cb, sb = math.cos(a), math.sin(a), math.cos(b), math.sin(b)
        # Right-handed outward winding, smooth radial side normals.
        slope = (radius-end_radius)/(end-start)
        scale = math.sqrt(1+slope*slope)
        na, nb = (slope/scale, ca/scale, sa/scale), (slope/scale, cb/scale, sb/scale)
        p = [(start,radius*ca,radius*sa),(start,radius*cb,radius*sb),(end,end_radius*cb,end_radius*sb),(end,end_radius*ca,end_radius*sa)]
        face(p,material,[na,nb,nb,na],[(start/80,i/segments),(start/80,(i+1)/segments),(end/80,(i+1)/segments),(end/80,i/segments)])
        face([(start,0,0),p[1],p[0]],material)
        face([(end,0,0),p[3],p[2]],material)

# Slender wooden shaft, tapered ferrule, dark nock, fine binding rings.
cylinder(1.8,70.8,.40,'Wood',20,end_radius=.36)
cylinder(0,2.2,.46,'Nock',16)
cylinder(68.8,72.4,.48,'Steel',16,end_radius=.34)
for start,end in [(2.3,2.7),(17.3,17.7),(68.1,68.45)]:
    cylinder(start,end,.455,'Binding',16)
for i in range(7):
    cylinder(3.0+i*.35,3.17+i*.35,.425,'Nock',12)

# Faceted broadhead: sharpened diamond cross-section with a central raised ridge.
tip=(80,0,0)
left=(72.0,1.9,0)
right=(72.0,-1.9,0)
back=(70.2,0,0)
upper=(73.0,0,.34)
lower=(73.0,0,-.34)
outline=[tip,left,back,right]
for i in range(4):
    p,q=outline[i],outline[(i+1)%4]
    face([upper,p,q],'Steel')
    face([lower,q,p],'Steel')

# Three closed, thin swept feathers: one ivory orientation feather and two teal.
profile=[(4.5,.40),(6.6,2.65),(14.7,2.28),(17.0,.40)]
for feather in range(3):
    angle=2*math.pi*feather/3+math.pi/6
    def point(x,r,t):
        return (x,r*math.cos(angle)-t*math.sin(angle),r*math.sin(angle)+t*math.cos(angle))
    front=[point(x,r,.055) for x,r in profile]
    backface=[point(x,r,-.055) for x,r in profile]
    material='FeatherIvory' if feather == 0 else 'FeatherTeal'
    face(list(reversed(front)),material)
    face(backface,material)
    for i in range(4):
        j=(i+1)%4
        face([front[j],backface[j],backface[i],front[i]],material)
    # The real closed feather geometry needs no two-sided rendering.

if REFINED:
    # Reuse the import pipeline while replacing the complete geometry.
    lines=lines[:2];vertex_count=0;triangles=0
    refinement=runpy.run_path(str(ROOT/'unreal/RefinedArrowGeometry.py'))
    refinement['build'](face,cylinder)
obj=SOURCE/(NAME+'.obj')
obj.write_text('\n'.join(lines)+'\n',encoding='utf-8')
palette={
    'Wood':((.20,.075,.025),0,.58),
    'Steel':((.34,.40,.47),1,.27),
    'Nock':((.035,.025,.018),0,.76),
    'Binding':((.40,.23,.07),.7,.4),
    'FeatherTeal':((.025,.22,.22),0,.65),
    'FeatherIvory':((.65,.58,.40),0,.73),
}
if REFINED:
    palette=refinement['PALETTE']
(SOURCE/(NAME+'.mtl')).write_text(''.join(f'newmtl {key}\nKd {rgb[0]} {rgb[1]} {rgb[2]}\n\n' for key,(rgb,_,_) in palette.items()),encoding='utf-8')
tools=unreal.AssetToolsHelpers.get_asset_tools()
if unreal.EditorAssetLibrary.does_asset_exist(DEST+'/'+NAME):
    raise RuntimeError('Arrow asset already exists; refusing to overwrite a reviewed model')
task=unreal.AssetImportTask()
task.filename=str(obj)
task.destination_path=DEST
task.destination_name=NAME
task.automated=True
task.replace_existing=False
task.save=True
options=unreal.FbxImportUI()
options.import_mesh=True
options.import_materials=False
options.import_textures=False
options.import_as_skeletal=False
options.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH
options.static_mesh_import_data.set_editor_property('combine_meshes',True)
options.static_mesh_import_data.set_editor_property('generate_lightmap_u_vs',False)
options.static_mesh_import_data.set_editor_property('auto_generate_collision',False)
options.static_mesh_import_data.set_editor_property('normal_import_method',unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
task.options=options
tools.import_asset_tasks([task])
mesh=unreal.load_asset(DEST+'/'+NAME)
if not isinstance(mesh,unreal.StaticMesh):
    raise RuntimeError('Arrow mesh import failed: '+str(task.imported_object_paths))
edit=unreal.MaterialEditingLibrary
materials={}
for key,(rgb,metal,rough) in palette.items():
    material=tools.create_asset(('M_ArrowRefined_' if REFINED else 'M_Arrow_')+key,DEST,unreal.Material,unreal.MaterialFactoryNew())
    if not material:
        raise RuntimeError('Could not create arrow material '+key)
    color=edit.create_material_expression(material,unreal.MaterialExpressionConstant3Vector,-350,0)
    color.set_editor_property('constant',unreal.LinearColor(*rgb,1))
    edit.connect_material_property(color,'',unreal.MaterialProperty.MP_BASE_COLOR)
    for value,prop,y in [(metal,unreal.MaterialProperty.MP_METALLIC,150),(rough,unreal.MaterialProperty.MP_ROUGHNESS,250)]:
        scalar=edit.create_material_expression(material,unreal.MaterialExpressionConstant,-350,y)
        scalar.set_editor_property('r',value)
        edit.connect_material_property(scalar,'',prop)
    if REFINED:
        refinement['detail_material'](unreal,material,key)
    edit.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    materials[key]=material
slots=mesh.get_editor_property('static_materials')
slot_report=[]
for i,slot in enumerate(slots):
    key=str(slot.get_editor_property('imported_material_slot_name'))
    if key not in materials:
        raise RuntimeError('Unexpected OBJ material slot '+key)
    mesh.set_material(i,materials[key])
    slot_report.append(key)
unreal.EditorAssetLibrary.set_metadata_tag(mesh,'Celest.Axis','+X forward; tail pivot; tip X=80cm')
unreal.EditorAssetLibrary.set_metadata_tag(mesh,'Celest.Purpose','Shared arrow projectile visual; effects and hit collision are separate')
unreal.EditorAssetLibrary.save_loaded_asset(mesh)
bounds=mesh.get_bounds()
size=bounds.box_extent*2
if not 79.9 <= max(size.x,size.y,size.z) <= 80.1:
    raise RuntimeError('Unexpected imported arrow scale '+str(size))
report={'asset':mesh.get_path_name(),'lengthCm':80,'forwardAxis':'+X','pivot':'tail','triangles':triangles,'materials':slot_report,'boundsCm':list(size.to_tuple()),'source':str(obj),'collision':'none; gameplay projectile supplies hit collision'}
(Path(unreal.Paths.project_saved_dir())/('arrow-refined-build.json' if REFINED else 'arrow-model-build.json')).write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
unreal.log('[CelestArrow] Built and verified '+json.dumps(report))
