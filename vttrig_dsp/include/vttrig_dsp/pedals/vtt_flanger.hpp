#pragma once

// VTTFLANGER: Stereo modulated short-delay flanger with bipolar feedback (-90%..+90%).

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttFlangerPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Flanger; }
  const char* id() const noexcept override { return "VTTFLANGER"; }
  const char* displayName() const noexcept override { return "VTT Flanger"; }
  const char* category() const noexcept override { return "Modulation"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"rate", "Rate", "Hz", 0.05f, 5.0f, 0.35f},
        {"depth", "Depth", "%", 0.0f, 100.0f, 70.0f},
        {"feedback", "Feedback", "%", -90.0f, 90.0f, 45.0f},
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

    const size_t len = static_cast<size_t>(std::ceil(sampleRate_ * 0.02)) + 4;
    bufL_.assign(len, 0.0f);
    bufR_.assign(len, 0.0f);
    reset();
  }

  void reset() noexcept override {
    std::fill(bufL_.begin(), bufL_.end(), 0.0f);
    std::fill(bufR_.begin(), bufR_.end(), 0.0f);
    write_ = 0;
    phase_ = 0.0;
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "rate") {
      rateHz_ = clampFinite(value, 0.05f, 5.0f);
      rateSm_.setTarget(rateHz_);
    } else if (paramId == "depth") {
      depth_ = clampFinite(value, 0.0f, 100.0f);
      depthSm_.setTarget(depth_);
    } else if (paramId == "feedback") {
      feedback_ = clampFinite(value, -90.0f, 90.0f);
      fbSm_.setTarget(feedback_ * 0.01f);
    } else if (paramId == "mix") {
      mix_ = clampFinite(value, 0.0f, 100.0f);
      mixSm_.setTarget(mix_ * 0.01f);
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "rate") return rateHz_;
    if (paramId == "depth") return depth_;
    if (paramId == "feedback") return feedback_;
    if (paramId == "mix") return mix_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0 || bufL_.size() < 4) return;
    const size_t len = bufL_.size();
    const double minDelaySamples = 0.0003 * sampleRate_;
    const double maxSpanSamples = std::min(0.008 * sampleRate_, static_cast<double>(len - 3) - minDelaySamples);

    for (int i = 0; i < numSamples; ++i) {
      const float wetMix = mixSm_.next() * bypassSmoother_.next();
      const double rate = static_cast<double>(rateSm_.next());
      const double depth = static_cast<double>(depthSm_.next()) * 0.01;
      const float fb = fbSm_.next();

      phase_ += kTwoPi * rate / sampleRate_;
      if (phase_ >= kTwoPi) phase_ -= kTwoPi;

      const double lfoL = 0.5 * (1.0 + std::sin(phase_));
      const double lfoR = 0.5 * (1.0 + std::sin(phase_ + kPi * 0.5));  // 90 deg stereo spread

      const float dL = readFrac(bufL_, write_, minDelaySamples + lfoL * depth * maxSpanSamples);
      const float dR = readFrac(bufR_, write_, minDelaySamples + lfoR * depth * maxSpanSamples);

      const float dryL = left[i];
      const float dryR = right[i];
      bufL_[write_] = flushDenormal(std::tanh(dryL + fb * dL));
      bufR_[write_] = flushDenormal(std::tanh(dryR + fb * dR));
      write_ = (write_ + len - 1) % len;

      const float makeup = 1.0f + 0.65f * wetMix * (1.0f - wetMix);
      left[i] = (dryL + wetMix * (dL - dryL)) * makeup;
      right[i] = (dryR + wetMix * (dR - dryR)) * makeup;
    }
  }

 private:
  static inline float readFrac(const std::vector<float>& buf, size_t write, double delay) noexcept {
    const size_t len = buf.size();
    const double clamped = std::clamp(delay, 1.0, static_cast<double>(len - 3));
    const size_t idx = static_cast<size_t>(clamped);
    const float frac = static_cast<float>(clamped - static_cast<double>(idx));
    const float a = buf[(write + idx) % len];
    const float b = buf[(write + idx + 1) % len];
    return a + (b - a) * frac;
  }

  float rateHz_ = 0.35f;
  float depth_ = 70.0f;
  float feedback_ = 45.0f;
  float mix_ = 50.0f;
  SmoothedParam rateSm_;
  SmoothedParam depthSm_;
  SmoothedParam fbSm_;
  SmoothedParam mixSm_;
  std::vector<float> bufL_;
  std::vector<float> bufR_;
  size_t write_ = 0;
  double phase_ = 0.0;
};

}  // namespace vttrig::dsp
