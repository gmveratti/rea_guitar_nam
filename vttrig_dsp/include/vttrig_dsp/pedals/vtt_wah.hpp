#pragma once

// VTTWAH: Resonant state-variable bandpass wah filter with manual pedal control
// (MIDI-mappable) and optional envelope Auto-Wah sensitivity.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttWahPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Wah; }
  const char* id() const noexcept override { return "VTTWAH"; }
  const char* displayName() const noexcept override { return "VTT Wah"; }
  const char* category() const noexcept override { return "Tone"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"pedal", "Pedal", "%", 0.0f, 100.0f, 50.0f},
        {"resonance", "Resonance", "%", 10.0f, 95.0f, 65.0f},
        {"auto", "Auto-Wah", "%", 0.0f, 100.0f, 0.0f},
        {"mix", "Mix", "%", 0.0f, 100.0f, 100.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    pedalSm_.prepare(sampleRate_, 12.0);
    resSm_.prepare(sampleRate_, 15.0);
    mixSm_.prepare(sampleRate_, 15.0);
    pedalSm_.reset(pedal_);
    resSm_.reset(resonance_);
    mixSm_.reset(mix_ * 0.01f);
    envAttack_ = static_cast<float>(1.0 - std::exp(-1.0 / std::max(1.0, 0.008 * sampleRate_)));
    envRelease_ = static_cast<float>(1.0 - std::exp(-1.0 / std::max(1.0, 0.14 * sampleRate_)));
    reset();
  }

  void reset() noexcept override {
    ic1L_ = ic2L_ = ic1R_ = ic2R_ = 0.0f;
    env_ = 0.0f;
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "pedal") {
      pedal_ = clampFinite(value, 0.0f, 100.0f);
      pedalSm_.setTarget(pedal_);
    } else if (paramId == "resonance") {
      resonance_ = clampFinite(value, 10.0f, 95.0f);
      resSm_.setTarget(resonance_);
    } else if (paramId == "auto") {
      autoSens_ = clampFinite(value, 0.0f, 100.0f);
    } else if (paramId == "mix") {
      mix_ = clampFinite(value, 0.0f, 100.0f);
      mixSm_.setTarget(mix_ * 0.01f);
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "pedal") return pedal_;
    if (paramId == "resonance") return resonance_;
    if (paramId == "auto") return autoSens_;
    if (paramId == "mix") return mix_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;
    for (int i = 0; i < numSamples; ++i) {
      const float wetMix = mixSm_.next() * bypassSmoother_.next();
      const float dryL = left[i];
      const float dryR = right[i];

      const float peak = std::max(std::abs(dryL), std::abs(dryR));
      const float envCoeff = (peak > env_) ? envAttack_ : envRelease_;
      env_ = flushDenormal(env_ + envCoeff * (peak - env_));

      const float pos = std::clamp(pedalSm_.next() * 0.01f + (autoSens_ * 0.01f) * std::min(1.0f, env_ * 4.0f), 0.0f, 1.0f);
      // Musical exponential sweep: 350 Hz to 2400 Hz
      const double freq = 350.0 * std::pow(2400.0 / 350.0, static_cast<double>(pos));
      const double q = 1.2 + (resSm_.next() * 0.01) * 5.5;

      // Cytomic / TPT SVF bandpass
      const float g = static_cast<float>(std::tan(kPi * std::min(freq, sampleRate_ * 0.42) / sampleRate_));
      const float k = static_cast<float>(1.0 / q);
      const float a1 = 1.0f / (1.0f + g * (g + k));
      const float a2 = g * a1;
      const float a3 = g * a2;

      const float v3L = dryL - ic2L_;
      const float v1L = a1 * ic1L_ + a2 * v3L;
      const float v2L = ic2L_ + a2 * ic1L_ + a3 * v3L;
      ic1L_ = flushDenormal(2.0f * v1L - ic1L_);
      ic2L_ = flushDenormal(2.0f * v2L - ic2L_);

      const float v3R = dryR - ic2R_;
      const float v1R = a1 * ic1R_ + a2 * v3R;
      const float v2R = ic2R_ + a2 * ic1R_ + a3 * v3R;
      ic1R_ = flushDenormal(2.0f * v1R - ic1R_);
      ic2R_ = flushDenormal(2.0f * v2R - ic2R_);

      const float bpL = v1L * 1.8f;
      const float bpR = v1R * 1.8f;

      left[i] = dryL + wetMix * (bpL - dryL);
      right[i] = dryR + wetMix * (bpR - dryR);
    }
  }

 private:
  float pedal_ = 50.0f;
  float resonance_ = 65.0f;
  float autoSens_ = 0.0f;
  float mix_ = 100.0f;

  SmoothedParam pedalSm_;
  SmoothedParam resSm_;
  SmoothedParam mixSm_;

  float envAttack_ = 0.005f;
  float envRelease_ = 0.0005f;
  float env_ = 0.0f;
  float ic1L_ = 0.0f, ic2L_ = 0.0f;
  float ic1R_ = 0.0f, ic2R_ = 0.0f;
};

}  // namespace vttrig::dsp
