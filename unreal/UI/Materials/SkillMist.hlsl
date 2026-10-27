// Procedural UI-only background; no textures, particles, scene captures or CPU animation.
struct CelestMistNoise
{
    float Hash(float2 p) { return frac(sin(dot(p,float2(127.1,311.7)))*43758.5453); }
    float Noise(float2 p)
    {
        float2 i=floor(p),f=frac(p); f=f*f*(3.0-2.0*f);
        return lerp(lerp(Hash(i),Hash(i+float2(1,0)),f.x),lerp(Hash(i+float2(0,1)),Hash(i+1.0),f.x),f.y);
    }
    float Cloud(float2 p)
    {
        return Noise(p)*0.57+Noise(p*2.03+17.1)*0.29+Noise(p*4.07-9.2)*0.14;
    }
};
CelestMistNoise n;
// Shared pixel coordinates keep all three clipped skill viewports seamless.
float2 p=(UV*Viewport.xy+Viewport.zw)/900.0;
float t=Clock*0.018;
float2 warp=float2(n.Noise(p*1.3+float2(t,-t*.3)),n.Noise(p*1.5+float2(-t*.4,t*.6)+8.7));
float cloud=n.Cloud(p*2.25+warp*1.7+float2(t*.35,-t*.55));
float ribbon=n.Noise(p*float2(2.3,4.2)+warp*2.6+float2(-t*.3,t*.4));
float folds=pow(saturate(1.0-abs(ribbon-.49)*3.3),3.0);
float haze=smoothstep(.28,.76,cloud);
float3 color=float3(.0016,.0028,.0060)+haze*float3(.003,.009,.027)+folds*haze*float3(.002,.009,.019);
// Sparse, soft motes fade in and out; no sharp flashes or large bright particles.
float2 grid=p*7.0+float2(0.0,-Clock*.006);
float2 cell=floor(grid),local=frac(grid);
float seed=n.Hash(cell+41.3);
float2 centre=.22+.56*float2(n.Hash(cell+7.1),n.Hash(cell+24.8));
float distanceToMote=length(local-centre);
float pulse=pow(saturate(sin(Clock*.32+seed*43.0)),5.0);
float mote=exp(-distanceToMote*distanceToMote*1800.0)*step(.88,seed)*pulse;
color+=mote*lerp(float3(.025,.075,.095),float3(.055,.025,.085),n.Hash(cell+9.6));
return color;
