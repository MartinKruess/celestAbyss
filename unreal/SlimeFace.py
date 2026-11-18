"""Surface-bound face study. Expressions: friendly, combat, happy, uncomfortable."""
FACE_CODE = r'''
float gate=saturate(Enabled)*smoothstep(18.,32.,P.x);
if(gate<.001)return float4(0,0,0,0);
float y=P.y,z=P.z,dy=abs(y)-17.;
float mode=floor(Expression+.5);
float eye=1.-smoothstep(.92,1.04,length(float2(dy/6.3,(z-39.)/9.2)));
if(mode==1.)eye*=1.-smoothstep(-.3,.3,z-(41.+.46*dy));
if(mode==3.)eye*=1.-smoothstep(-.3,.3,z-(41.-.32*dy));
float3 eyeColor=float3(.003,.009,.018);
float iris=1.-smoothstep(.85,1.02,length(float2(dy/4.8,(z-38.)/7.2)));
float3 irisColor=EyeTint*(.55+.65*saturate((44.-z)/13.));
eyeColor=lerp(eyeColor,irisColor,iris);
eyeColor=lerp(eyeColor,float3(.006,.012,.022),.62*smoothstep(38.,45.,z)*iris);
float shine=1.-smoothstep(1.2,1.8,length(float2(dy+1.5,z-43.)));
float smallShine=1.-smoothstep(.3,.65,length(float2(dy-2.,z-34.)));
eyeColor=lerp(eyeColor,float3(.82,.93,1.),saturate(shine+smallShine)*iris);
if(mode==2.)
{
    float arc=40.+3.8*(1.-saturate(dy*dy/46.));
    eye=(1.-smoothstep(.8,1.5,abs(z-arc)))*(1.-smoothstep(5.8,6.8,abs(dy)));
    eyeColor=float3(.004,.012,.025);
}
float mouth=0.;float3 mouthColor=float3(.004,.009,.020);
if(mode==2.)
{
    mouth=(1.-smoothstep(.9,1.04,length(float2(y/9.,(z-22.)/6.4))))*(1.-smoothstep(25.,25.6,z));
    mouthColor=lerp(mouthColor,float3(.15,.055,.085),1.-smoothstep(18.,21.,z));
}
else
{
    float curve=23.+3.*(y*y/81.);
    float width=9.;
    if(mode==1.){curve=26.-2.5*(y*y/64.);width=8.;}
    if(mode==3.){curve=24.+.85*sin(y*.85);width=7.5;}
    mouth=(1.-smoothstep(.55,1.1,abs(z-curve)))*(1.-smoothstep(width-.8,width+.3,abs(y)));
}
float alpha=saturate(eye+mouth)*gate;
return float4(lerp(mouthColor,eyeColor,eye),alpha);
'''
