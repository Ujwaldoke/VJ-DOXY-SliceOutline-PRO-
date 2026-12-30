#include "VJDOXYDotBulbBorderFX.h"
#include <chrono>
#include <cmath>
using namespace ffglex;

enum Params : unsigned int { P_BULB_SIZE, P_SPACING, P_THICKNESS, P_GLOW, P_SPEED, P_BLINK };

static CFFGLPluginInfo PluginInfo(
    PluginFactory<VJDOXYDotBulbBorderFX>,
    "VJDB",
    "VJ_DOXY Dot Bulb Border FX",
    2, 1, 1, 0, FF_EFFECT,
    "Animated RGB LED border",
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
uniform float Thickness, BulbSize, Spacing, Glow, Time, Blink;
in vec2 uv;
out vec4 fragColor;
void main() {
    vec4 src = texture(InputTexture, uv);
    float edgeDist = min(min(uv.x, 1.0-uv.x), min(uv.y, 1.0-uv.y));
    float inBorder = 1.0 - smoothstep(Thickness, Thickness + 0.003, edgeDist);
    float along = (uv.x < Thickness || uv.x > 1.0-Thickness) ? uv.y : uv.x;
    float across = edgeDist;
    float cell = max(Spacing, 2.0);
    float phase = fract(along * cell);
    float d = abs(phase - 0.5);
    float radius = max(BulbSize, 0.015);
    float bulb = 1.0 - smoothstep(radius, radius + 0.018, d);
    bulb *= inBorder;
    float pulse = (Blink > 0.5) ? (0.55 + 0.45 * sin(Time * 5.0)) : 1.0;
    float t = Time * 1.2;
    vec3 rgb = 0.5 + 0.5 * cos(t + vec3(0.0, 2.094, 4.188) + along * 5.0);
    float halo = bulb * max(Glow, 0.0);
    vec3 led = rgb * (pulse + halo * 1.8);
    vec3 col = mix(src.rgb, led, clamp(bulb * pulse, 0.0, 1.0));
    col += rgb * halo * 0.35;
    fragColor = vec4(col, src.a);
}
)";

VJDOXYDotBulbBorderFX::VJDOXYDotBulbBorderFX()
: bulbSize(0.16f), spacing(48.0f), thickness(0.035f), glow(1.0f), speed(1.0f), blink(0.0f)
{
    SetMinInputs(1); SetMaxInputs(1);
    SetParamInfof(P_BULB_SIZE, "Bulb_Size", FF_TYPE_STANDARD);
    SetParamInfof(P_SPACING, "Bulb_Spacing", FF_TYPE_STANDARD);
    SetParamInfof(P_THICKNESS, "Border_Thickness", FF_TYPE_STANDARD);
    SetParamInfof(P_GLOW, "Glow_Intensity", FF_TYPE_STANDARD);
    SetParamInfof(P_SPEED, "Animation_Speed", FF_TYPE_STANDARD);
    SetParamInfof(P_BLINK, "Blink_Mode", FF_TYPE_BOOLEAN);
}

FFResult VJDOXYDotBulbBorderFX::InitGL(const FFGLViewportStruct* vp) {
    if(!shader.Compile(vertexShader, fragmentShader)) return FF_FAIL;
    if(!quad.Initialise()) { shader.FreeGLResources(); return FF_FAIL; }
    startTime = std::chrono::steady_clock::now();
    return CFFGLPlugin::InitGL(vp);
}
FFResult VJDOXYDotBulbBorderFX::ProcessOpenGL(ProcessOpenGLStruct* pGL) {
    if(pGL->numInputTextures < 1 || !pGL->inputTextures[0]) return FF_FAIL;
    const auto now = std::chrono::steady_clock::now();
    const float elapsed = std::chrono::duration<float>(now - startTime).count() * speed;
    ScopedShaderBinding sb(shader.GetGLID());
    ScopedSamplerActivation sa(0);
    Scoped2DTextureBinding tb(pGL->inputTextures[0]->Handle);
    shader.Set("InputTexture", 0);
    FFGLTexCoords uvMax = GetMaxGLTexCoords(*pGL->inputTextures[0]);
    shader.Set("MaxUV", uvMax.s, uvMax.t);
    shader.Set("Thickness", thickness); shader.Set("BulbSize", bulbSize);
    shader.Set("Spacing", spacing); shader.Set("Glow", glow);
    shader.Set("Time", elapsed); shader.Set("Blink", blink);
    quad.Draw();
    return FF_SUCCESS;
}
FFResult VJDOXYDotBulbBorderFX::DeInitGL() {
    shader.FreeGLResources(); quad.Release(); return FF_SUCCESS;
}
FFResult VJDOXYDotBulbBorderFX::SetFloatParameter(unsigned int i, float v) {
    switch(i) {
    case P_BULB_SIZE: bulbSize = v; break;
    case P_SPACING: spacing = v; break;
    case P_THICKNESS: thickness = v; break;
    case P_GLOW: glow = v; break;
    case P_SPEED: speed = v; break;
    case P_BLINK: blink = v; break;
    default: return FF_FAIL;
    }
    return FF_SUCCESS;
}
float VJDOXYDotBulbBorderFX::GetFloatParameter(unsigned int i) {
    switch(i) {
    case P_BULB_SIZE: return bulbSize;
    case P_SPACING: return spacing;
    case P_THICKNESS: return thickness;
    case P_GLOW: return glow;
    case P_SPEED: return speed;
    case P_BLINK: return blink;
    default: return 0.0f;
    }
}
