#version 330
// final grade: tone map, mission colour grade, focus distortion, damage, vignette, grain, colour-blind assist
in vec2 uv; in vec4 col; out vec4 o; uniform sampler2D texture0; uniform sampler2D bloomA; uniform sampler2D bloomB;
uniform vec3 grade; uniform float focus; uniform float hurt; uniform float time; uniform float bloomK; uniform float flash; uniform vec2 res; uniform int cb; uniform float grain; uniform float dead; uniform float contrast;
float h(vec2 p){ return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453); }
void main(){
  vec2 d=uv-0.5; float r=dot(d,d); float ca=(0.0012+0.006*focus+0.004*hurt)*r*4.0;
  vec3 c; if(focus>0.01){ vec3 a=vec3(0.0); for(int i=0;i<5;i++){ float k=1.0-float(i)*0.007*focus*r*3.0; a+=vec3(texture(texture0,0.5+d*k*(1.0+ca)).r,texture(texture0,0.5+d*k).g,texture(texture0,0.5+d*k*(1.0-ca)).b); } c=a/5.0; }
  else c=vec3(texture(texture0,uv+d*ca).r,texture(texture0,uv).g,texture(texture0,uv-d*ca).b);
  c+=(texture(bloomA,uv).rgb*0.65+texture(bloomB,uv).rgb*0.7)*bloomK;
  c*=1.35; c=c*(2.51*c+0.03)/(c*(2.43*c+0.59)+0.14); c=pow(max(c,0.0),vec3(0.86))*grade;
  float l=dot(c,vec3(0.3,0.59,0.11)); c=mix(vec3(l),c,1.12); c=mix(c,mix(c,mix(vec3(0.05,0.06,0.14),vec3(1.0,0.86,0.7),l),0.22),1.0);
  vec3 fz=vec3(l)*vec3(0.62,0.78,1.12)+c*0.28; c=mix(c,mix(fz,c,smoothstep(0.35,0.8,c.r-max(c.g,c.b)*0.7)),focus*0.72);
  c=mix(c,vec3(l*1.1,l*0.35,l*0.33),clamp(hurt*r*5.0,0.0,0.8)); c=mix(c,vec3(l*0.8,l*0.12,l*0.12),dead*0.75);
  c*=1.0-r*(0.95+0.7*focus); c+=(h(uv*res+fract(time)*61.0)-0.5)*grain; c=mix(c,vec3(1.0),flash); c=(c-0.5)*contrast+0.5;
  if(cb==1) c=mat3(0.8,0.258,0.0, 0.2,0.742,0.142, 0.0,0.0,0.858)*c; else if(cb==2) c=mat3(0.817,0.333,0.0, 0.183,0.667,0.125, 0.0,0.0,0.875)*c; else if(cb==3) c=mat3(0.967,0.0,0.0, 0.033,0.733,0.183, 0.0,0.267,0.817)*c;
  o=vec4(clamp(c,0.0,1.0),1.0);
}
