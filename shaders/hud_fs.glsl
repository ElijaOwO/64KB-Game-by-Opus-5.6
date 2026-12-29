in vec2 q,tc;flat in vec4 hc,hp;flat in vec2 hs;
layout(binding=0) uniform sampler2D F0;
out vec4 O;
void main(){
  float a=1.;vec2 p=q*hs;float w=fwidth(p.y);
  if(hp.x==0.){float d=textureLod(F0,tc,log2(max(fwidth(tc.x)*2048.,1.))-.4).r;float s=textureLod(F0,tc-vec2(.0016,.0022),2.).r;O=vec4(hc.rgb*d,hc.a*max(d,s*.75));return;}   // weicher Schatten macht Schrift ueberall lesbar
  else if(hp.x==2.){                         // Kreisbogen: Anfang, Ende (Umdrehungen), Dicke
    float r=length(q),t=atan(q.x,q.y)/6.2832+.5,e=fwidth(r);a=smoothstep(e,-e,abs(r-1.+hp.w*.5+e)-hp.w*.5);
    a*=step(hp.y,t)*step(t,hp.z);
  }else if(hp.x==3.){vec2 b=abs(q);a=smoothstep(1.,.96,b.x+b.y)*(.35+.65*smoothstep(.72,.78,b.x+b.y));}          // Raute
  else if(hp.x==4.)a=(1.-abs(q.x))*(1.-abs(q.x));                                                                // weicher Balken
  else if(hp.x==5.)a=pow(max(1.-length(q),0.),hp.y);                                                             // weicher Fleck
  else if(hp.x==6.)a=smoothstep(1.,-.6,q.x);
  O=vec4(hc.rgb,hc.a*a);
}
