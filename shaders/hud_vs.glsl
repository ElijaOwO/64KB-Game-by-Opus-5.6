layout(std430,binding=1) readonly buffer Insts{vec4 I[];};
layout(location=0) uniform int base;
out vec2 q,tc;flat out vec4 hc,hp;flat out vec2 hs;
void main(){                                 // x,y,w,h | uv | Farbe | Typ, Parameter
  int k=(base+gl_InstanceID)*4;vec4 a=I[k],t=I[k+1];hc=I[k+2];hp=I[k+3];
  vec2 u=vec2(gl_VertexID&1,gl_VertexID>>1);q=u*2.-1.;tc=mix(t.xy,t.zw,u);hs=a.zw;
  vec2 p=a.xy+u*a.zw;gl_Position=vec4(p.x*2.-1.,1.-p.y*2.,0,1);
  hs.x*=mis2.w;                              // Seitenverhaeltnis
}
