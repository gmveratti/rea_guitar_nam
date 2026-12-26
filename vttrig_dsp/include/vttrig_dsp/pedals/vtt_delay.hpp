#pragma once

// VTTDELAY: Stereo delay with Classic and Tape modes, smooth click-free time
// interpolation, optional ping-pong, and true bypass trails preservation.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttDelayPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Delay; }
  const char* id() const noexcept override { return "VTTDELAY"; }
  const char* displayName() const noexcept override { return "VTT Delay"; }
  const char* category() const noexcept override { return "Time"; }
  bool supportsTrails() const noexcept override { return true; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"time", "Time", "ms", 20.0f, 1500.0f, 420.0f},
        {"feedback", "Feedback", "%", 0.0f, 92.0f, 38.0f},
        {"tone", "Tone", "%", 0.0f, 100.0f, 60.0f},
        {"mix", "Mix", "%", 0.0f, 100.0f, 28.0f},
        {"mode", "Mode", "", 0.0f, 2.0f, 0.0f, true, {"Classic", "Tape", "Ping-Pong"}},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    timeSm_.prepare(sampleRate_, 45.0);
    fbSm_.prepare(sampleRate_, 15.0);
    mixSm_.prepare(sampleRate_, 15.0);
    timeSm_.reset(timeMs_);
    fbSm_.reset(feedback_ * 0.01f);
    mixSm_.reset(mix_ * 0.01f);

    // Pre-allocate 1.6s stereo buffer off audio thread
    const size_t len = static_cast<size_t>(std::ceil(sampleRate_ * 1.6)) + 8;
    bufL_.assign(len, 0.0f);
    bufR_.assign(len, 0.0f);
    updateTone();
    reset();
  }

  void reset() noexcept override {
    std::fill(bufL_.begin(), bufL_.end(), 0.0f);
    std::fill(bufR_.begin(), bufR_.end(), 0.0f);
    write_ = 0;
    lpStateL_ = lpStateR_ = 0.0f;
    wowPhase_ = 0.0;
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "time") {
      timeMs_ = clampFinite(value, 20.0f, 1500.0f);
      timeSm_.setTarget(timeMs_);
    } else if (paramId == "feedback") {
      feedback_ = clampFinite(value, 0.0f, 92.0f);
      fbSm_.setTarget(feedback_ * 0.01f);
    } else if (paramId == "tone") {
      tone_ = clampFinite(value, 0.0f, 100.0f);
      updateTone();
    } else if (paramId == "mix") {
      mix_ = clampFinite(value, 0.0f, 100.0f);
      mixSm_.setTarget(mix_ * 0.01f);
    } else if (paramId == "mode") {
      mode_ = static_cast<int>(std::llround(clampFinite(value, 0.0f, 2.0f)));
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "time") return timeMs_;
    if (paramId == "feedback") return feedback_;
    if (paramId == "tone") return tone_;
    if (paramId == "mix") return mix_;
    if (paramId == "mode") return static_cast<float>(mode_);
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0 || bufL_.size() < 8) return;
    const size_t len = bufL_.size();

    for (int i = 0; i < numSamples; ++i) {
      // True trails: bypassSmoother_ gates the input send, letting tails ring out!
      const float sendGate = bypassSmoother_.next();
      const float mix = mixSm_.next();
      const float fb = fbSm_.next();
      const double baseDelaySamples = static_cast<double>(timeSm_.next()) * 0.001 * sampleRate_;

      double modSamples = 0.0;
      if (mode_ == 1) {
        // Tape mode: subtle wow & flutter
        wowPhase_ += kTwoPi * 0.85 / sampleRate_;
        if (wowPhase_ >= kTwoPi) wowPhase_ -= kTwoPi;
        modSamples = (std::sin(wowPhase_) * 0.0012 + std::sin(wowPhase_ * 5.3) * 0.00025) * sampleRate_;
      }

      const float echoL = readLinear(bufL_, write_, baseDelaySamples + modSamples);
      const float echoR = readLinear(bufR_, write_, baseDelaySamples - modSamples);

      lpStateL_ = flushDenormal(lpPole_ * lpStateL_ + (1.0f - lpPole_) * echoL);
      lpStateR_ = flushDenormal(lpPole_ * lpStateR_ + (1.0f - lpPole_) * echoR);

      const float satDrive = (mode_ == 1) ? 1.8f : 1.15f;
      const float regenL = std::tanh(lpStateL_ * satDrive) / satDrive;
      const float regenR = std::tanh(lpStateR_ * satDrive) / satDrive;

      const float dryL = left[i];
      const float dryR = right[i];
      const float inL = dryL * sendGate;
      const float inR = dryR * sendGate;

      if (mode_ == 2) {
        // Ping-Pong cross feedback
        bufL_[write_] = flushDenormal(inL + fb * regenR);
        bufR_[write_] = flushDenormal(inR * 0.5f + fb * regenL);
      } else {
        bufL_[write_] = flushDenormal(inL + fb * regenL);
        bufR_[write_] = flushDenormal(inR + fb * regenR);
      }

      write_ = (write_ + 1) % len;
      const float dryGain = 1.0f - sendGate * mix * 0.5f;
      left[i] = dryL * dryGain + echoL * mix;
      right[i] = dryR * dryGain + echoR * mix;
    }
  }

 private:
  static inline float readLinear(const std::vector<float>& buf, size_t write, double delaySamples) noexcept {
    const size_t len = buf.size();
    const double d = std::clamp(delaySamples, 1.0, static_cast<double>(len - 3));
    const size_t i0 = static_cast<size_t>(d);
    const float frac = static_cast<float>(d - static_cast<double>(i0));
    const size_t pos0 = (write + len - i0) % len;
    const size_t pos1 = (pos0 + len - 1) % len;
    return buf[pos0] + (buf[pos1] - buf[pos0]) * frac;
  }

  void updateTone() noexcept {
    const double cutoff = 1200.0 + (tone_ * 0.01) * 8800.0;
    lpPole_ = static_cast<float>(std::exp(-kTwoPi * cutoff / sampleRate_));
  }

  float timeMs_ = 420.0f;
  float feedback_ = 38.0f;
  float tone_ = 60.0f;
  float mix_ = 28.0f;
  int mode_ = 0;

  SmoothedParam timeSm_;
  SmoothedParam fbSm_;
  SmoothedParam mixSm_;
  std::vector<float> bufL_;
  std::vector<float> bufR_;
  size_t write_ = 0;
  float lpPole_ = 0.6f;
  float lpStateL_ = 0.0f;
  float lpStateR_ = 0.0f;
  double wowPhase_ = 0.0;
};

}  // namespace vttrig::dsp
