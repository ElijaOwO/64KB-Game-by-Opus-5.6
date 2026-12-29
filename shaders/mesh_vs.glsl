layout(location=0) in vec3 aP;
layout(location=1) in vec3 aN;
layout(location=2) in vec4 aC;
layout(location=3) in vec4 aA;
layout(std430,binding=1) readonly buffer Insts{vec4 I[];};
layout(location=0) uniform int base;
layout(location=1) uniform mat4 M;
out vec3 wp,nr,op;
out vec4 vc,va;
flat out vec4 ip,ic;
void main(){
  int k=(base+gl_InstanceID)*5;
  vec4 a=I[k],b=I[k+1],c=I[k+2];
  ip=I[k+3];ic=I[k+4];
  vec3 p=aP,n=aN;
  float w=aA.z,t=ip.y,s=ip.z,pv=0.;
  if(ip.x==1.){                              // Schwimmwelle seitlich
    float q=t-w*5.;p.x+=sin(q)*w*s;n.z+=cos(q)*s*.5*n.x;
  }else if(ip.x==2.){                        // Qualle: Pulsieren
    float q=sin(t-w*3.);p.xz*=1.+q*.22*(1.-w)*smoothstep(1.,0.,p.y);p.xz+=sin(t*.5+w*5.+vec2(0,1.6))*w*w*1.6;p.y-=q*w*.3;
  }else if(ip.x==3.){                        // Pflanze in der Stroemung
    vec2 q=vec2(cam.w*.7+a.w*.12,cam.w*.55+c.w*.1);p.xz+=(sin(q+w*2.5)*.7+.4+.3*sin(q.yx*2.3+t+w*4.))*w*w*s;pv=w;
  }else if(ip.x==4.){                        // Fluegelschlag / Tentakel
    p.y+=sin(t-w*2.2)*w*w*s;p.x+=cos(t*.7-w*3.)*w*w*s*.3*sign(p.x+.001);
  }
  op=p*length(vec3(a.x,b.x,c.x));            // Texturraum in Weltgroesse
  wp=vec3(dot(a.xyz,p)+a.w,dot(b.xyz,p)+b.w,dot(c.xyz,p)+c.w);
  vec3 aw=wp-sub.xyz+subD.xyz*2.5;float ad=length(aw);wp+=aw/(ad+.1)*pv*smoothstep(5.5,1.5,ad)*3.;   // Pflanzen weichen dem Boot aus
  nr=vec3(dot(a.xyz,n),dot(b.xyz,n),dot(c.xyz,n));
  vc=aC.bgra;va=aA;
  gl_Position=M*vec4(wp,1.);
}
