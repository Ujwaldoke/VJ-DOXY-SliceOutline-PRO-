#pragma once
#include <FFGLSDK.h>

class VJDOXYSliceBorderFX : public CFFGLPlugin
{
public:
    VJDOXYSliceBorderFX();
    FFResult InitGL(const FFGLViewportStruct* vp) override;
    FFResult ProcessOpenGL(ProcessOpenGLStruct* pGL) override;
    FFResult DeInitGL() override;
    FFResult SetFloatParameter(unsigned int index, float value) override;
    float GetFloatParameter(unsigned int index) override;
private:
    ffglex::FFGLShader shader;
    ffglex::FFGLScreenQuad quad;
    float mode, thickness, bulbSize, spacing, glow, red, green, blue, opacity;
};
