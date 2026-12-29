in vec2 uv;
out vec4 O;
void main(){
  vec3 wp=wpos(uv,texture(T0,uv).r),rd=wp-cam.xyz,c=vec3(0);float D=length(rd);rd/=D;D=min(D,120.);
  float j=jit(gl_FragCoord.xy);
  for(int i=0;i<36;i++){
    float u=(float(i)+j)/36.,t=D*u*u;vec3 p=cam.xyz+rd*t,T=exp(-ext.rgb*t)*D*u*2./36.;
    float dn=(.35+1.3*texture(N3,p*.03+vec3(cam.w*.003,-cam.w*.006,0)).r)*(1.+1.8*exp(-max(texture(D3,p*misc.yzw).r,0.)*.35)*texture(N3,p*.06+vec3(cam.w*.007,0,0)).a);  // Schwebstoffe am Grund
    c+=T*dn*texture(G3,p*misc.yzw).rgb*.013;
    vec3 l=p-sub.xyz;float d2=dot(l,l),d=sqrt(d2),ca=dot(l,subD.xyz)/d,s=smoothstep(subD.w-.02,subD.w+.2,ca);
    if(s>0.){vec4 q=SP*vec4(p,1.);s*=ext.w*sub.w*.0016/(d2+4.)*texture(S0,q.xyz/q.w);c+=T*dn*s*vec3(1.,.95,.85)*exp(-ext.rgb*d);}
    if(sunC.w>0.){
      vec4 q=DP*vec4(p,1.);float sh=any(greaterThan(abs(q.xy-.5),vec2(.49)))?1.:texture(S1,q.xyz);
      c+=T*dn*sunC.rgb*sh*(.015+caust(p)*1.9)*.0034*exp((p.y-200.)*.012);
    }
  }
  for(int i=0;i<int(mis2.x);i++){             // Punktlichter: Streuintegral analytisch
    vec4 a=Lt[i*2];vec3 o=a.xyz-cam.xyz;float b=dot(o,rd),h=sqrt(max(dot(o,o)-b*b,0.)+.4);
    float w=max(1.-h/a.w,0.);if(w<=0.)continue;
    c+=Lt[i*2+1].rgb*Lt[i*2+1].w*w*w*(atan((D-b)/h)+atan(b/h))/h*.008*exp(-ext.rgb*max(min(b,D),0.));
  }
  O=vec4(c,1.);
}
