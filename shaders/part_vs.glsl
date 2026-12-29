layout(std430,binding=1) readonly buffer Insts{vec4 I[];};
layout(location=0) uniform int base;
out vec2 q;flat out vec4 pc;out vec3 wp;flat out float ty,sz;
void main(){
  int k=(base+gl_InstanceID)*2;vec4 a=I[k];pc=I[k+1];
  q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
  vec3 r=normalize(vec3(VP[0][0],VP[1][0],VP[2][0])),u=normalize(vec3(VP[0][1],VP[1][1],VP[2][1]));
  ty=floor(pc.w);pc.w=fract(pc.w)*1.001;sz=a.w;
  if(ty==3.){r=vec3(1,0,0);u=vec3(0,0,1);}   // liegende Scheibe (Siegel)
  wp=a.xyz+(r*q.x+u*q.y)*a.w;gl_Position=VP*vec4(wp,1.);
}
