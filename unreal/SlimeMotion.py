"""Visual-only slime motion. Local +X is the front; measurements are centimetres."""
import math


def smooth(value):
    value = max(0., min(1., value))
    return value*value*(3-2*value)


def pose(t):
    if t < 1.5:
        z = 1+.025*math.sin(t*math.tau*1.3)
        return (0,0,.25), (z**-.5,z**-.5,z)
    if t < 3.5:
        p = (t-1.5)/2
        if p < .18:
            z = 1-.24*math.sin(p/.18*math.pi/2)
            return (0,0,.25), (z**-.5,z**-.5,z)
        if p < .78:
            q = (p-.18)/.6
            z = 1+.16*math.sin(math.pi*q)
            return (0,0,.25+55*math.sin(math.pi*q)), (z**-.5,z**-.5,z)
        q = (p-.78)/.22
        z = 1-.25*math.sin(math.pi*q)*math.exp(-q)
        return (0,0,.25), (z**-.5,z**-.5,z)
    if t < 5.3:
        a = t-3.5
        if a < .20:  # Gather on the floor before launching.
            q = smooth(a/.20)
            z = 1-.22*q
            return (-7*q,0,.25), (z**-.5,z**-.5,z)
        if a < .74:  # Forward leap: a clear 90 cm parabola.
            q = (a-.20)/.54
            z=1+.18*math.sin(math.pi*q)-.22*(1-q)**3
            return (-7+112*q,0,.25+90*4*q*(1-q)+10*q), (z**-.5,z**-.5,z)
        if a < .91:  # Front contact dents locally; the body gives way briefly.
            q = (a-.74)/.17
            compression = math.sin(math.pi*q)
            return (105-6*smooth(q),0,10.25-5*compression), (1-.12*compression,1+.10*compression,1-.08*compression)
        if a < 1.54:  # Elastic rebound to the original position, on its own arc.
            q = (a-.91)/.63
            z = 1+.10*math.sin(math.pi*q)
            return (99*(1-q),0,.25+10*(1-q)+44*4*q*(1-q)), (z**-.5,z**-.5,z)
        q = (a-1.54)/.26
        z = 1-.22*math.sin(math.pi*q)*math.exp(-q)
        return (0,0,.25), (z**-.5,z**-.5,z)
    if t < 6.8:
        q = smooth((t-5.3)/1.5)
        return (0,0,.25), (1+.68*q,1+.60*q,1-.945*q)
    if t < 7.6:
        return (0,0,.25), (1.68,1.60,.055)
    q = smooth((t-7.6)/.4)
    return (0,0,.25), (1.68-.68*q,1.60-.60*q,.055+.945*q)


def dent(t):
    # The front contact peaks after reaching the end of the forward leap.
    a = t-3.5
    if a < .71 or a > 1.03:
        return 0.
    if a < .80:
        return smooth((a-.71)/.09)
    return 1-smooth((a-.80)/.23)


WOBBLE_CODE = '''
float h=saturate(P.z/76.0);
float anchor=smoothstep(0.0,0.16,h);
float3 wobble=Amplitude*anchor*float3(
sin(T*3.1+P.z*.055)+.3*sin(T*4.7+P.y*.045),
.7*sin(T*2.8+P.x*.045), .42*sin(T*4.2+P.x*.04+P.y*.035));
// Indent only the +X-facing middle, with soft falloff to the sides/top/base.
float front=smoothstep(8.0,40.0,P.x);
float patch=exp(-P.y*P.y/850.0-(P.z-35.0)*(P.z-35.0)/550.0);
float deformation=saturate(Dent)*front*patch;
return wobble+float3(-23.0*deformation,0,2.2*deformation);
'''
