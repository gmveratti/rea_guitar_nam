#pragma once

// VTTSPRING: Dispersive Surf / Combo Spring Tank Reverb (Accutronics 3-spring inspired).
// Key DSP features:
//  - Cascaded dispersive all-pass chirp chain (24 first-order all-pass stages tuned to
//    create the authentic frequency-dependent metallic "boing / drip" of steel springs).
//  - Three parallel mutually-prime spring delay tanks (31.3 ms, 37.9 ms, 43.1 ms) with
//    bandpass tank transducer shaping (140 Hz - 4.2 kHz) and Dwell saturation.
//  - Smooth trails preserved on bypass.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttSpringPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::SpringReverb; }
  const char* id() const noexcept override { return "VTTSPRING"; }
  const char* displayName() const noexcept override { return "VTT Spring"; }
  const char* category() const noexcept override { return "Time"; }
  bool supportsTrails() const noexcept override { return true; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"dwell", "Dwell", "%", 0.0f, 100.0f, 55.0f},
        {"decay", "Decay", "%", 10.0f, 95.0f, 65.0f},
        {"tone", "Tone", "%", 0.0f, 100.0f, 55.0f},
        {"mix", "Mix", "%", 0.0f, 100.0f, 35.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    dwellSm_.prepare(sampleRate_, 15.0);
    decaySm_.prepare(sampleRate_, 20.0);
    mixSm_.prepare(sampleRate_, 15.0);
    dwellSm_.reset(dwell_ * 0.01f);
    decaySm_.reset(decay_ * 0.01f);
    mixSm_.reset(mix_ * 0.01f);

    tankHp_.setHighPass(sampleRate_, 150.0, 0.7071);
    updateTone();

    static constexpr double kSpringMs[3] = {31.3, 37.9, 43.7};
    for (int t = 0; t < 3; ++t) {
      tankLen_[t] = std::max(64, static_cast<int>(std::lround(kSpringMs[t] * 0.001 * sampleRate_)));
      tankBuf_[t].assign(static_cast<size_t>(tankLen_[t]), 0.0f);
      tankIdx_[t] = 0;
      tankLpState_[t] = 0.0f;
    }
    reset();
  }

  void reset() noexcept override {
    tankHp_.reset();
    toneLp_.reset();
    for (int i = 0; i < kNumChirpStages; ++i) chirpZ_[i] = 0.0f;
    for (int t = 0; t < 3; ++t) {
      std::fill(tankBuf_[t].begin(), tankBuf_[t].end(), 0.0f);
      tankIdx_[t] = 0;
      tankLpState_[t] = 0.0f;
    }
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "dwell") {
      dwell_ = clampFinite(value, 0.0f, 100.0f);
      dwellSm_.setTarget(dwell_ * 0.01f);
    } else if (paramId == "decay") {
      decay_ = clampFinite(value, 10.0f, 95.0f);
      decaySm_.setTarget(decay_ * 0.01f);
    } else if (paramId == "tone") {
      tone_ = clampFinite(value, 0.0f, 100.0f);
      updateTone();
    } else if (paramId == "mix") {
      mix_ = clampFinite(value, 0.0f, 100.0f);
      mixSm_.setTarget(mix_ * 0.01f);
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "dwell") return dwell_;
    if (paramId == "decay") return decay_;
    if (paramId == "tone") return tone_;
    if (paramId == "mix") return mix_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;
    constexpr float kChirpCoef = -0.68f;  // Negative allpass disperses highs slower than lows ("drip")
    const float damp = 0.25f + (1.0f - tone_ * 0.01f) * 0.45f;

    for (int i = 0; i < numSamples; ++i) {
      const float bp = bypassSmoother_.next();
      const float dwell = 0.6f + dwellSm_.next() * 2.4f;
      const float fb = 0.45f + decaySm_.next() * 0.46f;
      const float mix = mixSm_.next();

      const float dryL = left[i];
      const float dryR = right[i];
      const float mono = 0.5f * (dryL + dryR) * bp;

      // Drive input transducer with subtle coil saturation
      float driven = std::tanh(tankHp_.processL(mono) * dwell) / std::max(0.8f, dwell * 0.75f);

      // 24-stage dispersive chirp chain (produces signature spring "drip")
      for (int s = 0; s < kNumChirpStages; ++s) {
        const float v = driven - kChirpCoef * chirpZ_[s];
        const float y = flushDenormal(kChirpCoef * v + chirpZ_[s]);
        chirpZ_[s] = flushDenormal(v);
        driven = y;
      }

      // 3 parallel spring lines with mild cross-coupling
      float tap[3];
      for (int t = 0; t < 3; ++t) {
        const float delayed = tankBuf_[t][static_cast<size_t>(tankIdx_[t])];
        tankLpState_[t] = flushDenormal(tankLpState_[t] + (1.0f - damp) * (delayed - tankLpState_[t]));
        tap[t] = tankLpState_[t];
      }
      const float cross = (tap[0] + tap[1] + tap[2]) * 0.12f;
      for (int t = 0; t < 3; ++t) {
        const float nextVal = std::tanh((driven * 0.45f + (tap[t] - cross * 0.5f) * fb) * 1.15f);
        tankBuf_[t][static_cast<size_t>(tankIdx_[t])] = flushDenormal(nextVal);
        if (++tankIdx_[t] >= tankLen_[t]) tankIdx_[t] = 0;
      }

      const float wetL = toneLp_.processL((tap[0] + 0.7f * tap[1] - 0.5f * tap[2]) * 0.55f);
      const float wetR = toneLp_.processR((tap[2] + 0.7f * tap[1] - 0.5f * tap[0]) * 0.55f);

      left[i] = dryL + wetL * mix;
      right[i] = dryR + wetR * mix;
    }
  }

 private:
  void updateTone() noexcept {
    const double cutoff = 1600.0 * std::pow(6500.0 / 1600.0, static_cast<double>(tone_) * 0.01);
    toneLp_.setLowPass(sampleRate_, cutoff, 0.7071);
  }

  static constexpr int kNumChirpStages = 24;
  float dwell_ = 55.0f;
  float decay_ = 65.0f;
  float tone_ = 55.0f;
  float mix_ = 35.0f;

  SmoothedParam dwellSm_;
  SmoothedParam decaySm_;
  SmoothedParam mixSm_;
  StereoBiquad tankHp_;
  StereoBiquad toneLp_;
  float chirpZ_[kNumChirpStages]{};
  std::vector<float> tankBuf_[3];
  int tankLen_[3]{};
  int tankIdx_[3]{};
  float tankLpState_[3]{};
};

}  // namespace vttrig::dsp
