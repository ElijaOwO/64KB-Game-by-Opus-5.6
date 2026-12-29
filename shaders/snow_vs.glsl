out vec2 q;out vec3 c;
void main(){                                 // Meeresschnee: Teilchen, die um die Kamera umlaufen
  vec3 h=hash3(float(gl_InstanceID)*.7131),f=vec3(44.);
  vec3 p=h*f+vec3(sin(cam.w*.2+h.y*6.)*.8,-cam.w*(.1+h.x*.25),cos(cam.w*.17+h.x*6.)*.8);
  p=cam.xyz+mod(p-cam.xyz+f*.5,f)-f*.5;
  float D=distance(p,cam.xyz);q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
  vec3 l=p-sub.xyz;float d=length(l),s=smoothstep(subD.w,subD.w+.15,dot(l,subD.xyz)/d)*sub.w*.2/(d*d+4.);
  if(s>0.){vec4 k=SP*vec4(p,1.);s*=textureLod(S0,k.xyz/k.w,0.);}
  c=(fog.rgb*.9+s*.55*vec3(1.,.95,.85)*exp(-ext.rgb*d))*exp(-ext.rgb*D)*smoothstep(22.,12.,D)*smoothstep(.6,2.,D);
  for(int i=0;i<int(min(mis2.x,20.));i++){float e=distance(p,Lt[i*2].xyz);c+=Lt[i*2+1].rgb*max(1.-e/Lt[i*2].w,0.)/(e*e+3.)*.25;}
  c+=(glowC.rgb+fog.rgb)*glowC.w*step(.955,h.y)*pow(.5+.5*sin(cam.w*(.6+h.x)+h.z*40.),2.)*3.*exp(-ext.rgb*D)*smoothstep(22.,8.,D);  // Leuchtplankton
  vec4 v=VP*vec4(p,1.);float z=max((.012+.022*h.z*h.z)*(1.+step(.985,h.x)*2.+step(.955,h.y)*glowC.w*1.6),v.w*res.w*.8);
  v.xy+=q*z*vec2(res.y/res.x,1.)*1.3;gl_Position=v;c*=.8;
}
