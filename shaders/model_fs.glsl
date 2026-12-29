in vec3 wp,nr,op;
in vec4 vc,va;
flat in vec4 ip,ic;
layout(binding=0) uniform sampler2D F0;
layout(location=0) out vec4 O0;
layout(location=1) out vec4 O1;
layout(location=2) out vec4 O2;
float S(vec3 p){return texture(N3,p*1.15).g*.5+texture(N3,p*.31).g*.8+texture(N3,p*2.9).a*.12;}
void main(){
  bool fl=abs(ic.w-.2)<.05;if(fl&&distance(wp,cam.xyz)<3.5+6.*jit(gl_FragCoord.xy))discard;  // Pflanzen vor der Kamera ausblenden
  vec3 n=normalize(nr),c=vc.rgb*ic.rgb,v=normalize(wp-cam.xyz),g;
  float m=va.y,ro=va.x,k=m>.3?1.7:.9,em=vc.a*vc.a;
  vec4 a=texture(N3,op*k*.31),b=texture(N3,op*k*.09),d=texture(N3,op*1.7);
  if(m>.3){                                  // Blech: Fugen, Nieten, Rost, Kratzer
    n=normalize(n+(vec3(a.r,a.g,a.b)-.5)*.1+(d.rgb-.5)*.07);
    vec3 f=abs(fract(op*1.25)-.5),q=abs(fract(op*7.5)-.5);bvec3 u=lessThan(abs(nr),vec3(.8));
    float s=smoothstep(.485,.5,max(f.x*float(u.x),max(f.y*float(u.y),f.z))),r=smoothstep(.44,.46,max(f.y*float(u.y),f.z*float(u.z)))*smoothstep(.2,.12,length(q));
    c*=1.-.5*s;c*=1.+.35*r;float w=smoothstep(.55,.95,b.r+a.g*.25-.05+d.a*.3)*step(ic.w,.9);
    c=mix(c,vec3(.23,.12,.06)*(.6+d.r),w*.62);ro=mix(ro,.9,w);c*=.72+.4*a.r+.25*d.a;
    if(ic.w==1.&&abs(op.x)>.2&&abs(op.y-1.17)<.17){                         // Kennung K-64 am Turm
      vec2 t=vec2((op.z*sign(op.x)*-1.+.36)/.2,(1.34-op.y)/.34);int i=int(floor(t.x));
      if(t.x>0.&&i<4){int h=i==0?75:i==1?45:i==2?54:52;c=mix(c,vec3(.1,.13,.16),texture(F0,(vec2(h%16,h/16-2)+vec2(fract(t.x)*.68,t.y)*.95)/16.).r);}
    }
  }else if(ro>.7){                           // Stein: gleiches Relief wie das Gelaende
    float e=.04,h=H(wp);g=(vec3(H(wp+vec3(e,0,0)),H(wp+vec3(0,e,0)),H(wp+vec3(0,0,e)))-h)/e;d=texture(N3,wp*.67);
    c*=(.3+1.1*smoothstep(.55,1.35,h))*(.55+.8*d.a);c=mix(c,mossC.rgb*(.3+d.a),smoothstep(.45,.7,a.r*.6+n.y*.4)*.8);
    n=normalize(n-(g-n*dot(g,n))*.8);ro=.5+.4*d.r;
  }else{                                     // Haut: Schuppen und Poren, Farbschimmer am Rand
    float e=.02,h=S(op);g=(vec3(S(op+vec3(e,0,0)),S(op+vec3(0,e,0)),S(op+vec3(0,0,e)))-h)/e;
    bool sm=m>.1||ro<.1;                     // glatte Haut bzw. Kristall
    n=normalize(n-(g-nr*dot(g,nr))*(fl?.10:.22)*(sm?.12:1.));
    c*=fl||sm?.72+.35*a.r+.2*d.a:(.45+.75*h)*(.7+.6*a.r);
    if(ro<.1)em*=.12+2.2*pow(texture(N3,op*.33+v*.5).a,3.)+.5*pow(texture(N3,op*.7-v*.8).a,4.);
    float f=pow(1.-abs(dot(n,v)),3.);if(!fl)c+=(.5+.5*cos(vec3(0,2,4)+op.z*1.5+f*5.))*f*.14;
    ro*=.7+.4*d.r;
  }
  O0=vec4(c*c*1.3,ro);O1=vec4(n,ic.w);
  O2=vec4(vc.rgb*ic.rgb*em*(fl?5.5:3.5)*(.4+.8*pow(1.-abs(dot(n,v)),2.)+.5*a.b*d.a)*(ic.w==1.?1.:.8+.2*sin(cam.w*2.+wp.x))+ip.w*vec3(1.6,.5,.3),1);
}
