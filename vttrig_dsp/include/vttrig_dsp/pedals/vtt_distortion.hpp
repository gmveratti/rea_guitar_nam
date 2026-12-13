#pragma once

// VTTDISTORTION: Circuit-inspired Rodent Distortion (Pro Co RAT topology).
// Key architectural features:
//  - Dual RC pre-emphasis (60 Hz + gain-dependent upper-mid push).
//  - LM308 op-amp slew-rate limiting (limits |dx/dt| before diode clipping for
//    characteristic gritty compression and natural high-frequency rounding).
//  - Hard silicon diode clipping with 4x oversampling and anti-aliasing filter.
//  - Classic passive low-pass Filter control + 3-band sculpting + calibrated output
//    gain staging (~unity to +2 dB at Level=0 dB on -12 dBFS DI, zero digital clipping).

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttDistortionPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Distortion; }
  const char* id() const noexcept override { return "VTTDISTORTION"; }
  const char* displayName() const noexcept override { return "VTT Rodent Dist"; }
  const char* category() const noexcept override { return "Drive"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"gain", "Distortion", "%", 0.0f, 100.0f, 60.0f},
        {"bass", "Bass", "dB", -12.0f, 12.0f, 0.0f},
        {"mid", "Mid", "dB", -12.0f, 12.0f, 0.0f},
        {"treble", "Filter / Treble", "dB", -12.0f, 12.0f, 0.0f},
        {"level", "Level", "dB", -18.0f, 18.0f, 0.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    gainSm_.prepare(sampleRate_, 15.0);
    levelSm_.prepare(sampleRate_, 15.0);
    gainSm_.reset(gain_);
    levelSm_.reset(dbToGain(levelDb_));

    preHp_.setHighPass(sampleRate_, 65.0, 0.7071);
    preMidPush_.setPeaking(sampleRate_, 1500.0, 0.85, 4.5);
    // 6th-order Butterworth anti-aliasing decimation filter at 0.35 * fs (strong >35 dB rejection at Nyquist)
    const double aaCut = std::min(16500.0, sampleRate_ * 0.35);
    aaLp1_.setLowPass(sampleRate_ * 4.0, aaCut, 0.5176);
    aaLp2_.setLowPass(sampleRate_ * 4.0, aaCut, 0.7071);
    aaLp3_.setLowPass(sampleRate_ * 4.0, aaCut, 1.9319);
    dcHp_.setHighPass(sampleRate_, 28.0, 0.7071);
    // Smooth LM308 differential-pair slew rate limit per 4x oversampled sample
    maxSlewPerOsSample_ = static_cast<float>(11000.0 / (sampleRate_ * 4.0));
    updateToneStack();
    reset();
  }

  void reset() noexcept override {
    preHp_.reset();
    preMidPush_.reset();
    aaLp1_.reset();
    aaLp2_.reset();
    aaLp3_.reset();
    bassEq_.reset();
    midEq_.reset();
    filterLp_.reset();
    dcHp_.reset();
    prevInL_ = prevInR_ = 0.0f;
    slewL_ = slewR_ = 0.0f;
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "gain") {
      gain_ = clampFinite(value, 0.0f, 100.0f);
      gainSm_.setTarget(gain_);
    } else if (paramId == "bass") {
      bassDb_ = clampFinite(value, -12.0f, 12.0f);
      updateToneStack();
    } else if (paramId == "mid") {
      midDb_ = clampFinite(value, -12.0f, 12.0f);
      updateToneStack();
    } else if (paramId == "treble") {
      trebleDb_ = clampFinite(value, -12.0f, 12.0f);
      updateToneStack();
    } else if (paramId == "level") {
      levelDb_ = clampFinite(value, -18.0f, 18.0f);
      levelSm_.setTarget(dbToGain(levelDb_));
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "gain") return gain_;
    if (paramId == "bass") return bassDb_;
    if (paramId == "mid") return midDb_;
    if (paramId == "treble") return trebleDb_;
    if (paramId == "level") return levelDb_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;
    // Calibrated so Level=0 dB delivers ~-12 dBFS peak / ~-20 dBFS RMS to NAM
    constexpr float kCalibratedTrim = 0.28f;

    for (int i = 0; i < numSamples; ++i) {
      const float wetMix = bypassSmoother_.next();
      const float g = gainSm_.next() * 0.01f;
      // Musical progressive taper (clean-ish crunch at 25%, classic RAT grind at 60%, full saturation at 95%)
      const float drive = 1.2f + std::pow(g, 2.35f) * 65.0f;
      const float outGain = levelSm_.next() * kCalibratedTrim;

      const float dryL = left[i];
      const float dryR = right[i];
      const float inL = preMidPush_.processL(preHp_.processL(dryL));
      const float inR = preMidPush_.processR(preHp_.processR(dryR));

      float osL = 0.0f;
      float osR = 0.0f;
      for (int k = 1; k <= 4; ++k) {
        const float frac = static_cast<float>(k) * 0.25f;
        const float targetL = (prevInL_ + (inL - prevInL_) * frac) * drive;
        const float targetR = (prevInR_ + (inR - prevInR_) * frac) * drive;

        // Smooth LM308 differential-pair slew limiter (avoids hard-corner derivative aliasing)
        const float dL = targetL - slewL_;
        const float dR = targetR - slewR_;
        slewL_ += maxSlewPerOsSample_ * std::tanh(dL / maxSlewPerOsSample_);
        slewR_ += maxSlewPerOsSample_ * std::tanh(dR / maxSlewPerOsSample_);

        const float clipL = hardDiodeClip(slewL_);
        const float clipR = hardDiodeClip(slewR_);

        osL = aaLp3_.processL(aaLp2_.processL(aaLp1_.processL(clipL)));
        osR = aaLp3_.processR(aaLp2_.processR(aaLp1_.processR(clipR)));
      }
      prevInL_ = inL;
      prevInR_ = inR;

      float procL = filterLp_.processL(midEq_.processL(bassEq_.processL(osL)));
      float procR = filterLp_.processR(midEq_.processR(bassEq_.processR(osR)));
      procL = dcHp_.processL(procL) * outGain;
      procR = dcHp_.processR(procR) * outGain;

      left[i] = dryL + wetMix * (procL - dryL);
      right[i] = dryR + wetMix * (procR - dryR);
    }
  }

 private:
  static inline float hardDiodeClip(float x) noexcept {
    // Hard silicon diode shunting to ground (sharp knee around +-0.68)
    constexpr float kLimit = 0.68f;
    const float a = std::abs(x);
    if (a <= kLimit * 0.65f) return x;
    const float sign = (x >= 0.0f) ? 1.0f : -1.0f;
    const float excess = a - kLimit * 0.65f;
    return sign * (kLimit * 0.65f + (kLimit * 0.35f) * std::tanh(excess / (kLimit * 0.35f)));
  }

  void updateToneStack() noexcept {
    bassEq_.setLowShelf(sampleRate_, 140.0, bassDb_);
    midEq_.setPeaking(sampleRate_, 900.0, 1.0, midDb_);
    // Classic RAT passive Filter mapped from -12..+12 dB -> 1.4 kHz .. 9.5 kHz
    const double norm = (trebleDb_ + 12.0) / 24.0;
    const double cutoff = 1400.0 * std::pow(9500.0 / 1400.0, std::clamp(norm, 0.0, 1.0));
    filterLp_.setLowPass(sampleRate_, cutoff, 0.7071);
  }

  float gain_ = 60.0f;
  float bassDb_ = 0.0f;
  float midDb_ = 0.0f;
  float trebleDb_ = 0.0f;
  float levelDb_ = 0.0f;
  float maxSlewPerOsSample_ = 0.05f;

  SmoothedParam gainSm_;
  SmoothedParam levelSm_;
  StereoBiquad preHp_;
  StereoBiquad preMidPush_;
  StereoBiquad aaLp1_;
  StereoBiquad aaLp2_;
  StereoBiquad aaLp3_;
  StereoBiquad bassEq_;
  StereoBiquad midEq_;
  StereoBiquad filterLp_;
  StereoBiquad dcHp_;
  float prevInL_ = 0.0f, prevInR_ = 0.0f;
  float slewL_ = 0.0f, slewR_ = 0.0f;
};

}  // namespace vttrig::dsp
