in vec2 q;flat in vec4 pc;in vec3 wp;flat in float ty,sz;
out vec4 O;
void main(){
  float r=length(q),D=distance(wp,cam.xyz),a=0.;if(r>1.)discard;
  vec3 c=pc.rgb;float s=distance(wpos(gl_FragCoord.xy*res.zw,texture(T1,gl_FragCoord.xy*res.zw).r),cam.xyz)-D;
  s=clamp(s/(sz*.5+.02),0.,1.);
  if(ty==0.)c*=pow(1.-r,2.)+pow(max(1.-r*2.2,0.),2.)*2.;                      // Glut
  else if(ty==1.||ty==6.){float n=texture(N3,wp*.12+vec3(0,-cam.w*.05,0)).r;a=pc.w*smoothstep(1.,.1,r+(n-.5)*.9);c*=a*(.5+n);
    if(ty==6.){vec3 l=wp-sub.xyz;float d=length(l);c*=sqrt(fog.rgb)*fog.w*2.+texture(G3,wp*misc.yzw).rgb*6.+smoothstep(subD.w,1.,dot(l,subD.xyz)/d)*sub.w*.045/(d*4.+20.)+sunC.rgb*.5;}}   // 6: beleuchtetes Sediment   // Rauch, Tinte
  else if(ty==2.)c*=smoothstep(.55,.95,r)*.6+smoothstep(.35,.0,length(q-vec2(-.35,.4)))*1.5;                             // Blase
  else if(ty==3.){                           // Energiemembran
    float an=atan(q.y,q.x),n=texture(N3,vec3(q*.35,cam.w*.03)).r;
    c*=pow(r,3.)*1.4+.7*smoothstep(.06,.0,abs(fract(r*4.-cam.w*.25+n*1.5)-.5)*.4)+smoothstep(.62,.7,n)*.8+.15*sin(an*24.+cam.w*2.)*r;c*=smoothstep(1.,.96,r);s=step(.01,s);
  }else if(ty==5.){                          // Gasblase: turbulentes Gluehen mit hellem Rand
    float n=texture(N3,vec3(q*.42,cam.w*.35)+wp*.01).a,h=1.-r*r;a=smoothstep(.0,.25,h-n*.35*(1.3-pc.w));
    float k=n*n*n*pc.w;c=(vec3(.5,.07,.01)+vec3(5.,2.1,.6)*k+vec3(6.)*k*k)*a*(.3+pc.w)+vec3(.25,.4,.5)*pow(r,8.)*a;a*=.8*pc.w;
  }else{                                     // Druckring mit elektrischen Boegen
    float e=abs(r-.86),n=texture(N3,vec3(q*.6,cam.w*.5)).a;c*=smoothstep(.13,.0,e)*.12+smoothstep(.05,.0,abs(r-.86+(n-.55)*.3))*n*1.3+smoothstep(.02,.0,abs(r-.9))*.5;}                                 // Schockring
  if(ty!=1.&&ty!=6.)c*=pc.w;
  O=vec4(c*s,a*s)*exp(-ext.g*D);
}
