#pragma once

// VTTAUTOWAH: Dynamic Envelope Filter / Auto-Wah (Mutron III / Q-Tron inspired).
// Key DSP features:
//  - Pick-sensitive dual-time-constant envelope follower (fast attack, musical release).
//  - Zero-delay-feedback (Cytomic/TPT) State-Variable Filter (BPF / LPF / HPF modes)
//    that stays 100% stable under rapid pick-transient cutoff modulation.
//  - Up / Down sweep direction, Sensitivity, Resonance (Peak), Range, and Mix.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttAutoWahPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::AutoWah; }
  const char* id() const noexcept override { return "VTTAUTOWAH"; }
  const char* displayName() const noexcept override { return "VTT Auto-Wah"; }
  const char* category() const noexcept override { return "Tone"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"sensitivity", "Sensitivity", "%", 0.0f, 100.0f, 65.0f},
        {"resonance", "Resonance", "%", 0.0f, 100.0f, 60.0f},
        {"range", "Range", "%", 0.0f, 100.0f, 70.0f},
        {"mode", "Mode", "", 0.0f, 2.0f, 0.0f, true, {"Bandpass", "Lowpass", "Down"}},
        {"mix", "Mix", "%", 0.0f, 100.0f, 85.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    sensSm_.prepare(sampleRate_, 15.0);
    resSm_.prepare(sampleRate_, 15.0);
    rangeSm_.prepare(sampleRate_, 15.0);
    mixSm_.prepare(sampleRate_, 15.0);
    sensSm_.reset(sensitivity_ * 0.01f);
    resSm_.reset(resonance_ * 0.01f);
    rangeSm_.reset(range_ * 0.01f);
    mixSm_.reset(mix_ * 0.01f);

    atkCoeff_ = static_cast<float>(1.0 - std::exp(-1.0 / std::max(1.0, 0.004 * sampleRate_)));
    relCoeff_ = static_cast<float>(1.0 - std::exp(-1.0 / std::max(1.0, 0.140 * sampleRate_)));
    reset();
  }

  void reset() noexcept override {
    env_ = 0.0f;
    ic1L_ = ic2L_ = 0.0f;
    ic1R_ = ic2R_ = 0.0f;
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "sensitivity") {
      sensitivity_ = clampFinite(value, 0.0f, 100.0f);
      sensSm_.setTarget(sensitivity_ * 0.01f);
    } else if (paramId == "resonance") {
      resonance_ = clampFinite(value, 0.0f, 100.0f);
      resSm_.setTarget(resonance_ * 0.01f);
    } else if (paramId == "range") {
      range_ = clampFinite(value, 0.0f, 100.0f);
      rangeSm_.setTarget(range_ * 0.01f);
    } else if (paramId == "mode") {
      mode_ = static_cast<int>(std::lround(clampFinite(value, 0.0f, 2.0f)));
    } else if (paramId == "mix") {
      mix_ = clampFinite(value, 0.0f, 100.0f);
      mixSm_.setTarget(mix_ * 0.01f);
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "sensitivity") return sensitivity_;
    if (paramId == "resonance") return resonance_;
    if (paramId == "range") return range_;
    if (paramId == "mode") return static_cast<float>(mode_);
    if (paramId == "mix") return mix_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;

    const double invSr = 1.0 / std::max(1.0, sampleRate_);

    for (int i = 0; i < numSamples; ++i) {
      const float wetMix = mixSm_.next() * bypassSmoother_.next();
      const float sens = 1.5f + sensSm_.next() * 14.0f;
      const float res = resSm_.next();
      const float rng = rangeSm_.next();

      const float dryL = left[i];
      const float dryR = right[i];
      const float det = std::max(std::abs(dryL), std::abs(dryR));
      const float coeff = (det > env_) ? atkCoeff_ : relCoeff_;
      env_ = flushDenormal(env_ + coeff * (det - env_));

      const float mod = std::clamp(env_ * sens, 0.0f, 1.0f);
      const float norm = (mode_ == 2) ? (1.0f - mod) : mod;

      const double minHz = 260.0;
      const double maxHz = 1200.0 + static_cast<double>(rng) * 3200.0;
      const double fc = std::clamp(minHz * std::pow(maxHz / minHz, static_cast<double>(norm)),
                                   120.0, sampleRate_ * 0.40);

      // Cytomic TPT SVF (guaranteed stable under fast modulation)
      const float g = static_cast<float>(std::tan(kPi * fc * invSr));
      const float k = 1.6f - res * 1.32f;  // Q ~ 0.62 to 3.6
      const float a1 = 1.0f / (1.0f + g * (g + k));
      const float a2 = g * a1;
      const float a3 = g * a2;

      auto runSvf = [&](float v0, float& ic1, float& ic2) noexcept -> float {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = flushDenormal(2.0f * v1 - ic1);
        ic2 = flushDenormal(2.0f * v2 - ic2);
        return (mode_ == 1) ? v2 : (v1 * (1.25f + res * 0.5f));
      };

      const float filtL = std::tanh(runSvf(dryL, ic1L_, ic2L_) * 0.95f);
      const float filtR = std::tanh(runSvf(dryR, ic1R_, ic2R_) * 0.95f);

      left[i] = dryL + wetMix * (filtL - dryL);
      right[i] = dryR + wetMix * (filtR - dryR);
    }
  }

 private:
  float sensitivity_ = 65.0f;
  float resonance_ = 60.0f;
  float range_ = 70.0f;
  int mode_ = 0;  // 0=BPF Up, 1=LPF Up, 2=BPF Down
  float mix_ = 85.0f;

  SmoothedParam sensSm_;
  SmoothedParam resSm_;
  SmoothedParam rangeSm_;
  SmoothedParam mixSm_;
  float atkCoeff_ = 0.005f;
  float relCoeff_ = 0.0002f;
  float env_ = 0.0f;
  float ic1L_ = 0.0f, ic2L_ = 0.0f;
  float ic1R_ = 0.0f, ic2R_ = 0.0f;
};

}  // namespace vttrig::dsp
