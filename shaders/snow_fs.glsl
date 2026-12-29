in vec2 q;in vec3 c;
out vec4 O;
void main(){if(gl_FragCoord.z>texture(T1,gl_FragCoord.xy*res.zw).r)discard;O=vec4(c*max(1.-dot(q,q),0.),0.);}
