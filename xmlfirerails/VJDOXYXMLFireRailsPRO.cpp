#include "VJDOXYXMLFireRailsPRO.h"
#include <chrono>
#include <cmath>
using namespace ffglex;

enum Params : unsigned int { P_THICKNESS, P_HEIGHT, P_INTENSITY, P_SPEED, P_DENSITY, P_RAILS, P_GLOW, P_SMOKE };
static CFFGLPluginInfo PluginInfo(
    PluginFactory<VJDOXYXMLFireRailsPRO>, "XFRP", "VJ_DOXY XML FIRE RAILS PRO",
    2, 1, 1, 0, FF_EFFECT, "Animated fire border rails", "VJ_DOXY"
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
uniform float Time, Thickness, Height, Intensity, Density, Rails, Glow, Smoke;
in vec2 uv; out vec4 fragColor;
float hash(vec2 p){ return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453); }
float noise(vec2 p){ vec2 i=floor(p), f=fract(p); f=f*f*(3.0-2.0*f);
 return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+vec2(1,1)),f.x),f.y); }
void main(){
 vec4 src=texture(InputTexture,uv);
 float edge=min(min(uv.x,1.0-uv.x),min(uv.y,1.0-uv.y));
 float along=(uv.x<0.08||uv.x>0.92)?uv.y:uv.x;
 float band=0.0;
 for(int i=0;i<3;i++){ if(float(i)<Rails) band=max(band,1.0-smoothstep(Thickness*0.30,Thickness*0.30+0.003,abs(edge-(Thickness*0.34+float(i)*Thickness*0.55)))); }
 float n=noise(vec2(along*Density*8.0,uv.y*11.0-Time*2.0));
 float n2=noise(vec2(along*Density*19.0-Time*0.7,uv.y*21.0+Time*1.4));
 float flame=band*smoothstep(0.0,0.75,n*0.72+n2*0.55)*exp(-max(edge,0.0)/max(Height,0.005));
 float flick=0.65+0.35*sin(Time*9.0+along*73.0+n*8.0);
 flame=clamp(flame*flick*Intensity,0.0,1.0);
 vec3 fire=mix(vec3(0.65,0.015,0.001),vec3(1.0,0.22,0.008),clamp(n*1.5,0.0,1.0));
 fire=mix(fire,vec3(1.0,0.88,0.25),pow(clamp(n2,0.0,1.0),3.0));
 float ember=noise(vec2(along*Density*33.0-Time*2.8,uv.y*34.0));
 fire+=vec3(1.0,0.32,0.04)*step(0.91,ember)*flame;
 float halo=band*Glow*0.16*(0.5+n);
 vec3 col=src.rgb+fire*flame+vec3(0.22,0.035,0.002)*halo;
 if(Smoke>0.5){ float s=noise(vec2(along*Density*5.0,uv.y*5.0-Time*0.3))*band*0.10; col=mix(col,vec3(0.18),s*Smoke); }
 fragColor=vec4(col,src.a);
}
)";
VJDOXYXMLFireRailsPRO::VJDOXYXMLFireRailsPRO()
: thickness(0.035f), height(0.16f), intensity(1.0f), speed(1.0f), density(1.0f), rails(2.0f), glow(1.0f), smoke(0.0f) {
 SetMinInputs(1); SetMaxInputs(1);
 SetParamInfof(P_THICKNESS,"Rail_Thickness",FF_TYPE_STANDARD);
 SetParamInfof(P_HEIGHT,"Flame_Height",FF_TYPE_STANDARD);
 SetParamInfof(P_INTENSITY,"Fire_Intensity",FF_TYPE_STANDARD);
 SetParamInfof(P_SPEED,"Fire_Speed",FF_TYPE_STANDARD);
 SetParamInfof(P_DENSITY,"Fire_Density",FF_TYPE_STANDARD);
 SetParamInfof(P_RAILS,"Fire_Rails_1_to_3",FF_TYPE_STANDARD);
 SetParamInfof(P_GLOW,"Glow",FF_TYPE_STANDARD);
 SetParamInfof(P_SMOKE,"Smoke",FF_TYPE_BOOLEAN);
}
FFResult VJDOXYXMLFireRailsPRO::InitGL(const FFGLViewportStruct* vp){
 if(!shader.Compile(vertexShader,fragmentShader)) return FF_FAIL;
 if(!quad.Initialise()){shader.FreeGLResources();return FF_FAIL;}
 startTime=std::chrono::steady_clock::now(); return CFFGLPlugin::InitGL(vp);
}
FFResult VJDOXYXMLFireRailsPRO::ProcessOpenGL(ProcessOpenGLStruct* pGL){
 if(pGL->numInputTextures<1||!pGL->inputTextures[0]) return FF_FAIL;
 float t=std::chrono::duration<float>(std::chrono::steady_clock::now()-startTime).count()*speed;
 ScopedShaderBinding sb(shader.GetGLID()); ScopedSamplerActivation sa(0); Scoped2DTextureBinding tb(pGL->inputTextures[0]->Handle);
 shader.Set("InputTexture",0); FFGLTexCoords m=GetMaxGLTexCoords(*pGL->inputTextures[0]); shader.Set("MaxUV",m.s,m.t);
 shader.Set("Time",t); shader.Set("Thickness",thickness); shader.Set("Height",height); shader.Set("Intensity",intensity);
 shader.Set("Density",density); shader.Set("Rails",rails); shader.Set("Glow",glow); shader.Set("Smoke",smoke);
 quad.Draw(); return FF_SUCCESS;
}
FFResult VJDOXYXMLFireRailsPRO::DeInitGL(){shader.FreeGLResources();quad.Release();return FF_SUCCESS;}
FFResult VJDOXYXMLFireRailsPRO::SetFloatParameter(unsigned int i,float v){
 switch(i){case P_THICKNESS:thickness=v;break;case P_HEIGHT:height=v;break;case P_INTENSITY:intensity=v;break;case P_SPEED:speed=v;break;case P_DENSITY:density=v;break;case P_RAILS:rails=std::max(1.0f,std::min(3.0f,std::round(v)));break;case P_GLOW:glow=v;break;case P_SMOKE:smoke=v;break;default:return FF_FAIL;} return FF_SUCCESS;
}
float VJDOXYXMLFireRailsPRO::GetFloatParameter(unsigned int i){
 switch(i){case P_THICKNESS:return thickness;case P_HEIGHT:return height;case P_INTENSITY:return intensity;case P_SPEED:return speed;case P_DENSITY:return density;case P_RAILS:return rails;case P_GLOW:return glow;case P_SMOKE:return smoke;default:return 0.0f;}
}
