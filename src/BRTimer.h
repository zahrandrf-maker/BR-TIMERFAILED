#pragma once

#include <FFGLSDK.h>
#include <chrono>
#include <memory>
#include <string>
#include <vector>

namespace Gdiplus { class PrivateFontCollection; }

class BRTimer final : public CFFGLPlugin {
public:
  BRTimer();
  ~BRTimer() override;

  FFResult InitGL(const FFGLViewportStruct* viewport) override;
  FFResult ProcessOpenGL(ProcessOpenGLStruct* process) override;
  FFResult DeInitGL() override;
  FFResult SetFloatParameter(unsigned int index, float value) override;
  float GetFloatParameter(unsigned int index) override;
  FFResult SetTextParameter(unsigned int index, const char* value) override;
  char* GetTextParameter(unsigned int index) override;

private:
  void addOption(unsigned int parameter, unsigned int element, const char* name, float value);
  void addIntegerParameter(unsigned int parameter, const char* name, float minimum, float maximum);
  bool loadEmbeddedFont(unsigned int resourceId);
  void applyTime();
  void startTimer(bool restart);
  void pauseTimer();
  void resumeTimer();
  void resetTimer();
  void updateClock();
  void renderTexture();
  void releaseTexture();
  std::wstring formatTime(double seconds) const;
  std::wstring utf8ToWide(const std::string& value) const;

  std::vector<float> values_;
  std::string topText_ = "EVENT STARTS IN";
  std::string bottomText_ = "PLEASE STAND BY";
  std::string endText_ = "TIME IS UP";
  const std::string credit_ = "Effect by Belajar Resolume";

  unsigned int viewportWidth_ = 1920;
  unsigned int viewportHeight_ = 1080;
  unsigned int timerTexture_ = 0;
  unsigned long long gdiplusToken_ = 0;
  std::unique_ptr<Gdiplus::PrivateFontCollection> digitalFonts_;
  bool textureDirty_ = true;
  bool running_ = false;
  bool paused_ = false;
  bool stopped_ = false;
  bool ended_ = false;
  bool hiddenByEnd_ = false;
  double configuredSeconds_ = 300.0;
  double elapsedSeconds_ = 0.0;
  double displaySeconds_ = 300.0;
  long long lastRenderedTick_ = -1;
  long long lastFrameBucket_ = -1;
  long long lastClockSecond_ = -1;
  long long lastAnimationSecond_ = -1;
  std::chrono::steady_clock::time_point lastTick_;
  std::chrono::steady_clock::time_point startedAt_;
  std::chrono::steady_clock::time_point animationStartedAt_;

  ffglex::FFGLShader shader_;
  ffglex::FFGLScreenQuad quad_;
};
