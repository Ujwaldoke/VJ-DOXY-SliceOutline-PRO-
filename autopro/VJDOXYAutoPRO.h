#pragma once
#include <FFGLSDK.h>
#include <chrono>
class VJDOXYAutoPRO : public CFFGLPlugin {
public:
 VJDOXYAutoPRO();
 FFResult InitGL(const FFGLViewportStruct* vp) override;
 FFResult ProcessOpenGL(ProcessOpenGLStruct* p) override;
 FFResult DeInitGL() override;
 FFResult SetFloatParameter(unsigned int index,float value) override;
 float GetFloatParameter(unsigned int index) override;
private:
 ffglex::FFGLShader shader; ffglex::FFGLScreenQuad quad;
 std::chrono::steady_clock::time_point start{};
 float mode,preset,anim,width,glow,speed,density,gap,trail,red,green,blue,opacity,colorMode,direction,softness,pulse,randomize,sync,xmlAuto;
};