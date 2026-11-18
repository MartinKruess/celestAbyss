"""Saturated preview transition; preserve the approved five- and 25-feed colours."""
import colorsys, math

BLUE=(.025,.27,.62)
GREEN=(.12,.38,.014)
TRANSMISSION_BLUE=(.72,.86,.98)
TRANSMISSION_GREEN=(.42,.79,.13)

def lerp(a,b,t):return tuple(x+(y-x)*t for x,y in zip(a,b))
def window(q):
    def smooth(a,b,x):
        x=max(0.,min(1.,(x-a)/(b-a)));return x*x*(3.-2.*x)
    return smooth(0.,.20,q)*(1.-smooth(.75,1.,q))

def colour(progress,transmission=False,chroma=1.,tint=BLUE):
    progress=max(0.,min(1.,progress))
    start=TRANSMISSION_BLUE if transmission else tint
    end=TRANSMISSION_GREEN if transmission else GREEN
    old=lerp(start,end,progress)
    if progress<=.15 or progress>=1. or chroma<=0:return old
    q=(progress-.15)/.85
    a=colorsys.rgb_to_hsv(*lerp(start,end,.15));b=colorsys.rgb_to_hsv(*end)
    delta=(b[0]-a[0]+.5)%1.-.5
    h=(a[0]+delta*q)%1.
    s=a[1]+(b[1]-a[1])*q
    if transmission:s=min(.96,s+.12*math.sin(math.pi*q))
    v=max(old) if transmission else max(old)*.65+(a[2]+(b[2]-a[2])*q)*.35
    return lerp(old,colorsys.hsv_to_rgb(h,s,v),window(q)*max(0.,min(1.,chroma)))

def shader(transmission=False):
    start='float3(.72,.86,.98)' if transmission else 'Tint'
    end='float3(.42,.79,.13)' if transmission else 'float3(.12,.38,.014)'
    value='float v=max(old.r,max(old.g,old.b));' if transmission else 'float v=lerp(max(old.r,max(old.g,old.b)),lerp(hsv[0].z,hsv[1].z,q),.35);'
    saturation='s=min(.96,s+.12*sin(3.14159265359*q));' if transmission else ''
    return r'''
float p=saturate(Progress);
float3 start=START,finish=FINISH;
float3 old=lerp(start,finish,p);
if(p<=.15 || p>=1. || Chroma<=0.)return old;
float q=saturate((p-.15)/.85);
float3 stops[2]={lerp(start,finish,.15),finish};
float3 hsv[2];
[unroll]for(int i=0;i<2;i++)
{
    float3 c=stops[i];float4 k=float4(0.,-1./3.,2./3.,-1.);
    float4 a=lerp(float4(c.bg,k.wz),float4(c.gb,k.xy),step(c.b,c.g));
    float4 b=lerp(float4(a.xyw,c.r),float4(c.r,a.yzx),step(a.x,c.r));
    float d=b.x-min(b.w,b.y);
    hsv[i]=float3(abs(b.z+(b.w-b.y)/(6.*d+1e-10)),d/(b.x+1e-10),b.x);
}
float delta=frac(hsv[1].x-hsv[0].x+.5)-.5;
float h=frac(hsv[0].x+delta*q);
float s=lerp(hsv[0].y,hsv[1].y,q);
SATURATION
VALUE
float3 rgb=v*lerp(float3(1.,1.,1.),saturate(abs(frac(h+float3(0.,2./3.,1./3.))*6.-3.)-1.),s);
float weight=smoothstep(0.,.20,q)*(1.-smoothstep(.75,1.,q))*saturate(Chroma);
return lerp(old,rgb,weight);
'''.replace('START',start).replace('FINISH',end).replace('SATURATION',saturation).replace('VALUE',value)

BODY_CODE=shader()
TRANSMISSION_CODE=shader(True)

def audit():
    import json
    from pathlib import Path
    stages=[]
    for feeds in range(5,26):
        p=.15+.85*(feeds-5)/20
        old,new=colour(p,chroma=0),colour(p)
        old_t,new_t=colour(p,True,chroma=0),colour(p,True)
        if feeds in [5,25]:assert old==new and old_t==new_t
        if 8<=feeds<=20:
            assert colorsys.rgb_to_hsv(*new)[1]>colorsys.rgb_to_hsv(*old)[1]
            assert colorsys.rgb_to_hsv(*new_t)[1]>colorsys.rgb_to_hsv(*old_t)[1]
        stages.append({'feeds':feeds,'old':old,'new':new,'oldSaturation':colorsys.rgb_to_hsv(*old)[1],'newSaturation':colorsys.rgb_to_hsv(*new)[1]})
    for index in range(1001):
        for transmission in [False,True]:
            assert all(math.isfinite(v) and 0<=v<=1 for v in colour(index/1000,transmission))
    report={'endpointsPreserved':True,'saturationImprovedFeeds8Through20':True,'finiteRangeSamples':2002,'stages':stages}
    out=Path(__file__).resolve().parents[1]/'output/slime-poison-colour'
    out.mkdir(parents=True,exist_ok=True)
    (out/'numeric-checks.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    return report

if __name__=='__main__':
    audit()
    print('Colour endpoints, intermediate saturation and 2002 finite-range samples verified.')
