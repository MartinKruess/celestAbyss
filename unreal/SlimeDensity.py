"""Poison optical density; hue progression, faces and embedded geometry stay intact."""
DENSITY=2.2
COVERAGE_BOOST=.80
TRANSMITTANCE_CODE=r'''
// A thicker optical path in the middle retains more of the slime's own colour.
float thickness=lerp(max(1.,Density),1.+.45*(max(1.,Density)-1.),saturate(Rim));
return pow(max(saturate(Transmission),.0001),thickness);
'''
COVERAGE_CODE='return saturate(Coverage+(1.-Coverage)*saturate(Boost));'

def apply(material):
    import unreal as u
    E=u.MaterialEditingLibrary
    def node(kind,**props):
        n=E.create_material_expression(material,getattr(u,'MaterialExpression'+kind))
        for k,v in props.items():n.set_editor_property(k,v)
        return n
    def wire(a,b,pin):assert E.connect_material_expressions(a,'',b,pin)
    def custom(description,code,names):
        n=node('Custom',description=description,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3 if names[0]=='Transmission' else u.CustomMaterialOutputType.CMOT_FLOAT1)
        entries=[]
        for name in names:
            e=u.CustomInput();e.set_editor_property('input_name',name);entries.append(e)
        n.set_editor_property('inputs',entries);n.set_editor_property('code',code)
        return n
    expressions=list(E.get_material_expressions(material))
    if any(isinstance(n,u.MaterialExpressionCustom) and str(n.get_editor_property('description'))=='Slime optical density' for n in expressions):
        for n in expressions:
            if isinstance(n,u.MaterialExpressionScalarParameter):
                name=str(n.get_editor_property('parameter_name'))
                if name=='BodyDensity':n.set_editor_property('default_value',DENSITY)
                if name=='ColourCoverageBoost':n.set_editor_property('default_value',COVERAGE_BOOST)
            if isinstance(n,u.MaterialExpressionCustom):
                description=str(n.get_editor_property('description'))
                if description=='Slime optical density':n.set_editor_property('code',TRANSMITTANCE_CODE)
                if description=='Slime colour coverage':n.set_editor_property('code',COVERAGE_CODE)
        E.recompile_material(material)
        return
    thin=next(n for n in expressions if isinstance(n,u.MaterialExpressionThinTranslucentMaterialOutput))
    old=list(E.get_inputs_for_material_expression(material,thin));assert len(old)==2
    # The thin output's first input is transmittance; second is surface coverage.
    names=list(E.get_material_expression_input_names(thin))
    density=custom('Slime optical density',TRANSMITTANCE_CODE,['Transmission','Density','Rim'])
    coverage=custom('Slime colour coverage',COVERAGE_CODE,['Coverage','Boost'])
    rim=node('Fresnel',exponent=3.,base_reflect_fraction=0.)
    wire(old[0],density,'Transmission');wire(rim,density,'Rim')
    wire(node('ScalarParameter',parameter_name='BodyDensity',default_value=DENSITY),density,'Density')
    wire(old[1],coverage,'Coverage')
    wire(node('ScalarParameter',parameter_name='ColourCoverageBoost',default_value=COVERAGE_BOOST),coverage,'Boost')
    wire(density,thin,str(names[0]));wire(coverage,thin,str(names[1]))
    assert E.connect_material_property(coverage,'',u.MaterialProperty.MP_OPACITY)
    E.recompile_material(material)
