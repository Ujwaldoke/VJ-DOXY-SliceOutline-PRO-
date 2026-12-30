#include "VJDOXYSliceBorderFX.h"
using namespace ffglex;

enum Params : unsigned int { P_MODE, P_THICKNESS, P_BULBSIZE, P_SPACING, P_GLOW, P_RED, P_GREEN, P_BLUE, P_OPACITY };

static CFFGLPluginInfo PluginInfo(
    PluginFactory<VJDOXYSliceBorderFX>,
    "VJDX", 2, 1, 1, 0, FF_EFFECT,
    "VJ_DOXY Slice Border FX - Outline and LED dot border",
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
uniform float Mode, Thickness, BulbSize, Spacing, Glow, Opacity;
uniform vec3 BorderColor;
in vec2 uv;
out vec4 fragColor;
void main() {
    vec4 src = texture(InputTexture, uv);
    float edge = min(min(uv.x, 1.0-uv.x), min(uv.y, 1.0-uv.y));
    float outline = 1.0 - smoothstep(Thickness, Thickness + 0.002, edge);
    float horizontalEdge = 1.0 - smoothstep(Thickness, Thickness*2.0, min(uv.y,1.0-uv.y));
    float verticalEdge = 1.0 - smoothstep(Thickness, Thickness*2.0, min(uv.x,1.0-uv.x));
    float phaseX = abs(fract(uv.x * Spacing) - 0.5);
    float phaseY = abs(fract(uv.y * Spacing) - 0.5);
    float dotX = 1.0 - smoothstep(BulbSize, BulbSize + 0.018, phaseX);
    float dotY = 1.0 - smoothstep(BulbSize, BulbSize + 0.018, phaseY);
    float led = max(dotX * horizontalEdge, dotY * verticalEdge);
    float border = Mode < 0.5 ? outline : (Mode < 1.5 ? led : max(outline, led));
    float halo = led * max(Glow, 0.0) * 0.45;
    vec3 col = mix(src.rgb, BorderColor * (1.0 + halo), clamp(border * Opacity, 0.0, 1.0));
    fragColor = vec4(col, src.a);
}
)";

VJDOXYSliceBorderFX::VJDOXYSliceBorderFX()
: mode(2.0f), thickness(0.025f), bulbSize(0.16f), spacing(48.0f),
  glow(1.0f), red(0.1f), green(0.85f), blue(1.0f), opacity(1.0f)
{
    SetMinInputs(1); SetMaxInputs(1);
    SetParamInfof(P_MODE, "Mode", FF_TYPE_STANDARD);
    SetParamInfof(P_THICKNESS, "Border_Thickness", FF_TYPE_STANDARD);
    SetParamInfof(P_BULBSIZE, "LED_Bulb_Size", FF_TYPE_STANDARD);
    SetParamInfof(P_SPACING, "LED_Spacing", FF_TYPE_STANDARD);
    SetParamInfof(P_GLOW, "Glow", FF_TYPE_STANDARD);
    SetParamInfof(P_RED, "Border_Red", FF_TYPE_RED);
    SetParamInfof(P_GREEN, "Border_Green", FF_TYPE_GREEN);
    SetParamInfof(P_BLUE, "Border_Blue", FF_TYPE_BLUE);
    SetParamInfof(P_OPACITY, "Border_Opacity", FF_TYPE_STANDARD);
}
FFResult VJDOXYSliceBorderFX::InitGL(const FFGLViewportStruct* vp) {
    if(!shader.Compile(vertexShader, fragmentShader)) return FF_FAIL;
    if(!quad.Initialise()) { shader.FreeGLResources(); return FF_FAIL; }
    return CFFGLPlugin::InitGL(vp);
}
FFResult VJDOXYSliceBorderFX::ProcessOpenGL(ProcessOpenGLStruct* pGL) {
    if(pGL->numInputTextures < 1 || !pGL->inputTextures[0]) return FF_FAIL;
    ScopedShaderBinding sb(shader.GetGLID());
    ScopedSamplerActivation sa(0);
    Scoped2DTextureBinding tb(pGL->inputTextures[0]->Handle);
    shader.Set("InputTexture", 0);
    FFGLTexCoords uvMax = GetMaxGLTexCoords(*pGL->inputTextures[0]);
    shader.Set("MaxUV", uvMax.s, uvMax.t);
    shader.Set("Mode", mode); shader.Set("Thickness", thickness);
    shader.Set("BulbSize", bulbSize); shader.Set("Spacing", spacing);
    shader.Set("Glow", glow); shader.Set("BorderColor", red, green, blue);
    shader.Set("Opacity", opacity);
    quad.Draw();
    return FF_SUCCESS;
}
FFResult VJDOXYSliceBorderFX::DeInitGL() {
    shader.FreeGLResources(); quad.Release(); return FF_SUCCESS;
}
FFResult VJDOXYSliceBorderFX::SetFloatParameter(unsigned int i, float v) {
    switch(i) {
    case P_MODE: mode = v < 0.5f ? 0.0f : (v < 1.5f ? 1.0f : 2.0f); break;
    case P_THICKNESS: thickness = v; break; case P_BULBSIZE: bulbSize = v; break;
    case P_SPACING: spacing = v; break; case P_GLOW: glow = v; break;
    case P_RED: red = v; break; case P_GREEN: green = v; break; case P_BLUE: blue = v; break;
    case P_OPACITY: opacity = v; break; default: return FF_FAIL;
    }
    return FF_SUCCESS;
}
float VJDOXYSliceBorderFX::GetFloatParameter(unsigned int i) {
    switch(i) {
    case P_MODE: return mode; case P_THICKNESS: return thickness; case P_BULBSIZE: return bulbSize;
    case P_SPACING: return spacing; case P_GLOW: return glow; case P_RED: return red;
    case P_GREEN: return green; case P_BLUE: return blue; case P_OPACITY: return opacity;
    default: return 0.0f;
    }
}
