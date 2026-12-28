// Height-field shadows: march from the surface towards the light through the G-buffer's height channel.
// Walls are handled exactly by the visibility polygon; this adds people, furniture and debris.
uniform int shadowSteps;
float heightShadow(vec2 fc, float h, vec2 toL, float lh){
  if(shadowSteps<=0) return 1.0;
  float L=length(toL); if(L<2.0) return 1.0; vec2 d=toL/L; float reach=min(L*0.92,58.0), s=1.0;
  float j=fract(52.9829189*fract(dot(fc,vec2(0.06711056,0.00583715))));
  for(int i=0;i<shadowSteps;i++){ float t=(float(i)+0.35+j*0.65)/float(shadowSteps)*reach; float hh=texelFetch(gN,ivec2(fc+vec2(d.x,-d.y)*t),0).b; float ray=mix(h,lh,t/L)+0.05; if(hh>ray && hh<0.86) s*=0.45; }
  return s;
}
