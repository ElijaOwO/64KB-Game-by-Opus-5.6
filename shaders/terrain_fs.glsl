in vec3 wp,nr;
layout(location=0) out vec4 O0;
layout(location=1) out vec4 O1;
layout(location=2) out vec4 O2;
float line(vec2 p,vec2 a,vec2 b){p-=a;b-=a;return length(p-b*clamp(dot(p,b)/dot(b,b),0.,1.));}
// zufaellige Schriftzeichen aus Strichen auf einem 3x3-Raster
float glyph(vec2 q){
  vec2 c=floor(q),f=(fract(q)-.5)*1.5+.5;float d=1.;
  for(int i=0;i<5;i++){
    vec3 h=hash3(dot(c,vec2(7.1,3.7))+float(i)*1.37),g=hash3(dot(c,vec2(5.3,9.1))+float(i)*2.11);
    vec2 a=floor(h.xy*2.99)*.5,b=floor(vec2(h.z,g.x)*2.99)*.5;
    if(a!=b&&(a.x==b.x||a.y==b.y||g.y>.7))d=min(d,line(f,a,b));
  }
  return smoothstep(.07,.03,d);
}
void main(){
  vec3 p=wp,n=normalize(nr),g0=n;
  float ds=distance(p,cam.xyz),e=.035+ds*.0022,h=H(p);
  vec3 g=(vec3(H(p+vec3(e,0,0)),H(p+vec3(0,e,0)),H(p+vec3(0,0,e)))-h)/e;
  float sand=sandy(n.y,h);
  vec4 lo=texture(N3,p*.013),mi=texture(N3,p*.09),b=texture(N3,p*.16),d=texture(N3,p*.67),f=texture(N3,p*1.9);
  g=mix(g*.8+(f.rgb-.5)*.5,vec3(0),sand*.9);
  // Sandrippel mit wechselnder Richtung und Kiesel
  float r=dot(p.xz,vec2(.8,.6))*3.1+texture(N3,p*.03).r*26.,pb=smoothstep(.3,.18,texture(N3,p*.34).g)*sand;
  g+=vec3(.8,0,.6)*(cos(r)*.2+.05*cos(r*2.1))*sand*exp(-ds*.02)*(.4+lo.a)+(d.rgb-.5)*(.25+pb)*sand;
  n=normalize(n-(g-n*dot(g,n)));
  // Gestein: Grundton, Schichten, dunkle Fugen, helle abgeriebene Kanten
  vec3 c=mix(rockA.rgb,rockB.rgb,smoothstep(.35,.65,mi.b+(lo.r-.5)*.8));
  c*=.72+.65*texture(N3,vec3(p.x*.011,p.y*.13+lo.b*1.3,p.z*.011)).r;
  c*=.28+1.*smoothstep(.55,1.35,h)+.35*smoothstep(.55,.85,b.a);c*=.62+.7*d.a;c*=.8+.4*f.r;
  c=mix(c,rockB.rgb*1.5,.5*smoothstep(.62,.9,b.a*.6+d.a*.4));
  // Bewuchs: Algenteppich oben, Krustenflecken an den Seiten
  float ms=smoothstep(.5,.66,texture(N3,p*.028+.3).r+.16*d.a)*smoothstep(-.3,.5,g0.y),sp=smoothstep(.62,.4,texture(N3,p*.21).g+.5*d.a+.15*f.r)*smoothstep(.45,.6,mi.r);
  c=mix(c,mossC.rgb*(.35+1.1*d.a),ms*.9);c=mix(c,mix(mossC.rgb,glowC.rgb,.3)*(.5+1.1*f.r)+.05,sp*.75*(1.-sand));
  c=mix(c,sandC.rgb*(.62+.35*texture(N3,p*.4).r+.25*f.r)*(1.-.12*sin(r)),sand);c=mix(c,mix(rockB.rgb,vec3(.8),.4*b.r),pb*.8);
  float ro=mix(.55+.4*d.r,.93,max(sand,ms*.6));
  // leuchtende Adern / Lava
  float v=abs(texture(N3,p*.021+.17).b-.5)+.05*(mi.r-.5)+.012*mi.g;
  float vm=smoothstep(.45,.6,lo.b)*smoothstep(.42,.6,texture(N3,p*.043+.6).r)*glowC.w;
  // winzige Leuchtpunkte in den Tiefenzonen
  vec3 em=glowC.rgb*glowC.w*9.*smoothstep(.09,.02,texture(N3,p*.55).g)*smoothstep(.52,.75,mi.r)*(.5+.5*sin(cam.w*1.3+p.x*2.+p.z*3.))*(1.-sand);
  em+=glowC.rgb*(smoothstep(.02,.0,v)+.12*smoothstep(.09,.0,v))*vm*(.65+.35*sin(cam.w*.8+p.x*.1+p.z*.13+p.y*.2))*5.;
  if(misc.x==2.){
    float cr=smoothstep(.035,.0,abs(texture(N3,p*.05+mi.r*.06).r-.5)+.02*mi.g)*smoothstep(.42,.6,lo.r)*smoothstep(125.,60.,p.y);
    em+=vec3(1.,.22,.03)*cr*4.*(.6+.4*sin(cam.w+lo.b*30.));
    c*=.75;
  }
  if(misc.x==3.){
    vec3 q=abs(g0);vec2 f=q.x>q.z?p.zy:p.xy;float gm=smoothstep(.45,.52,texture(N3,p*.017).r)*smoothstep(.5,.2,q.y);
    float gl=glyph(f*.9)*gm;c*=1.-.3*gl;
    em+=glowC.rgb*gl*(.5+1.2*smoothstep(.55,.8,texture(N3,vec3(floor(f*.9)*.13,cam.w*.03)).r));
    vec2 b=abs(fract(f*vec2(.25,.45)+vec2(floor(f.y*.45)*.5,0))-.5);c*=1.-.5*smoothstep(.47,.5,max(b.x,b.y))*smoothstep(.6,.3,q.y);
  }
  O0=vec4(c*c*2.1,ro);O1=vec4(n,0);O2=vec4(em,1);
}
