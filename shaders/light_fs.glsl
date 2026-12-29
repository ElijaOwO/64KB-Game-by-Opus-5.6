in vec2 uv;
out vec4 O;
float ggx(vec3 n,vec3 l,vec3 v,float r){
  vec3 h=normalize(l+v);float a=r*r,d=max(dot(n,h),0.);d=d*d*(a*a-1.)+1.;
  return a*a/(d*d*3.14*(.5+4.*max(dot(l,h),.1)*max(dot(l,h),.1)*(r+.5)));
}
float spotSh(vec3 p,float j){
  vec4 q=SP*vec4(p,1.);q.xyz/=q.w;float s=0.;
  for(int i=0;i<6;i++){float a=(float(i)+j)*2.4,r=sqrt((float(i)+j)/6.);s+=texture(S0,q.xyz+vec3(vec2(cos(a),sin(a))*r*.0022,-.0004));}
  return s/6.;
}
float sunSh(vec3 p,float j){
  vec4 q=DP*vec4(p,1.);float s=0.;
  if(any(greaterThan(abs(q.xy-.5),vec2(.49))))return 1.;
  for(int i=0;i<5;i++){float a=(float(i)+j)*2.4,r=sqrt((float(i)+j)/5.);s+=texture(S1,q.xyz+vec3(vec2(cos(a),sin(a))*r*.0018,-.0012));}
  return s/5.;
}
void main(){
  float z=texture(T0,uv).r;vec3 wp=wpos(uv,z),rd=wp-cam.xyz;float D=length(rd);rd/=D;
  float own=0.;vec3 up=fog.rgb*(1.+.9*rd.y*(sunC.w>0.?1.6:.6)),c=up;
  if(sunC.w>0.&&rd.y>.02&&z==1.){            // Wasseroberflaeche von unten: Lichtfenster, Brechung, Sonne
    float t=(275.-cam.y)/rd.y;vec2 q=(cam.xz+rd.xz*t)*.012,w=vec2(cam.w*.013,-cam.w*.009);
    vec4 a=texture(N3,vec3(q+w,cam.w*.02)),b=texture(N3,vec3(q.yx*2.7-w,cam.w*.03));
    vec3 n=normalize(vec3((a.rb-.5)*.55+(b.rb-.5)*.3,-1.).xzy),r=refract(rd,n,1.33);
    vec3 s=dot(r,r)>0.?vec3(.55,.85,.95)*(.7+.6*a.a)+vec3(1.,.9,.7)*30.*pow(max(dot(r,normalize(vec3(.3,1.,.18))),0.),90.):fog.rgb*2.;
    c=mix(up,s*sunC.rgb*3.2,exp(-ext.rgb*t*.22-t*.0035));
  }
  if(z<1.){
    vec4 al=texture(T1,uv),nn=texture(T2,uv);vec3 n=normalize(nn.xyz),em=texture(T3,uv).rgb;
    own=step(.9,nn.w);float ro=al.a,j=jit(gl_FragCoord.xy);
    vec3 F=mix(vec3(.05),al.rgb,step(ro,.4)*.8);
    // Umgebungsverdeckung: grossraeumig aus dem Dichtefeld, fein aus dem Tiefenpuffer
    float ao=1.;
    for(int i=1;i<5;i++){float s=float(i)*1.5-j;ao-=max(0.,s*.8-texture(D3,(wp+n*s)*misc.yzw).r)*.16;}
    ao=misc.x<0.?1.:clamp(ao,.12,1.);
    float ss=0.;
    for(int i=0;i<12;i++){
      float a=(float(i)+j)*2.4,r=(float(i)+j)/12.*1.8;vec3 t=normalize(vec3(cos(a),sin(a*1.7),sin(a)))*r;t*=sign(dot(t,n));t+=wp+n*.08;
      vec4 q=cVP*vec4(t,1.);q.xyz=q.xyz/q.w*.5+.5;float z2=texture(T0,q.xy).r;vec3 o=wpos(q.xy,z2);
      float d=distance(o,cam.xyz),e=distance(t,cam.xyz);ss+=step(d,e-.05)*smoothstep(3.,.5,e-d);
    }
    ao*=1.-.8*ss/12.;
    float fl=nn.w>.1&&nn.w<.3?1.:0.;                      // Pflanzen lassen Licht durch
    vec3 li=(sqrt(fog.rgb)*fog.w*(1.+.6*n.y+.5*dot(n,-rd))+texture(G3,(wp+n*2.5)*misc.yzw).rgb*5.)*ao;
    vec3 sp=vec3(0);
    if(sunC.w>0.){
      vec3 l=normalize(vec3(.3,1.,.18));float s=mix(max(dot(n,l),0.),.55,fl*.7)*sunSh(wp,j)*(.35+caust(wp))*exp((wp.y-200.)*.006);
      li+=sunC.rgb*s*sunC.w;sp+=sunC.rgb*s*ggx(n,l,-rd,ro);
    }
    // Scheinwerfer
    vec3 l=sub.xyz-wp;float d=length(l);l/=d;float ca=dot(-l,subD.xyz),s=smoothstep(subD.w,subD.w+.18,ca)*(.55+.45*smoothstep(.93,1.,ca));
    if(s>0.&&nn.w<.9){
      s*=sub.w/(d*5.+d*d*.12+40.)*spotSh(wp,j);vec3 k=vec3(1.,.93,.8)*exp(-ext.rgb*d*.6)*s*mix(max(dot(n,l),0.),.5,fl*.7);
      li+=k;sp+=k*ggx(n,l,-rd,ro);
    }
    for(int i=0;i<int(mis2.x);i++){
      vec4 a=Lt[i*2];l=a.xyz-wp;d=length(l);if(d>a.w)continue;l/=d;
      float w=1.-d/a.w;vec3 k=Lt[i*2+1].rgb*w*w*2.6/(d*d*.6+1.5)*(max(dot(n,l),0.)*.85+.15)*mix(1.,ao,.6);
      float sh=1.;for(int q=0;q<5;q++){float t=(float(q)+.3+j*.7)/5.*(d-.8);sh=min(sh,(texture(D3,(wp+n*.4+l*t)*misc.yzw).r+.5+99.*step(misc.x,-.5))/(.35+t*.12));}  // weicher Schatten durchs Dichtefeld
      k*=clamp(sh,0.,1.);li+=k;sp+=k*ggx(n,l,-rd,max(ro,.3));
    }
    li*=1.-.45*own;sp*=1.-.4*own;
    // Spiegelung der Umgebung aus dem Lichtvolumen
    vec3 rf=reflect(rd,n);float fr=pow(1.-max(dot(n,-rd),0.),5.)*(1.-ro);
    vec3 ev=texture(G3,(wp+rf*6.)*misc.yzw).rgb*5.+sqrt(fog.rgb)*fog.w*(.8+rf.y)*1.3+sunC.rgb*sunC.w*pow(max(rf.y,0.),4.)*.5;
    c=al.rgb*li+sp*F*.8+em+ev*ao*(F+fr*.6)*(1.-ro)*(1.-ro)*(1.-.5*own);
    c+=fog.rgb*.4*pow(1.-max(dot(n,-rd),0.),4.)*(1.-ro)*ao;
    if(nn.w==.5)c+=(sqrt(fog.rgb)*fog.w+texture(G3,wp*misc.yzw).rgb*3.)*pow(1.-max(dot(n,-rd),0.),5.)*.12;   // Lichtkante hebt Gegner ab
    // Sonar: laufender Ring mit nachleuchtenden Hoehenlinien
    d=distance(wp,son.xyz);float e=son.w-d,fa=max(1.-son.w/170.,0.);
    if(son.w>0.&&own<.5){
      vec3 q=abs(fract(wp*.5)-.5);float g=smoothstep(.003+.0013*D,.0,min(q.y,min(q.x,q.z)));
      vec3 sc=nn.w==.5?vec3(1.,.12,.08):vec3(.1,.75,1.);
      c=c*(1.-.45*fa*step(0.,e)*exp(-e*.03))+sc*fa*(exp(-abs(e)*1.6)*1.7+step(0.,e)*exp(-e*.03)*(g*1.5+(nn.w==.5?1.6:.03)));
    }
    c=mix(up,c,exp(-ext.rgb*D*(1.-.7*own)));   // eigenes Boot bleibt farbecht
  }
  // halbaufgeloestes Volumenlicht weich hochskalieren
  vec2 o=res.zw*2.*(vec2(jit(gl_FragCoord.xy),jit(gl_FragCoord.yx+31.))-.5)*2.;
  c+=(texture(T4,uv+o).rgb+texture(T4,uv-o).rgb)*(.5-.28*own);
  O=vec4(max(c,0.),1.);
}
