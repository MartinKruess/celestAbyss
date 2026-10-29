"""Read available editor component APIs without changing gameplay or assets."""
import json
from pathlib import Path
import unreal
report = {}
for cls in (unreal.Actor,unreal.InstancedStaticMeshComponent,unreal.StaticMeshComponent):
    report[cls.__name__] = {name: str(getattr(cls,name).__doc__) for name in
        ('add_component_by_class','add_instance_component','register_component','add_instances',
         'batch_update_instances_transforms','clear_instances','set_custom_data_value') if hasattr(cls,name)}
Path('D:/Projects/celestAbyss/tmp/self-buff-tools.json').write_text(json.dumps(report,indent=2))
unreal.log('[CelestSelfBuff] Component API inspection complete')
