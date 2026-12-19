#pragma once

// VTTGATE: Stereo linked noise gate adapted from TONE3000 Plugin NoiseGate (MIT).
// Copyright (c) 2026 TONE3000. Attribution in THIRD_PARTY_NOTICES.md.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttGatePedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Gate; }
  const char* id() const noexcept override { return "VTTGATE"; }
  const char* displayName() const noexcept override { return "VTT Gate"; }
  const char* category() const noexcept override { return "Dynamics"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"threshold", "Threshold", "dB", -90.0f, 0.0f, -55.0f},
        {"release", "Release", "ms", 10.0f, 500.0f, 80.0f},
        {"hold", "Hold", "ms", 0.0f, 200.0f, 20.0f},
        {"range", "Range", "dB", -90.0f, 0.0f, -80.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    detectorHp_.setHighPass(sampleRate_, 120.0, 0.7071);
    detectorLp_.setLowPass(sampleRate_, 4000.0, 0.7071);
    updateTimeConstants();
    reset();
  }

  void reset() noexcept override {
    detectorHp_.reset();
    detectorLp_.reset();
    envelope_ = 0.0f;
    gain_ = 1.0f;
    holdCounter_ = 0;
    gateOpen_ = false;
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "threshold") thresholdDb_ = clampFinite(value, -90.0f, 0.0f);
    else if (paramId == "release") {
      releaseMs_ = clampFinite(value, 10.0f, 500.0f);
      updateTimeConstants();
    } else if (paramId == "hold") {
      holdMs_ = clampFinite(value, 0.0f, 200.0f);
      updateTimeConstants();
    } else if (paramId == "range") {
      rangeDb_ = clampFinite(value, -90.0f, 0.0f);
      floorGain_ = dbToGain(rangeDb_);
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "threshold") return thresholdDb_;
    if (paramId == "release") return releaseMs_;
    if (paramId == "hold") return holdMs_;
    if (paramId == "range") return rangeDb_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;
    const float openThresh = dbToGain(thresholdDb_);
    const float closeThresh = dbToGain(thresholdDb_ - 4.0f);  // 4 dB hysteresis

    for (int i = 0; i < numSamples; ++i) {
      const float inL = left[i];
      const float inR = right[i];
      const float wetMix = bypassSmoother_.next();

      const float detL = detectorLp_.processL(detectorHp_.processL(inL));
      const float detR = detectorLp_.processR(detectorHp_.processR(inR));
      const float level = std::max(std::abs(detL), std::abs(detR));

      if (level > envelope_) {
        envelope_ += envAttackCoeff_ * (level - envelope_);
      } else {
        envelope_ += envReleaseCoeff_ * (level - envelope_);
      }
      envelope_ = flushDenormal(envelope_);

      if (gateOpen_) {
        if (envelope_ < closeThresh) {
          if (holdCounter_ > 0) {
            --holdCounter_;
          } else {
            gateOpen_ = false;
          }
        } else {
          holdCounter_ = holdSamples_;
        }
      } else {
        if (envelope_ >= openThresh) {
          gateOpen_ = true;
          holdCounter_ = holdSamples_;
        }
      }

      const float targetGain = gateOpen_ ? 1.0f : floorGain_;
      const float coeff = (targetGain > gain_) ? gainAttackCoeff_ : gainReleaseCoeff_;
      gain_ += coeff * (targetGain - gain_);
      gain_ = flushDenormal(gain_);

      const float effectiveGain = 1.0f + wetMix * (gain_ - 1.0f);
      left[i] = inL * effectiveGain;
      right[i] = inR * effectiveGain;
    }
  }

 private:
  void updateTimeConstants() noexcept {
    envAttackCoeff_ = static_cast<float>(1.0 - std::exp(-1.0 / std::max(1.0, 0.001 * sampleRate_)));
    envReleaseCoeff_ = static_cast<float>(1.0 - std::exp(-1.0 / std::max(1.0, 0.025 * sampleRate_)));
    gainAttackCoeff_ = static_cast<float>(1.0 - std::exp(-1.0 / std::max(1.0, 0.0015 * sampleRate_)));
    gainReleaseCoeff_ = static_cast<float>(
        1.0 - std::exp(-1.0 / std::max(1.0, (releaseMs_ * 0.001) * sampleRate_)));
    holdSamples_ = static_cast<int>(std::llround((holdMs_ * 0.001) * sampleRate_));
  }

  float thresholdDb_ = -55.0f;
  float releaseMs_ = 80.0f;
  float holdMs_ = 20.0f;
  float rangeDb_ = -80.0f;
  float floorGain_ = 0.0001f;

  float envAttackCoeff_ = 0.02f;
  float envReleaseCoeff_ = 0.001f;
  float gainAttackCoeff_ = 0.015f;
  float gainReleaseCoeff_ = 0.0005f;
  int holdSamples_ = 960;
  int holdCounter_ = 0;

  StereoBiquad detectorHp_;
  StereoBiquad detectorLp_;
  float envelope_ = 0.0f;
  float gain_ = 1.0f;
  bool gateOpen_ = false;
};

}  // namespace vttrig::dsp
