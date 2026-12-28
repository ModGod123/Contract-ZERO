#version 330
// sprite batch: screen-space position in 640x360 pixels
layout(location=0) in vec2 aPos; layout(location=1) in vec2 aUV; layout(location=2) in vec4 aCol; layout(location=3) in vec4 aExt; layout(location=4) in vec2 aMode;
uniform vec2 res; out vec2 uv; out vec4 col; flat out vec2 rot; out float z; out float emis; flat out vec2 mode;
void main(){ uv=aUV; col=aCol; rot=aExt.xy; z=aExt.z; emis=aExt.w; mode=aMode; gl_Position=vec4(aPos.x/res.x*2.0-1.0, 1.0-aPos.y/res.y*2.0, 0.0, 1.0); }
