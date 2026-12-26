#pragma once

// VTTROTARY: Dual-Rotor Rotary Speaker Simulation (Leslie 122 inspired).
// Key DSP features:
//  - 800 Hz 2-way crossover splitting Horn (treble rotor) and Drum (bass rotor).
//  - Authentic mechanical rotor inertia: Horn accelerates faster (~0.65s) than the
//    heavy wooden Drum (~1.9s) when toggling Slow (Chorale) / Fast (Tremolo).
//  - True stereo Doppler pitch shift via fractional delay lines + directional AM
//    baffle modulation + subtle tube preamp saturation.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttRotaryPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Rotary; }
  const char* id() const noexcept override { return "VTTROTARY"; }
  const char* displayName() const noexcept override { return "VTT Rotary"; }
  const char* category() const noexcept override { return "Modulation"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"speed", "Speed", "", 0.0f, 1.0f, 1.0f, true, {"Slow", "Fast"}},
        {"drive", "Tube Drive", "%", 0.0f, 100.0f, 25.0f},
        {"balance", "Horn / Drum", "%", 0.0f, 100.0f, 55.0f},
        {"mix", "Mix", "%", 0.0f, 100.0f, 100.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    driveSm_.prepare(sampleRate_, 15.0);
    balanceSm_.prepare(sampleRate_, 15.0);
    mixSm_.prepare(sampleRate_, 15.0);
    driveSm_.reset(drive_ * 0.01f);
    balanceSm_.reset(balance_ * 0.01f);
    mixSm_.reset(mix_ * 0.01f);

    xoverLp_.setLowPass(sampleRate_, 800.0, 0.7071);
    xoverHp_.setHighPass(sampleRate_, 800.0, 0.7071);
    hornLp_.setLowPass(sampleRate_, 6200.0, 0.7071);

    hornAccelCoeff_ = static_cast<float>(1.0 - std::exp(-1.0 / std::max(1.0, 0.65 * sampleRate_)));
    drumAccelCoeff_ = static_cast<float>(1.0 - std::exp(-1.0 / std::max(1.0, 1.90 * sampleRate_)));

    const int maxDelay = static_cast<int>(sampleRate_ * 0.020) + 16;
    bufSize_ = 1;
    while (bufSize_ < maxDelay) bufSize_ <<= 1;
    hornBufL_.assign(static_cast<size_t>(bufSize_), 0.0f);
    hornBufR_.assign(static_cast<size_t>(bufSize_), 0.0f);
    drumBufL_.assign(static_cast<size_t>(bufSize_), 0.0f);
    drumBufR_.assign(static_cast<size_t>(bufSize_), 0.0f);
    reset();
  }

  void reset() noexcept override {
    xoverLp_.reset();
    xoverHp_.reset();
    hornLp_.reset();
    std::fill(hornBufL_.begin(), hornBufL_.end(), 0.0f);
    std::fill(hornBufR_.begin(), hornBufR_.end(), 0.0f);
    std::fill(drumBufL_.begin(), drumBufL_.end(), 0.0f);
    std::fill(drumBufR_.begin(), drumBufR_.end(), 0.0f);
    writeIdx_ = 0;
    hornPhase_ = 0.0;
    drumPhase_ = 0.0;
    curHornHz_ = fastMode_ ? 6.4f : 0.80f;
    curDrumHz_ = fastMode_ ? 5.6f : 0.68f;
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "speed") {
      fastMode_ = (clampFinite(value, 0.0f, 1.0f) >= 0.5f);
    } else if (paramId == "drive") {
      drive_ = clampFinite(value, 0.0f, 100.0f);
      driveSm_.setTarget(drive_ * 0.01f);
    } else if (paramId == "balance") {
      balance_ = clampFinite(value, 0.0f, 100.0f);
      balanceSm_.setTarget(balance_ * 0.01f);
    } else if (paramId == "mix") {
      mix_ = clampFinite(value, 0.0f, 100.0f);
      mixSm_.setTarget(mix_ * 0.01f);
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "speed") return fastMode_ ? 1.0f : 0.0f;
    if (paramId == "drive") return drive_;
    if (paramId == "balance") return balance_;
    if (paramId == "mix") return mix_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0 || bufSize_ <= 0) return;

    const int mask = bufSize_ - 1;
    const double invSr = 1.0 / std::max(1.0, sampleRate_);
    const float targetHornHz = fastMode_ ? 6.4f : 0.80f;
    const float targetDrumHz = fastMode_ ? 5.6f : 0.68f;

    const float baseDelaySmp = static_cast<float>(0.0045 * sampleRate_);
    const float hornDopplerSmp = static_cast<float>(0.0014 * sampleRate_);
    const float drumDopplerSmp = static_cast<float>(0.0008 * sampleRate_);

    for (int i = 0; i < numSamples; ++i) {
      const float wetMix = mixSm_.next() * bypassSmoother_.next();
      const float drv = 1.0f + driveSm_.next() * 3.0f;
      const float bal = balanceSm_.next();

      curHornHz_ += hornAccelCoeff_ * (targetHornHz - curHornHz_);
      curDrumHz_ += drumAccelCoeff_ * (targetDrumHz - curDrumHz_);

      hornPhase_ += static_cast<double>(curHornHz_) * invSr;
      if (hornPhase_ >= 1.0) hornPhase_ -= 1.0;
      drumPhase_ += static_cast<double>(curDrumHz_) * invSr;
      if (drumPhase_ >= 1.0) drumPhase_ -= 1.0;

      const float hSin = static_cast<float>(std::sin(kTwoPi * hornPhase_));
      const float hCos = static_cast<float>(std::cos(kTwoPi * hornPhase_));
      const float dSin = static_cast<float>(std::sin(kTwoPi * drumPhase_));
      const float dCos = static_cast<float>(std::cos(kTwoPi * drumPhase_));

      const float dryL = left[i];
      const float dryR = right[i];
      const float mono = 0.5f * (dryL + dryR);
      const float driven = std::tanh(mono * drv) / std::tanh(drv);

      const float hornIn = hornLp_.processL(xoverHp_.processL(driven));
      const float drumIn = xoverLp_.processL(driven);

      hornBufL_[static_cast<size_t>(writeIdx_)] = hornIn;
      hornBufR_[static_cast<size_t>(writeIdx_)] = hornIn;
      drumBufL_[static_cast<size_t>(writeIdx_)] = drumIn;
      drumBufR_[static_cast<size_t>(writeIdx_)] = drumIn;

      const float hL = readFrac(hornBufL_, writeIdx_, mask, baseDelaySmp + hornDopplerSmp * hSin);
      const float hR = readFrac(hornBufR_, writeIdx_, mask, baseDelaySmp - hornDopplerSmp * hSin);
      const float dL = readFrac(drumBufL_, writeIdx_, mask, baseDelaySmp + drumDopplerSmp * dSin);
      const float dR = readFrac(drumBufR_, writeIdx_, mask, baseDelaySmp - drumDopplerSmp * dSin);

      const float hAmpL = 0.72f + 0.28f * hCos;
      const float hAmpR = 0.72f - 0.28f * hCos;
      const float dAmpL = 0.80f + 0.20f * dCos;
      const float dAmpR = 0.80f - 0.20f * dCos;

      const float hornGain = 0.5f + bal;
      const float drumGain = 1.5f - bal;
      const float outL = (hL * hAmpL * hornGain + dL * dAmpL * drumGain) * 0.72f;
      const float outR = (hR * hAmpR * hornGain + dR * dAmpR * drumGain) * 0.72f;

      left[i] = dryL + wetMix * (outL - dryL);
      right[i] = dryR + wetMix * (outR - dryR);

      writeIdx_ = (writeIdx_ + 1) & mask;
    }
  }

 private:
  static inline float readFrac(const std::vector<float>& buf, int wIdx, int mask, float delaySmp) noexcept {
    const float rPos = static_cast<float>(wIdx) - delaySmp;
    const int i0 = static_cast<int>(std::floor(rPos));
    const float frac = rPos - static_cast<float>(i0);
    const float a = buf[static_cast<size_t>(i0 & mask)];
    const float b = buf[static_cast<size_t>((i0 + 1) & mask)];
    return a + (b - a) * frac;
  }

  bool fastMode_ = true;
  float drive_ = 25.0f;
  float balance_ = 55.0f;
  float mix_ = 100.0f;

  SmoothedParam driveSm_;
  SmoothedParam balanceSm_;
  SmoothedParam mixSm_;

  StereoBiquad xoverLp_;
  StereoBiquad xoverHp_;
  StereoBiquad hornLp_;
  float hornAccelCoeff_ = 0.0001f;
  float drumAccelCoeff_ = 0.00003f;
  float curHornHz_ = 6.4f;
  float curDrumHz_ = 5.6f;
  double hornPhase_ = 0.0;
  double drumPhase_ = 0.0;

  std::vector<float> hornBufL_, hornBufR_, drumBufL_, drumBufR_;
  int bufSize_ = 0;
  int writeIdx_ = 0;
};

}  // namespace vttrig::dsp
