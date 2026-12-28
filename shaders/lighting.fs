#version 330
// one light: normal mapping, wet specular, cone, height-field shadow. shadows.fs is spliced in at the marker.
in vec2 uv; in vec4 col; out vec4 o;
uniform sampler2D gA; uniform sampler2D gN; uniform sampler2D gM;
uniform vec2 res; uniform vec2 lpos; uniform vec3 lcol; uniform float lrad; uniform float lz; uniform float zoom; uniform float persp; uniform vec4 cone; uniform float specK;
//@SHADOWS
void main(){
  ivec2 c=ivec2(gl_FragCoord.xy); vec4 A=texelFetch(gA,c,0), N=texelFetch(gN,c,0), M=texelFetch(gM,c,0);
  vec2 sp=vec2(gl_FragCoord.x,res.y-gl_FragCoord.y), ctr=res*0.5; float z=N.b*32.0;
  vec2 bp=ctr+(sp-ctr)/(1.0+z*persp); vec2 toL=lpos-bp, w=toL/zoom; float d=length(w); if(d>lrad) discard;
  float a=1.0-d/lrad; a=a*a*(0.6+0.4*a)/(1.0+1.5*d*d/(lrad*lrad)); if(cone.z>-1.5){ float k=dot(normalize(-toL+vec2(1e-4)),cone.xy); a*=smoothstep(cone.z,cone.w,k); }
  if(a<0.003) discard;
  vec2 n2=N.rg*2.0-1.0; vec3 n=normalize(vec3(n2,sqrt(max(0.06,1.0-dot(n2,n2))))), l=normalize(vec3(w,max(lz-z,3.0)));
  float df=max(dot(n,l)*0.85+0.15,0.0); if(M.b>0.5) df*=0.16;
  float s=heightShadow(gl_FragCoord.xy,N.b,toL,lz/32.0);
  vec3 v=normalize(vec3((ctr-sp)/zoom*0.9,190.0)); float g=M.g; float sf=pow(max(dot(n,normalize(l+v)),0.0),mix(6.0,120.0,g))*g*g*specK*(M.b>0.5?0.0:1.0);
  vec3 r=(A.rgb*df*1.25+vec3(sf))*lcol*a*s; o=vec4(r,a*s*dot(lcol,vec3(0.33)));
}
