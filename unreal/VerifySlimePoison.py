"""Fresh rendering check of the frozen production poison materials; never saves the review map."""
import json
from pathlib import Path
import unreal as u

ROOT = Path(__file__).resolve().parents[1]
DEST = '/Game/Creatures/Slimes/Poison/'
E = u.MaterialEditingLibrary
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
assert levels.load_level('/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev')
registry = u.AssetRegistryHelpers.get_asset_registry()
options = u.AssetRegistryDependencyOptions(include_hard_package_references=True,
                                         include_soft_package_references=True)
report = {'freshRenderingEditor': True, 'materials': []}
for name in ['M_Slime_Poison', 'M_Poison_Pigments', 'M_Poison_Air', 'MI_Slime_Poison']:
    material = u.load_asset(DEST + name)
    assert material
    dependencies = [str(p) for p in registry.get_dependencies(DEST + name, options)]
    assert not any('/Lookdev/' in p for p in dependencies), dependencies
    if isinstance(material, u.Material):
        expressions = list(E.get_material_expressions(material))
        if name == 'M_Slime_Poison':
            assert sum(isinstance(e, u.MaterialExpressionThinTranslucentMaterialOutput) for e in expressions) == 1
        E.recompile_material(material)
        statistics = E.get_statistics(material)
        assert statistics.num_vertex_shader_instructions > 0 and statistics.num_pixel_shader_instructions > 0
        stats = str(statistics)
    else:
        assert material.get_editor_property('parent').get_path_name().startswith(DEST)
        stats = None
    report['materials'].append({'name': name, 'dependencies': dependencies, 'stats': stats})

(ROOT / 'output/slime-lookdev/runtime-verification.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
u.log('SLIME_POISON_PRODUCTION_VERIFIED')
u.SystemLibrary.quit_editor()
