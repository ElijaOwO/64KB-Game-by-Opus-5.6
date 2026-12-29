in vec2 uv;
out vec4 O;
vec3 yc(vec3 c){c=c/(1.+max(c.r,max(c.g,c.b)));return vec3(dot(c,vec3(.25,.5,.25)),c.r-c.b,c.g*.5-(c.r+c.b)*.25);}
vec3 iyc(vec3 c){float t=c.x-c.z;c=vec3(t+c.y*.5,c.x+c.z,t-c.y*.5);return c/max(1.-max(c.r,max(c.g,c.b)),.004);}
void main(){
  vec3 m=vec3(0),s=m,c0=m;float zn=1.;vec2 bo=vec2(0);
  for(int y=-1;y<2;y++)for(int x=-1;x<2;x++){
    vec2 o=vec2(x,y)*res.zw;vec3 c=yc(texture(T0,uv+o).rgb);m+=c;s+=c*c;if(x==0&&y==0)c0=c;
    float z=texture(T2,uv+o).r;if(z<zn){zn=z;bo=o;}
  }
  m/=9.;s=sqrt(max(s/9.-m*m,0.));
  vec4 q=pVP*vec4(wpos(uv,zn),1.);vec2 p=q.xy/q.w*.5+.5;
  float own=texture(T3,uv+bo).w>.9?1.:0.;if(own>0.)p=uv;
  // Catmull-Rom-Filter (5 Abtastungen) haelt das Verlaufsbild scharf
  vec2 sp=p*res.xy,t1=floor(sp-.5)+.5,f=sp-t1,w0=f*(-.5+f*(1.-.5*f)),w1=1.+f*f*(-2.5+1.5*f),w2=f*(.5+f*(2.-1.5*f)),w3=f*f*(-.5+.5*f),w=w1+w2,ta=(t1-1.)*res.zw,tb=(t1+2.)*res.zw,tc=(t1+w2/w)*res.zw;
  vec4 hs=vec4(texture(T1,tc).rgb,1.)*w.x*w.y+vec4(texture(T1,vec2(tc.x,ta.y)).rgb,1.)*w.x*w0.y+vec4(texture(T1,vec2(ta.x,tc.y)).rgb,1.)*w0.x*w.y+vec4(texture(T1,vec2(tb.x,tc.y)).rgb,1.)*w3.x*w.y+vec4(texture(T1,vec2(tc.x,tb.y)).rgb,1.)*w.x*w3.y;
  vec3 h=yc(max(hs.rgb/hs.a,0.));h=clamp(h,m-s*1.25,m+s*1.25);
  float k=any(greaterThan(abs(p-.5),vec2(.5)))?1.:mix(.08,.16,clamp(length((p-uv)*res.xy)*.05,0.,1.));
  O=vec4(iyc(mix(h,c0,k)),1.);
}
