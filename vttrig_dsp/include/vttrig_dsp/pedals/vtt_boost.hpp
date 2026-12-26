#pragma once

// VTTBOOST: Clean boost with optional low-cut and treble tilt.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttBoostPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Boost; }
  const char* id() const noexcept override { return "VTTBOOST"; }
  const char* displayName() const noexcept override { return "VTT Boost"; }
  const char* category() const noexcept override { return "Drive"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"gain", "Gain", "dB", 0.0f, 24.0f, 6.0f},
        {"lowcut", "Low Cut", "Hz", 20.0f, 300.0f, 40.0f},
        {"bright", "Bright", "dB", -6.0f, 6.0f, 0.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    gainSm_.prepare(sampleRate_, 15.0);
    gainSm_.reset(dbToGain(gainDb_));
    updateFilters();
    reset();
  }

  void reset() noexcept override {
    hp_.reset();
    shelf_.reset();
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "gain") {
      gainDb_ = clampFinite(value, 0.0f, 24.0f);
      gainSm_.setTarget(dbToGain(gainDb_));
    } else if (paramId == "lowcut") {
      lowCutHz_ = clampFinite(value, 20.0f, 300.0f);
      updateFilters();
    } else if (paramId == "bright") {
      brightDb_ = clampFinite(value, -6.0f, 6.0f);
      updateFilters();
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "gain") return gainDb_;
    if (paramId == "lowcut") return lowCutHz_;
    if (paramId == "bright") return brightDb_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;
    for (int i = 0; i < numSamples; ++i) {
      const float wetMix = bypassSmoother_.next();
      const float g = gainSm_.next();
      const float dryL = left[i];
      const float dryR = right[i];
      const float procL = shelf_.processL(hp_.processL(dryL)) * g;
      const float procR = shelf_.processR(hp_.processR(dryR)) * g;
      left[i] = dryL + wetMix * (procL - dryL);
      right[i] = dryR + wetMix * (procR - dryR);
    }
  }

 private:
  void updateFilters() noexcept {
    hp_.setHighPass(sampleRate_, lowCutHz_, 0.7071);
    shelf_.setHighShelf(sampleRate_, 3500.0, brightDb_);
  }

  float gainDb_ = 6.0f;
  float lowCutHz_ = 40.0f;
  float brightDb_ = 0.0f;
  SmoothedParam gainSm_;
  StereoBiquad hp_;
  StereoBiquad shelf_;
};

}  // namespace vttrig::dsp
