in vec3 wp,nr,op;
in vec4 vc,va;
flat in vec4 ip,ic;
out vec4 O;
void main(){                                 // durchscheinendes Gewebe
  if(gl_FragCoord.z>texture(T1,gl_FragCoord.xy*res.zw).r)discard;
  vec3 v=wp-cam.xyz;float d=length(v);v/=d;
  float f=1.-abs(dot(normalize(nr),v)),a=vc.a;
  float w=atan(op.z,op.x),st=va.z<.02?pow(abs(cos(w*8.)),12.)*.7*smoothstep(.0,.8,length(op.xz))+.35*smoothstep(.5,.8,texture(N3,op*.6).a):0.;  // Radialkanaele im Schirm
  vec3 c=ic.rgb*(pow(f,2.)*1.1+.08+st*.45+.5*a*a*(1.-va.z)*smoothstep(.55,.8,texture(N3,op*.35).g))*a+ip.w*vec3(1.,.8,.5);
  O=vec4(c*1.5*exp(-ext.rgb*d*.6),.25*a*f)*smoothstep(1.5,6.,d);
}
