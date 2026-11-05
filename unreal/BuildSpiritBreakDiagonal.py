"""Build separate spectral armor-break assets in the isolated Unreal review project."""
import json
from pathlib import Path
import unreal
root=Path('D:/Projects/celestAbyss')
assert Path(unreal.Paths.project_dir()).resolve()==(root/'tmp/DownloadedAnimationReview').resolve()
assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
dest='/Game/Combat/VFX/ArmorBreak/BlueV8'
tools=unreal.AssetToolsHelpers.get_asset_tools();edit=unreal.MaterialEditingLibrary

def material(name,edge=False):
    common="""
float2 p=float2(frac(UV.x),1-UV.y);
float n0=frac(sin(dot(floor(p*float2(91,137)),float2(12.9898,78.233)))*43758.5453);
float a=sin(p.x*31+p.y*49+sin(p.y*23)*1.8);
float b=sin(p.x*77-p.y*43+sin(p.x*19)*2.1);
float2 nc=floor(p*float2(19,27)), nf=frac(p*float2(19,27));nf=nf*nf*(3-2*nf);
float4 nh=frac(sin(float4(dot(nc,float2(127.1,311.7)),dot(nc+float2(1,0),float2(127.1,311.7)),dot(nc+float2(0,1),float2(127.1,311.7)),dot(nc+1,float2(127.1,311.7))))*43758.5453);
float cloud=lerp(lerp(nh.x,nh.y,nf.x),lerp(nh.z,nh.w,nf.x),nf.y);
float filaments=0;
float glint=pow(saturate(dot(normalize(Normal),normalize(View))),10);
float3 white=lerp(Tint,float3(1,1,1),.8);

struct FractureStroke {float distanceTo(float2 p,float2 a,float2 b){float2 v=b-a;return length(p-a-v*saturate(dot(p-a,v)/dot(v,v)));}};
FractureStroke fs;
float2 hitCm=float2(-(p.x-.5)*140,p.y*200-100);
float trunk=1000,twigs=1000,extensions=1000;
trunk=min(trunk,fs.distanceTo(hitCm,float2(-64.0000,-29.0000),float2(-48.0000,-22.0000)));
trunk=min(trunk,fs.distanceTo(hitCm,float2(-48.0000,-22.0000),float2(-33.0000,-15.0000)));
trunk=min(trunk,fs.distanceTo(hitCm,float2(-33.0000,-15.0000),float2(-18.0000,-9.0000)));
trunk=min(trunk,fs.distanceTo(hitCm,float2(-18.0000,-9.0000),float2(-2.0000,-3.0000)));
trunk=min(trunk,fs.distanceTo(hitCm,float2(-2.0000,-3.0000),float2(12.0000,5.0000)));
trunk=min(trunk,fs.distanceTo(hitCm,float2(12.0000,5.0000),float2(28.0000,10.0000)));
trunk=min(trunk,fs.distanceTo(hitCm,float2(28.0000,10.0000),float2(43.0000,19.0000)));
trunk=min(trunk,fs.distanceTo(hitCm,float2(43.0000,19.0000),float2(62.0000,27.0000)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(-48.0000,-22.0000),float2(-47.9881,-41.5122)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(-47.9881,-41.5122),float2(-58.5329,-53.7167)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(-47.9881,-41.5122),float2(-63.2993,-51.8432)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(-63.2993,-51.8432),float2(-65.1892,-60.8432)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(-58.5329,-53.7167),float2(-56.8905,-65.7167)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(-48.0000,-22.0000),float2(-54.2846,-4.8674)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(-54.2846,-4.8674),float2(-48.5141,30.2209)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(-54.2846,-4.8674),float2(-42.4581,6.4254)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(-42.4581,6.4254),float2(-48.4438,15.4254)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(-48.5141,30.2209),float2(-58.1437,42.2209)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(-33.0000,-15.0000),float2(-38.9695,-34.5617)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(-38.9695,-34.5617),float2(-28.0868,-58.3644)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(-38.9695,-34.5617),float2(-29.1735,-44.6806)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(-29.1735,-44.6806),float2(-28.7154,-53.6806)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(-33.0000,-15.0000),float2(-33.0911,6.4509)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(-33.0911,6.4509),float2(-24.4899,35.5666)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(-33.0911,6.4509),float2(-49.1346,18.4423)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(-49.1346,18.4423),float2(-51.2673,27.4423)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(-18.0000,-9.0000),float2(-25.0018,-28.8890)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(-25.0018,-28.8890),float2(-11.3331,-60.1726)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(-25.0018,-28.8890),float2(-39.1138,-46.6288)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(-39.1138,-46.6288),float2(-35.0647,-55.6288)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(-11.3331,-60.1726),float2(-6.7366,-72.1726)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(-18.0000,-9.0000),float2(-21.2155,9.5423)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(-21.2155,9.5423),float2(-18.9948,40.3056)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(-21.2155,9.5423),float2(-36.1832,22.9945)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(-36.1832,22.9945),float2(-28.4994,31.9945)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(-18.9948,40.3056),float2(-24.6025,52.3056)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(-2.0000,-3.0000),float2(-7.4632,-18.6787)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(-7.4632,-18.6787),float2(-5.6374,-50.4058)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(-7.4632,-18.6787),float2(-23.9115,-31.1802)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(-23.9115,-31.1802),float2(-27.4704,-40.1802)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(-2.0000,-3.0000),float2(1.8905,17.6596)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(1.8905,17.6596),float2(-1.9161,42.9587)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(1.8905,17.6596),float2(-11.8766,35.5302)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(-11.8766,35.5302),float2(-4.7775,44.5302)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(12.0000,5.0000),float2(5.6328,-7.0795)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(5.6328,-7.0795),float2(2.8849,-31.3875)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(5.6328,-7.0795),float2(22.4469,-20.2153)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(22.4469,-20.2153),float2(24.9521,-29.2153)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(2.8849,-31.3875),float2(-7.5619,-43.3875)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(12.0000,5.0000),float2(13.8755,18.5190)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(13.8755,18.5190),float2(15.9338,53.8107)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(13.8755,18.5190),float2(2.3088,28.7961)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(2.3088,28.7961),float2(-0.4596,37.7961)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(15.9338,53.8107),float2(7.7230,65.8107)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(28.0000,10.0000),float2(29.3126,-11.6938)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(29.3126,-11.6938),float2(18.3270,-37.6049)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(29.3126,-11.6938),float2(18.8052,-22.5528)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(18.8052,-22.5528),float2(11.9806,-31.5528)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(28.0000,10.0000),float2(29.6420,24.0067)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(29.6420,24.0067),float2(33.7272,62.1996)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(29.6420,24.0067),float2(39.1583,40.4468)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(39.1583,40.4468),float2(38.7956,49.4468)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(43.0000,19.0000),float2(48.6853,-0.5373)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(48.6853,-0.5373),float2(53.0790,-11.7262)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(48.6853,-0.5373),float2(31.4279,-18.3404)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(31.4279,-18.3404),float2(36.9405,-27.3404)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(53.0790,-11.7262),float2(61.1547,-23.7262)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(43.0000,19.0000),float2(36.4005,37.9755)));
twigs=min(twigs,fs.distanceTo(hitCm,float2(36.4005,37.9755),float2(49.5527,61.2297)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(36.4005,37.9755),float2(26.7126,48.1853)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(26.7126,48.1853),float2(24.4910,57.1853)));
extensions=min(extensions,fs.distanceTo(hitCm,float2(49.5527,61.2297),float2(60.8791,73.2297)));

float stageThree=step(2.5,DamageStage);
float width=.46;
float sweep=step(hitCm.x,lerp(-68.,68.,saturate(HitAge/.08)));
float offCut=abs(hitCm.y-(hitCm.x*.44));
float branchReveal=1-smoothstep(HitAge*310.,HitAge*310.+4.,offCut);
float core=1-smoothstep(.46,.85,trunk);
float limbs=(1-smoothstep(.21,.50,twigs))*branchReveal;
float fine=(1-smoothstep(.08,.32,extensions))*branchReveal;
float branchGlow=max(core,max(limbs*.95,fine*.72))*sweep*step(.5,DamageStage);
float darkGap=(1-smoothstep(.08,.30,trunk))*step(.5,DamageStage);

"""
    if 'Cracks' in name:
        shader=common+"""
float energy=.5+.5*sin(p.x*67+p.y*91+sin(p.y*41)*3);
float bright=1.3+pow(energy,7)*3.5+Pulse*3;
return float4(lerp(Tint,white,.25+energy*.65)*bright,Opacity*Crack*.95*step(2.5,DamageStage));
"""
    elif 'Cut' in name:
        shader=common+"""
float value=.22+cloud*.65+filaments*.65+Pulse;
return float4(lerp(Tint,white,filaments*.6)*value,Opacity*Crack*(.18+glint*.4));
"""
    elif edge:
        shader=common+"""
float facet=.14+glint*.65+cloud*.45;
float highlights=pow(cloud,6);
return float4(Tint*facet+white*(highlights*3.2+filaments*.12+Pulse),Opacity*(.38+glint*.4));
"""
    else:
        shader=common+"""
float2 warped=p+float2(sin(p.y*37+p.x*11),sin(p.x*29-p.y*17))*.012;
float2 q=warped*float2(12,17),cell=floor(q),f=frac(q);
float d1=10,d2=10;
for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++){
 float2 g=float2(x,y),h=cell+g;
 float2 n=frac(sin(float2(dot(h,float2(127.1,311.7)),dot(h,float2(269.5,183.3))))*43758.5453);
 float d=length(g+n-f);if(d<d1){d2=d1;d1=d;}else d2=min(d2,d);
}
float veins=(1-smoothstep(.001,.012,d2-d1))*Crack*.28;
// Four upright glyphs: large Algiz above, Uruz pair at the shoulders, Berkano below.
float2 cm=float2(-(p.x-.5)*140,p.y*200-100);
float2 glyph=(cm-float2(0,60))/18;
int symbol=2;
float2 side=(cm-float2(cm.x<0?-40:40,24))/11;
float2 bottom=(cm-float2(0,-62))/13;
if(length(side)<length(glyph)){glyph=side;symbol=0;}
if(length(bottom)<length(glyph)){glyph=bottom;symbol=1;}
struct RuneStroke {
 float segmentDistance(float2 p,float2 a,float2 b){float2 v=b-a;return length(p-a-v*saturate(dot(p-a,v)/dot(v,v)));}
};
RuneStroke stroke;
float ink=10;

if(symbol==2){ // Algiz: stem and raised branches.
 ink=min(ink,stroke.segmentDistance(glyph,float2(0,-.55),float2(0,.55)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(0,.02),float2(-.37,.48)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(0,.02),float2(.37,.48)));
}else if(RuneSet<.5 && symbol==0){ // Uruz.
 ink=min(ink,stroke.segmentDistance(glyph,float2(-.32,-.55),float2(-.32,.55)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(-.32,.55),float2(.32,.22)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(.32,.22),float2(.32,-.55)));
}else if(RuneSet<.5){ // Berkano: two angular lobes on one stem.
 ink=min(ink,stroke.segmentDistance(glyph,float2(-.32,-.55),float2(-.32,.55)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(-.32,.55),float2(.32,.27)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(.32,.27),float2(-.32,0)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(-.32,0),float2(.32,-.27)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(.32,-.27),float2(-.32,-.55)));
}else if(symbol==0){ // Ansuz: stem and two descending branches.
 ink=min(ink,stroke.segmentDistance(glyph,float2(-.28,-.55),float2(-.28,.55)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(-.28,.55),float2(.34,.20)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(-.28,.06),float2(.34,-.29)));
}else{ // Kenaz: open angular torch.
 ink=min(ink,stroke.segmentDistance(glyph,float2(.3,.52),float2(-.3,0)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(-.3,0),float2(.3,-.52)));
}
float rune=(1-smoothstep(.025,.065,ink))*(1-step(1.,UV.x));
float details=rune*.95+veins*stageThree+branchGlow*2.8*(1-step(1.,UV.x));
float sparkle=pow(n0,70)*pow(cloud,8)*2;
return float4(Tint*(.28+cloud*.18+Pulse*.4)+white*(details+filaments*.075+sparkle),Opacity*(.17+cloud*.035+details*.22)*(1-darkGap*.65));
"""
    path=dest+'/'+name
    existing=unreal.load_asset(path)
    if existing:
        nodes=[n for n in unreal.ObjectIterator(unreal.MaterialExpressionCustom) if n.get_outer()==existing]
        assert len(nodes)==1
        nodes[0].set_editor_property('code',shader);edit.recompile_material(existing)
        assert unreal.EditorAssetLibrary.save_loaded_asset(existing,False)
        return existing
    m=tools.create_asset(name,dest,unreal.Material,unreal.MaterialFactoryNew())
    m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property('two_sided',True)
    m.set_editor_property('enable_responsive_aa',True)
    pins=[('UV',edit.create_material_expression(m,unreal.MaterialExpressionTextureCoordinate,-700,0),''),('Normal',edit.create_material_expression(m,unreal.MaterialExpressionVertexNormalWS,-900,0),''),('View',edit.create_material_expression(m,unreal.MaterialExpressionCameraVectorWS,-900,100),'')]
    for key,value in [('Crack',0),('Opacity',1),('Pulse',0),('RuneSet',1),('DamageStage',0),('HitAge',0)]:
        n=edit.create_material_expression(m,unreal.MaterialExpressionScalarParameter,-700,len(pins)*100)
        n.set_editor_property('parameter_name',key);n.set_editor_property('default_value',value);pins.append((key,n,''))
    n=edit.create_material_expression(m,unreal.MaterialExpressionVectorParameter,-700,450)
    n.set_editor_property('parameter_name','Tint');n.set_editor_property('default_value',unreal.LinearColor(.015,.24,1,1));pins.append(('Tint',n,'RGB'))
    c=edit.create_material_expression(m,unreal.MaterialExpressionCustom,-200,0)
    c.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    inputs=[]
    for key,_,_ in pins:
        p=unreal.CustomInput();p.set_editor_property('input_name',key);inputs.append(p)
    c.set_editor_property('inputs',inputs)
    c.set_editor_property('code',shader)
    for key,n,output in pins:assert edit.connect_material_expressions(n,output,c,key)
    for alpha,prop in [(False,unreal.MaterialProperty.MP_EMISSIVE_COLOR),(True,unreal.MaterialProperty.MP_OPACITY)]:
        mask=edit.create_material_expression(m,unreal.MaterialExpressionComponentMask,150,200 if alpha else 0)
        for key in ['r','g','b']:mask.set_editor_property(key,not alpha)
        mask.set_editor_property('a',alpha)
        assert edit.connect_material_expressions(c,'',mask,'');assert edit.connect_material_property(mask,'',prop)
    edit.recompile_material(m);assert unreal.EditorAssetLibrary.save_loaded_asset(m,False)
    return m

glass=material('M_SpectralArmorGlass');rim=material('M_SpectralArmorRim',True)
cut=material('M_SpectralArmorCut');cracks=material('M_SpectralArmorCracks')
source=root/'unreal/ArtSource/VFX/ArmorBreakSpiritGlassV8'
manifest=json.loads((source/'fragments.json').read_text())
tasks=[]
for name in [r['name'] for r in manifest['fragments']]+['SM_ArmorGlass_Rim']:
    o=unreal.FbxImportUI();o.automated_import_should_detect_type=False;o.import_as_skeletal=False;o.import_mesh=True;o.import_animations=False;o.import_materials=False;o.import_textures=False;o.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH
    o.static_mesh_import_data.combine_meshes=True;o.static_mesh_import_data.auto_generate_collision=False
    t=unreal.AssetImportTask();t.filename=str(source/(name+'.obj'));t.destination_path=dest;t.destination_name=name;t.automated=True;t.save=True;t.replace_existing=True;t.options=o;t.factory=unreal.FbxFactory();tasks.append(t)
if tasks:tools.import_asset_tasks(tasks)
for name in [r['name'] for r in manifest['fragments']]+['SM_ArmorGlass_Rim']:
    mesh=unreal.load_asset(dest+'/'+name);assert isinstance(mesh,unreal.StaticMesh),name
    labels=[str(slot.get_editor_property('imported_material_slot_name')) for slot in mesh.get_editor_property('static_materials')]
    if not name.endswith('Rim'):assert all(any(key in label for label in labels) for key in ['Glass','CutEdge','Crack']),(name,labels)
    for slot_index,slot in enumerate(mesh.get_editor_property('static_materials')):
        label=str(slot.get_editor_property('imported_material_slot_name'))
        selected=cut if 'CutEdge' in label else cracks if 'Crack' in label else rim if 'Rim' in label or name.endswith('Rim') else glass
        mesh.set_material(slot_index,selected)
    assert unreal.EditorAssetLibrary.save_loaded_asset(mesh,False)
    assert 2.49<=mesh.get_bounds().box_extent.x<=22,(name,'Unexpected import axes',mesh.get_bounds())
for variant,tint,rune_set in [('Blue',unreal.LinearColor(.015,.24,1,1),1.)]:
    for parent in [glass,rim,cut,cracks]:
        name='MI_'+variant+'_'+parent.get_name()[2:]
        instance=unreal.load_asset(dest+'/'+name) or tools.create_asset(name,dest,unreal.MaterialInstanceConstant,unreal.MaterialInstanceConstantFactoryNew())
        edit.set_material_instance_parent(instance,parent)
        edit.set_material_instance_vector_parameter_value(instance,'Tint',tint)
        edit.set_material_instance_scalar_parameter_value(instance,'RuneSet',rune_set)
        assert unreal.EditorAssetLibrary.save_loaded_asset(instance,False)
unreal.log('[ArmorBreakDraft] '+str(len(manifest['fragments']))+' thick jagged glass fragments, materials and perimeter saved; no gameplay binding.')
unreal.SystemLibrary.quit_editor()
