#pragma once

// VTTTREMOLO: Stereo amplitude modulation with sine/triangle/square shapes
// and optional stereo autopan phase offset.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttTremoloPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Tremolo; }
  const char* id() const noexcept override { return "VTTTREMOLO"; }
  const char* displayName() const noexcept override { return "VTT Tremolo"; }
  const char* category() const noexcept override { return "Modulation"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"rate", "Rate", "Hz", 0.2f, 14.0f, 4.5f},
        {"depth", "Depth", "%", 0.0f, 100.0f, 65.0f},
        {"shape", "Shape", "", 0.0f, 2.0f, 0.0f, true, {"Sine", "Triangle", "Square"}},
        {"stereo", "Stereo Phase", "%", 0.0f, 100.0f, 0.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    rateSm_.prepare(sampleRate_, 20.0);
    depthSm_.prepare(sampleRate_, 15.0);
    rateSm_.reset(rateHz_);
    depthSm_.reset(depth_ * 0.01f);
    reset();
  }

  void reset() noexcept override {
    phase_ = 0.0;
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "rate") {
      rateHz_ = clampFinite(value, 0.2f, 14.0f);
      rateSm_.setTarget(rateHz_);
    } else if (paramId == "depth") {
      depth_ = clampFinite(value, 0.0f, 100.0f);
      depthSm_.setTarget(depth_ * 0.01f);
    } else if (paramId == "shape") {
      shape_ = static_cast<int>(std::llround(clampFinite(value, 0.0f, 2.0f)));
    } else if (paramId == "stereo") {
      stereoPhase_ = clampFinite(value, 0.0f, 100.0f);
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "rate") return rateHz_;
    if (paramId == "depth") return depth_;
    if (paramId == "shape") return static_cast<float>(shape_);
    if (paramId == "stereo") return stereoPhase_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;
    const double phaseOffset = (stereoPhase_ * 0.01) * 0.5;  // up to 180 degrees

    for (int i = 0; i < numSamples; ++i) {
      const float active = bypassSmoother_.next();
      const float depth = depthSm_.next() * active;
      const double rate = static_cast<double>(rateSm_.next());

      phase_ += rate / sampleRate_;
      if (phase_ >= 1.0) phase_ -= 1.0;

      const double pR = phase_ + phaseOffset - std::floor(phase_ + phaseOffset);
      const float lfoL = evalWave(phase_, shape_);
      const float lfoR = evalWave(pR, shape_);

      const float gainL = 1.0f - depth * (1.0f - lfoL);
      const float gainR = 1.0f - depth * (1.0f - lfoR);

      left[i] *= gainL;
      right[i] *= gainR;
    }
  }

 private:
  static inline float evalWave(double p, int shape) noexcept {
    if (shape == 1) {
      // Triangle [0, 1]
      return static_cast<float>(1.0 - std::abs(2.0 * p - 1.0));
    }
    if (shape == 2) {
      // Softened square [0, 1] to avoid harsh clicks
      const double s = std::sin(kTwoPi * p);
      return static_cast<float>(0.5 * (1.0 + std::tanh(s * 6.0)));
    }
    // Sine [0, 1]
    return static_cast<float>(0.5 * (1.0 + std::sin(kTwoPi * p)));
  }

  float rateHz_ = 4.5f;
  float depth_ = 65.0f;
  int shape_ = 0;
  float stereoPhase_ = 0.0f;
  SmoothedParam rateSm_;
  SmoothedParam depthSm_;
  double phase_ = 0.0;
};

}  // namespace vttrig::dsp
