#include "VJDOXYAutoPRO.h"
#include <chrono>
#include <cmath>
#include <string>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <windows.h>
#include <commdlg.h>
#pragma comment(lib, "Comdlg32.lib")

using namespace ffglex;
static inline float cf(float v,float a,float b){return v<a?a:(v>b?b:v);}
enum P : unsigned int {
 P_MODE,P_PRESET,P_ANIM,P_WIDTH,P_GLOW,P_SPEED,P_DENSITY,P_GAP,P_TRAIL,
 P_R,P_G,P_B,P_OPACITY,P_COLOR_MODE,P_DIRECTION,P_SOFTNESS,P_PULSE,
 P_RANDOM,P_SYNC,P_XML_LOAD,P_XML_AUTO,P_COUNT
};
static CFFGLPluginInfo PluginInfo(PluginFactory<VJDOXYAutoPRO>,
 "VDAP","VJ_DOXY AUTO PRO ENGINE",2,1,1,0,FF_EFFECT,
 "Multi-mode VJ border and animation engine with automatic Resolume XML discovery","VJ_DOXY");

static int gSliceCount=0;
static bool gXmlFound=false;
static std::chrono::steady_clock::time_point gScanAt{};
static std::string gXmlPath;
static bool gManualXml=false;

static void considerXml(const std::string& path, FILETIME& bestTime) {
 WIN32_FILE_ATTRIBUTE_DATA d{};
 if(!GetFileAttributesExA(path.c_str(),GetFileExInfoStandard,&d)) return;
 if(CompareFileTime(&d.ftLastWriteTime,&bestTime)<=0) return;
 std::ifstream f(path.c_str(),std::ios::binary); if(!f) return;
 std::ostringstream ss; ss<<f.rdbuf(); std::string s=ss.str();
 if(s.find("<XmlState")==std::string::npos) return;
 int n=0; size_t pos=0;
 while((pos=s.find("<Slice ",pos))!=std::string::npos){++n;pos+=7;}
 if(n<=0) return;
 bestTime=d.ftLastWriteTime; gSliceCount=n; gXmlFound=true; gXmlPath=path;
}
static bool loadXmlFile(const std::string& path) {
 std::ifstream f(path.c_str(),std::ios::binary); if(!f) return false;
 std::ostringstream ss; ss<<f.rdbuf(); std::string s=ss.str();
 if(s.find("<XmlState")==std::string::npos) return false;
 int n=0; size_t pos=0;
 while((pos=s.find("<Slice ",pos))!=std::string::npos){++n;pos+=7;}
 if(n<=0) return false;
 gSliceCount=n; gXmlFound=true; gXmlPath=path; gManualXml=true; return true;
}
static void openXmlPicker() {
 char path[MAX_PATH]={0};
 OPENFILENAMEA ofn{}; ofn.lStructSize=sizeof(ofn); ofn.lpstrFile=path;
 ofn.nMaxFile=MAX_PATH; ofn.lpstrFilter="Resolume XML (*.xml)\0*.xml\0All files (*.*)\0*.*\0";
 ofn.nFilterIndex=1; ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 ofn.lpstrTitle="Load Resolume Advanced Output XML";
 if(GetOpenFileNameA(&ofn)) loadXmlFile(path);
}
static void scanDir(const std::string& dir, FILETIME& bestTime) {
 if(dir.empty()) return;
 WIN32_FIND_DATAA fd{}; HANDLE h=FindFirstFileA((dir+"\\*.xml").c_str(),&fd);
 if(h!=INVALID_HANDLE_VALUE){
  do { if(!(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)) considerXml(dir+"\\"+fd.cFileName,bestTime); } while(FindNextFileA(h,&fd));
  FindClose(h);
 }
}
static void autoDetectXml(){
 auto now=std::chrono::steady_clock::now();
 if(gScanAt.time_since_epoch().count()!=0 && std::chrono::duration_cast<std::chrono::seconds>(now-gScanAt).count()<3) return;
 gScanAt=now; FILETIME best{}; char b[MAX_PATH]{};
 DWORD n=GetEnvironmentVariableA("USERPROFILE",b,MAX_PATH);
 if(n && n<MAX_PATH){
  std::string u=b; scanDir(u+"\\Desktop",best); scanDir(u+"\\Documents",best); scanDir(u+"\\Downloads",best);
 }
 n=GetEnvironmentVariableA("APPDATA",b,MAX_PATH);
 if(n && n<MAX_PATH) scanDir(std::string(b)+"\\Resolume",best);
}

static const char* vs=R"(#version 410 core
uniform vec2 MaxUV; layout(location=0) in vec4 vPosition; layout(location=1) in vec2 vUV;
out vec2 uv; void main(){gl_Position=vPosition;uv=vUV*MaxUV;})";
static const char* fs=R"(#version 410 core
uniform sampler2D InputTexture; uniform float Time,Mode,Preset,Anim,Width,Glow,Speed,Density,Gap,Trail,Opacity,ColorMode,Direction,Softness,Pulse,Randomize,Sync,SliceCount;
uniform vec3 BaseColor; in vec2 uv; out vec4 fragColor;
float hash(vec2 p){p=fract(p*vec2(123.34,456.21));p+=dot(p,p+45.32);return fract(p.x*p.y);}
float noise(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+vec2(1,1)),f.x),f.y);}
float fbm(vec2 p){float v=0.,a=.5;for(int i=0;i<4;i++){v+=a*noise(p);p*=2.02;a*=.5;}return v;}
vec3 pal(float t){return .5+.5*cos(6.28318*(t+vec3(0.,.333,.667)));}
void main(){
 vec4 src=texture(InputTexture,uv); float edge=min(min(uv.x,1.-uv.x),min(uv.y,1.-uv.y));
 float w=max(.001,Width); float border=1.-smoothstep(w,w+max(.0005,Softness*.01),edge);
 float along=uv.x; if(uv.y<uv.x && uv.y<1.-uv.x)along=uv.x; else if(1.-uv.x<uv.y && 1.-uv.x<1.-uv.y)along=1.-uv.y; else if(uv.y<1.-uv.y)along=1.-uv.x; else along=uv.y;
 float t=Time*Speed*(Direction>.5?-1.:1.); float phase=along*max(4.,Density)*max(.2,SliceCount/8.);
 float p=fract(phase+t*.12); float d=min(p,1.-p);
 float dots=1.-smoothstep(Gap*.12,Gap*.12+.025,d);
 float dash=1.-smoothstep(.18,.28,abs(p-.5));
 float pulse=.55+.45*sin(t*4.+phase*6.283);
 float fire=fbm(vec2(along*13.,t*1.8+edge*50.));
 float mode=floor(Mode*21.99+.5), pre=floor(Preset*19.99+.5), an=floor(Anim*15.99+.5);
 float move=fract(t*(.08+.025*an)); float anim=1.;
 if(an==1.)anim=pulse; else if(an==2.)anim=step(.42,fract(phase-move)); else if(an==3.)anim=step(.42,fract(phase+move)); else if(an==4.)anim=.4+.6*abs(sin(t*2.+phase)); else if(an==5.)anim=1.-smoothstep(0.,Trail*.3,abs(fract(phase-move)-.5)); else if(an==6.)anim=step(.5,fract(phase*.5-move)); else if(an==7.)anim=.5+.5*sin(t*6.+phase*2.); else if(an==8.)anim=step(.3,fract(phase*2.-move)); else if(an==9.)anim=.5+.5*sin(t+phase*8.); else if(an==10.)anim=step(.55,noise(vec2(phase,t))); else if(an==11.)anim=.35+.65*fract(phase-move); else if(an==12.)anim=.5+.5*cos(t*1.4+phase*3.); else if(an==13.)anim=step(.6,fract(phase*.25-move)); else if(an==14.)anim=.5+.5*sin(t*9.); else if(an==15.)anim=fbm(vec2(phase,t));
 float pat=1.;
 if(pre==1.)pat=dots; else if(pre==2.)pat=dash; else if(pre==3.)pat=max(dots,dash); else if(pre==4.)pat=.55+.45*sin(phase*6.283); else if(pre==5.)pat=step(.5,fract(phase*.5)); else if(pre==6.)pat=1.-smoothstep(.2,.48,abs(fract(phase*.5)-.5)); else if(pre==7.)pat=.4+.6*noise(vec2(phase,t)); else if(pre==8.)pat=step(.35,fract(phase*.25)); else if(pre==9.)pat=.5+.5*sin(phase*3.14+move*6.28); else if(pre>=10.)pat=max(dots,.35+.65*noise(vec2(phase*pre*.1,t)));
 vec3 c=BaseColor;
 if(ColorMode>.01){c=pal(along*.8+t*.035);if(ColorMode> .65)c=pal(floor(phase*2.)*.13+t*.03);}
 if(mode==1.){pat=dots; c=mix(c,vec3(1.),.12);}
 else if(mode==2.)pat=dash;
 else if(mode==3.){float f=fire;c=mix(vec3(1.,.08,.005),vec3(1.,.78,.03),f);c=mix(c,vec3(1.,.95,.6),smoothstep(.7,.95,f));}
 else if(mode==4.){c=pal(along+t*.06);pat=max(dots,pulse);}
 else if(mode==5.){c=mix(vec3(.02,.1,1.),vec3(.1,1.,1.),pulse);pat=max(dash,pulse);}
 else if(mode==6.){pat=max(dots,step(.85,noise(vec2(phase*3.,t*2.))));}
 else if(mode==7.){pat=step(.82,noise(vec2(phase*2.,t*3.)));}
 else if(mode==8.){pat=1.-smoothstep(.0,.18,abs(fract(phase-move)-.5));}
 else if(mode==9.){c=pal(phase*.08+t*.05);pat=.5+.5*sin(phase*2.+t*4.);}
 else if(mode==10.){pat=.5+.5*sin(phase*4.+t*7.);}
 else if(mode==11.){pat=max(dots,step(.72,noise(vec2(phase,t))));}
 else if(mode==12.){c=mix(vec3(1.,.1,.01),vec3(1.,.8,.02),fire);pat=.3+.7*fire;}
 else if(mode==13.){pat=step(.5,fract(phase*.5+t*.1));}
 else if(mode==14.){pat=1.-smoothstep(0.,.22,abs(fract(phase-t*.1)-.5));}
 else if(mode==15.){pat=.45+.55*noise(vec2(phase*2.,t));}
 else if(mode==16.){c=pal(along*.9+t*.1);pat=max(dash,dots*.5);}
 else if(mode==17.){pat=.5+.5*sin(phase*2.5+t*2.);}
 else if(mode==18.){pat=step(.65,fract(phase*.25-t*.08));}
 else if(mode==19.){c=pal(t*.1+along*.15);pat=max(dots,.5+.5*sin(t*5.));}
 else if(mode==20.){pat=1.-smoothstep(.1,.3,abs(fract(phase*.5+t*.08)-.5));}
 else if(mode==21.){c=mix(vec3(.2,.5,1.),vec3(1.,.1,.5),fire);pat=.4+.6*fbm(vec2(phase,t));}
 float v=border*pat*anim*(.8+.2*Pulse); float halo=border*pat*Glow*.55;
 vec3 outc=mix(src.rgb,c*(1.+halo*2.),clamp(v*Opacity,0.,1.));outc+=c*halo*.35;
 fragColor=vec4(outc,src.a);
})";

VJDOXYAutoPRO::VJDOXYAutoPRO():mode(0),preset(0),anim(2),width(.025f),glow(.7f),speed(.35f),density(.35f),gap(.35f),trail(.4f),red(.05f),green(.8f),blue(1.f),opacity(1.f),colorMode(0),direction(0),softness(.2f),pulse(.5f),randomize(0),sync(1),xmlAuto(1){
 SetMinInputs(1);SetMaxInputs(1);
 const char* names[P_COUNT]={"Effect_Mode_22","Style_Preset_20","Animation_Mode_16","Border_Width","Glow","Speed","Density","Gap","Trail_Length","Red","Green","Blue","Opacity","Color_Mode","Direction_Reverse","Edge_Softness","Pulse_Intensity","Randomize","Global_Sync","Load_XML","Auto_XML_Detect"};
 for(unsigned i=0;i<P_COUNT;i++)SetParamInfof(i,names[i],(i>=P_R&&i<=P_B)?(i==P_R?FF_TYPE_RED:(i==P_G?FF_TYPE_GREEN:FF_TYPE_BLUE)):FF_TYPE_STANDARD);
}
FFResult VJDOXYAutoPRO::InitGL(const FFGLViewportStruct* vp){if(!shader.Compile(vs,fs))return FF_FAIL;if(!quad.Initialise()){shader.FreeGLResources();return FF_FAIL;}start=std::chrono::steady_clock::now();autoDetectXml();return CFFGLPlugin::InitGL(vp);}
FFResult VJDOXYAutoPRO::ProcessOpenGL(ProcessOpenGLStruct* p){
 if(!p->numInputTextures||!p->inputTextures[0])return FF_FAIL;if(xmlAuto>.5f && !gManualXml)autoDetectXml();
 float t=std::chrono::duration<float>(std::chrono::steady_clock::now()-start).count();
 ScopedShaderBinding sb(shader.GetGLID());ScopedSamplerActivation sa(0);Scoped2DTextureBinding tb(p->inputTextures[0]->Handle);
 shader.Set("InputTexture",0);FFGLTexCoords uv=GetMaxGLTexCoords(*p->inputTextures[0]);shader.Set("MaxUV",uv.s,uv.t);
 shader.Set("Time",t);shader.Set("Mode",mode/21.f);shader.Set("Preset",preset/19.f);shader.Set("Anim",anim/15.f);shader.Set("Width",width);shader.Set("Glow",glow*4.f);shader.Set("Speed",.15f+speed*4.f);shader.Set("Density",8.f+density*150.f);shader.Set("Gap",.1f+gap);shader.Set("Trail",.1f+trail*2.f);shader.Set("Opacity",opacity);shader.Set("ColorMode",colorMode);shader.Set("Direction",direction);shader.Set("Softness",softness);shader.Set("Pulse",pulse);shader.Set("Randomize",randomize);shader.Set("Sync",sync);shader.Set("SliceCount",gXmlFound?(float)cf((float)gSliceCount,1.f,128.f):8.f);shader.Set("BaseColor",red,green,blue);quad.Draw();return FF_SUCCESS;
}
FFResult VJDOXYAutoPRO::DeInitGL(){shader.FreeGLResources();quad.Release();return FF_SUCCESS;}
FFResult VJDOXYAutoPRO::SetFloatParameter(unsigned i,float v){
 v=cf(v,0.f,1.f);switch(i){case P_MODE:mode=v;break;case P_PRESET:preset=v;break;case P_ANIM:anim=v;break;case P_WIDTH:width=.002f+v*.12f;break;case P_GLOW:glow=v;break;case P_SPEED:speed=v;break;case P_DENSITY:density=v;break;case P_GAP:gap=v;break;case P_TRAIL:trail=v;break;case P_R:red=v;break;case P_G:green=v;break;case P_B:blue=v;break;case P_OPACITY:opacity=v;break;case P_COLOR_MODE:colorMode=v;break;case P_DIRECTION:direction=v;break;case P_SOFTNESS:softness=v;break;case P_PULSE:pulse=v;break;case P_RANDOM:randomize=v;break;case P_SYNC:sync=v;break;case P_XML_LOAD:if(v>.5f)openXmlPicker();break;case P_XML_AUTO:xmlAuto=v;if(v>.5f)gManualXml=false;break;default:return FF_FAIL;}return FF_SUCCESS;
}
float VJDOXYAutoPRO::GetFloatParameter(unsigned i){switch(i){case P_MODE:return mode;case P_PRESET:return preset;case P_ANIM:return anim;case P_WIDTH:return (width-.002f)/.12f;case P_GLOW:return glow;case P_SPEED:return speed;case P_DENSITY:return density;case P_GAP:return gap;case P_TRAIL:return trail;case P_R:return red;case P_G:return green;case P_B:return blue;case P_OPACITY:return opacity;case P_COLOR_MODE:return colorMode;case P_DIRECTION:return direction;case P_SOFTNESS:return softness;case P_PULSE:return pulse;case P_RANDOM:return randomize;case P_SYNC:return sync;case P_XML_LOAD:return 0.f;case P_XML_AUTO:return xmlAuto;default:return 0.f;}}
