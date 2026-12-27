#pragma once

// VTTDISTORTION: Circuit-modeled Rodent Distortion (Pro Co RAT LM308 topology).
// Key circuit features:
//  - Gain-dependent dual RC pre-emphasis (65 Hz + variable upper-mid push scaling
//    with the Distortion control, mirroring the dual RC legs in the RAT feedback loop).
//  - Smooth LM308 differential-pair slew-rate limiter (models ~0.3 V/us tail-current
//    saturation without hard-corner derivative aliasing).
//  - Hard silicon diode shunting clipper inside a true 4x Polyphase IIR Halfband
//    Oversampler (eliminates linear-interpolation pre-clipper imaging).
//  - Classic passive Filter low-pass (1.4 kHz .. 9.5 kHz) + 3-band sculpting.

#include "../oversampler.hpp"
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
        {"filter", "Filter", "%", 0.0f, 100.0f, 35.0f},
        {"level", "Volume", "dB", -18.0f, 18.0f, 0.0f},
        {"bass", "Bass (Adv)", "dB", -12.0f, 12.0f, 0.0f},
        {"mid", "Mid (Adv)", "dB", -12.0f, 12.0f, 0.0f},
        {"treble", "Treble (Adv)", "dB", -12.0f, 12.0f, 0.0f},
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
    updatePreEmphasis();
    dcHp_.setHighPass(sampleRate_, 28.0, 0.7071);
    maxSlewPerOsSample_ = static_cast<float>(11000.0 / (sampleRate_ * 4.0));
    updateToneStack();
    reset();
  }

  void reset() noexcept override {
    preHp_.reset();
    preMidPush_.reset();
    os4x_.reset();
    bassEq_.reset();
    midEq_.reset();
    filterLp_.reset();
    trebleShelf_.reset();
    dcHp_.reset();
    slewL_ = slewR_ = 0.0f;
    prevClipInL_ = prevClipInR_ = 0.0f;
    prevClipFL_ = prevClipFR_ = 0.0f;
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "gain") {
      gain_ = clampFinite(value, 0.0f, 100.0f);
      gainSm_.setTarget(gain_);
      updatePreEmphasis();
    } else if (paramId == "filter") {
      filter_ = clampFinite(value, 0.0f, 100.0f);
      updateToneStack();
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
    if (paramId == "filter") return filter_;
    if (paramId == "bass") return bassDb_;
    if (paramId == "mid") return midDb_;
    if (paramId == "treble") return trebleDb_;
    if (paramId == "level") return levelDb_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;
    constexpr float kCalibratedTrim = 0.28f;

    for (int i = 0; i < numSamples; ++i) {
      const float wetMix = bypassSmoother_.next();
      const float g = gainSm_.next() * 0.01f;
      // Progressive musical taper: clean-crunch at 25%, classic RAT grind at 60%, full saturation at 95%
      const float drive = 1.2f + std::pow(g, 2.35f) * 65.0f;
      const float outGain = levelSm_.next() * kCalibratedTrim;

      const float dryL = left[i];
      const float dryR = right[i];
      const float inL = preMidPush_.processL(preHp_.processL(dryL));
      const float inR = preMidPush_.processR(preHp_.processR(dryR));

      float osL = 0.0f;
      float osR = 0.0f;
      os4x_.processStereoSample(inL, inR, osL, osR, [&](float& xL, float& xR) noexcept {
        const float targetL = xL * drive;
        const float targetR = xR * drive;
        // Smooth LM308 differential-pair slew limiter
        slewL_ += maxSlewPerOsSample_ * std::tanh((targetL - slewL_) / maxSlewPerOsSample_);
        slewR_ += maxSlewPerOsSample_ * std::tanh((targetR - slewR_) / maxSlewPerOsSample_);
        xL = adaaHardDiodeClip(slewL_, prevClipInL_, prevClipFL_);
        xR = adaaHardDiodeClip(slewR_, prevClipInR_, prevClipFR_);
      });

      float procL = trebleShelf_.processL(filterLp_.processL(midEq_.processL(bassEq_.processL(osL))));
      float procR = trebleShelf_.processR(filterLp_.processR(midEq_.processR(bassEq_.processR(osR))));
      procL = dcHp_.processL(procL) * outGain;
      procR = dcHp_.processR(procR) * outGain;

      left[i] = dryL + wetMix * (procL - dryL);
      right[i] = dryR + wetMix * (procR - dryR);
    }
  }

 private:
  static inline double logCoshSafe(double u) noexcept {
    const double a = std::abs(u);
    return a + std::log1p(std::exp(-2.0 * a)) - 0.6931471805599453;
  }

  // 1st-order Antiderivative Anti-Aliasing (ADAA1) for sharp silicon diode clipper:
  // f(x) = kLimit * tanh(x / kKnee), exact F(x) = kLimit * kKnee * ln(cosh(x / kKnee)).
  static inline float adaaHardDiodeClip(float x, double& prevX, double& prevF) noexcept {
    constexpr double kLimit = 0.68;
    constexpr double kKnee = 0.42;  // Sharp silicon knee
    const double xd = static_cast<double>(x);
    const double fx = kLimit * kKnee * logCoshSafe(xd / kKnee);
    const double dx = xd - prevX;
    double y = 0.0;
    if (std::abs(dx) > 1.0e-5) {
      y = (fx - prevF) / dx;
    } else {
      y = kLimit * std::tanh(0.5 * (xd + prevX) / kKnee);
    }
    prevX = xd;
    prevF = fx;
    return static_cast<float>(y);
  }

  void updatePreEmphasis() noexcept {
    // Gain-dependent upper-mid emphasis (1.5 kHz push grows with Distortion pot)
    const double g = static_cast<double>(gain_) * 0.01;
    preMidPush_.setPeaking(sampleRate_, 1540.0, 0.85, 1.5 + g * 4.0);
  }

  void updateToneStack() noexcept {
    bassEq_.setLowShelf(sampleRate_, 140.0, bassDb_);
    midEq_.setPeaking(sampleRate_, 900.0, 1.0, midDb_);
    // Classic Pro Co RAT passive Filter: turning RIGHT (0 -> 100%) DARKENS (10 kHz -> 1.1 kHz)
    const double darkNorm = std::clamp(static_cast<double>(filter_) * 0.01, 0.0, 1.0);
    const double cutoff = 10000.0 * std::pow(1100.0 / 10000.0, darkNorm);
    filterLp_.setLowPass(sampleRate_, cutoff, 0.7071);
    // Legacy advanced treble shelf preserved for backward compatibility with older presets
    trebleShelf_.setHighShelf(sampleRate_, 3200.0, trebleDb_);
  }

  float gain_ = 60.0f;
  float filter_ = 35.0f;
  float bassDb_ = 0.0f;
  float midDb_ = 0.0f;
  float trebleDb_ = 0.0f;
  float levelDb_ = 0.0f;
  float maxSlewPerOsSample_ = 0.055f;

  SmoothedParam gainSm_;
  SmoothedParam levelSm_;
  StereoBiquad preHp_;
  StereoBiquad preMidPush_;
  StereoOversampler4x os4x_;
  StereoBiquad bassEq_;
  StereoBiquad midEq_;
  StereoBiquad filterLp_;
  StereoBiquad trebleShelf_;
  StereoBiquad dcHp_;
  float slewL_ = 0.0f, slewR_ = 0.0f;
  double prevClipInL_ = 0.0, prevClipInR_ = 0.0;
  double prevClipFL_ = 0.0, prevClipFR_ = 0.0;
};

}  // namespace vttrig::dsp
