#pragma once

// VTTKLON: Circuit-modeled Golden Overdrive (Klon Centaur / Mulholland Drive family).
// Key circuit features:
//  - Dual-path summing topology with ganged Gain potentiometer:
//      * Clean path (18V high-headroom unity buffer) fades smoothly down as Gain rises.
//      * Overdrive path (~400 Hz HPF + 1 kHz mid-emphasis -> antiparallel 1N34A germanium
//        diode clipping inside 4x Polyphase IIR Halfband Oversampler) fades up in parallel.
//  - Active post-summing Treble shelf (centered at ~1.8 kHz, -9 dB to +9 dB).
//  - Calibrated output staging allowing transparent clean boost at low Gain and tight
//    harmonically rich crunch into NAM amps at higher Gain.

#include "../oversampler.hpp"
#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttKlonPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Klon; }
  const char* id() const noexcept override { return "VTTKLON"; }
  const char* displayName() const noexcept override { return "VTT Golden OD"; }
  const char* category() const noexcept override { return "Drive"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"gain", "Gain", "%", 0.0f, 100.0f, 40.0f},
        {"treble", "Treble", "%", 0.0f, 100.0f, 50.0f},
        {"level", "Output", "dB", -18.0f, 18.0f, 0.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    gainSm_.prepare(sampleRate_, 15.0);
    levelSm_.prepare(sampleRate_, 15.0);
    gainSm_.reset(gain_);
    levelSm_.reset(dbToGain(levelDb_));

    inHp_.setHighPass(sampleRate_, 30.0, 0.7071);
    // Overdrive branch pre-shaping (keeps sub-400 Hz clean in the parallel clean branch)
    odHp_.setHighPass(sampleRate_ * 4.0, 390.0, 0.7071);
    odMid_.setPeaking(sampleRate_ * 4.0, 1050.0, 0.9, 5.5);
    outLp_.setLowPass(sampleRate_, 7200.0, 0.7071);
    dcHp_.setHighPass(sampleRate_, 25.0, 0.7071);
    updateTreble();
    reset();
  }

  void reset() noexcept override {
    inHp_.reset();
    odHp_.reset();
    odMid_.reset();
    os4x_.reset();
    trebleShelf_.reset();
    outLp_.reset();
    dcHp_.reset();
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "gain") {
      gain_ = clampFinite(value, 0.0f, 100.0f);
      gainSm_.setTarget(gain_);
    } else if (paramId == "treble") {
      treble_ = clampFinite(value, 0.0f, 100.0f);
      updateTreble();
    } else if (paramId == "level") {
      levelDb_ = clampFinite(value, -18.0f, 18.0f);
      levelSm_.setTarget(dbToGain(levelDb_));
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "gain") return gain_;
    if (paramId == "treble") return treble_;
    if (paramId == "level") return levelDb_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;
    constexpr float kCalibratedTrim = 0.85f;

    for (int i = 0; i < numSamples; ++i) {
      const float wetMix = bypassSmoother_.next();
      const float g = gainSm_.next() * 0.01f;
      // Ganged dual-pot crossfade: clean path stays strong at low Gain, yields to OD path at high Gain
      const float cleanWeight = 1.0f - 0.82f * g;
      const float odWeight = 0.12f + 1.15f * g;
      const float odDrive = 1.8f + g * g * 34.0f;
      const float outGain = levelSm_.next() * kCalibratedTrim;

      const float dryL = left[i];
      const float dryR = right[i];
      const float inL = inHp_.processL(dryL);
      const float inR = inHp_.processR(dryR);

      float osL = 0.0f;
      float osR = 0.0f;
      os4x_.processStereoSample(inL, inR, osL, osR, [&](float& xL, float& xR) noexcept {
        const float cleanL = xL * cleanWeight;
        const float cleanR = xR * cleanWeight;

        const float odInL = odMid_.processL(odHp_.processL(xL)) * odDrive;
        const float odInR = odMid_.processR(odHp_.processR(xR)) * odDrive;

        // Antiparallel 1N34A germanium hard-ish clipping (~0.34V knee)
        const float clipL = germaniumDiodeClip(odInL);
        const float clipR = germaniumDiodeClip(odInR);

        // 18V-headroom summing node (soft ceiling only near rail)
        xL = std::tanh((cleanL + clipL * odWeight) * 0.85f) / 0.85f;
        xR = std::tanh((cleanR + clipR * odWeight) * 0.85f) / 0.85f;
      });

      const float procL = dcHp_.processL(outLp_.processL(trebleShelf_.processL(osL))) * outGain;
      const float procR = dcHp_.processR(outLp_.processR(trebleShelf_.processR(osR))) * outGain;

      left[i] = dryL + wetMix * (procL - dryL);
      right[i] = dryR + wetMix * (procR - dryR);
    }
  }

 private:
  static inline float germaniumDiodeClip(float x) noexcept {
    // 1N34A germanium diode: lower forward threshold (~0.34) with softer, warmer knee than silicon
    constexpr float kVf = 0.34f;
    const float a = std::abs(x);
    if (a <= kVf * 0.55f) return x;
    const float sign = (x >= 0.0f) ? 1.0f : -1.0f;
    const float excess = a - kVf * 0.55f;
    return sign * (kVf * 0.55f + (kVf * 0.45f) * std::tanh(excess / (kVf * 0.50f)));
  }

  void updateTreble() noexcept {
    const double shelfDb = ((treble_ * 0.01) - 0.5) * 18.0;
    trebleShelf_.setHighShelf(sampleRate_, 1800.0, shelfDb);
  }

  float gain_ = 40.0f;
  float treble_ = 50.0f;
  float levelDb_ = 0.0f;

  SmoothedParam gainSm_;
  SmoothedParam levelSm_;
  StereoBiquad inHp_;
  StereoBiquad odHp_;
  StereoBiquad odMid_;
  StereoOversampler4x os4x_;
  StereoBiquad trebleShelf_;
  StereoBiquad outLp_;
  StereoBiquad dcHp_;
};

}  // namespace vttrig::dsp
