#pragma once

// VTTBITCRUSH: Digital Lo-Fi / Bitcrusher (Guitar Rig Bite / Digital LoFi family).
// Key DSP features:
//  - Fractional sample-rate decimation (zero-order hold phase accumulator from native
//    sample rate down to 800 Hz for authentic vintage sampler crunch and aliasing grit).
//  - Mid-tread bit-depth quantization (2 to 16 bits) with smooth parameter tracking.
//  - Post-decimation analog-style resonant low-pass filter (800 Hz - 18 kHz) to tame
//    harsh digital ultrasonic edges + wet/dry Mix control.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttBitcrushPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Bitcrush; }
  const char* id() const noexcept override { return "VTTBITCRUSH"; }
  const char* displayName() const noexcept override { return "VTT LoFi Bite"; }
  const char* category() const noexcept override { return "Drive"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"bits", "Bits", "bit", 2.0f, 16.0f, 8.0f},
        {"rate", "Sample Rate", "Hz", 800.0f, 48000.0f, 12000.0f},
        {"filter", "Tone Filter", "Hz", 800.0f, 18000.0f, 8500.0f},
        {"mix", "Mix", "%", 0.0f, 100.0f, 100.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    mixSm_.prepare(sampleRate_, 15.0);
    mixSm_.reset(mix_ * 0.01f);
    dcHp_.setHighPass(sampleRate_, 25.0, 0.7071);
    updateFilter();
    reset();
  }

  void reset() noexcept override {
    postLp_.reset();
    dcHp_.reset();
    phase_ = 0.0f;
    holdL_ = holdR_ = 0.0f;
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "bits") {
      bits_ = clampFinite(value, 2.0f, 16.0f);
    } else if (paramId == "rate") {
      targetRate_ = clampFinite(value, 800.0f, 48000.0f);
    } else if (paramId == "filter") {
      filterHz_ = clampFinite(value, 800.0f, 18000.0f);
      updateFilter();
    } else if (paramId == "mix") {
      mix_ = clampFinite(value, 0.0f, 100.0f);
      mixSm_.setTarget(mix_ * 0.01f);
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "bits") return bits_;
    if (paramId == "rate") return targetRate_;
    if (paramId == "filter") return filterHz_;
    if (paramId == "mix") return mix_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;

    const float phaseInc = std::clamp(
        static_cast<float>(targetRate_ / std::max(1.0, sampleRate_)), 0.01f, 1.0f);
    const float levels = std::pow(2.0f, bits_ - 1.0f);
    const float invLevels = 1.0f / levels;

    for (int i = 0; i < numSamples; ++i) {
      const float wetMix = mixSm_.next() * bypassSmoother_.next();
      const float dryL = left[i];
      const float dryR = right[i];

      phase_ += phaseInc;
      if (phase_ >= 1.0f) {
        phase_ -= 1.0f;
        // Mid-tread bit quantization clamped to [-1, 1]
        const float cL = std::clamp(dryL, -1.0f, 1.0f);
        const float cR = std::clamp(dryR, -1.0f, 1.0f);
        holdL_ = std::round(cL * levels) * invLevels;
        holdR_ = std::round(cR * levels) * invLevels;
      }

      const float procL = dcHp_.processL(postLp_.processL(holdL_));
      const float procR = dcHp_.processR(postLp_.processR(holdR_));

      left[i] = dryL + wetMix * (procL - dryL);
      right[i] = dryR + wetMix * (procR - dryR);
    }
  }

 private:
  void updateFilter() noexcept {
    const double clamped = std::min(static_cast<double>(filterHz_), sampleRate_ * 0.44);
    postLp_.setLowPass(sampleRate_, clamped, 0.85);
  }

  float bits_ = 8.0f;
  float targetRate_ = 12000.0f;
  float filterHz_ = 8500.0f;
  float mix_ = 100.0f;

  SmoothedParam mixSm_;
  StereoBiquad postLp_;
  StereoBiquad dcHp_;
  float phase_ = 0.0f;
  float holdL_ = 0.0f, holdR_ = 0.0f;
};

}  // namespace vttrig::dsp
