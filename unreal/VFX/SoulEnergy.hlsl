// Shared procedural soul surface: soft wisps and a separately selectable seal.
struct SoulNoise {
 float segment(float2 p,float2 a,float2 b) {
  float2 ab=b-a;return length(p-a-ab*saturate(dot(p-a,ab)/dot(ab,ab)));
 }
 float hash(float2 p) { return frac(sin(dot(p,float2(127.1,311.7)))*43758.5453); }
 float noise(float2 p) {
  float2 i=floor(p),f=frac(p); f=f*f*(3-2*f);
  return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),lerp(hash(i+float2(0,1)),hash(i+1),f.x),f.y);
 }
}; SoulNoise n;
float2 p=float2((UV.x-.5)*2,1-UV.y);
float t=Clock*FlowSpeed+Seed;
float envelope=smoothstep(0,.12,p.y)*(1-smoothstep(.65,1,p.y));
float width=lerp(.29,.035,smoothstep(.25,1,p.y));
float center=.13*sin(p.y*8-t*1.2)+.055*sin(p.y*17-t*.7);
float mist=exp(-pow((p.x-center)/(width+.07),2)*2)*envelope;
float strands=0;
for(int i=0;i<9;i++) {
 float fi=(float)i;
 float path=center+sin(p.y*(9+fi*.73)-t*(.7+fi*.045)+fi*2.399)*width;
 float thin=lerp(.007,.018,n.hash(float2(fi,5)));
 float filament=exp(-pow((p.x-path)/thin,2));
 float breakup=.35+.65*n.noise(float2(p.y*17-t*1.8,fi*7));
 strands+=filament*breakup*envelope*(.45+.55*sin(p.y*4+fi)*sin(p.y*4+fi));
}
float core=exp(-dot(float2(p.x-center,(p.y-.27)*1.7),float2(p.x-center,(p.y-.27)*1.7))*110);
float body=mist*(.10+.23*n.noise(float2(p.x*12,p.y*10-t)))+strands*.58+core*.7;
float2 q=float2(p.x,(p.y-.5)*2);
// Match the front-facing Unreal effect plane's horizontal UV orientation.
q.x=-q.x;
float r=length(q),a=atan2(q.y,q.x);
// A restrained travelling shimmer on the outer ring; glyphs remain stable.
float shimmer=.88+.12*sin(a*5-Clock*1.4)+.04*sin(a*13+Clock*2.1);
float ring=exp(-pow((r-.68)/.009,2))*.7*shimmer+exp(-pow((r-.50)/.006,2))*.45;
// Expanded by BuildSoulEnergy.py, preserving the individual reference symbols.
__SOUL_GLYPHS__
// Concave curved flares, with a particularly long downward point.
float diamond=0;
for(int k=0;k<4;k++) {
 float angle=k*1.57079633;
 float2 radial=float2(cos(angle),sin(angle));
 float2 tangent=float2(-radial.y,radial.x);
 float2 v=float2(dot(q,radial)-.68,dot(q,tangent));
 float outerLength=k==3?.30:(k==1?.24:.27);
 float innerLength=k==3?.20:(k==1?.22:.18);
 float radialLength=v.x>0?outerLength:innerLength;
 float contour=pow(abs(v.x)/radialLength,.54)+pow(abs(v.y)/.105,.54);
 float edge=abs(contour-1);
 float flare=(1-smoothstep(.015,.10,edge))+.14*(1-smoothstep(.9,1,contour));
 diamond=max(diamond,flare);
}
float seal=ring+marks*.75+diamond;
float mask=lerp(body,seal,saturate(Marker));
float hot=lerp(saturate(core*.9+strands*.2),.15,saturate(Marker));
float3 color=lerp(Tint,CoreTint,hot);
return float4(color*Brightness*(.65+hot*.6),saturate(mask*Opacity));
