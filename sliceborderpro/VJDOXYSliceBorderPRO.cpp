#include "VJDOXYSliceBorderPRO.h"
#include <chrono>
#include <cmath>
using namespace ffglex;

static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

enum Params : unsigned int {
    P_BORDER_PRESET, P_ANIMATION, P_THICKNESS, P_GLOW,
    P_RED, P_GREEN, P_BLUE, P_OPACITY,
    P_SPEED, P_SPACING, P_DOT_SIZE, P_RAINBOW,
    P_SLICE_EDGE, P_COUNT
};

static CFFGLPluginInfo PluginInfo(
    PluginFactory<VJDOXYSliceBorderPRO>,
    "VJSP",
    "VJ_DOXY Slice Border FX PRO",
    2, 1, 1, 0, FF_EFFECT,
    "15 border styles and 15 animation styles",
    "VJ_DOXY"
);

static const char* vertexShader = R"(#version 410 core
uniform vec2 MaxUV;
layout(location=0) in vec4 vPosition;
layout(location=1) in vec2 vUV;
out vec2 uv;
void main(){ gl_Position=vPosition; uv=vUV*MaxUV; }
)";

static const char* fragmentShader = R"(#version 410 core
uniform sampler2D InputTexture;
uniform float Thickness, Glow, Opacity, Time, Spacing, DotSize;
uniform float BorderPreset, Animation, Rainbow, SliceEdge;
uniform vec3 BorderColor;
in vec2 uv;
out vec4 fragColor;

float hash21(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}
float noise2(vec2 p) {
    vec2 i=floor(p), f=fract(p);
    f=f*f*(3.0-2.0*f);
    return mix(mix(hash21(i),hash21(i+vec2(1,0)),f.x),
               mix(hash21(i+vec2(0,1)),hash21(i+vec2(1,1)),f.x),f.y);
}
float fbm(vec2 p) {
    float v=0.0, a=0.5;
    for(int i=0;i<4;i++){ v+=a*noise2(p); p*=2.03; a*=0.5; }
    return v;
}
vec3 palette(float t) {
    return 0.5 + 0.5*cos(6.28318*(t+vec3(0.0,0.3333,0.6667)));
}
void main() {
    vec4 src=texture(InputTexture,uv);
    float edge=min(min(uv.x,1.0-uv.x),min(uv.y,1.0-uv.y));
    float width=max(Thickness,0.001);
    float border=1.0-smoothstep(width,width+0.002,edge);
    float along=(uv.y<uv.x && uv.y<1.0-uv.x) ? uv.x :
                ((1.0-uv.x<uv.y && 1.0-uv.x<1.0-uv.y) ? 1.0-uv.y :
                ((uv.y<1.0-uv.y) ? 1.0-uv.x : uv.y));
    float across=edge/max(width,0.001);
    float t=max(Time,0.0);
    float speed=max(0.05,Time==0.0?1.0:1.0);
    float anim=floor(Animation*14.999+0.5);
    float phase=along*max(Spacing,4.0);
    float aTime=t;
    float move=0.0;
    if(anim<0.5) move=0.0;
    else if(anim<1.5) move=sin(t*2.0)*0.5+0.5;
    else if(anim<2.5) move=fract(t*0.18);
    else if(anim<3.5) move=fract(t*0.35);
    else if(anim<4.5) move=sin(t*3.0)*0.5+0.5;
    else if(anim<5.5) move=fract(t*0.12);
    else if(anim<6.5) move=fract(t*0.55);
    else if(anim<7.5) move=0.5+0.5*sin(t*1.2);
    else if(anim<8.5) move=fract(t*0.25);
    else if(anim<9.5) move=fract(t*0.08);
    else if(anim<10.5) move=0.5+0.5*sin(t*5.0);
    else if(anim<11.5) move=fract(t*0.42);
    else if(anim<12.5) move=fract(t*0.16);
    else if(anim<13.5) move=0.5+0.5*sin(t*0.7);
    else move=fract(t*0.30);

    float p=fract(phase);
    float d=min(p,1.0-p);
    float dotMask=1.0-smoothstep(DotSize,DotSize+0.025,d);
    float dashMask=1.0-smoothstep(0.23,0.28,abs(p-0.5));
    float pattern=1.0;
    float preset=floor(BorderPreset*14.999+0.5);
    if(preset<0.5) pattern=1.0;                                      // Solid
    else if(preset<1.5) pattern=dotMask;                              // Dot
    else if(preset<2.5) pattern=dashMask*(step(0.48,p)+step(p,0.52)); // Dot-dash
    else if(preset<3.5) pattern=1.0-smoothstep(0.35,0.48,abs(p-0.5));// Dash
    else if(preset<4.5) pattern=max(dotMask,1.0-smoothstep(0.08,0.14,abs(p-0.5)));
    else if(preset<5.5) pattern=0.55+0.45*sin(phase*6.28318);
    else if(preset<6.5) pattern=0.45+0.55*step(0.5,fract(phase*0.5));
    else if(preset<7.5) pattern=1.0-smoothstep(0.20,0.48,abs(fract(phase*0.5)-0.5));
    else if(preset<8.5) pattern=0.5+0.5*sin(phase*3.14159+move*6.28318);
    else if(preset<9.5) pattern=step(0.25,fract(phase*0.25));
    else if(preset<10.5) pattern=1.0-smoothstep(0.28,0.48,abs(fract(phase*0.5)-0.5));
    else if(preset<11.5) pattern=step(0.35,fract(phase*0.5));
    else if(preset<12.5) pattern=1.0-smoothstep(0.30,0.48,abs(fract(phase*0.5)-0.5));
    else if(preset<13.5) pattern=0.45+0.55*step(0.5,fract(phase*0.25+move));
    else pattern=0.55+0.45*noise2(vec2(phase*2.0,t*0.7));

    float animMask=1.0;
    if(anim<0.5) animMask=1.0;
    else if(anim<1.5) animMask=0.55+0.45*sin(t*4.0);
    else if(anim<2.5) animMask=0.35+0.65*step(0.45,fract(phase-move));
    else if(anim<3.5) animMask=0.4+0.6*step(0.35,fract(phase+move));
    else if(anim<4.5) animMask=0.55+0.45*sin(t*2.2+phase*0.5);
    else if(anim<5.5) animMask=0.35+0.65*step(0.5,fract(phase-move));
    else if(anim<6.5) animMask=0.25+0.75*step(0.35,fract(phase+move*2.0));
    else if(anim<7.5) animMask=0.45+0.55*sin(t*1.4+phase*0.3);
    else if(anim<8.5) animMask=0.5+0.5*sin(phase*2.0+t*3.0);
    else if(anim<9.5) animMask=0.35+0.65*step(0.5,fract(phase*0.5-move));
    else if(anim<10.5) animMask=0.55+0.45*sin(t*7.0+phase);
    else if(anim<11.5) animMask=0.25+0.75*step(0.5,fract(phase-move*2.0));
    else if(anim<12.5) animMask=0.4+0.6*step(0.25,fract(phase+move));
    else if(anim<13.5) animMask=0.6+0.4*sin(t+phase*1.8);
    else animMask=0.45+0.55*noise2(vec2(phase*2.5,t*2.0));

    vec3 col=BorderColor;
    if(Rainbow>0.5) col=palette(along*0.7+t*0.08);
    if(preset>2.5 && preset<3.5) { // Fire
        float flame=fbm(vec2(along*12.0,t*1.8+across*2.0));
        col=mix(vec3(0.9,0.05,0.005),vec3(1.0,0.72,0.04),flame);
        col=mix(col,vec3(1.0,0.95,0.55),smoothstep(0.72,0.95,flame));
    }
    float visible=border*pattern*animMask;
    float halo=border*pattern*max(Glow,0.0)*0.45;
    if(SliceEdge>0.5) {
        // FFGL receives the input texture, not Resolume composition slice metadata.
        // This mode emphasizes the four input-texture boundaries.
        visible=max(visible,1.0-smoothstep(width*0.45,width*0.45+0.002,edge));
    }
    vec3 outCol=mix(src.rgb,col*(1.0+halo*2.0),clamp(visible*Opacity,0.0,1.0));
    outCol+=col*halo*0.35;
    fragColor=vec4(outCol,src.a);
}
)";

VJDOXYSliceBorderPRO::VJDOXYSliceBorderPRO()
: borderPreset(0.0f), animation(0.0f), thickness(0.025f), glow(1.0f),
  red(0.1f), green(0.85f), blue(1.0f), opacity(1.0f),
  speed(1.0f), spacing(48.0f), dotSize(0.16f), rainbow(0.0f), sliceEdge(0.0f)
{
    SetMinInputs(1); SetMaxInputs(1);
    SetParamInfof(P_BORDER_PRESET, "Border_Preset_0-14", FF_TYPE_STANDARD);
    SetParamInfof(P_ANIMATION, "Animation_Preset_0-14", FF_TYPE_STANDARD);
    SetParamInfof(P_THICKNESS, "Thickness", FF_TYPE_STANDARD);
    SetParamInfof(P_GLOW, "Glow", FF_TYPE_STANDARD);
    SetParamInfof(P_RED, "Border_Red", FF_TYPE_RED);
    SetParamInfof(P_GREEN, "Border_Green", FF_TYPE_GREEN);
    SetParamInfof(P_BLUE, "Border_Blue", FF_TYPE_BLUE);
    SetParamInfof(P_OPACITY, "Opacity", FF_TYPE_STANDARD);
    SetParamInfof(P_SPEED, "Animation_Speed", FF_TYPE_STANDARD);
    SetParamInfof(P_SPACING, "Pattern_Spacing", FF_TYPE_STANDARD);
    SetParamInfof(P_DOT_SIZE, "Dot_Size", FF_TYPE_STANDARD);
    SetParamInfof(P_RAINBOW, "Rainbow_Colour", FF_TYPE_BOOLEAN);
    SetParamInfof(P_SLICE_EDGE, "Input_Edge_Emphasis", FF_TYPE_BOOLEAN);
}
FFResult VJDOXYSliceBorderPRO::InitGL(const FFGLViewportStruct* vp) {
    if(!shader.Compile(vertexShader,fragmentShader)) return FF_FAIL;
    if(!quad.Initialise()){ shader.FreeGLResources(); return FF_FAIL; }
    startTime=std::chrono::steady_clock::now();
    return CFFGLPlugin::InitGL(vp);
}
FFResult VJDOXYSliceBorderPRO::ProcessOpenGL(ProcessOpenGLStruct* pGL) {
    if(pGL->numInputTextures<1 || !pGL->inputTextures[0]) return FF_FAIL;
    float elapsed=std::chrono::duration<float>(std::chrono::steady_clock::now()-startTime).count()*speed;
    ScopedShaderBinding sb(shader.GetGLID());
    ScopedSamplerActivation sa(0);
    Scoped2DTextureBinding tb(pGL->inputTextures[0]->Handle);
    shader.Set("InputTexture",0);
    FFGLTexCoords uvMax=GetMaxGLTexCoords(*pGL->inputTextures[0]);
    shader.Set("MaxUV",uvMax.s,uvMax.t);
    shader.Set("Thickness",thickness); shader.Set("Glow",glow);
    shader.Set("Opacity",opacity); shader.Set("Time",elapsed);
    shader.Set("Spacing",spacing); shader.Set("DotSize",dotSize);
    shader.Set("BorderPreset",borderPreset/14.0f);
    shader.Set("Animation",animation/14.0f);
    shader.Set("Rainbow",rainbow); shader.Set("SliceEdge",sliceEdge);
    shader.Set("BorderColor",red,green,blue);
    quad.Draw();
    return FF_SUCCESS;
}
FFResult VJDOXYSliceBorderPRO::DeInitGL(){
    shader.FreeGLResources(); quad.Release(); return FF_SUCCESS;
}
FFResult VJDOXYSliceBorderPRO::SetFloatParameter(unsigned int i,float v){
    switch(i){
    case P_BORDER_PRESET: borderPreset=clampf(v,0.0f,14.0f); break;
    case P_ANIMATION: animation=clampf(v,0.0f,14.0f); break;
    case P_THICKNESS: thickness=0.001f+clampf(v,0.0f,1.0f)*0.199f; break;
    case P_GLOW: glow=clampf(v,0.0f,1.0f)*5.0f; break;
    case P_RED: red=clampf(v,0.0f,1.0f); break;
    case P_GREEN: green=clampf(v,0.0f,1.0f); break;
    case P_BLUE: blue=clampf(v,0.0f,1.0f); break;
    case P_OPACITY: opacity=clampf(v,0.0f,1.0f); break;
    case P_SPEED: speed=0.05f+clampf(v,0.0f,1.0f)*3.95f; break;
    case P_SPACING: spacing=4.0f+clampf(v,0.0f,1.0f)*156.0f; break;
    case P_DOT_SIZE: dotSize=0.02f+clampf(v,0.0f,1.0f)*0.43f; break;
    case P_RAINBOW: rainbow=v>0.5f?1.0f:0.0f; break;
    case P_SLICE_EDGE: sliceEdge=v>0.5f?1.0f:0.0f; break;
    default:return FF_FAIL;
    }
    return FF_SUCCESS;
}
float VJDOXYSliceBorderPRO::GetFloatParameter(unsigned int i){
    switch(i){
    case P_BORDER_PRESET:return borderPreset;
    case P_ANIMATION:return animation;
    case P_THICKNESS:return (thickness-0.001f)/0.199f;
    case P_GLOW:return glow/5.0f;
    case P_RED:return red;
    case P_GREEN:return green;
    case P_BLUE:return blue;
    case P_OPACITY:return opacity;
    case P_SPEED:return (speed-0.05f)/3.95f;
    case P_SPACING:return (spacing-4.0f)/156.0f;
    case P_DOT_SIZE:return (dotSize-0.02f)/0.43f;
    case P_RAINBOW:return rainbow;
    case P_SLICE_EDGE:return sliceEdge;
    default:return 0.0f;
    }
}
