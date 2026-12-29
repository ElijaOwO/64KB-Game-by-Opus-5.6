layout(vertices=3) out;
in vec3 wp[],nr[];out vec3 tw[],tn[];
float lod(vec3 a,vec3 b){return clamp(26./(distance((a+b)*.5,cam.xyz)*.55+.5),1.,14.);}
void main(){
  tw[gl_InvocationID]=wp[gl_InvocationID];tn[gl_InvocationID]=nr[gl_InvocationID];
  float a=lod(wp[1],wp[2]),b=lod(wp[2],wp[0]),c=lod(wp[0],wp[1]);
  gl_TessLevelOuter[0]=a;gl_TessLevelOuter[1]=b;gl_TessLevelOuter[2]=c;gl_TessLevelInner[0]=max(a,max(b,c));
}
