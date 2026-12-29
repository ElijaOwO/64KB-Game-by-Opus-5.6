#version 430 core
layout(std140,binding=0) uniform Frame{
  mat4 VP,iVP,pVP,cVP,SP,DP;       // Kamera (mit Jitter), Inverse, voriges Bild, aktuelles ohne Jitter, Scheinwerfer, Sonne
  vec4 cam,camF,res,sub,subD,son,fog,ext,sunC,rockA,rockB,sandC,mossC,glowC,misc,mis2,shk;                                // shk: Druckwelle (Bildmitte xy, Radius, Staerke)
  vec4 Lt[96];
};
layout(binding=0) uniform sampler2D T0;
layout(binding=1) uniform sampler2D T1;
layout(binding=2) uniform sampler2D T2;
layout(binding=3) uniform sampler2D T3;
layout(binding=4) uniform sampler2D T4;
layout(binding=5) uniform sampler3D N3;
layout(binding=6) uniform sampler3D D3;
layout(binding=9) uniform sampler3D G3;       // Lichtvolumen
layout(binding=7) uniform sampler2DShadow S0;
layout(binding=8) uniform sampler2DShadow S1;
float ign(vec2 p){return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715))));}
float jit(vec2 p){return ign(p+5.588238*mod(camF.w,64.));}
vec3 hash3(float n){return fract(sin(vec3(n,n+17.3,n+41.7)*vec3(12.9898,78.233,39.425))*vec3(43758.5453,22578.1459,19642.3490));}
vec3 wpos(vec2 uv,float z){vec4 h=iVP*vec4(uv*2.-1.,z*2.-1.,1.);return h.xyz/h.w;}
// Lichtmuster der Wasseroberflaeche entlang der Sonnenrichtung
float caust(vec3 p){
  vec2 q=(p.xz-p.y*vec2(.3,.18))*.021;
  float a=texture(N3,vec3(q,cam.w*.011)).a,b=texture(N3,vec3(q.yx*1.37+.3,.5-cam.w*.013)).a;
  return pow(clamp(a*b*1.9,0.,1.2),3.)*2.6;
}
// Relief des Gesteins: Bloecke, Grate, Risse, Koernung
float H(vec3 p){
  vec4 a=texture(N3,p*vec3(.043,.058,.043)),b=texture(N3,p*.16),c=texture(N3,p*.67);
  return a.r*.75+a.a*.55+b.a*.42-b.g*.22-.14*smoothstep(.1,.0,abs(a.b-.5+.1*b.b-.05))+c.a*.13;
}
float sandy(float ny,float h){return smoothstep(.62,.84,ny+(h-1.)*.3);}
