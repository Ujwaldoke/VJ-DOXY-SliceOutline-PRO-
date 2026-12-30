#include <windows.h>
#include <commdlg.h>
#include <bcrypt.h>
#include <wincrypt.h>
#include <vector>
#include <cstring>
#pragma comment(lib, "Bcrypt.lib")
#pragma comment(lib, "Crypt32.lib")
#pragma comment(lib, "Advapi32.lib")
#include "VJDOXYAutoPRO.h"
#include <chrono>
#include <cmath>
#include <string>
#include <fstream>
#include <sstream>
#include <algorithm>

using namespace ffglex;
static inline float cf(float v,float a,float b){return v<a?a:(v>b?b:v);}
enum P : unsigned int {
 P_MODE,P_PRESET,P_ANIM,P_WIDTH,P_GLOW,P_SPEED,P_DENSITY,P_GAP,P_TRAIL,
 P_R,P_G,P_B,P_OPACITY,P_COLOR_MODE,P_DIRECTION,P_SOFTNESS,P_PULSE,
 P_RANDOM,P_SYNC,P_XML_LOAD,P_XML_AUTO,P_MACHINE_EXPORT,P_LICENSE_IMPORT,P_COUNT
};
static CFFGLPluginInfo PluginInfo(PluginFactory<VJDOXYAutoPRO>,
 "VDAP","VJ_DOXY AUTO PRO ENGINE",2,1,1,0,FF_EFFECT,
 "Multi-mode VJ border and animation engine with automatic Resolume XML discovery","VJ_DOXY");

static int gSliceCount=0;
static bool gXmlFound=false;
static std::chrono::steady_clock::time_point gScanAt{};
static std::string gXmlPath;
static bool gManualXml=false;
static bool gLicenseValid=false;
static std::string gMachineId;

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

static const BYTE kRsaModulus[256]={
0xab,0x08,0xbd,0x16,0xd9,0x09,0x73,0xae,0x7a,0xc6,0xd9,0xa3,0xf0,0x0a,0x91,0x1e,
0x5c,0xc5,0xb3,0x07,0xa5,0x56,0x26,0xc6,0x4a,0x6a,0xd3,0xfc,0x3a,0xe8,0x03,0xda,
0xe8,0x2f,0x65,0xd5,0x0e,0x16,0x43,0xcc,0x79,0x2f,0x9d,0x00,0xa9,0xc4,0xe4,0x6c,
0x37,0x26,0x9e,0xc5,0x43,0x9a,0x04,0x34,0x1c,0x95,0xb0,0xf0,0xb8,0x66,0x14,0x01,
0x9d,0x6e,0xe8,0x81,0x05,0x96,0x07,0xfe,0xa3,0x48,0xdc,0xc2,0x38,0x07,0xea,0x36,
0xdf,0x79,0x88,0x47,0xce,0x7c,0x5a,0xdc,0x14,0xcf,0x6b,0xce,0x5d,0x26,0x51,0x49,
0x5e,0xa1,0x7f,0x1f,0x19,0x0d,0xab,0x4c,0xc3,0x9c,0xb7,0x9b,0x70,0x05,0xcf,0x6d,
0x6d,0x16,0xd1,0x90,0xd7,0xd3,0xc4,0xcd,0xf9,0xbd,0xf3,0x52,0x5d,0xa1,0xe9,0x8d,
0x00,0xa7,0x93,0x4d,0x0f,0x45,0x83,0x7d,0x73,0x85,0x58,0x19,0xc9,0x6f,0xc9,0xf1,
0xa9,0x95,0xb9,0xbb,0xd3,0xc7,0xb6,0x3a,0x78,0xad,0x93,0xa0,0x34,0xa5,0x0e,0xe8,
0xf3,0x4d,0xc4,0xba,0xd0,0x4e,0x89,0x1b,0x0c,0x64,0xa3,0x27,0xe6,0xd0,0xb3,0xc5,
0x1d,0x2a,0x1b,0x67,0x8d,0x63,0x57,0x24,0xd1,0xc4,0x79,0xf4,0x98,0x74,0x11,0xe2,
0xb4,0x85,0xde,0xdc,0x77,0x2d,0xe6,0x11,0x22,0x36,0x97,0x57,0x2d,0xfc,0x2e,0xc2,
0x82,0x64,0x10,0x57,0x41,0xc5,0x7e,0x5a,0x8b,0x9b,0xf1,0x40,0x7e,0xa3,0x71,0xfc,
0xf0,0xea,0x69,0x70,0xc5,0x30,0xbb,0x8d,0x47,0x5c,0x9c,0x1e,0x47,0x18,0x41,0x2d,
0xc7,0xfd,0xc7,0x58,0x18,0x38,0x10,0x28,0xfa,0x97,0x6f,0xa4,0xb1,0x8c,0x8b,0x25};
static std::string hexLower(const BYTE* p,size_t n){static const char*h="0123456789ABCDEF";std::string o;for(size_t i=0;i<n;i++){o+=h[p[i]>>4];o+=h[p[i]&15];}return o;}
static bool sha256(const BYTE* data,ULONG len,BYTE out[32]){
 BCRYPT_ALG_HANDLE a=nullptr;BCRYPT_HASH_HANDLE h=nullptr;DWORD objLen=0,got=0;std::vector<BYTE> obj;
 if(BCryptOpenAlgorithmProvider(&a,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return false;
 bool ok=false;
 if(BCryptGetProperty(a,BCRYPT_OBJECT_LENGTH,(PUCHAR)&objLen,sizeof(objLen),&got,0)>=0){
  obj.resize(objLen);
  if(BCryptCreateHash(a,&h,obj.data(),objLen,nullptr,0,0)>=0 &&
     BCryptHashData(h,(PUCHAR)data,len,0)>=0 &&
     BCryptFinishHash(h,out,32,0)>=0)ok=true;
 }
 if(h)BCryptDestroyHash(h);BCryptCloseAlgorithmProvider(a,0);return ok;
}
static std::string getMachineId(){
 char guid[128]={0};DWORD n=sizeof(guid);
 if(RegGetValueA(HKEY_LOCAL_MACHINE,"SOFTWARE\\Microsoft\\Cryptography","MachineGuid",RRF_RT_REG_SZ,nullptr,guid,&n)!=ERROR_SUCCESS)return "VDX-UNAVAILABLE";
 BYTE digest[32]{};if(!sha256((BYTE*)guid,(ULONG)strlen(guid),digest))return "VDX-UNAVAILABLE";
 return "VDX-"+hexLower(digest,8);
}
static bool verifyLicense(const std::string& payload,const std::string& sig64){
 DWORD sigLen=0;if(!CryptStringToBinaryA(sig64.c_str(),0,CRYPT_STRING_BASE64,nullptr,&sigLen,nullptr,nullptr)||sigLen!=256)return false;
 std::vector<BYTE> sig(sigLen);if(!CryptStringToBinaryA(sig64.c_str(),0,CRYPT_STRING_BASE64,sig.data(),&sigLen,nullptr,nullptr))return false;
 BYTE hash[32]{};if(!sha256((BYTE*)payload.data(),(ULONG)payload.size(),hash))return false;
 BCRYPT_ALG_HANDLE alg=nullptr;BCRYPT_KEY_HANDLE key=nullptr;bool ok=false;
 if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_RSA_ALGORITHM,nullptr,0)<0)return false;
 BCRYPT_RSAKEY_BLOB hdr{};hdr.Magic=BCRYPT_RSAPUBLIC_MAGIC;hdr.BitLength=2048;hdr.cbPublicExp=3;hdr.cbModulus=256;
 std::vector<BYTE> blob(sizeof(hdr)+3+256);memcpy(blob.data(),&hdr,sizeof(hdr));blob[sizeof(hdr)]=0x01;blob[sizeof(hdr)+1]=0x00;blob[sizeof(hdr)+2]=0x01;memcpy(blob.data()+sizeof(hdr)+3,kRsaModulus,256);
 if(BCryptImportKeyPair(alg,nullptr,BCRYPT_RSAPUBLIC_BLOB,&key,blob.data(),(ULONG)blob.size(),0)>=0){
  BCRYPT_PKCS1_PADDING_INFO pad{BCRYPT_SHA256_ALGORITHM};
  ok=BCryptVerifySignature(key,&pad,hash,32,sig.data(),sigLen,BCRYPT_PAD_PKCS1)>=0;
 }
 if(key)BCryptDestroyKey(key);BCryptCloseAlgorithmProvider(alg,0);return ok;
}
static void exportMachineId(){
 gMachineId=getMachineId();char path[MAX_PATH]="VJDOXY_MACHINE_ID.txt";OPENFILENAMEA o{};o.lStructSize=sizeof(o);o.lpstrFile=path;o.nMaxFile=MAX_PATH;o.lpstrFilter="Text file (*.txt)\0*.txt\0";o.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST;o.lpstrTitle="Save VJ_DOXY Machine ID";
 if(GetSaveFileNameA(&o)){std::ofstream f(path);f<<gMachineId<<"\n";MessageBoxA(nullptr,"Machine ID saved. Send this ID to VJ_DOXY for activation.","VJ_DOXY License",MB_OK|MB_ICONINFORMATION);}
}
static void importLicense(){
 char path[MAX_PATH]={0};OPENFILENAMEA o{};o.lStructSize=sizeof(o);o.lpstrFile=path;o.nMaxFile=MAX_PATH;o.lpstrFilter="VJ_DOXY License (*.vdl)\0*.vdl\0All files (*.*)\0*.*\0";o.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST;o.lpstrTitle="Import VJ_DOXY License";
 if(!GetOpenFileNameA(&o))return;
 std::ifstream f(path);std::string payload,sig;std::getline(f,payload);std::getline(f,sig);
 gMachineId=getMachineId();gLicenseValid=(payload=="VJDOXY-LICENSE-V1|"+gMachineId+"|LIFETIME")&&verifyLicense(payload,sig);
 MessageBoxA(nullptr,gLicenseValid?"License activated successfully on this PC.":"Invalid license or license belongs to another PC.", "VJ_DOXY License",MB_OK|(gLicenseValid?MB_ICONINFORMATION:MB_ICONWARNING));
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
uniform vec3 BaseColor; uniform float Demo; in vec2 uv; out vec4 fragColor;
float rect2(vec2 p,vec2 a,vec2 b){return step(a.x,p.x)*step(a.y,p.y)*step(p.x,b.x)*step(p.y,b.y);}
float glyph(int id,vec2 p){
 float l=rect2(p,vec2(.08,.08),vec2(.22,.92));
 float r=rect2(p,vec2(.78,.08),vec2(.92,.92));
 float t=rect2(p,vec2(.08,.78),vec2(.92,.92));
 float m=rect2(p,vec2(.08,.44),vec2(.92,.56));
 float b=rect2(p,vec2(.08,.08),vec2(.92,.22));
 if(id==0)return max(max(l,r),max(t,b)); 
 if(id==1)return max(l,max(t,max(m,b)));
 if(id==2){float d1=step(abs(p.y-p.x*.95-.08),.10);float d2=step(abs(p.y-(.98-p.x*.95)),.10);return max(l,max(r,max(d1,d2)));}
 return max(max(l,r),max(t,b));
}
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
 if(Demo>.5){float gx=(uv.x-.5)*5.0+2.0;int id=int(floor(gx));vec2 gp=vec2(fract(gx), (uv.y-.5)*2.5+.5);float mark=(id>=0&&id<4)?glyph(id,gp):0.;outc=mix(outc,vec3(1.,.015,.01),mark*.82);}
 fragColor=vec4(outc,src.a);
})";

VJDOXYAutoPRO::VJDOXYAutoPRO():mode(0),preset(0),anim(2),width(.025f),glow(.7f),speed(.35f),density(.35f),gap(.35f),trail(.4f),red(.05f),green(.8f),blue(1.f),opacity(1.f),colorMode(0),direction(0),softness(.2f),pulse(.5f),randomize(0),sync(1),xmlAuto(1){
 SetMinInputs(1);SetMaxInputs(1);
 const char* names[P_COUNT]={"Effect_Mode_22","Style_Preset_20","Animation_Mode_16","Border_Width","Glow","Speed","Density","Gap","Trail_Length","Red","Green","Blue","Opacity","Color_Mode","Direction_Reverse","Edge_Softness","Pulse_Intensity","Randomize","Global_Sync","Load_XML","Auto_XML_Detect","Export_Machine_ID","Import_License"};
 for(unsigned i=0;i<P_COUNT;i++)SetParamInfof(i,names[i],(i>=P_R&&i<=P_B)?(i==P_R?FF_TYPE_RED:(i==P_G?FF_TYPE_GREEN:FF_TYPE_BLUE)):FF_TYPE_STANDARD);
}
FFResult VJDOXYAutoPRO::InitGL(const FFGLViewportStruct* vp){if(!shader.Compile(vs,fs))return FF_FAIL;if(!quad.Initialise()){shader.FreeGLResources();return FF_FAIL;}start=std::chrono::steady_clock::now();autoDetectXml();return CFFGLPlugin::InitGL(vp);}
FFResult VJDOXYAutoPRO::ProcessOpenGL(ProcessOpenGLStruct* p){
 if(!p->numInputTextures||!p->inputTextures[0])return FF_FAIL;if(xmlAuto>.5f && !gManualXml)autoDetectXml();
 float t=std::chrono::duration<float>(std::chrono::steady_clock::now()-start).count();
 ScopedShaderBinding sb(shader.GetGLID());ScopedSamplerActivation sa(0);Scoped2DTextureBinding tb(p->inputTextures[0]->Handle);
 shader.Set("InputTexture",0);FFGLTexCoords uv=GetMaxGLTexCoords(*p->inputTextures[0]);shader.Set("MaxUV",uv.s,uv.t);
 shader.Set("Time",t);shader.Set("Mode",mode/21.f);shader.Set("Preset",preset/19.f);shader.Set("Anim",anim/15.f);shader.Set("Width",width);shader.Set("Glow",glow*4.f);shader.Set("Speed",.15f+speed*4.f);shader.Set("Density",8.f+density*150.f);shader.Set("Gap",.1f+gap);shader.Set("Trail",.1f+trail*2.f);shader.Set("Opacity",opacity);shader.Set("ColorMode",colorMode);shader.Set("Direction",direction);shader.Set("Softness",softness);shader.Set("Pulse",pulse);shader.Set("Randomize",randomize);shader.Set("Sync",sync);shader.Set("SliceCount",gXmlFound?(float)cf((float)gSliceCount,1.f,128.f):8.f);shader.Set("BaseColor",red,green,blue);shader.Set("Demo",gLicenseValid?0.f:1.f);quad.Draw();return FF_SUCCESS;
}
FFResult VJDOXYAutoPRO::DeInitGL(){shader.FreeGLResources();quad.Release();return FF_SUCCESS;}
FFResult VJDOXYAutoPRO::SetFloatParameter(unsigned i,float v){
 v=cf(v,0.f,1.f);switch(i){case P_MODE:mode=v;break;case P_PRESET:preset=v;break;case P_ANIM:anim=v;break;case P_WIDTH:width=.002f+v*.12f;break;case P_GLOW:glow=v;break;case P_SPEED:speed=v;break;case P_DENSITY:density=v;break;case P_GAP:gap=v;break;case P_TRAIL:trail=v;break;case P_R:red=v;break;case P_G:green=v;break;case P_B:blue=v;break;case P_OPACITY:opacity=v;break;case P_COLOR_MODE:colorMode=v;break;case P_DIRECTION:direction=v;break;case P_SOFTNESS:softness=v;break;case P_PULSE:pulse=v;break;case P_RANDOM:randomize=v;break;case P_SYNC:sync=v;break;case P_XML_LOAD:if(v>.5f)openXmlPicker();break;case P_XML_AUTO:xmlAuto=v;if(v>.5f)gManualXml=false;break;case P_MACHINE_EXPORT:if(v>.5f)exportMachineId();break;case P_LICENSE_IMPORT:if(v>.5f)importLicense();break;default:return FF_FAIL;}return FF_SUCCESS;
}
float VJDOXYAutoPRO::GetFloatParameter(unsigned i){switch(i){case P_MODE:return mode;case P_PRESET:return preset;case P_ANIM:return anim;case P_WIDTH:return (width-.002f)/.12f;case P_GLOW:return glow;case P_SPEED:return speed;case P_DENSITY:return density;case P_GAP:return gap;case P_TRAIL:return trail;case P_R:return red;case P_G:return green;case P_B:return blue;case P_OPACITY:return opacity;case P_COLOR_MODE:return colorMode;case P_DIRECTION:return direction;case P_SOFTNESS:return softness;case P_PULSE:return pulse;case P_RANDOM:return randomize;case P_SYNC:return sync;case P_XML_LOAD:return 0.f;case P_XML_AUTO:return xmlAuto;case P_MACHINE_EXPORT:case P_LICENSE_IMPORT:return 0.f;default:return 0.f;}}
