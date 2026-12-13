#pragma once

// VTTFUZZ: Nonlinear transistor fuzz with bias/sag voltage starving and tone control.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttFuzzPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Fuzz; }
  const char* id() const noexcept override { return "VTTFUZZ"; }
  const char* displayName() const noexcept override { return "VTT Fuzz"; }
  const char* category() const noexcept override { return "Drive"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"fuzz", "Fuzz", "%", 0.0f, 100.0f, 70.0f},
        {"bias", "Bias / Sag", "%", 0.0f, 100.0f, 35.0f},
        {"tone", "Tone", "%", 0.0f, 100.0f, 50.0f},
        {"level", "Level", "dB", -18.0f, 18.0f, -4.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    fuzzSm_.prepare(sampleRate_, 15.0);
    biasSm_.prepare(sampleRate_, 15.0);
    levelSm_.prepare(sampleRate_, 15.0);
    fuzzSm_.reset(fuzz_);
    biasSm_.reset(bias_);
    levelSm_.reset(dbToGain(levelDb_));
    aaLp_.setLowPass(sampleRate_ * 2.0, std::min(15000.0, sampleRate_ * 0.38), 0.7071);
    dcHp_.setHighPass(sampleRate_, 35.0, 0.7071);
    sagCoeff_ = static_cast<float>(1.0 - std::exp(-1.0 / std::max(1.0, 0.018 * sampleRate_)));
    updateTone();
    reset();
  }

  void reset() noexcept override {
    aaLp_.reset();
    toneLp_.reset();
    dcHp_.reset();
    sagEnvL_ = sagEnvR_ = 0.0f;
    prevL_ = prevR_ = 0.0f;
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "fuzz") {
      fuzz_ = clampFinite(value, 0.0f, 100.0f);
      fuzzSm_.setTarget(fuzz_);
    } else if (paramId == "bias") {
      bias_ = clampFinite(value, 0.0f, 100.0f);
      biasSm_.setTarget(bias_);
    } else if (paramId == "tone") {
      tone_ = clampFinite(value, 0.0f, 100.0f);
      updateTone();
    } else if (paramId == "level") {
      levelDb_ = clampFinite(value, -18.0f, 18.0f);
      levelSm_.setTarget(dbToGain(levelDb_));
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "fuzz") return fuzz_;
    if (paramId == "bias") return bias_;
    if (paramId == "tone") return tone_;
    if (paramId == "level") return levelDb_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;
    for (int i = 0; i < numSamples; ++i) {
      const float wetMix = bypassSmoother_.next();
      const float f = fuzzSm_.next() * 0.01f;
      const float b = biasSm_.next() * 0.01f;
      const float drive = 6.0f + f * f * 120.0f;
      const float outGain = levelSm_.next();

      const float dryL = left[i];
      const float dryR = right[i];

      sagEnvL_ = flushDenormal(sagEnvL_ + sagCoeff_ * (std::abs(dryL) - sagEnvL_));
      sagEnvR_ = flushDenormal(sagEnvR_ + sagCoeff_ * (std::abs(dryR) - sagEnvR_));
      const float offsetL = b * 0.45f + sagEnvL_ * b * 0.8f;
      const float offsetR = b * 0.45f + sagEnvR_ * b * 0.8f;

      const float midL = 0.5f * (prevL_ + dryL);
      const float midR = 0.5f * (prevR_ + dryR);
      prevL_ = dryL;
      prevR_ = dryR;

      (void)aaLp_.processL(fuzzShape(midL * drive, offsetL));
      const float osL = aaLp_.processL(fuzzShape(dryL * drive, offsetL));
      (void)aaLp_.processR(fuzzShape(midR * drive, offsetR));
      const float osR = aaLp_.processR(fuzzShape(dryR * drive, offsetR));

      const float procL = dcHp_.processL(toneLp_.processL(osL)) * outGain;
      const float procR = dcHp_.processR(toneLp_.processR(osR)) * outGain;

      left[i] = dryL + wetMix * (procL - dryL);
      right[i] = dryR + wetMix * (procR - dryR);
    }
  }

 private:
  static inline float fuzzShape(float x, float biasOffset) noexcept {
    // Voltage-starved transistor wavefolding / sputtering gate behavior
    const float biased = x + biasOffset;
    const float clipped = std::tanh(biased * 1.8f);
    return clipped - std::tanh(biasOffset * 1.8f);
  }

  void updateTone() noexcept {
    const double cutoff = 700.0 + (tone_ * 0.01) * 5800.0;
    toneLp_.setLowPass(sampleRate_, cutoff, 0.85);
  }

  float fuzz_ = 70.0f;
  float bias_ = 35.0f;
  float tone_ = 50.0f;
  float levelDb_ = -4.0f;

  SmoothedParam fuzzSm_;
  SmoothedParam biasSm_;
  SmoothedParam levelSm_;
  StereoBiquad aaLp_;
  StereoBiquad toneLp_;
  StereoBiquad dcHp_;
  float sagCoeff_ = 0.002f;
  float sagEnvL_ = 0.0f;
  float sagEnvR_ = 0.0f;
  float prevL_ = 0.0f;
  float prevR_ = 0.0f;
};

}  // namespace vttrig::dsp
