"""Author UV-mapped arrow/bolt assets using the user-provided atlas, unchanged.

Run in the isolated editor with -run=pythonscript. Finalize LODs separately in
the full editor. Atlas rectangles are sampled in materials, never baked from
the reference renders. Feather opacity is derived from the matching color
island because the overview's labelled mask is not pixel-registered to it.
"""
import hashlib
import json
import math
from pathlib import Path
import unreal

ROOT=Path(__file__).resolve().parents[1]
SOURCE=ROOT/'unreal/ArtSource/Arrow/Atlas'
DEST='/Game/Combat/Projectiles/Arrow/Atlas'
SOURCE.mkdir(parents=True,exist_ok=True)
atlas=SOURCE/'ArrowAtlas_Original.png'
if not atlas.exists():raise RuntimeError('Copy the supplied original atlas to ArtSource/Arrow/Atlas first')
tools=unreal.AssetToolsHelpers.get_asset_tools()
for asset_name in ['SM_Arrow_Atlas','SM_Bolt_Atlas','T_ArrowAtlas_Color','T_ArrowAtlas_Data']:
    if unreal.EditorAssetLibrary.does_asset_exist(DEST+'/'+asset_name):raise RuntimeError('Refusing to overwrite existing atlas asset '+asset_name)

textures={}
for key,srgb in [('Color',True),('Data',False)]:
    task=unreal.AssetImportTask()
    task.filename=str(atlas);task.destination_path=DEST;task.destination_name='T_ArrowAtlas_'+key
    task.automated=True;task.save=True
    tools.import_asset_tasks([task])
    texture=unreal.load_asset(DEST+'/T_ArrowAtlas_'+key)
    if not isinstance(texture,unreal.Texture2D):raise RuntimeError('Atlas import failed')
    texture.set_editor_property('srgb',srgb)
    texture.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_DEFAULT)
    texture.set_editor_property('max_texture_size',2048)
    texture.set_editor_property('address_x',unreal.TextureAddress.TA_CLAMP)
    texture.set_editor_property('address_y',unreal.TextureAddress.TA_CLAMP)
    unreal.EditorAssetLibrary.save_loaded_asset(texture);textures[key]=texture

edit=unreal.MaterialEditingLibrary
materials={}
unreal.log('[CelestArrowAtlas] New material build begins')
def constant(material,value,prop,x=-250,y=200):
    n=edit.create_material_expression(material,unreal.MaterialExpressionConstant,x,y)
    n.set_editor_property('r',value);edit.connect_material_property(n,'',prop)

def custom(material,code,output_type,y):
    node=edit.create_material_expression(material,unreal.MaterialExpressionCustom,-450,y)
    node.set_editor_property('code',code);node.set_editor_property('output_type',output_type)
    inputs=[]
    for name in ['UV','ColorAtlas','DataAtlas']:
        p=unreal.CustomInput();p.set_editor_property('input_name',name);inputs.append(p)
    node.set_editor_property('inputs',inputs)
    uv=edit.create_material_expression(material,unreal.MaterialExpressionTextureCoordinate,-900,y)
    edit.connect_material_expressions(uv,'',node,'UV')
    for i,key in enumerate(['Color','Data']):
        obj=edit.create_material_expression(material,unreal.MaterialExpressionTextureObject,-900,y+100+i*100)
        obj.set_editor_property('texture',textures[key]);edit.connect_material_expressions(obj,'',node,key+'Atlas')
    return node

for key in ['Wood','Steel','Bronze','Wrap','Feather']:
    m=tools.create_asset('M_ArrowAtlas_'+key,DEST,unreal.Material,unreal.MaterialFactoryNew())
    if not m:raise RuntimeError('Material creation failed '+key)
    if key=='Feather':
        m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED)
        m.set_editor_property('two_sided',True)
        m.set_editor_property('opacity_mask_clip_value',.35)
        # One side of the natural feather, quill aligned along the wooden shaft.
        uv='float2 p=float2(63.+saturate(UV.y)*61.,315.-saturate(UV.x)*298.);'
        code=uv+'''float2 a=p/float2(1536.,1024.);
float3 c=Texture2DSample(ColorAtlas,ColorAtlasSampler,a).rgb;
float3 d=Texture2DSample(DataAtlas,DataAtlasSampler,a).rgb;
float mask=smoothstep(.055,.105,max(d.r,max(d.g,d.b)));
return float4(c*1.35,mask);'''
    elif key=='Wood':
        uv='float2 p=float2(12.+saturate(UV.x)*522.,666.+frac(UV.y)*74.);'
        code=uv+'''float2 a=p/float2(1536.,1024.);
float3 c=Texture2DSample(ColorAtlas,ColorAtlasSampler,a).rgb;
return float4(c,.61);'''
    elif key=='Steel':
        # UVs projected from the blade faces into the matching arrowhead island.
        uv='float2 p=float2(18.+saturate(UV.x)*140.,874.+saturate(UV.y)*60.);'
        code=uv+'''float3 c=Texture2DSample(ColorAtlas,ColorAtlasSampler,p/float2(1536.,1024.)).rgb;
return float4(max(c,float3(.035,.038,.04)),.34);'''
    elif key=='Bronze':
        uv='float2 p=float2(164.+frac(UV.y)*47.,889.+frac(UV.x*12.)*28.);'
        code=uv+'''float3 c=Texture2DSample(ColorAtlas,ColorAtlasSampler,p/float2(1536.,1024.)).rgb;
return float4(lerp(c,float3(.28,.15,.045),.38),.38);'''
    else:
        uv='float2 p=float2(167.+frac(UV.y)*32.,882.+frac(UV.x*35.)*40.);'
        code=uv+'''float3 c=Texture2DSample(ColorAtlas,ColorAtlasSampler,p/float2(1536.,1024.)).rgb;
return float4(c*.55,.77);'''
    color=custom(m,code,unreal.CustomMaterialOutputType.CMOT_FLOAT4,-500)
    rgb=edit.create_material_expression(m,unreal.MaterialExpressionComponentMask,0,-300)
    for prop,value in [('r',True),('g',True),('b',True),('a',False)]:rgb.set_editor_property(prop,value)
    if not edit.connect_material_expressions(color,'',rgb,''):raise RuntimeError('Could not connect base color mask '+key)
    edit.connect_material_property(rgb,'',unreal.MaterialProperty.MP_BASE_COLOR)
    alpha=edit.create_material_expression(m,unreal.MaterialExpressionComponentMask,0,-50)
    for prop,value in [('r',False),('g',False),('b',False),('a',True)]:alpha.set_editor_property(prop,value)
    if not edit.connect_material_expressions(color,'',alpha,''):raise RuntimeError('Could not connect alpha mask '+key)
    if key=='Feather':
        edit.connect_material_property(alpha,'',unreal.MaterialProperty.MP_OPACITY_MASK)
        constant(m,.72,unreal.MaterialProperty.MP_ROUGHNESS)
    else:edit.connect_material_property(alpha,'',unreal.MaterialProperty.MP_ROUGHNESS)
    constant(m,.94 if key in ['Steel','Bronze'] else 0,unreal.MaterialProperty.MP_METALLIC,y=350)
    if key in ['Wood','Feather','Steel']:
        if key=='Wood':
            normal_uv='float2 p=float2(552.+saturate(UV.x)*488.,666.+frac(UV.y)*74.);'
            strength='.18'
        elif key=='Feather':
            normal_uv='float2 p=float2(603.+saturate(UV.y)*59.,315.-saturate(UV.x)*298.);'
            strength='.10'
        else:
            normal_uv='float2 p=float2(353.+saturate(UV.x)*105.,876.+saturate(UV.y)*57.);'
            strength='.14'
        normal=custom(m,normal_uv+'float3 n=Texture2DSample(DataAtlas,DataAtlasSampler,p/float2(1536.,1024.)).rgb*2.-1.; return normalize(float3(n.xy*'+strength+',1.));',unreal.CustomMaterialOutputType.CMOT_FLOAT3,500)
        edit.connect_material_property(normal,'',unreal.MaterialProperty.MP_NORMAL)
    edit.recompile_material(m);unreal.EditorAssetLibrary.save_loaded_asset(m);materials[key]=m

class MeshSource:
    def __init__(self,name,length):
        self.name=name;self.length=length;self.lines=['# Original Celest Abyss arrow; cm, +X, tail pivot','mtllib '+name+'.mtl'];self.count=0;self.triangles=0
    def remap(self,p):
        # Keep the blade and fittings full-size; shorten the shaft for a bolt.
        x,y,z=p
        if self.length<80:
            x=x*.62 if x<20 else 12.4+(x-20)*(self.length-10-12.4)/50 if x<70 else x-(80-self.length)
        return x,y,z
    def face(self,points,mat,uvs=None,normals=None):
        points=[self.remap(p) for p in points]
        u=[points[1][j]-points[0][j] for j in range(3)];v=[points[2][j]-points[0][j] for j in range(3)]
        n=[u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]]
        mag=math.sqrt(sum(a*a for a in n))
        if mag<1e-9:raise RuntimeError('Degenerate atlas mesh face')
        n=[a/mag for a in n];base=self.count+1
        self.lines.append('usemtl '+mat)
        for i,p in enumerate(points):
            self.lines.append('v '+' '.join(f'{a:.7f}' for a in p))
            uv=(uvs or [(0,0),(1,0),(1,1),(0,1)])[i]
            # The FBX OBJ importer flips V for DirectX; encode our top-left UVs.
            self.lines.append(f'vt {uv[0]:.7f} {1-uv[1]:.7f}')
            self.lines.append('vn '+' '.join(f'{a:.7f}' for a in (normals[i] if normals else n)))
        self.lines.append('f '+' '.join(f'{base+i}/{base+i}/{base+i}' for i in range(len(points))))
        self.count+=len(points);self.triangles+=len(points)-2
    def cylinder(self,start,end,radius,mat,end_radius=None):
        er=radius if end_radius is None else end_radius
        for i in range(32):
            a,b=i*2*math.pi/32,(i+1)*2*math.pi/32
            na,nb=(0,math.cos(a),math.sin(a)),(0,math.cos(b),math.sin(b))
            p=[(start,radius*na[1],radius*na[2]),(start,radius*nb[1],radius*nb[2]),(end,er*nb[1],er*nb[2]),(end,er*na[1],er*na[2])]
            self.face(p,mat,[(start/80,i/32),(start/80,(i+1)/32),(end/80,(i+1)/32),(end/80,i/32)],[na,nb,nb,na])
            self.face([(start,0,0),p[1],p[0]],mat);self.face([(end,0,0),p[3],p[2]],mat)
    def build(self):
        self.cylinder(1.8,71,.37,'Wood',.33)
        self.cylinder(.95 if self.length==80 else .1,2.2,.43,'Bronze',.38)
        if self.length==80:
            limit=math.acos(.12/.43)
            for center in [0,math.pi]:
                profile=[(.43*math.cos(center-limit+i*limit/6),.43*math.sin(center-limit+i*limit/6)) for i in range(13)]
                for i in range(1,12):
                    self.face([(.1,*profile[0]),(.1,*profile[i+1]),(.1,*profile[i])],'Bronze')
                    self.face([(.96,*profile[0]),(.96,*profile[i]),(.96,*profile[i+1])],'Bronze')
                for i in range(13):
                    a,b=profile[i],profile[(i+1)%13]
                    self.face([(.1,*a),(.1,*b),(.96,*b),(.96,*a)],'Bronze')
        self.cylinder(68.5,72.8,.44,'Steel',.30)
        for x,w,r in [(2.3,.18,.435),(3.4,.12,.43),(18.9,.16,.43),(19.5,.12,.42),(67.9,.16,.43),(69.1,.19,.46),(70.5,.12,.40)]:
            self.cylinder(x,x+w,r,'Bronze')
        for x in [2.65+i*.15 for i in range(5)]+[18.25+i*.13 for i in range(4)]+[67.0+i*.14 for i in range(5)]:
            self.cylinder(x,x+.08,.405,'Wrap')
        # Narrow barbed broadhead; real bevels catch light, atlas supplies wear.
        xy=[(80,0),(75,1.08),(74.1,1.72),(74.45,1.03),(72.5,.86),(72.8,.48),(71.4,.36),(71.1,0),(71.4,-.36),(72.8,-.48),(72.5,-.86),(74.45,-1.03),(74.1,-1.72),(75,-1.08)]
        outer=[(x,y,0) for x,y in xy]
        def blade_uv(p):return ((80-p[0])/8.9,(p[1]+1.72)/3.44)
        for sign in [1,-1]:
            inner=[(x*.97+74.7*.03,y*.80,.085*sign) for x,y in xy]
            ridge=(74.9,0,.28*sign)
            for i in range(len(outer)):
                j=(i+1)%len(outer)
                points=[outer[i],outer[j],inner[j],inner[i]]
                if sign<0:points.reverse()
                self.face(points,'Steel',[blade_uv(p) for p in points])
                points=[ridge,inner[i],inner[j]]
                if sign<0:points.reverse()
                self.face(points,'Steel',[blade_uv(p) for p in points])
        # Three subtly bowed feather cards. Alpha supplies the real silhouette.
        for f in range(3):
            angle=f*math.pi*2/3+math.pi/6
            def point(t,r):
                x=4.1+t*14.0;radial=.38+r*2.25;bow=.13*math.sin(t*math.pi)*r*r
                return (x,radial*math.cos(angle)-bow*math.sin(angle),radial*math.sin(angle)+bow*math.cos(angle))
            for i in range(16):
                t0,t1=i/16,(i+1)/16
                for j in range(3):
                    r0,r1=j/3,(j+1)/3
                    self.face([point(t0,r0),point(t1,r0),point(t1,r1),point(t0,r1)],'Feather',[(t0,r0),(t1,r0),(t1,r1),(t0,r1)])
        obj=SOURCE/(self.name+'.obj');obj.write_text('\n'.join(self.lines)+'\n',encoding='utf-8')
        (SOURCE/(self.name+'.mtl')).write_text(''.join('newmtl '+k+'\nKd .5 .5 .5\n\n' for k in materials),encoding='utf-8')
        task=unreal.AssetImportTask();task.filename=str(obj);task.destination_path=DEST;task.destination_name=self.name;task.automated=True;task.save=True
        options=unreal.FbxImportUI();options.import_mesh=True;options.import_materials=False;options.import_textures=False;options.import_as_skeletal=False
        options.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH
        options.static_mesh_import_data.set_editor_property('combine_meshes',True)
        options.static_mesh_import_data.set_editor_property('generate_lightmap_u_vs',False)
        options.static_mesh_import_data.set_editor_property('auto_generate_collision',False)
        options.static_mesh_import_data.set_editor_property('normal_import_method',unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
        task.options=options;tools.import_asset_tasks([task]);mesh=unreal.load_asset(DEST+'/'+self.name)
        if not isinstance(mesh,unreal.StaticMesh):raise RuntimeError('Mesh import failed '+self.name)
        for i,slot in enumerate(mesh.get_editor_property('static_materials')):
            key=str(slot.get_editor_property('imported_material_slot_name'))
            mesh.set_material(i,materials[key])
        size=mesh.get_bounds().box_extent*2
        if abs(size.x-(self.length-.1))>.12:raise RuntimeError('Incorrect arrow/bolt length '+str(size))
        unreal.EditorAssetLibrary.set_metadata_tag(mesh,'Celest.Axis',f'+X forward; tail pivot; tip X={self.length}cm')
        unreal.EditorAssetLibrary.set_metadata_tag(mesh,'Celest.SourceAtlasSHA256',hashlib.sha256(atlas.read_bytes()).hexdigest())
        unreal.EditorAssetLibrary.save_loaded_asset(mesh)
        return dict(asset=mesh.get_path_name(),lengthCm=self.length,triangles=self.triangles,boundsCm=list(size.to_tuple()),materials=list(materials))

report={'models':[MeshSource('SM_Arrow_Atlas',80).build(),MeshSource('SM_Bolt_Atlas',45).build()],
    'atlasSource':str(atlas),'atlasSHA256':hashlib.sha256(atlas.read_bytes()).hexdigest(),
    'featherOpacity':'Derived from matching base-color island; overview alpha panel is not pixel registered.',
    'normalStrength':'Conservative; supplied normal panels are reference-quality, not verified bakes.',
    'gameplay':'Visual assets only; arrow retention, projectile flight and damage are not implemented here.'}
(Path(unreal.Paths.project_saved_dir())/'arrow-atlas-build.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
unreal.log('[CelestArrowAtlas] Built '+json.dumps(report))
