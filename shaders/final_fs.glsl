in vec2 uv;
out vec4 O;
vec3 tone(vec3 x){return clamp(x*(2.51*x+.03)/(x*(2.43*x+.59)+.14),0.,1.);}
void main(){
  vec2 q=uv-.5;float r=dot(q,q),dm=mis2.y;
  vec2 u=uv+dm*.004*sin(uv.yx*30.+cam.w*20.);
  vec2 w=uv-shk.xy;w.x*=res.x/res.y;float wl=length(w),wr=(wl-shk.z)/(.03+shk.z*.22);     // Druckwelle verzerrt das Bild
  float wd=wr*exp(-wr*wr*1.6)*shk.w;u-=w/(wl+.001)*wd*.055;
  vec3 c;vec2 ca=w/(wl+.001)*abs(wd)*.012+q*(r*.006+dm*.012);
  // Bewegungsunschaerfe entlang der Kamerabewegung, das eigene Boot bleibt scharf
  vec4 pq=pVP*vec4(wpos(uv,texture(T2,uv).r),1.);vec2 ve=(uv-pq.xy/pq.w*.5-.5)*.35*step(texture(T3,uv).w,.9);ve*=min(1.,.02/(length(ve)+1e-5));
  c=vec3(0);for(int i=0;i<16;i++){vec2 k=u+ve*((float(i)+ign(gl_FragCoord.xy))/16.-.5);c+=vec3(texture(T0,k+ca).r,texture(T0,k).g,texture(T0,k-ca).b)*.0625;}
  vec3 bl=(texture(T0,u+vec2(res.z,0)).rgb+texture(T0,u-vec2(res.z,0)).rgb+texture(T0,u+vec2(0,res.w)).rgb+texture(T0,u-vec2(0,res.w)).rgb)*.25;
  c=max(c+(c-bl)*.35,0.);c*=1.+max(-wd,0.)*.6;                    // leichte Schaerfung nach dem TAA
  vec3 b=texture(T1,uv).rgb;
  vec3 st=vec3(0);for(int i=-9;i<10;i++)st+=max(textureLod(T1,uv+vec2(float(i)*.013,0),3.).rgb-1.4,0.)*exp(-abs(float(i))*.28);   // waagerechte Linsenstreifen
  c=mix(c,b/6.,.16)+b*.018+st*vec3(.006,.012,.02);
  float ex=0.;for(int i=0;i<9;i++)ex+=dot(textureLod(T1,vec2(i%3,i/3)*.3+.2,0.).rgb,vec3(.05));   // traege Blende
  c*=mis2.z*(1.-r*1.05)*clamp(.8/(ex*.4+.6),.6,1.12);
  c=tone(c*1.15);
  c=mix(c,c*c*(3.-2.*c),.4);
  c=mix(c,vec3(dot(c,vec3(.3,.6,.1)))*vec3(1.2,.3,.25),dm*(.25+r*1.6));
  c=pow(c,vec3(1./2.2));
  vec2 gr=fract(sin(dot(gl_FragCoord.xy,vec2(12.9898,78.233))+fract(cam.w)*vec2(91.7,37.3))*43758.5453);c+=(gr.x+gr.y-1.)*.013;   // Filmkorn ohne Muster
  O=vec4(c,1.);
}
