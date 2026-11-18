"""Read back density wiring in a fresh renderer; do not save any asset."""
from pathlib import Path
import json,runpy,math
import unreal as u
ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/'output/slime-density'
settings=runpy.run_path(str(ROOT/'unreal/SlimeDensity.py'))
colour=runpy.run_path(str(ROOT/'unreal/SlimePoisonColor.py'))
face=runpy.run_path(str(ROOT/'unreal/SlimeFace.py'))['FACE_CODE']
E=u.MaterialEditingLibrary
assert u.SystemLibrary.get_console_variable_int_value('r.Substrate')==1
report={'freshRenderingEditor':True,'materials':[]}
for path in ['/Game/Creatures/Slimes/Pets/M_Pet_Poison','/Game/Creatures/Slimes/Lookdev/M_Slime_Lookdev','/Game/Creatures/Slimes/Lookdev/Faces/M_Face_Poison']:
    material=u.load_asset(path);expressions=list(E.get_material_expressions(material))
    customs=[n for n in expressions if isinstance(n,u.MaterialExpressionCustom)]
    assert sum(str(n.get_editor_property('code')) in [colour['BODY_CODE'],colour['TRANSMISSION_CODE']] for n in customs)==2
    if 'M_Slime_Lookdev' not in path:assert any(str(n.get_editor_property('code'))==face for n in customs)
    density=next(n for n in customs if str(n.get_editor_property('description'))=='Slime optical density')
    coverage=next(n for n in customs if str(n.get_editor_property('description'))=='Slime colour coverage')
    assert str(density.get_editor_property('code'))==settings['TRANSMITTANCE_CODE']
    assert str(coverage.get_editor_property('code'))==settings['COVERAGE_CODE']
    for key,value in [('BodyDensity',settings['DENSITY']),('ColourCoverageBoost',settings['COVERAGE_BOOST'])]:
        parameter=next(n for n in expressions if isinstance(n,u.MaterialExpressionScalarParameter) and str(n.get_editor_property('parameter_name'))==key)
        assert abs(parameter.get_editor_property('default_value')-value)<1e-5
        assert parameter in E.get_inputs_for_material_expression(material,density if key=='BodyDensity' else coverage)
    thin=next(n for n in expressions if isinstance(n,u.MaterialExpressionThinTranslucentMaterialOutput))
    assert set(E.get_inputs_for_material_expression(material,thin))=={density,coverage}
    assert E.get_material_property_input_node(material,u.MaterialProperty.MP_OPACITY)==coverage
    E.recompile_material(material);stats=E.get_statistics(material)
    assert stats.num_pixel_shader_instructions>0 and stats.num_vertex_shader_instructions>0
    report['materials'].append({'asset':path,'statistics':str(stats)})
samples=[]
for feeds in range(5,26):
    p=.15+.85*(feeds-5)/20;t=colour['colour'](p,True)
    for rim in [0.,.5,1.]:
        thickness=settings['DENSITY']*(1-rim)+(1+.45*(settings['DENSITY']-1))*rim
        new=[v**thickness for v in t]
        assert all(math.isfinite(v) and 0<v<=old for v,old in zip(new,t))
    samples.append({'feeds':feeds,'bodyColourUnchanged':colour['colour'](p),'transmissionBefore':t,'transmissionCentreAfter':[v**settings['DENSITY'] for v in t]})
report.update(hueAndFaceCodeUnchanged=True,samples=samples,bodyDensity=settings['DENSITY'],coverageBoost=settings['COVERAGE_BOOST'],centreCoverage=.5+.5*settings['COVERAGE_BOOST'],rimCoverage=.86+.14*settings['COVERAGE_BOOST'])
(OUT/'verification.json').write_text(json.dumps(report,indent=2));u.SystemLibrary.quit_editor()
