#pragma once

// VTTTREBLE: Circuit-modeled Range Boost (Dallas Rangemaster / Treble Booster family).
// Key circuit features:
//  - Single-stage OC44 germanium PNP transistor topology:
//      * Tunable input coupling HPF (Range knob sweeps 220 Hz Full -> 1.15 kHz Classic Treble)
//      * Resonant upper-mid push (+5 dB around 1.8 kHz)
//      * Asymmetric germanium transistor transfer curve inside 4x Polyphase Oversampler
//        producing warm 2nd-harmonic enrichment and pick-sensitive dynamic sag.
//  - Voiced to slam British tube amp NAM captures (Marshall Plexi / JCM800 / Vox AC30)
//    into singing harmonic sustain without flubby bass.

#include "../oversampler.hpp"
#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttTrebleBoostPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::TrebleBoost; }
  const char* id() const noexcept override { return "VTTTREBLE"; }
  const char* displayName() const noexcept override { return "VTT Range Boost"; }
  const char* category() const noexcept override { return "Drive"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"boost", "Boost", "dB", 0.0f, 24.0f, 12.0f},
        {"range", "Range / Bite", "%", 0.0f, 100.0f, 70.0f},
        {"level", "Output", "dB", -18.0f, 12.0f, 0.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    boostSm_.prepare(sampleRate_, 15.0);
    levelSm_.prepare(sampleRate_, 15.0);
    boostSm_.reset(dbToGain(boostDb_));
    levelSm_.reset(dbToGain(levelDb_));

    midPeak_.setPeaking(sampleRate_, 1850.0, 0.85, 4.5);
    outLp_.setLowPass(sampleRate_, 7800.0, 0.7071);
    dcHp_.setHighPass(sampleRate_, 30.0, 0.7071);
    updateRangeFilter();
    reset();
  }

  void reset() noexcept override {
    rangeHp_.reset();
    midPeak_.reset();
    os4x_.reset();
    outLp_.reset();
    dcHp_.reset();
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "boost") {
      boostDb_ = clampFinite(value, 0.0f, 24.0f);
      boostSm_.setTarget(dbToGain(boostDb_));
    } else if (paramId == "range") {
      range_ = clampFinite(value, 0.0f, 100.0f);
      updateRangeFilter();
    } else if (paramId == "level") {
      levelDb_ = clampFinite(value, -18.0f, 12.0f);
      levelSm_.setTarget(dbToGain(levelDb_));
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "boost") return boostDb_;
    if (paramId == "range") return range_;
    if (paramId == "level") return levelDb_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;
    // Calibrated so Boost=12 dB / Output=0 dB gives a strong, musical push into NAM without hard clipping
    constexpr float kCalibratedTrim = 0.52f;

    for (int i = 0; i < numSamples; ++i) {
      const float wetMix = bypassSmoother_.next();
      const float drive = boostSm_.next();
      const float outGain = levelSm_.next() * kCalibratedTrim;

      const float dryL = left[i];
      const float dryR = right[i];
      const float shapedL = midPeak_.processL(rangeHp_.processL(dryL));
      const float shapedR = midPeak_.processR(rangeHp_.processR(dryR));

      float osL = 0.0f;
      float osR = 0.0f;
      os4x_.processStereoSample(shapedL, shapedR, osL, osR, [&](float& xL, float& xR) noexcept {
        xL = germaniumBjtStage(xL * drive);
        xR = germaniumBjtStage(xR * drive);
      });

      const float procL = dcHp_.processL(outLp_.processL(osL)) * outGain;
      const float procR = dcHp_.processR(outLp_.processR(osR)) * outGain;

      left[i] = dryL + wetMix * (procL - dryL);
      right[i] = dryR + wetMix * (procR - dryR);
    }
  }

 private:
  static inline float germaniumBjtStage(float x) noexcept {
    // Asymmetric single-ended class-A germanium BJT transfer (strong warm 2nd harmonic)
    constexpr float kBias = 0.16f;
    const float y = std::tanh(x * 0.78f + kBias) - std::tanh(kBias);
    return y * 1.15f;
  }

  void updateRangeFilter() noexcept {
    // 0% = 220 Hz (Full-range germanium boost), 70% = ~820 Hz, 100% = 1350 Hz (Classic Rangemaster treble)
    const double norm = static_cast<double>(range_) * 0.01;
    const double fc = 220.0 * std::pow(1350.0 / 220.0, norm);
    rangeHp_.setHighPass(sampleRate_, fc, 0.78);
  }

  float boostDb_ = 12.0f;
  float range_ = 70.0f;
  float levelDb_ = 0.0f;

  SmoothedParam boostSm_;
  SmoothedParam levelSm_;
  StereoBiquad rangeHp_;
  StereoBiquad midPeak_;
  StereoOversampler4x os4x_;
  StereoBiquad outLp_;
  StereoBiquad dcHp_;
};

}  // namespace vttrig::dsp
