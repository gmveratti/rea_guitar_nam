#pragma once

// VTTUNIVIBE: Optical 4-Stage Asymmetric Phase-Vibrato (Shin-Ei Uni-Vibe topology).
// Key circuit features:
//  - 4 cascaded 1st-order all-pass stages with STAGGERED, non-uniform photoresistor
//    center frequencies (~110 Hz, ~320 Hz, ~980 Hz, ~2800 Hz) — producing the iconic
//    lopsided, pulsing throb instead of a symmetrical phaser sweep.
//  - Asymmetric incandescent lamp / CdS photoresistor LFO waveshaping (warped exponential
//    rise/fall curve).
//  - Chorus (50/50 dry+wet lush throb) vs Vibrato (100% wet pitch warble) mode.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttUnivibePedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Univibe; }
  const char* id() const noexcept override { return "VTTUNIVIBE"; }
  const char* displayName() const noexcept override { return "VTT Optical Vibe"; }
  const char* category() const noexcept override { return "Modulation"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"speed", "Speed", "Hz", 0.2f, 9.0f, 1.8f},
        {"intensity", "Intensity", "%", 0.0f, 100.0f, 70.0f},
        {"mode", "Mode", "", 0.0f, 1.0f, 0.0f, true, {"Chorus", "Vibrato"}},
        {"mix", "Mix", "%", 0.0f, 100.0f, 50.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    speedSm_.prepare(sampleRate_, 20.0);
    intensitySm_.prepare(sampleRate_, 20.0);
    mixSm_.prepare(sampleRate_, 15.0);
    speedSm_.reset(speedHz_);
    intensitySm_.reset(intensity_ * 0.01f);
    mixSm_.reset(mix_ * 0.01f);
    warmLp_.setLowPass(sampleRate_, 5200.0, 0.7071);
    dcHp_.setHighPass(sampleRate_, 25.0, 0.7071);
    reset();
  }

  void reset() noexcept override {
    phase_ = 0.0;
    for (int i = 0; i < 4; ++i) {
      apX1L_[i] = apY1L_[i] = 0.0f;
      apX1R_[i] = apY1R_[i] = 0.0f;
    }
    warmLp_.reset();
    dcHp_.reset();
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "speed") {
      speedHz_ = clampFinite(value, 0.2f, 9.0f);
      speedSm_.setTarget(speedHz_);
    } else if (paramId == "intensity") {
      intensity_ = clampFinite(value, 0.0f, 100.0f);
      intensitySm_.setTarget(intensity_ * 0.01f);
    } else if (paramId == "mode") {
      vibratoMode_ = (clampFinite(value, 0.0f, 1.0f) >= 0.5f);
    } else if (paramId == "mix") {
      mix_ = clampFinite(value, 0.0f, 100.0f);
      mixSm_.setTarget(mix_ * 0.01f);
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "speed") return speedHz_;
    if (paramId == "intensity") return intensity_;
    if (paramId == "mode") return vibratoMode_ ? 1.0f : 0.0f;
    if (paramId == "mix") return mix_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;

    // Staggered Uni-Vibe all-pass base frequencies (Hz) — authentic asymmetric ratio
    static constexpr double kBaseFreqs[4] = {115.0, 325.0, 980.0, 2750.0};
    const double invSr = 1.0 / std::max(1.0, sampleRate_);

    for (int i = 0; i < numSamples; ++i) {
      const float bp = bypassSmoother_.next();
      const float speed = speedSm_.next();
      const float depth = intensitySm_.next();
      const float mix = vibratoMode_ ? 1.0f : mixSm_.next();

      phase_ += static_cast<double>(speed) * invSr;
      if (phase_ >= 1.0) phase_ -= 1.0;

      // Lamp/CdS asymmetric throb curve (skewed sine -> nonlinear exponential resistance)
      const double rawL = 0.5 + 0.5 * std::sin(kTwoPi * phase_);
      const double rawR = 0.5 + 0.5 * std::sin(kTwoPi * phase_ + 0.35);  // subtle stereo spread
      const double lampL = std::pow(rawL, 1.65);
      const double lampR = std::pow(rawR, 1.65);

      const double sweepL = std::pow(5.5, (lampL - 0.5) * 2.0 * static_cast<double>(depth));
      const double sweepR = std::pow(5.5, (lampR - 0.5) * 2.0 * static_cast<double>(depth));

      const float dryL = left[i];
      const float dryR = right[i];
      float yL = dryL;
      float yR = dryR;

      for (int s = 0; s < 4; ++s) {
        const double fL = std::clamp(kBaseFreqs[s] * sweepL, 35.0, sampleRate_ * 0.42);
        const double fR = std::clamp(kBaseFreqs[s] * sweepR, 35.0, sampleRate_ * 0.42);
        const float tL = static_cast<float>(std::tan(kPi * fL * invSr));
        const float tR = static_cast<float>(std::tan(kPi * fR * invSr));
        const float aL = (tL - 1.0f) / (tL + 1.0f);
        const float aR = (tR - 1.0f) / (tR + 1.0f);

        const float outL = flushDenormal(aL * yL + apX1L_[s] - aL * apY1L_[s]);
        apX1L_[s] = yL;
        apY1L_[s] = outL;
        yL = outL;

        const float outR = flushDenormal(aR * yR + apX1R_[s] - aR * apY1R_[s]);
        apX1R_[s] = yR;
        apY1R_[s] = outR;
        yR = outR;
      }

      // Vintage preamp warmth & subtle phase cancellation voicing
      const float wetL = dcHp_.processL(warmLp_.processL(yL));
      const float wetR = dcHp_.processR(warmLp_.processR(yR));

      const float blendedL = dryL * (1.0f - mix) + wetL * mix;
      const float blendedR = dryR * (1.0f - mix) + wetR * mix;

      left[i] = dryL + bp * (blendedL - dryL);
      right[i] = dryR + bp * (blendedR - dryR);
    }
  }

 private:
  float speedHz_ = 1.8f;
  float intensity_ = 70.0f;
  bool vibratoMode_ = false;
  float mix_ = 50.0f;

  SmoothedParam speedSm_;
  SmoothedParam intensitySm_;
  SmoothedParam mixSm_;
  double phase_ = 0.0;
  float apX1L_[4]{}, apY1L_[4]{};
  float apX1R_[4]{}, apY1R_[4]{};
  StereoBiquad warmLp_;
  StereoBiquad dcHp_;
};

}  // namespace vttrig::dsp
