in vec2 uv;
layout(location=0) uniform vec4 bp;          // Texelgroesse, Mip, Modus
out vec4 O;
void main(){
  vec3 c=vec3(0);float w=0.;
  for(int y=-1;y<2;y++)for(int x=-1;x<2;x++){
    float g=(2.-abs(float(x)))*(2.-abs(float(y)));vec3 t=textureLod(T0,uv+vec2(x,y)*bp.xy,bp.z).rgb;
    if(bp.w==1.)g/=1.+dot(t,vec3(.3));
    c+=t*g;w+=g;
  }
  O=vec4(c/w,1.);
}
