"""Shared mannequin pose math and contact solver for gesture authoring."""
import copy, math
import unreal

def add(a,b): return tuple(x+y for x,y in zip(a,b))
def sub(a,b): return tuple(x-y for x,y in zip(a,b))
def mul(a,s): return tuple(x*s for x in a)
def dot(a,b): return sum(x*y for x,y in zip(a,b))
def cross(a,b): return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def length(a): return math.sqrt(dot(a,a))
def unit(a): return mul(a,1./max(1e-10,length(a)))
def qmul(a,b):
    return (*add(add(mul(b[:3],a[3]),mul(a[:3],b[3])),cross(a[:3],b[:3])),a[3]*b[3]-dot(a[:3],b[:3]))
def inv(q): return (-q[0],-q[1],-q[2],q[3])
def rotate(q,v): return qmul(qmul(q,(*v,0)),inv(q))[:3]
def axisq(axis,angle): return (*mul(unit(axis),math.sin(angle/2)),math.cos(angle/2))
def between(a,b):
    a,b=unit(a),unit(b)
    d=max(-1.,min(1.,dot(a,b)))
    if d < -.999999:
        pole=cross(a,(0,0,1))
        if length(pole)<.001: pole=cross(a,(0,1,0))
        return axisq(pole,math.pi)
    return unit((*cross(a,b),1.+d))
def slerp(a,b,t):
    d=dot(a,b)
    if d<0: b=mul(b,-1);d=-d
    if d>.9995: return unit(add(mul(a,1-t),mul(b,t)))
    angle=math.acos(max(-1,min(1,d)))
    return add(mul(a,math.sin((1-t)*angle)/math.sin(angle)),mul(b,math.sin(t*angle)/math.sin(angle)))

if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world():
    raise RuntimeError('Stop PIE before authoring the wind draft.')
idle=unreal.load_asset('/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle')
if not idle: raise RuntimeError('The existing unarmed idle is missing.')
sample=unreal.AnimPoseExtensions.get_anim_pose_at_time(idle,0.,unreal.AnimPoseEvaluationOptions())
names=[str(n) for n in unreal.AnimPoseExtensions.get_bone_names(sample)]
mesh=unreal.new_object(unreal.SkeletalMeshComponent)
mesh.set_skeletal_mesh_asset(unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple'))
parents={n:str(mesh.get_parent_bone(n)) for n in names}
def packed(t): return {'p':tuple(t.translation.to_tuple()),'q':tuple(t.rotation.to_tuple()),'s':tuple(t.scale3d.to_tuple())}
base={n:packed(unreal.AnimPoseExtensions.get_bone_pose(sample,n,unreal.AnimPoseSpaces.LOCAL)) for n in names}
reference={n:packed(unreal.AnimPoseExtensions.get_ref_bone_pose(sample,n,unreal.AnimPoseSpaces.LOCAL)) for n in names}
def components(pose):
    result={}
    def visit(n):
        if n in result: return result[n]
        t=pose[n];parent=parents[n]
        if parent not in pose: result[n]={'p':t['p'],'q':t['q']}
        else:
            p=visit(parent)
            result[n]={'p':add(p['p'],rotate(p['q'],t['p'])),'q':unit(qmul(p['q'],t['q']))}
        return result[n]
    for name in names: visit(name)
    return result
def turn(pose,bone,delta):
    c=components(pose);parent=parents[bone]
    world=unit(qmul(delta,c[bone]['q']))
    pose[bone]['q']=unit(qmul(inv(c[parent]['q']),world)) if parent in c else world

rest=components(base)
right=unit(mul(sub(rest['upperarm_r']['p'],rest['upperarm_l']['p']),1))
right=unit((right[0],right[1],0))
up=(0,0,1);forward=unit(cross(right,up))
center=mul(add(rest['upperarm_r']['p'],rest['upperarm_l']['p']),.5)
def solve_leg(pose,suffix,goal,pole_direction=None):
    upper,lower,foot=['%s_%s'%(b,suffix) for b in ('thigh','calf','foot')]
    c=components(pose);hip=c[upper]['p'];knee=c[lower]['p'];ankle=c[foot]['p']
    a,b=length(sub(knee,hip)),length(sub(ankle,knee))
    direction=unit(sub(goal,hip));distance=length(sub(goal,hip))
    if distance>a+b-.05: raise RuntimeError('Foot target exceeds leg reach: '+suffix)
    pole=pole_direction if pole_direction is not None else add(forward,mul(right,.12 if suffix=='r' else -.12))
    pole=unit(sub(pole,mul(direction,dot(pole,direction))))
    along=(a*a+distance*distance-b*b)/(2*distance)
    target_knee=add(add(hip,mul(direction,along)),mul(pole,math.sqrt(max(0,a*a-along*along))))
    turn(pose,upper,between(sub(knee,hip),sub(target_knee,hip)))
    c=components(pose)
    turn(pose,lower,between(sub(c[foot]['p'],c[lower]['p']),sub(goal,c[lower]['p'])))
    c=components(pose)
    pose[foot]['q']=unit(qmul(inv(c[parents[foot]]['q']),rest[foot]['q']))

