#version 330
// mode 0: soft-knee bright pass; mode 1: separable 9-tap blur
in vec2 uv; in vec4 col; out vec4 o; uniform sampler2D texture0; uniform vec2 dir; uniform float mode; uniform vec2 texel;
void main(){ if(mode<0.5){ vec3 c=texture(texture0,uv).rgb*0.4+(texture(texture0,uv+texel).rgb+texture(texture0,uv-texel).rgb+texture(texture0,uv+vec2(texel.x,-texel.y)).rgb+texture(texture0,uv-vec2(texel.x,-texel.y)).rgb)*0.15; float l=max(c.r,max(c.g,c.b)); o=vec4(min(c*smoothstep(0.5,1.25,l),vec3(6.0)),1.0); return; }
  float w[5]=float[](0.227,0.1946,0.1216,0.054,0.0162); vec3 s=texture(texture0,uv).rgb*w[0]; for(int i=1;i<5;i++){ s+=texture(texture0,uv+dir*float(i)).rgb*w[i]; s+=texture(texture0,uv-dir*float(i)).rgb*w[i]; } o=vec4(s,1.0); }
