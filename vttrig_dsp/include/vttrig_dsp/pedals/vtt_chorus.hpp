#pragma once

// VTTCHORUS: Stereo guitar chorus adapted from DaisySP ChorusEngine (MIT).
// Copyright (c) 2020 Electrosmith, Corp. Attribution in THIRD_PARTY_NOTICES.md.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttChorusPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Chorus; }
  const char* id() const noexcept override { return "VTTCHORUS"; }
  const char* displayName() const noexcept override { return "VTT Chorus"; }
  const char* category() const noexcept override { return "Modulation"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"rate", "Rate", "Hz", 0.1f, 8.0f, 1.2f},
        {"depth", "Depth", "%", 0.0f, 100.0f, 48.0f},
        {"feedback", "Feedback", "%", 0.0f, 60.0f, 20.0f},
        {"mix", "Mix", "%", 0.0f, 100.0f, 35.0f},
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

    // 50 ms delay line capacity for any sample rate
    const size_t len = static_cast<size_t>(std::ceil(sampleRate_ * 0.05)) + 4;
    voiceL_.prepare(len, 0.0, 1.0);
    voiceR_.prepare(len, 1.0, -1.0);
    reset();
  }

  void reset() noexcept override {
    voiceL_.reset(0.0, 1.0);
    voiceR_.reset(1.0, -1.0);
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "rate") {
      rateHz_ = clampFinite(value, 0.1f, 8.0f);
      rateSm_.setTarget(rateHz_);
    } else if (paramId == "depth") {
      depth_ = clampFinite(value, 0.0f, 100.0f);
      depthSm_.setTarget(depth_);
    } else if (paramId == "feedback") {
      feedback_ = clampFinite(value, 0.0f, 60.0f);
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
    if (!left || !right || numSamples <= 0) return;
    const double baseDelay = 0.006025 * sampleRate_;

    for (int i = 0; i < numSamples; ++i) {
      const float wetMix = mixSm_.next() * bypassSmoother_.next();
      const double rate = static_cast<double>(rateSm_.next());
      const double depth = static_cast<double>(depthSm_.next()) * 0.01;
      const double fb = static_cast<double>(fbSm_.next());
      const double inc = 4.0 * rate / sampleRate_;
      const double modAmt = depth * 0.90 * baseDelay;

      const float dryL = left[i];
      const float dryR = right[i];
      const float wL = static_cast<float>(voiceL_.process(dryL, baseDelay, modAmt, inc, fb));
      const float wR = static_cast<float>(voiceR_.process(dryR, baseDelay, modAmt, inc, fb));

      // Equal-power / comb-loss compensation (~+2.2 dB around 50% mix)
      const float makeup = 1.0f + 0.55f * wetMix * (1.0f - wetMix);
      left[i] = (dryL + wetMix * (wL - dryL)) * makeup;
      right[i] = (dryR + wetMix * (wR - dryR)) * makeup;
    }
  }

 private:
  class Voice {
   public:
    void prepare(size_t length, double initPhase, double initDir) {
      ring_.assign(length, 0.0f);
      reset(initPhase, initDir);
    }

    void reset(double initPhase, double initDir) noexcept {
      std::fill(ring_.begin(), ring_.end(), 0.0f);
      write_ = 0;
      phase_ = initPhase;
      dir_ = initDir;
    }

    double process(float input, double base, double amount, double absInc, double fb) noexcept {
      if (ring_.size() < 4) return input;
      phase_ += absInc * dir_;
      if (phase_ > 1.0) {
        phase_ = 2.0 - phase_;
        dir_ = -1.0;
      } else if (phase_ < -1.0) {
        phase_ = -2.0 - phase_;
        dir_ = 1.0;
      }

      const double maxDelay = static_cast<double>(ring_.size() - 3);
      const double delay = std::clamp(base + phase_ * amount, 1.0, maxDelay);
      const size_t whole = static_cast<size_t>(delay);
      const double frac = delay - static_cast<double>(whole);
      const size_t len = ring_.size();
      const float a = ring_[(write_ + whole) % len];
      const float b = ring_[(write_ + whole + 1) % len];
      const float delayed = static_cast<float>(a + (b - a) * frac);

      ring_[write_] = flushDenormal(input + static_cast<float>(fb) * delayed);
      write_ = (write_ + len - 1) % len;
      return delayed;
    }

   private:
    std::vector<float> ring_;
    size_t write_ = 0;
    double phase_ = 0.0;
    double dir_ = 1.0;
  };

  float rateHz_ = 1.2f;
  float depth_ = 48.0f;
  float feedback_ = 20.0f;
  float mix_ = 35.0f;
  SmoothedParam rateSm_;
  SmoothedParam depthSm_;
  SmoothedParam fbSm_;
  SmoothedParam mixSm_;
  Voice voiceL_;
  Voice voiceR_;
};

}  // namespace vttrig::dsp
