#ifdef WIN32_LEAN_AND_MEAN
#undef WIN32_LEAN_AND_MEAN
#endif
#ifdef NOMETAFILE
#undef NOMETAFILE
#endif
#ifdef NOGDI
#undef NOGDI
#endif
#include <windows.h>
#include <wingdi.h>
#include <objidl.h>
#include <gdiplus.h>

#include "BRTimer.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <cstring>
#include <iomanip>
#include <memory>
#include <sstream>

#pragma comment(lib, "gdiplus.lib")

using namespace Gdiplus;
using namespace ffglex;

namespace {
constexpr unsigned IDR_FONT_DIGI=201;
constexpr unsigned IDR_FONT_DIGIB=202;
constexpr unsigned IDR_FONT_DIGII=203;
constexpr unsigned IDR_FONT_DIGIT=204;

enum Param : FFUInt32 {
  P_MODE, P_HOURS, P_MINUTES, P_SECONDS, P_APPLY_TIME,
  P_START, P_PAUSE, P_RESUME, P_STOP, P_RESET, P_RESTART,
  P_KEEP_RUNNING, P_AUTO_START,
  P_FORMAT, P_LAYOUT, P_LEADING_ZERO, P_POSITION_X, P_POSITION_Y, P_GLOBAL_SCALE,
  P_END_BEHAVIOR, P_BLINK_SPEED, P_WARNING_TIME, P_CRITICAL_TIME,
  P_TOP_TEXT, P_BOTTOM_TEXT, P_END_TEXT,
  P_CURRENT_SLIDE, P_TOTAL_SLIDES, P_PREV_SLIDE, P_NEXT_SLIDE, P_RESET_SLIDE,
  P_SHOW_CLOCK, P_CLOCK_FORMAT, P_SHOW_PROGRESS, P_PROGRESS_HEIGHT, P_PROGRESS_RADIUS,
  P_FONT, P_FONT_SIZE, P_FONT_BOLD,
  P_COLOR_MODE, P_COLOR_H1, P_COLOR_S1, P_COLOR_B1, P_COLOR_A1,
  P_COLOR_H2, P_COLOR_S2, P_COLOR_B2, P_COLOR_A2,
  P_COLOR_H3, P_COLOR_S3, P_COLOR_B3, P_COLOR_A3, P_GRADIENT_DIRECTION,
  P_WARNING_H, P_WARNING_S, P_WARNING_B, P_CRITICAL_H, P_CRITICAL_S, P_CRITICAL_B,
  P_END_H, P_END_S, P_END_B,
  P_TEXT_STROKE, P_TEXT_STROKE_WIDTH, P_TEXT_STROKE_H, P_TEXT_STROKE_S, P_TEXT_STROKE_B, P_TEXT_STROKE_A,
  P_TEXT_GLOW, P_TEXT_GLOW_SIZE, P_TEXT_GLOW_H, P_TEXT_GLOW_S, P_TEXT_GLOW_B, P_TEXT_GLOW_A,
  P_BOX_ENABLE, P_BOX_WIDTH, P_BOX_HEIGHT, P_BOX_RADIUS, P_BOX_H, P_BOX_S, P_BOX_B, P_BOX_A,
  P_BOX_STROKE, P_BOX_STROKE_WIDTH, P_BOX_STROKE_H, P_BOX_STROKE_S, P_BOX_STROKE_B, P_BOX_STROKE_A,
  P_BACKGROUND_MODE, P_BG_H1, P_BG_S1, P_BG_B1, P_BG_A1, P_BG_H2, P_BG_S2, P_BG_B2, P_BG_A2, P_BG_DIRECTION,
  P_ANIMATION, P_ANIMATION_SPEED, P_ANIMATION_AMOUNT, P_PERFORMANCE,
  P_PROGRESS_BG_H, P_PROGRESS_BG_S, P_PROGRESS_BG_B, P_PROGRESS_H, P_PROGRESS_S, P_PROGRESS_B,
  P_CREDIT,
  // v0.2 parameters are appended to preserve every v0.1 saved parameter index.
  P_END_FONT_SIZE,
  P_TOP_H, P_TOP_S, P_TOP_B, P_TOP_A,
  P_BOTTOM_H, P_BOTTOM_S, P_BOTTOM_B, P_BOTTOM_A,
  P_WARNING_KEEP_GRADIENT, P_CRITICAL_KEEP_GRADIENT,
  P_COUNT
};

static CFFGLPluginInfo PluginInfo(
  PluginFactory<BRTimer>, "BRTM", "BR TIMER",
  2, 2, 0, 100, FF_SOURCE,
  "Countdown, stopwatch and presentation timer by BELAJAR RESOLUME",
  "Effect by Belajar Resolume");

const char* vertexShader = R"GLSL(#version 410 core
layout(location=0) in vec4 vPosition;
layout(location=1) in vec2 vUV;
out vec2 uv;
void main(){gl_Position=vPosition;uv=vUV;}
)GLSL";

const char* fragmentShader = R"GLSL(#version 410 core
uniform sampler2D timerTex;
in vec2 uv;
out vec4 fragColor;
void main(){fragColor=texture(timerTex,vec2(uv.x,1.0-uv.y));}
)GLSL";

// Use a plug-in-specific name. FFGLUtilities also declares ffglex::clamp01;
// because this file imports the ffglex namespace, the generic name becomes
// ambiguous on MSVC even though this helper lives in an anonymous namespace.
float brClamp01(float v){return std::max(0.0f,std::min(1.0f,v));}

Color hsvColor(float h,float s,float v,float a=1.0f){
  h=h-std::floor(h);s=brClamp01(s);v=brClamp01(v);a=brClamp01(a);
  float r=v,g=v,b=v;
  if(s>0.0001f){float x=h*6.0f;int i=int(std::floor(x));float f=x-i;float p=v*(1-s),q=v*(1-s*f),t=v*(1-s*(1-f));
    switch(i%6){case 0:r=v;g=t;b=p;break;case 1:r=q;g=v;b=p;break;case 2:r=p;g=v;b=t;break;case 3:r=p;g=q;b=v;break;case 4:r=t;g=p;b=v;break;default:r=v;g=p;b=q;break;}}
  return Color(BYTE(a*255),BYTE(r*255),BYTE(g*255),BYTE(b*255));
}

void addRoundedRect(GraphicsPath& p,const RectF& r,float radius){
  float d=std::max(0.0f,std::min(radius,std::min(r.Width,r.Height)*0.5f))*2.0f;
  if(d<=0.1f){p.AddRectangle(r);return;}
  p.AddArc(r.X,r.Y,d,d,180,90);p.AddArc(r.GetRight()-d,r.Y,d,d,270,90);
  p.AddArc(r.GetRight()-d,r.GetBottom()-d,d,d,0,90);p.AddArc(r.X,r.GetBottom()-d,d,d,90,90);p.CloseFigure();
}

std::wstring two(long long n){std::wostringstream s;s<<std::setw(2)<<std::setfill(L'0')<<n;return s.str();}
}

BRTimer::BRTimer():values_(P_COUNT,0.0f){
  SetMinInputs(0);SetMaxInputs(0);GdiplusStartupInput input;GdiplusStartup(&gdiplusToken_,&input,nullptr);
  digitalFonts_=std::make_unique<PrivateFontCollection>();loadEmbeddedFont(IDR_FONT_DIGI);loadEmbeddedFont(IDR_FONT_DIGIB);loadEmbeddedFont(IDR_FONT_DIGII);loadEmbeddedFont(IDR_FONT_DIGIT);
  values_[P_MINUTES]=5;values_[P_KEEP_RUNNING]=1;values_[P_LEADING_ZERO]=1;
  values_[P_POSITION_X]=.5f;values_[P_POSITION_Y]=.5f;values_[P_GLOBAL_SCALE]=.55f;
  values_[P_BLINK_SPEED]=.35f;values_[P_WARNING_TIME]=30.0f/120.0f;values_[P_CRITICAL_TIME]=10.0f/30.0f;
  values_[P_CURRENT_SLIDE]=1;values_[P_TOTAL_SLIDES]=7;values_[P_SHOW_PROGRESS]=0;values_[P_PROGRESS_HEIGHT]=.18f;values_[P_PROGRESS_RADIUS]=.4f;
  values_[P_END_FONT_SIZE]=.42f;values_[P_TOP_B]=1;values_[P_TOP_A]=1;values_[P_BOTTOM_B]=1;values_[P_BOTTOM_A]=1;
  values_[P_FONT_SIZE]=.56f;values_[P_FONT_BOLD]=1;values_[P_COLOR_B1]=1;values_[P_COLOR_A1]=1;values_[P_COLOR_H2]=.55f;values_[P_COLOR_S2]=.8f;values_[P_COLOR_B2]=1;values_[P_COLOR_A2]=1;values_[P_COLOR_H3]=.82f;values_[P_COLOR_S3]=.75f;values_[P_COLOR_B3]=1;values_[P_COLOR_A3]=1;
  values_[P_WARNING_H]=.12f;values_[P_WARNING_S]=1;values_[P_WARNING_B]=1;values_[P_CRITICAL_H]=0;values_[P_CRITICAL_S]=1;values_[P_CRITICAL_B]=1;values_[P_END_H]=0;values_[P_END_S]=1;values_[P_END_B]=1;
  values_[P_TEXT_STROKE_WIDTH]=.12f;values_[P_TEXT_STROKE_B]=0;values_[P_TEXT_STROKE_A]=1;values_[P_TEXT_GLOW_SIZE]=.25f;values_[P_TEXT_GLOW_H]=.55f;values_[P_TEXT_GLOW_S]=.8f;values_[P_TEXT_GLOW_B]=1;values_[P_TEXT_GLOW_A]=.75f;
  values_[P_BOX_WIDTH]=.62f;values_[P_BOX_HEIGHT]=.42f;values_[P_BOX_RADIUS]=.18f;values_[P_BOX_B]=.08f;values_[P_BOX_A]=.78f;values_[P_BOX_STROKE_WIDTH]=.08f;values_[P_BOX_STROKE_B]=1;values_[P_BOX_STROKE_A]=1;
  values_[P_ANIMATION_SPEED]=.35f;values_[P_ANIMATION_AMOUNT]=.3f;values_[P_PERFORMANCE]=1;
  values_[P_PROGRESS_BG_B]=.25f;values_[P_PROGRESS_H]=.34f;values_[P_PROGRESS_S]=1;values_[P_PROGRESS_B]=.8f;

  SetOptionParamInfo(P_MODE,"Timer Mode",4,0);addOption(P_MODE,0,"Countdown",0);addOption(P_MODE,1,"Stopwatch",1);addOption(P_MODE,2,"Presentation / Matador",2);addOption(P_MODE,3,"Real Clock",3);
  addIntegerParameter(P_HOURS,"Hours",0,99);addIntegerParameter(P_MINUTES,"Minutes",0,60);addIntegerParameter(P_SECONDS,"Seconds",0,60);SetParamInfof(P_APPLY_TIME,"Apply Time",FF_TYPE_EVENT);
  SetParamInfof(P_START,"Start",FF_TYPE_EVENT);SetParamInfof(P_PAUSE,"Pause",FF_TYPE_EVENT);SetParamInfof(P_RESUME,"Resume",FF_TYPE_EVENT);SetParamInfof(P_STOP,"Stop",FF_TYPE_EVENT);SetParamInfof(P_RESET,"Reset",FF_TYPE_EVENT);SetParamInfof(P_RESTART,"Restart",FF_TYPE_EVENT);SetParamInfof(P_KEEP_RUNNING,"Keep Running When Hidden",FF_TYPE_BOOLEAN);SetParamInfof(P_AUTO_START,"Auto Start On Load",FF_TYPE_BOOLEAN);
  SetOptionParamInfo(P_FORMAT,"Time Format",6,1);addOption(P_FORMAT,0,"HH:MM:SS",0);addOption(P_FORMAT,1,"MM:SS",1);addOption(P_FORMAT,2,"SS",2);addOption(P_FORMAT,3,"MM.SS",3);addOption(P_FORMAT,4,"HH:MM:SS.000",4);addOption(P_FORMAT,5,"Days Hours Minutes Seconds",5);
  SetOptionParamInfo(P_LAYOUT,"Layout Preset",5,0);addOption(P_LAYOUT,0,"Timer Only",0);addOption(P_LAYOUT,1,"Text Above",1);addOption(P_LAYOUT,2,"Text Below",2);addOption(P_LAYOUT,3,"Text Above + Below",3);addOption(P_LAYOUT,4,"Presentation / Matador",4);
  SetParamInfof(P_LEADING_ZERO,"Leading Zero",FF_TYPE_BOOLEAN);SetParamInfof(P_POSITION_X,"Position X",FF_TYPE_XPOS);SetParamInfof(P_POSITION_Y,"Position Y",FF_TYPE_YPOS);SetParamInfof(P_GLOBAL_SCALE,"Global Scale",FF_TYPE_STANDARD);
  SetOptionParamInfo(P_END_BEHAVIOR,"At Zero",6,0);addOption(P_END_BEHAVIOR,0,"Hold 00:00",0);addOption(P_END_BEHAVIOR,1,"Blink 00:00",1);addOption(P_END_BEHAVIOR,2,"Show End Text",2);addOption(P_END_BEHAVIOR,3,"Blink End Text",3);addOption(P_END_BEHAVIOR,4,"Hide",4);addOption(P_END_BEHAVIOR,5,"Overtime",5);
  SetParamInfof(P_BLINK_SPEED,"Blink Speed",FF_TYPE_STANDARD);SetParamInfof(P_WARNING_TIME,"Warning Under 0-120 sec",FF_TYPE_STANDARD);SetParamInfof(P_CRITICAL_TIME,"Critical Under 0-30 sec",FF_TYPE_STANDARD);
  SetParamInfo(P_TOP_TEXT,"Top Text",FF_TYPE_TEXT,topText_.c_str());SetParamInfo(P_BOTTOM_TEXT,"Bottom Text",FF_TYPE_TEXT,bottomText_.c_str());SetParamInfo(P_END_TEXT,"End Text",FF_TYPE_TEXT,endText_.c_str());
  addIntegerParameter(P_CURRENT_SLIDE,"Current Slide",1,100);addIntegerParameter(P_TOTAL_SLIDES,"Total Slides",1,100);SetParamInfof(P_PREV_SLIDE,"Previous Slide",FF_TYPE_EVENT);SetParamInfof(P_NEXT_SLIDE,"Next Slide",FF_TYPE_EVENT);SetParamInfof(P_RESET_SLIDE,"Reset Slide",FF_TYPE_EVENT);
  SetParamInfof(P_SHOW_CLOCK,"Show Real Clock",FF_TYPE_BOOLEAN);SetOptionParamInfo(P_CLOCK_FORMAT,"Clock Format",2,0);addOption(P_CLOCK_FORMAT,0,"24 Hour",0);addOption(P_CLOCK_FORMAT,1,"12 Hour",1);SetParamInfof(P_SHOW_PROGRESS,"Show Progress Bar",FF_TYPE_BOOLEAN);SetParamInfof(P_PROGRESS_HEIGHT,"Progress Height",FF_TYPE_STANDARD);SetParamInfof(P_PROGRESS_RADIUS,"Progress Radius",FF_TYPE_STANDARD);
  SetOptionParamInfo(P_FONT,"Font Preset",6,0);addOption(P_FONT,0,"Segoe UI",0);addOption(P_FONT,1,"Arial",1);addOption(P_FONT,2,"Bahnschrift",2);addOption(P_FONT,3,"Consolas",3);addOption(P_FONT,4,"Impact",4);addOption(P_FONT,5,"DS-Digital (Embedded)",5);SetParamInfof(P_FONT_SIZE,"Font Size",FF_TYPE_STANDARD);SetParamInfof(P_FONT_BOLD,"Bold",FF_TYPE_BOOLEAN);
  SetOptionParamInfo(P_COLOR_MODE,"Font Color",3,0);addOption(P_COLOR_MODE,0,"Solid",0);addOption(P_COLOR_MODE,1,"Gradient 2",1);addOption(P_COLOR_MODE,2,"Gradient 3",2);
  SetParamInfof(P_COLOR_H1,"Color 1",FF_TYPE_HUE);SetParamInfof(P_COLOR_S1,"Color 1 Sat",FF_TYPE_SATURATION);SetParamInfof(P_COLOR_B1,"Color 1 Bri",FF_TYPE_BRIGHTNESS);SetParamInfof(P_COLOR_A1,"Color 1 Alpha",FF_TYPE_ALPHA);
  SetParamInfof(P_COLOR_H2,"Color 2",FF_TYPE_HUE);SetParamInfof(P_COLOR_S2,"Color 2 Sat",FF_TYPE_SATURATION);SetParamInfof(P_COLOR_B2,"Color 2 Bri",FF_TYPE_BRIGHTNESS);SetParamInfof(P_COLOR_A2,"Color 2 Alpha",FF_TYPE_ALPHA);
  SetParamInfof(P_COLOR_H3,"Color 3",FF_TYPE_HUE);SetParamInfof(P_COLOR_S3,"Color 3 Sat",FF_TYPE_SATURATION);SetParamInfof(P_COLOR_B3,"Color 3 Bri",FF_TYPE_BRIGHTNESS);SetParamInfof(P_COLOR_A3,"Color 3 Alpha",FF_TYPE_ALPHA);SetOptionParamInfo(P_GRADIENT_DIRECTION,"Font Gradient",2,0);addOption(P_GRADIENT_DIRECTION,0,"Horizontal",0);addOption(P_GRADIENT_DIRECTION,1,"Vertical",1);
  SetParamInfof(P_WARNING_H,"Under 30s Color",FF_TYPE_HUE);SetParamInfof(P_WARNING_S,"Under 30s Sat",FF_TYPE_SATURATION);SetParamInfof(P_WARNING_B,"Under 30s Bri",FF_TYPE_BRIGHTNESS);SetParamInfof(P_CRITICAL_H,"Under 10s Color",FF_TYPE_HUE);SetParamInfof(P_CRITICAL_S,"Under 10s Sat",FF_TYPE_SATURATION);SetParamInfof(P_CRITICAL_B,"Under 10s Bri",FF_TYPE_BRIGHTNESS);SetParamInfof(P_END_H,"End Color",FF_TYPE_HUE);SetParamInfof(P_END_S,"End Sat",FF_TYPE_SATURATION);SetParamInfof(P_END_B,"End Bri",FF_TYPE_BRIGHTNESS);
  SetParamInfof(P_TEXT_STROKE,"Text Stroke",FF_TYPE_BOOLEAN);SetParamInfof(P_TEXT_STROKE_WIDTH,"Stroke Width",FF_TYPE_STANDARD);SetParamInfof(P_TEXT_STROKE_H,"Stroke Color",FF_TYPE_HUE);SetParamInfof(P_TEXT_STROKE_S,"Stroke Sat",FF_TYPE_SATURATION);SetParamInfof(P_TEXT_STROKE_B,"Stroke Bri",FF_TYPE_BRIGHTNESS);SetParamInfof(P_TEXT_STROKE_A,"Stroke Alpha",FF_TYPE_ALPHA);
  SetParamInfof(P_TEXT_GLOW,"Text Glow",FF_TYPE_BOOLEAN);SetParamInfof(P_TEXT_GLOW_SIZE,"Glow Size",FF_TYPE_STANDARD);SetParamInfof(P_TEXT_GLOW_H,"Glow Color",FF_TYPE_HUE);SetParamInfof(P_TEXT_GLOW_S,"Glow Sat",FF_TYPE_SATURATION);SetParamInfof(P_TEXT_GLOW_B,"Glow Bri",FF_TYPE_BRIGHTNESS);SetParamInfof(P_TEXT_GLOW_A,"Glow Alpha",FF_TYPE_ALPHA);
  SetParamInfof(P_BOX_ENABLE,"Timer Box",FF_TYPE_BOOLEAN);SetParamInfof(P_BOX_WIDTH,"Box Width",FF_TYPE_STANDARD);SetParamInfof(P_BOX_HEIGHT,"Box Height",FF_TYPE_STANDARD);SetParamInfof(P_BOX_RADIUS,"Rounded Corner",FF_TYPE_STANDARD);SetParamInfof(P_BOX_H,"Box Color",FF_TYPE_HUE);SetParamInfof(P_BOX_S,"Box Sat",FF_TYPE_SATURATION);SetParamInfof(P_BOX_B,"Box Bri",FF_TYPE_BRIGHTNESS);SetParamInfof(P_BOX_A,"Box Opacity",FF_TYPE_ALPHA);
  SetParamInfof(P_BOX_STROKE,"Box Stroke",FF_TYPE_BOOLEAN);SetParamInfof(P_BOX_STROKE_WIDTH,"Box Stroke Width",FF_TYPE_STANDARD);SetParamInfof(P_BOX_STROKE_H,"Box Stroke Color",FF_TYPE_HUE);SetParamInfof(P_BOX_STROKE_S,"Box Stroke Sat",FF_TYPE_SATURATION);SetParamInfof(P_BOX_STROKE_B,"Box Stroke Bri",FF_TYPE_BRIGHTNESS);SetParamInfof(P_BOX_STROKE_A,"Box Stroke Alpha",FF_TYPE_ALPHA);
  SetOptionParamInfo(P_BACKGROUND_MODE,"Background",3,0);addOption(P_BACKGROUND_MODE,0,"Transparent",0);addOption(P_BACKGROUND_MODE,1,"Solid",1);addOption(P_BACKGROUND_MODE,2,"Gradient 2",2);SetParamInfof(P_BG_H1,"Background Color 1",FF_TYPE_HUE);SetParamInfof(P_BG_S1,"Background 1 Sat",FF_TYPE_SATURATION);SetParamInfof(P_BG_B1,"Background 1 Bri",FF_TYPE_BRIGHTNESS);SetParamInfof(P_BG_A1,"Background Opacity",FF_TYPE_ALPHA);SetParamInfof(P_BG_H2,"Background Color 2",FF_TYPE_HUE);SetParamInfof(P_BG_S2,"Background 2 Sat",FF_TYPE_SATURATION);SetParamInfof(P_BG_B2,"Background 2 Bri",FF_TYPE_BRIGHTNESS);SetParamInfof(P_BG_A2,"Background 2 Alpha",FF_TYPE_ALPHA);SetOptionParamInfo(P_BG_DIRECTION,"Background Gradient",2,0);addOption(P_BG_DIRECTION,0,"Horizontal",0);addOption(P_BG_DIRECTION,1,"Vertical",1);
  SetOptionParamInfo(P_ANIMATION,"Animation",7,0);addOption(P_ANIMATION,0,"None / Lite",0);addOption(P_ANIMATION,1,"Fade",1);addOption(P_ANIMATION,2,"Scale Pop",2);addOption(P_ANIMATION,3,"Slide X",3);addOption(P_ANIMATION,4,"Slide Y",4);addOption(P_ANIMATION,5,"Pulse",5);addOption(P_ANIMATION,6,"Blink",6);SetParamInfof(P_ANIMATION_SPEED,"Animation Speed",FF_TYPE_STANDARD);SetParamInfof(P_ANIMATION_AMOUNT,"Animation Amount",FF_TYPE_STANDARD);SetOptionParamInfo(P_PERFORMANCE,"Performance",3,1);addOption(P_PERFORMANCE,0,"Lite 10 FPS",0);addOption(P_PERFORMANCE,1,"Standard 30 FPS",1);addOption(P_PERFORMANCE,2,"High 60 FPS",2);
  SetParamInfof(P_PROGRESS_BG_H,"Progress Background",FF_TYPE_HUE);SetParamInfof(P_PROGRESS_BG_S,"Progress BG Sat",FF_TYPE_SATURATION);SetParamInfof(P_PROGRESS_BG_B,"Progress BG Bri",FF_TYPE_BRIGHTNESS);SetParamInfof(P_PROGRESS_H,"Progress Color",FF_TYPE_HUE);SetParamInfof(P_PROGRESS_S,"Progress Sat",FF_TYPE_SATURATION);SetParamInfof(P_PROGRESS_B,"Progress Bri",FF_TYPE_BRIGHTNESS);
  SetParamInfo(P_CREDIT,"Effect by Belajar Resolume",FF_TYPE_TEXT,credit_.c_str());
  SetParamInfof(P_END_FONT_SIZE,"End Text Size",FF_TYPE_STANDARD);
  SetParamInfof(P_TOP_H,"Top Text Color",FF_TYPE_HUE);SetParamInfof(P_TOP_S,"Top Text Sat",FF_TYPE_SATURATION);SetParamInfof(P_TOP_B,"Top Text Bri",FF_TYPE_BRIGHTNESS);SetParamInfof(P_TOP_A,"Top Text Opacity",FF_TYPE_ALPHA);
  SetParamInfof(P_BOTTOM_H,"Bottom Text Color",FF_TYPE_HUE);SetParamInfof(P_BOTTOM_S,"Bottom Text Sat",FF_TYPE_SATURATION);SetParamInfof(P_BOTTOM_B,"Bottom Text Bri",FF_TYPE_BRIGHTNESS);SetParamInfof(P_BOTTOM_A,"Bottom Text Opacity",FF_TYPE_ALPHA);
  SetParamInfof(P_WARNING_KEEP_GRADIENT,"Under 30s Gradient",FF_TYPE_BOOLEAN);SetParamInfof(P_CRITICAL_KEEP_GRADIENT,"Under 10s Gradient",FF_TYPE_BOOLEAN);

  for(unsigned i=P_MODE;i<=P_AUTO_START;++i)SetParamGroup(i,"Playback & Time");for(unsigned i=P_FORMAT;i<=P_GLOBAL_SCALE;++i)SetParamGroup(i,"Layout & Format");for(unsigned i=P_END_BEHAVIOR;i<=P_CRITICAL_TIME;++i)SetParamGroup(i,"At Zero & Warning");for(unsigned i=P_TOP_TEXT;i<=P_END_TEXT;++i)SetParamGroup(i,"Top Bottom & End Text");for(unsigned i=P_CURRENT_SLIDE;i<=P_PROGRESS_RADIUS;++i)SetParamGroup(i,"Matador / Presentation");for(unsigned i=P_FONT;i<=P_GRADIENT_DIRECTION;++i)SetParamGroup(i,"Main Font & Gradient");for(unsigned i=P_WARNING_H;i<=P_END_B;++i)SetParamGroup(i,"Last 30s / 10s Colors");for(unsigned i=P_TEXT_STROKE;i<=P_TEXT_GLOW_A;++i)SetParamGroup(i,"Main Text Stroke & Glow");for(unsigned i=P_BOX_ENABLE;i<=P_BOX_STROKE_A;++i)SetParamGroup(i,"Timer Box & Opacity");for(unsigned i=P_BACKGROUND_MODE;i<=P_BG_DIRECTION;++i)SetParamGroup(i,"Full Background");for(unsigned i=P_ANIMATION;i<=P_PERFORMANCE;++i)SetParamGroup(i,"Animation Every Second");for(unsigned i=P_PROGRESS_BG_H;i<=P_PROGRESS_B;++i)SetParamGroup(i,"Matador Progress Bar");SetParamGroup(P_CREDIT,"Credit");SetParamGroup(P_END_FONT_SIZE,"Top Bottom & End Text");for(unsigned i=P_TOP_H;i<=P_BOTTOM_A;++i)SetParamGroup(i,"Top Bottom & End Text");SetParamGroup(P_WARNING_KEEP_GRADIENT,"Last 30s / 10s Colors");SetParamGroup(P_CRITICAL_KEEP_GRADIENT,"Last 30s / 10s Colors");

  applyTime();lastTick_=startedAt_=animationStartedAt_=std::chrono::steady_clock::now();
}

BRTimer::~BRTimer(){digitalFonts_.reset();if(gdiplusToken_)GdiplusShutdown(gdiplusToken_);}
void BRTimer::addOption(unsigned p,unsigned e,const char* n,float v){SetParamElementInfo(p,e,n,v);}
void BRTimer::addIntegerParameter(unsigned p,const char* n,float minimum,float maximum){SetParamInfof(p,n,FF_TYPE_INTEGER);SetParamRange(p,minimum,maximum);if(auto* info=FindParamInfo(p))info->defaultFloatVal=values_[p];}
bool BRTimer::loadEmbeddedFont(unsigned resourceId){if(!digitalFonts_)return false;HMODULE module=nullptr;if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&PluginInfo),&module))return false;HRSRC resource=FindResourceW(module,MAKEINTRESOURCEW(resourceId),RT_RCDATA);if(!resource)return false;HGLOBAL loaded=LoadResource(module,resource);if(!loaded)return false;void* data=LockResource(loaded);DWORD size=SizeofResource(module,resource);return data&&size&&digitalFonts_->AddMemoryFont(data,int(size))==Ok;}

std::wstring BRTimer::utf8ToWide(const std::string& value)const{if(value.empty())return L"";int count=MultiByteToWideChar(CP_UTF8,0,value.c_str(),-1,nullptr,0);if(count<=0)return std::wstring(value.begin(),value.end());std::wstring result(size_t(count),L'\0');MultiByteToWideChar(CP_UTF8,0,value.c_str(),-1,result.data(),count);result.pop_back();return result;}

void BRTimer::applyTime(){long long h=llround(values_[P_HOURS]),m=llround(values_[P_MINUTES]),s=llround(values_[P_SECONDS]);configuredSeconds_=double(h*3600+m*60+s);elapsedSeconds_=0;displaySeconds_=int(values_[P_MODE]+.5f)==1?0:configuredSeconds_;ended_=hiddenByEnd_=false;running_=paused_=stopped_=false;textureDirty_=true;lastRenderedTick_=lastAnimationSecond_=-1;}
void BRTimer::startTimer(bool restart){if(restart)elapsedSeconds_=0;running_=true;paused_=stopped_=ended_=hiddenByEnd_=false;lastAnimationSecond_=-1;lastTick_=startedAt_=animationStartedAt_=std::chrono::steady_clock::now();textureDirty_=true;}
void BRTimer::pauseTimer(){if(running_){updateClock();paused_=true;running_=false;textureDirty_=true;}}
void BRTimer::resumeTimer(){if(paused_||stopped_){running_=true;paused_=stopped_=false;lastTick_=std::chrono::steady_clock::now();textureDirty_=true;}}
void BRTimer::resetTimer(){elapsedSeconds_=0;displaySeconds_=int(values_[P_MODE]+.5f)==1?0:configuredSeconds_;running_=paused_=stopped_=ended_=hiddenByEnd_=false;lastRenderedTick_=lastAnimationSecond_=-1;textureDirty_=true;}

void BRTimer::updateClock(){
  auto now=std::chrono::steady_clock::now();double delta=std::chrono::duration<double>(now-lastTick_).count();lastTick_=now;
  if(running_&&!paused_){if(values_[P_KEEP_RUNNING]<.5f)delta=std::min(delta,.12);elapsedSeconds_+=std::max(0.0,delta);}
  int mode=int(values_[P_MODE]+.5f);if(mode==1)displaySeconds_=elapsedSeconds_;else if(mode==3)displaySeconds_=0;else displaySeconds_=configuredSeconds_-elapsedSeconds_;
  if((mode==0||mode==2)&&displaySeconds_<=0){ended_=true;if(int(values_[P_END_BEHAVIOR]+.5f)==5){displaySeconds_=configuredSeconds_-elapsedSeconds_;}else{displaySeconds_=0;running_=false;if(int(values_[P_END_BEHAVIOR]+.5f)==4)hiddenByEnd_=true;}}
}

std::wstring BRTimer::formatTime(double value)const{
  bool negative=value<0;double absValue=std::abs(value);long long total=int(values_[P_MODE]+.5f)==1?static_cast<long long>(std::floor(absValue)):static_cast<long long>(std::ceil(absValue));long long h=total/3600,m=(total/60)%60,s=total%60;int format=int(values_[P_FORMAT]+.5f);std::wstring out;
  const bool leading=values_[P_LEADING_ZERO]>.5f;auto part=[leading](long long n){return leading?two(n):std::to_wstring(n);};
  if(format==0)out=part(h)+L":"+part(m)+L":"+part(s);else if(format==1)out=part(total/60)+L":"+part(s);else if(format==2)out=part(total);else if(format==3)out=part(total/60)+L"."+part(s);else if(format==4){long long ms=static_cast<long long>(std::floor(absValue*1000.0))%1000;std::wostringstream z;z<<part(h)<<L":"<<part(m)<<L":"<<part(s)<<L"."<<std::setw(3)<<std::setfill(L'0')<<ms;out=z.str();}else{long long d=total/86400;out=part(d)+L" DAYS  "+part((total/3600)%24)+L" HOURS  "+part(m)+L" MIN  "+part(s)+L" SEC";}
  if(negative)out=L"-"+out;return out;
}

void BRTimer::releaseTexture(){if(timerTexture_){glDeleteTextures(1,&timerTexture_);timerTexture_=0;}}

void BRTimer::renderTexture(){
  if(viewportWidth_==0||viewportHeight_==0)return;Bitmap bitmap(viewportWidth_,viewportHeight_,PixelFormat32bppARGB);Graphics g(&bitmap);g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetInterpolationMode(InterpolationModeHighQualityBicubic);g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);g.Clear(Color(0,0,0,0));
  int bgMode=int(values_[P_BACKGROUND_MODE]+.5f);if(bgMode>0){Color c1=hsvColor(values_[P_BG_H1],values_[P_BG_S1],values_[P_BG_B1],values_[P_BG_A1]);Color c2=hsvColor(values_[P_BG_H2],values_[P_BG_S2],values_[P_BG_B2],values_[P_BG_A2]);RectF full(0,0,float(viewportWidth_),float(viewportHeight_));if(bgMode==1){SolidBrush b(c1);g.FillRectangle(&b,full);}else{LinearGradientBrush b(full,c1,c2,values_[P_BG_DIRECTION]<.5f?0.0f:90.0f,TRUE);g.FillRectangle(&b,full);}}
  if(!hiddenByEnd_){

  float cx=values_[P_POSITION_X]*viewportWidth_,cy=values_[P_POSITION_Y]*viewportHeight_;float global=.25f+values_[P_GLOBAL_SCALE]*1.55f;float boxW=(.2f+values_[P_BOX_WIDTH]*.78f)*viewportWidth_*global,boxH=(.16f+values_[P_BOX_HEIGHT]*.68f)*viewportHeight_*global;
  RectF box(cx-boxW*.5f,cy-boxH*.5f,boxW,boxH);float radius=values_[P_BOX_RADIUS]*std::min(boxW,boxH)*.5f;
  if(values_[P_BOX_ENABLE]>.5f){GraphicsPath path;addRoundedRect(path,box,radius);SolidBrush b(hsvColor(values_[P_BOX_H],values_[P_BOX_S],values_[P_BOX_B],values_[P_BOX_A]));g.FillPath(&b,&path);if(values_[P_BOX_STROKE]>.5f){Pen p(hsvColor(values_[P_BOX_STROKE_H],values_[P_BOX_STROKE_S],values_[P_BOX_STROKE_B],values_[P_BOX_STROKE_A]),1+values_[P_BOX_STROKE_WIDTH]*20);p.SetLineJoin(LineJoinRound);g.DrawPath(&p,&path);}}

  double animTime=std::chrono::duration<double>(std::chrono::steady_clock::now()-animationStartedAt_).count();int anim=int(values_[P_ANIMATION]+.5f);float speed=.25f+values_[P_ANIMATION_SPEED]*3.75f,amount=values_[P_ANIMATION_AMOUNT];float phase=float(animTime*speed);float opacity=1,animScale=1,offsetX=0,offsetY=0;
  if(anim==1)opacity=brClamp01(phase);else if(anim==2)animScale=1+amount*.28f*std::exp(-phase*2.4f)*std::sin(phase*8);else if(anim==3)offsetX=(1-brClamp01(phase))*viewportWidth_*amount*(phase<1?-1:0);else if(anim==4)offsetY=(1-brClamp01(phase))*viewportHeight_*amount*(phase<1?1:0);else if(anim==5)animScale=1+amount*.08f*(.5f+.5f*std::sin(phase*6.28318f));else if(anim==6)opacity=(std::fmod(phase,1.0f)<.5f)?1.0f:.15f;
  int endBehavior=int(values_[P_END_BEHAVIOR]+.5f);if(ended_&&(endBehavior==1||endBehavior==3)){float hz=1+values_[P_BLINK_SPEED]*9;opacity*=std::fmod(float(animTime)*hz,1.0f)<.5f?1.0f:.08f;}

  int mode=int(values_[P_MODE]+.5f);std::wstring mainText;if(mode==3){std::time_t t=std::time(nullptr);std::tm tm{};localtime_s(&tm,&t);wchar_t buf[32]{};wcsftime(buf,32,values_[P_CLOCK_FORMAT]<.5f?L"%H:%M:%S":L"%I:%M:%S %p",&tm);mainText=buf;}else if(ended_&&(endBehavior==2||endBehavior==3))mainText=utf8ToWide(endText_);else mainText=formatTime(displaySeconds_);
  float warning=float(llround(values_[P_WARNING_TIME]*120)),critical=float(llround(values_[P_CRITICAL_TIME]*30));bool countdownMode=(mode==0||mode==2);bool isCritical=(countdownMode&&displaySeconds_>=0&&displaySeconds_<=critical),isWarning=(countdownMode&&displaySeconds_>=0&&displaySeconds_<=warning);
  bool keepWarningGradient=isWarning&&values_[P_WARNING_KEEP_GRADIENT]>.5f;bool keepCriticalGradient=isCritical&&values_[P_CRITICAL_KEEP_GRADIENT]>.5f;
  Color c1,c2,c3;if(ended_&&(endBehavior==2||endBehavior==3)){c1=c2=c3=hsvColor(values_[P_END_H],values_[P_END_S],values_[P_END_B],opacity);}else if(isCritical&&!keepCriticalGradient){c1=c2=c3=hsvColor(values_[P_CRITICAL_H],values_[P_CRITICAL_S],values_[P_CRITICAL_B],opacity);}else if(isWarning&&!keepWarningGradient){c1=c2=c3=hsvColor(values_[P_WARNING_H],values_[P_WARNING_S],values_[P_WARNING_B],opacity);}else{c1=hsvColor(values_[P_COLOR_H1],values_[P_COLOR_S1],values_[P_COLOR_B1],values_[P_COLOR_A1]*opacity);c2=hsvColor(values_[P_COLOR_H2],values_[P_COLOR_S2],values_[P_COLOR_B2],values_[P_COLOR_A2]*opacity);c3=hsvColor(values_[P_COLOR_H3],values_[P_COLOR_S3],values_[P_COLOR_B3],values_[P_COLOR_A3]*opacity);}
  const wchar_t* fonts[]={L"Segoe UI",L"Arial",L"Bahnschrift",L"Consolas",L"Impact"};int fontIndex=std::max(0,std::min(5,int(values_[P_FONT]+.5f)));std::unique_ptr<FontFamily> family;if(fontIndex==5&&digitalFonts_&&digitalFonts_->GetFamilyCount()>0)family=std::make_unique<FontFamily>(L"DS-Digital",digitalFonts_.get());else family=std::make_unique<FontFamily>(fonts[std::min(fontIndex,4)]);if(family->GetLastStatus()!=Ok)family=std::make_unique<FontFamily>(L"Arial");
  bool showingEndText=ended_&&(endBehavior==2||endBehavior==3);float fontPx=showingEndText?(30+values_[P_END_FONT_SIZE]*220)*global:(50+values_[P_FONT_SIZE]*260)*global;StringFormat sf;sf.SetAlignment(StringAlignmentCenter);sf.SetLineAlignment(StringAlignmentCenter);sf.SetFormatFlags(StringFormatFlagsNoWrap);GraphicsPath textPath;RectF timerRect(cx-boxW*.48f,cy-fontPx*.72f,boxW*.96f,fontPx*1.45f);textPath.AddString(mainText.c_str(),-1,family.get(),values_[P_FONT_BOLD]>.5f?FontStyleBold:FontStyleRegular,fontPx,timerRect,&sf);
  Matrix transform(animScale,0,0,animScale,cx+offsetX-animScale*cx,cy+offsetY-animScale*cy);textPath.Transform(&transform);
  if(values_[P_TEXT_GLOW]>.5f){Color glow=hsvColor(values_[P_TEXT_GLOW_H],values_[P_TEXT_GLOW_S],values_[P_TEXT_GLOW_B],values_[P_TEXT_GLOW_A]*opacity);for(int i=4;i>=1;--i){Color gc(BYTE(glow.GetA()/float(i+1)),glow.GetR(),glow.GetG(),glow.GetB());Pen p(gc,2+values_[P_TEXT_GLOW_SIZE]*18*i);p.SetLineJoin(LineJoinRound);g.DrawPath(&p,&textPath);}}
  if(values_[P_TEXT_STROKE]>.5f){Pen p(hsvColor(values_[P_TEXT_STROKE_H],values_[P_TEXT_STROKE_S],values_[P_TEXT_STROKE_B],values_[P_TEXT_STROKE_A]*opacity),1+values_[P_TEXT_STROKE_WIDTH]*18);p.SetLineJoin(LineJoinRound);g.DrawPath(&p,&textPath);}
  int colorMode=int(values_[P_COLOR_MODE]+.5f);bool forceSolid=(isWarning&&!keepWarningGradient)||(isCritical&&!keepCriticalGradient)||showingEndText;if(forceSolid||colorMode==0){SolidBrush b(c1);g.FillPath(&b,&textPath);}else{RectF bounds;textPath.GetBounds(&bounds);LinearGradientBrush b(bounds,c1,colorMode==1?c2:c3,values_[P_GRADIENT_DIRECTION]<.5f?0.0f:90.0f,TRUE);if(colorMode==2){Color colors[3]={c1,c2,c3};REAL positions[3]={0,.5f,1};b.SetInterpolationColors(colors,positions,3);}g.FillPath(&b,&textPath);}

  int layout=int(values_[P_LAYOUT]+.5f);Font labelFont(family.get(),std::max(18.0f,(50+values_[P_FONT_SIZE]*260)*global*.16f),FontStyleBold,UnitPixel);SolidBrush topBrush(hsvColor(values_[P_TOP_H],values_[P_TOP_S],values_[P_TOP_B],values_[P_TOP_A]*opacity));SolidBrush bottomBrush(hsvColor(values_[P_BOTTOM_H],values_[P_BOTTOM_S],values_[P_BOTTOM_B],values_[P_BOTTOM_A]*opacity));StringFormat labelFormat;labelFormat.SetAlignment(StringAlignmentCenter);labelFormat.SetLineAlignment(StringAlignmentCenter);
  if(layout==1||layout==3||layout==4){RectF r(cx-boxW*.48f,box.Y+boxH*.06f,boxW*.96f,fontPx*.3f);g.DrawString(utf8ToWide(topText_).c_str(),-1,&labelFont,r,&labelFormat,&topBrush);}if(layout==2||layout==3){RectF r(cx-boxW*.48f,box.GetBottom()-fontPx*.36f,boxW*.96f,fontPx*.3f);g.DrawString(utf8ToWide(bottomText_).c_str(),-1,&labelFont,r,&labelFormat,&bottomBrush);}
  if(layout==4||mode==2){int current=std::max(1,int(std::round(values_[P_CURRENT_SLIDE]))),total=std::max(1,int(std::round(values_[P_TOTAL_SLIDES])));current=std::min(current,total);std::wstring slide=std::to_wstring(current)+L"/"+std::to_wstring(total);RectF sr(cx-boxW*.48f,box.Y+boxH*.04f,boxW*.96f,fontPx*.25f);g.DrawString(slide.c_str(),-1,&labelFont,sr,&labelFormat,&topBrush);}
  if(values_[P_SHOW_CLOCK]>.5f){std::time_t t=std::time(nullptr);std::tm tm{};localtime_s(&tm,&t);wchar_t buf[32]{};wcsftime(buf,32,values_[P_CLOCK_FORMAT]<.5f?L"%H:%M:%S":L"%I:%M:%S %p",&tm);StringFormat left;left.SetAlignment(StringAlignmentNear);left.SetLineAlignment(StringAlignmentCenter);RectF r(box.X+boxW*.04f,box.Y+boxH*.04f,boxW*.4f,fontPx*.25f);g.DrawString(buf,-1,&labelFont,r,&left,&topBrush);}
  if(values_[P_SHOW_PROGRESS]>.5f&&mode==2){float ratio=configuredSeconds_>0?brClamp01(float(std::max(0.0,displaySeconds_)/configuredSeconds_)):0;float ph=8+values_[P_PROGRESS_HEIGHT]*42;RectF base(box.X+boxW*.06f,box.GetBottom()-ph-boxH*.06f,boxW*.88f,ph);GraphicsPath bp;addRoundedRect(bp,base,values_[P_PROGRESS_RADIUS]*ph*.5f);SolidBrush bb(hsvColor(values_[P_PROGRESS_BG_H],values_[P_PROGRESS_BG_S],values_[P_PROGRESS_BG_B],.85f));g.FillPath(&bb,&bp);RectF fill=base;fill.Width*=ratio;Color pc=isCritical?hsvColor(values_[P_CRITICAL_H],values_[P_CRITICAL_S],values_[P_CRITICAL_B]):isWarning?hsvColor(values_[P_WARNING_H],values_[P_WARNING_S],values_[P_WARNING_B]):hsvColor(values_[P_PROGRESS_H],values_[P_PROGRESS_S],values_[P_PROGRESS_B]);if(fill.Width>1){GraphicsPath fp;addRoundedRect(fp,fill,values_[P_PROGRESS_RADIUS]*ph*.5f);SolidBrush fb(pc);g.FillPath(&fb,&fp);}}

  }
  Rect rect(0,0,viewportWidth_,viewportHeight_);BitmapData data{};if(bitmap.LockBits(&rect,ImageLockModeRead,PixelFormat32bppARGB,&data)!=Ok)return;
  GLint oldTexture=0,oldAlignment=4,oldRowLength=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&oldTexture);glGetIntegerv(GL_UNPACK_ALIGNMENT,&oldAlignment);glGetIntegerv(GL_UNPACK_ROW_LENGTH,&oldRowLength);if(!timerTexture_)glGenTextures(1,&timerTexture_);glBindTexture(GL_TEXTURE_2D,timerTexture_);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glPixelStorei(GL_UNPACK_ALIGNMENT,4);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,viewportWidth_,viewportHeight_,0,GL_BGRA,GL_UNSIGNED_BYTE,data.Scan0);glPixelStorei(GL_UNPACK_ALIGNMENT,oldAlignment);glPixelStorei(GL_UNPACK_ROW_LENGTH,oldRowLength);glBindTexture(GL_TEXTURE_2D,GLuint(oldTexture));bitmap.UnlockBits(&data);textureDirty_=false;
}

FFResult BRTimer::InitGL(const FFGLViewportStruct* viewport){viewportWidth_=viewport->width;viewportHeight_=viewport->height;if(!shader_.Compile(vertexShader,fragmentShader)||!quad_.Initialise())return FF_FAIL;textureDirty_=true;if(values_[P_AUTO_START]>.5f)startTimer(true);return CFFGLPlugin::InitGL(viewport);}
FFResult BRTimer::ProcessOpenGL(ProcessOpenGLStruct*){
  updateClock();int perf=int(values_[P_PERFORMANCE]+.5f);double fps=perf==0?10.0:(perf==1?30.0:60.0);auto now=std::chrono::steady_clock::now();long long frameBucket=static_cast<long long>(std::floor(std::chrono::duration<double>(now.time_since_epoch()).count()*fps));
  int endMode=int(values_[P_END_BEHAVIOR]+.5f);bool animated=int(values_[P_ANIMATION]+.5f)!=0||(ended_&&(endMode==1||endMode==3));long long animationSecond=static_cast<long long>(std::floor(std::abs(displaySeconds_)));if(animated&&animationSecond!=lastAnimationSecond_){animationStartedAt_=now;lastAnimationSecond_=animationSecond;}long long timeTick=int(values_[P_FORMAT]+.5f)==4?static_cast<long long>(std::floor(displaySeconds_*1000.0)):static_cast<long long>(std::floor(displaySeconds_));bool realClock=int(values_[P_MODE]+.5f)==3||values_[P_SHOW_CLOCK]>.5f;long long clockSecond=static_cast<long long>(std::time(nullptr));
  bool animationFrame=animated&&frameBucket!=lastFrameBucket_;bool clockFrame=realClock&&clockSecond!=lastClockSecond_;if(textureDirty_||timeTick!=lastRenderedTick_||animationFrame||clockFrame){renderTexture();lastRenderedTick_=timeTick;lastFrameBucket_=frameBucket;lastClockSecond_=clockSecond;}
  ScopedShaderBinding binding(shader_.GetGLID());glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,timerTexture_);glUniform1i(shader_.FindUniform("timerTex"),0);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);quad_.Draw();glDisable(GL_BLEND);glBindTexture(GL_TEXTURE_2D,0);return FF_SUCCESS;
}
FFResult BRTimer::DeInitGL(){releaseTexture();shader_.FreeGLResources();quad_.Release();return FF_SUCCESS;}

FFResult BRTimer::SetFloatParameter(unsigned index,float value){if(index>=P_COUNT)return FF_FAIL;values_[index]=value;bool pressed=value!=0;if(index==P_APPLY_TIME&&pressed)applyTime();else if(index==P_START&&pressed)startTimer(false);else if(index==P_PAUSE&&pressed)pauseTimer();else if(index==P_RESUME&&pressed)resumeTimer();else if(index==P_STOP&&pressed){updateClock();running_=paused_=false;stopped_=true;textureDirty_=true;}else if(index==P_RESET&&pressed)resetTimer();else if(index==P_RESTART&&pressed)startTimer(true);else if(index==P_PREV_SLIDE&&pressed){values_[P_CURRENT_SLIDE]=float(std::max(1,int(std::round(values_[P_CURRENT_SLIDE]))-1));RaiseParamEvent(P_CURRENT_SLIDE,FF_EVENT_FLAG_VALUE);}else if(index==P_NEXT_SLIDE&&pressed){int total=std::max(1,int(std::round(values_[P_TOTAL_SLIDES])));values_[P_CURRENT_SLIDE]=float(std::min(total,int(std::round(values_[P_CURRENT_SLIDE]))+1));RaiseParamEvent(P_CURRENT_SLIDE,FF_EVENT_FLAG_VALUE);}else if(index==P_RESET_SLIDE&&pressed){values_[P_CURRENT_SLIDE]=1;RaiseParamEvent(P_CURRENT_SLIDE,FF_EVENT_FLAG_VALUE);}textureDirty_=true;return FF_SUCCESS;}
float BRTimer::GetFloatParameter(unsigned index){return index<P_COUNT?values_[index]:0;}
FFResult BRTimer::SetTextParameter(unsigned index,const char* value){std::string text=value?value:"";if(index==P_TOP_TEXT)topText_=text;else if(index==P_BOTTOM_TEXT)bottomText_=text;else if(index==P_END_TEXT)endText_=text;else if(index==P_CREDIT)return FF_SUCCESS;else return FF_FAIL;textureDirty_=true;return FF_SUCCESS;}
char* BRTimer::GetTextParameter(unsigned index){static thread_local char buffer[8192];std::string value;if(index==P_TOP_TEXT)value=topText_;else if(index==P_BOTTOM_TEXT)value=bottomText_;else if(index==P_END_TEXT)value=endText_;else if(index==P_CREDIT)value=credit_;else return buffer;size_t len=std::min(value.size(),sizeof(buffer)-1);std::memcpy(buffer,value.data(),len);buffer[len]=0;return buffer;}
