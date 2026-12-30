#pragma once
#include <FFGLSDK.h>
#include <chrono>

class VJDOXYDotBulbBorderFX : public CFFGLPlugin
{
public:
    VJDOXYDotBulbBorderFX();
    FFResult InitGL(const FFGLViewportStruct* vp) override;
    FFResult ProcessOpenGL(ProcessOpenGLStruct* pGL) override;
    FFResult DeInitGL() override;
    FFResult SetFloatParameter(unsigned int index, float value) override;
    float GetFloatParameter(unsigned int index) override;
private:
    ffglex::FFGLShader shader;
    ffglex::FFGLScreenQuad quad;
    std::chrono::steady_clock::time_point startTime{};
    float bulbSize, spacing, thickness, glow, speed, blink;
};
