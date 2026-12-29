layout(triangles,fractional_odd_spacing,ccw) in;
in vec3 tw[],tn[];out vec3 wp,nr;
layout(location=1) uniform mat4 M;
void main(){                                 // echtes Relief: Dreiecke unterteilen und entlang der Normale verschieben
  vec3 b=gl_TessCoord;wp=tw[0]*b.x+tw[1]*b.y+tw[2]*b.z;nr=normalize(tn[0]*b.x+tn[1]*b.y+tn[2]*b.z);
  float h=H(wp);wp+=nr*(h-1.)*.85*(1.-.9*sandy(nr.y,h));
  gl_Position=M*vec4(wp,1.);
}
