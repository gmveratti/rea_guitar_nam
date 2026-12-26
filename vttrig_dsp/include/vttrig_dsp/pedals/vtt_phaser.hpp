#pragma once

// VTTPHASER: Stereo 4/6-stage first-order all-pass phaser with quadrature LFO.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttPhaserPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Phaser; }
  const char* id() const noexcept override { return "VTTPHASER"; }
  const char* displayName() const noexcept override { return "VTT Phaser"; }
  const char* category() const noexcept override { return "Modulation"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"rate", "Rate", "Hz", 0.05f, 6.0f, 0.6f},
        {"depth", "Depth", "%", 0.0f, 100.0f, 75.0f},
        {"feedback", "Feedback", "%", -85.0f, 85.0f, 45.0f},
        {"stages", "Stages", "", 4.0f, 6.0f, 4.0f},
        {"mix", "Mix", "%", 0.0f, 100.0f, 50.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    rateSm_.prepare(sampleRate_, 20.0);
    depthSm_.prepare(sampleRate_, 20.0);
    fbSm_.prepare(sampleRate_, 20.0);
    mixSm_.prepare(sampleRate_, 15.0);
    rateSm_.reset(rateHz_);
    depthSm_.reset(depth_);
    fbSm_.reset(feedback_ * 0.01f);
    mixSm_.reset(mix_ * 0.01f);
    reset();
  }

  void reset() noexcept override {
    for (auto& s : apL_) s = 0.0f;
    for (auto& s : apR_) s = 0.0f;
    fbL_ = fbR_ = 0.0f;
    phase_ = 0.0;
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "rate") {
      rateHz_ = clampFinite(value, 0.05f, 6.0f);
      rateSm_.setTarget(rateHz_);
    } else if (paramId == "depth") {
      depth_ = clampFinite(value, 0.0f, 100.0f);
      depthSm_.setTarget(depth_);
    } else if (paramId == "feedback") {
      feedback_ = clampFinite(value, -85.0f, 85.0f);
      fbSm_.setTarget(feedback_ * 0.01f);
    } else if (paramId == "stages") {
      stages_ = (value >= 5.0f) ? 6 : 4;
    } else if (paramId == "mix") {
      mix_ = clampFinite(value, 0.0f, 100.0f);
      mixSm_.setTarget(mix_ * 0.01f);
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "rate") return rateHz_;
    if (paramId == "depth") return depth_;
    if (paramId == "feedback") return feedback_;
    if (paramId == "stages") return static_cast<float>(stages_);
    if (paramId == "mix") return mix_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;
    const int numStages = stages_;

    for (int i = 0; i < numSamples; ++i) {
      const float wetMix = mixSm_.next() * bypassSmoother_.next();
      const double rate = static_cast<double>(rateSm_.next());
      const double depth = static_cast<double>(depthSm_.next()) * 0.01;
      const float fb = fbSm_.next();

      phase_ += kTwoPi * rate / sampleRate_;
      if (phase_ >= kTwoPi) phase_ -= kTwoPi;

      const double lfoL = 0.5 * (1.0 + std::sin(phase_));
      const double lfoR = 0.5 * (1.0 + std::sin(phase_ + kPi * 0.5));

      const double freqL = 220.0 * std::pow(12.0, lfoL * depth);
      const double freqR = 220.0 * std::pow(12.0, lfoR * depth);
      const float aL = allpassCoeff(freqL, sampleRate_);
      const float aR = allpassCoeff(freqR, sampleRate_);

      const float dryL = left[i];
      const float dryR = right[i];

      float yL = std::tanh(dryL + fbL_ * fb);
      float yR = std::tanh(dryR + fbR_ * fb);

      for (int s = 0; s < numStages; ++s) {
        const float outL = -aL * yL + apL_[s];
        apL_[s] = flushDenormal(yL + aL * outL);
        yL = outL;

        const float outR = -aR * yR + apR_[s];
        apR_[s] = flushDenormal(yR + aR * outR);
        yR = outR;
      }

      fbL_ = yL;
      fbR_ = yR;

      const float makeup = 1.0f + 0.65f * wetMix * (1.0f - wetMix);
      left[i] = (dryL + wetMix * (yL - dryL)) * makeup;
      right[i] = (dryR + wetMix * (yR - dryR)) * makeup;
    }
  }

 private:
  static inline float allpassCoeff(double freq, double sr) noexcept {
    const double t = std::tan(kPi * std::clamp(freq, 40.0, sr * 0.4) / sr);
    return static_cast<float>((1.0 - t) / (1.0 + t));
  }

  float rateHz_ = 0.6f;
  float depth_ = 75.0f;
  float feedback_ = 45.0f;
  int stages_ = 4;
  float mix_ = 50.0f;

  SmoothedParam rateSm_;
  SmoothedParam depthSm_;
  SmoothedParam fbSm_;
  SmoothedParam mixSm_;
  std::array<float, 6> apL_{};
  std::array<float, 6> apR_{};
  float fbL_ = 0.0f;
  float fbR_ = 0.0f;
  double phase_ = 0.0;
};

}  // namespace vttrig::dsp
