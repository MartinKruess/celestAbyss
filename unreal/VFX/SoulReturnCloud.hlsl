// Broad breathing luminous head, diffuse trailing veils. Local +X is travel.
float2 p=(UV-.5)*2;
float t=Clock*.55+Seed*6.283;
float2 head=p-float2(.22,.035*sin(t*1.3));
float core=exp(-dot(head*float2(3.8,4.4),head*float2(3.8,4.4)));
float halo=exp(-dot(head*float2(2.,2.5),head*float2(2.,2.5)));
float veil=0;
for(int i=0;i<4;i++) {
 float fi=(float)i;
 float bend=.12*sin(p.x*4-t+fi*1.7);
 float center=(fi-1.5)*.095+bend;
 float width=.09+.025*sin(t+fi);
 float ribbon=exp(-pow((p.y-center)/width,2));
 float taper=smoothstep(-.95,-.3,p.x)*(1-smoothstep(-.15,.45,p.x));
 veil+=ribbon*taper*.10;
}
float fade=1-smoothstep(.72,1.,length(p));
float density=(core*.72+halo*.18+veil)*fade;
float3 color=lerp(Tint,CoreTint,core*.8);
return float4(color*Brightness,saturate(density*Opacity));
