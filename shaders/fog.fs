#version 330
// composite: ambient + lights + emission, sight mask, puddle glow, then lit drifting fog
in vec2 uv; in vec4 col; out vec4 o;
uniform sampler2D gA; uniform sampler2D gN; uniform sampler2D gM; uniform sampler2D lightTex; uniform sampler2D visTex; uniform sampler2D glowTex;
uniform vec2 res; uniform vec3 ambient; uniform vec3 fogCol; uniform float fogAmt; uniform vec2 cam; uniform float zoom; uniform float time; uniform float useVis; uniform float flash;
float h(vec2 p){ return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453); }
float n(vec2 p){ vec2 i=floor(p),f=fract(p); f=f*f*(3.0-2.0*f); return mix(mix(h(i),h(i+vec2(1,0)),f.x),mix(h(i+vec2(0,1)),h(i+vec2(1,1)),f.x),f.y); }
void main(){
  ivec2 c=ivec2(gl_FragCoord.xy); vec2 q=gl_FragCoord.xy/res; vec4 A=texelFetch(gA,c,0),N=texelFetch(gN,c,0),M=texelFetch(gM,c,0),L=texelFetch(lightTex,c,0);
  float vis=mix(1.0,texture(visTex,q).r,useVis); if(M.b>0.5) vis=max(vis,0.6);
  vec2 n2=N.rg*2.0-1.0; float top=M.b>0.5?0.45:1.0;
  vec3 amb=ambient*(0.9+0.35*n2.y*-1.0)*top; vec3 s=A.rgb*amb+L.rgb;
  s+=A.rgb*M.r*4.0;
  if(N.b<0.08){ vec2 rq=q+n2*0.03+vec2(0.0,0.035); s+=texture(glowTex,rq).rgb*M.g*M.g*0.75; }
  s*=mix(vec3(0.26,0.29,0.38),vec3(1.0),vis);
  if(fogAmt>0.0){ vec2 wp=(vec2(gl_FragCoord.x,res.y-gl_FragCoord.y)-res*0.5)/zoom+cam; float f=n(wp*0.012+vec2(time*0.07,time*0.03))*0.6+n(wp*0.031-vec2(time*0.11,0.0))*0.4; f=smoothstep(0.25,0.9,f)*fogAmt; s=mix(s,fogCol*(ambient*0.9+vec3(min(L.a,1.4))*0.55),f*0.55*(1.0-N.b*0.5)); }
  o=vec4(s+vec3(flash),1.0);
}
