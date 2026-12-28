#version 330
// writes albedo, normal+height, material (emission, gloss, unlit-top flag)
in vec2 uv; in vec4 col; flat in vec2 rot; in float z; in float emis; flat in vec2 mode;
uniform sampler2D albedoTex; uniform sampler2D normalTex;
layout(location=0) out vec4 oA; layout(location=1) out vec4 oN; layout(location=2) out vec4 oM;
void main(){
  vec4 a=texture(albedoTex,uv)*col; if(a.a<0.02) discard;
  vec4 t=texture(normalTex,uv); vec2 n=t.rg*2.0-1.0; vec3 w;
  if(mode.x>0.5) w=normalize(vec3(rot.x-rot.y*n.x*0.9, rot.y+rot.x*n.x*0.9, 0.28-n.y*0.4));   // vertical face: rot is its outward direction
  else w=vec3(rot.x*n.x-rot.y*n.y, rot.y*n.x+rot.x*n.y, 0.0);
  oA=a; oN=vec4(w.xy*0.5+0.5, clamp(z,0.0,1.0), a.a); oM=vec4(clamp(emis*0.25,0.0,1.0), t.a, mode.y, a.a);
}
