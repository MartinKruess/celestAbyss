"""Replace the ground waves in the current Henker review with dissipating wisps."""
from pathlib import Path
import random
import runpy

# Reuse the review's sequence lookup, material builder and key writer.
source = Path(__file__).with_name("ReviseExecutionerEnergyTransfer.py")
globals().update({name: value for name, value in runpy.run_path(str(source)).items()
                  if not name.startswith("__")})

mist = surface("M_Henker_Energienebel", """
float2 p = UV * 2 - 1;
float t = Clock * 2.1;
float curl = .18*sin(5*p.x + 3*p.y - t) + .08*sin(13*p.x - 5*p.y + 1.4*t);
float2 q = float2(p.x, p.y + curl);
float envelope = 1-smoothstep(.18, 1.0, length(q * float2(1, 1.45)));
float billow = .56 + .22*sin(8*q.x + 4*q.y - t) + .13*sin(17*q.x - 10*q.y + t);
float erosion = smoothstep(.25, .72, billow);
float edges = (1-smoothstep(.68, 1., abs(p.x))) * (1-smoothstep(.67, 1., abs(p.y)));
return float3(1.16, .04, .065) * envelope * edges * erosion;
""", u.BlendMode.BLEND_ADDITIVE)

groups = {"Energieabfluss": [], "Aufsteigender Schleier": []}
for binding in sequence.get_bindings():
    for group, entries in groups.items():
        if binding.get_name().startswith("234 VFX " + group):
            bound = seq.get_bound_objects(sequence.get_binding_id(binding))
            section = binding.get_tracks()[0].get_sections()[0]
            assert len(bound) == 1 and len(section.get_all_channels()) == 9, binding.get_name()
            entries.append((bound[0].static_mesh_component, section))
assert all(len(entries) == 9 for entries in groups.values()), groups.keys()

rng = random.Random(234)
for i, (ground, air) in enumerate(zip(*groups.values(), strict=True)):
    angle = math.tau*i/9 + rng.uniform(-.35,.35)
    dx, dy = math.cos(angle), math.sin(angle)
    reach = rng.uniform(13.,34.)
    lift = rng.uniform(9.,23.)
    width = rng.uniform(.11,.19)
    start = hit + rng.randrange(1,5)
    yaw = math.degrees(angle)
    flat = (0.,0.,yaw)
    low = (rng.uniform(5.,16.),rng.uniform(-8.,8.),yaw)
    high = (rng.uniform(30.,48.),low[1],yaw+12.)

    def position(distance, height):
        return (x+dx*distance,y+dy*distance,height)

    origin = position(3.,.7)
    edge = position(reach,1.)
    for (component, section), poses in (
        (ground, [(0,origin,flat,hidden),(start-1,origin,flat,hidden),
                  (start+3,position(reach*.49,.8),flat,(.27,width,1)),
                  (start+7,edge,flat,(.32,width*.83,1)),
                  (start+13,position(reach+3,.8),flat,hidden)]),
        (air, [(0,edge,low,hidden),(start+5,edge,low,hidden),
               (start+9,position(reach+1,4.),low,(.21,width*.76,1)),
               (start+14,position(reach+5,lift*.7),high,(.25,width*.7,1)),
               (start+22,position(reach+9,lift+6),high,hidden)]),
    ):
        component.set_material(0, mist)
        for channel in section.get_all_channels():
            for key in channel.get_keys():
                channel.remove_key(key)
        keys(section, poses)

seq.set_current_time(hit+10)
seq.force_update()
assert assets.save_loaded_asset(sequence, False)
assert u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level()
u.log("HENKER_GROUND_MIST_READY")
