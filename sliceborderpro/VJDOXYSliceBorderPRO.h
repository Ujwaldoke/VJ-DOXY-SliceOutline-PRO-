#pragma once
#include <FFGLSDK.h>
#include <chrono>
#include <algorithm>

class VJDOXYSliceBorderPRO : public CFFGLPlugin
{
public:
    VJDOXYSliceBorderPRO();
    FFResult InitGL(const FFGLViewportStruct* vp) override;
    FFResult ProcessOpenGL(ProcessOpenGLStruct* pGL) override;
    FFResult DeInitGL() override;
    FFResult SetFloatParameter(unsigned int index, float value) override;
    float GetFloatParameter(unsigned int index) override;
private:
    ffglex::FFGLShader shader;
    ffglex::FFGLScreenQuad quad;
    std::chrono::steady_clock::time_point startTime{};
    float borderPreset, animation, thickness, glow;
    float red, green, blue, opacity, speed, spacing, dotSize, rainbow, sliceEdge;
};
