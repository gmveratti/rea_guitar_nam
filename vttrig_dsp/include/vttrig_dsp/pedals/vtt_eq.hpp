#pragma once

// VTTEQ: 5-band stereo guitar equalizer using RBJ biquad filters.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttEqPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Eq; }
  const char* id() const noexcept override { return "VTTEQ"; }
  const char* displayName() const noexcept override { return "VTT EQ"; }
  const char* category() const noexcept override { return "Tone"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"band1", "100 Hz", "dB", -15.0f, 15.0f, 0.0f},
        {"band2", "350 Hz", "dB", -15.0f, 15.0f, 0.0f},
        {"band3", "1.0 kHz", "dB", -15.0f, 15.0f, 0.0f},
        {"band4", "3.2 kHz", "dB", -15.0f, 15.0f, 0.0f},
        {"band5", "6.5 kHz", "dB", -15.0f, 15.0f, 0.0f},
        {"level", "Level", "dB", -15.0f, 15.0f, 0.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    levelSm_.prepare(sampleRate_, 15.0);
    levelSm_.reset(dbToGain(levelDb_));
    updateFilters();
    reset();
  }

  void reset() noexcept override {
    for (auto& b : bands_) b.reset();
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "band1") { gains_[0] = clampFinite(value, -15.0f, 15.0f); updateFilters(); }
    else if (paramId == "band2") { gains_[1] = clampFinite(value, -15.0f, 15.0f); updateFilters(); }
    else if (paramId == "band3") { gains_[2] = clampFinite(value, -15.0f, 15.0f); updateFilters(); }
    else if (paramId == "band4") { gains_[3] = clampFinite(value, -15.0f, 15.0f); updateFilters(); }
    else if (paramId == "band5") { gains_[4] = clampFinite(value, -15.0f, 15.0f); updateFilters(); }
    else if (paramId == "level") {
      levelDb_ = clampFinite(value, -15.0f, 15.0f);
      levelSm_.setTarget(dbToGain(levelDb_));
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "band1") return gains_[0];
    if (paramId == "band2") return gains_[1];
    if (paramId == "band3") return gains_[2];
    if (paramId == "band4") return gains_[3];
    if (paramId == "band5") return gains_[4];
    if (paramId == "level") return levelDb_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;
    for (int i = 0; i < numSamples; ++i) {
      const float wetMix = bypassSmoother_.next();
      const float lvl = levelSm_.next();
      const float dryL = left[i];
      const float dryR = right[i];
      float pL = dryL;
      float pR = dryR;
      for (auto& b : bands_) {
        pL = b.processL(pL);
        pR = b.processR(pR);
      }
      pL *= lvl;
      pR *= lvl;
      left[i] = dryL + wetMix * (pL - dryL);
      right[i] = dryR + wetMix * (pR - dryR);
    }
  }

 private:
  void updateFilters() noexcept {
    bands_[0].setLowShelf(sampleRate_, 100.0, gains_[0]);
    bands_[1].setPeaking(sampleRate_, 350.0, 1.1, gains_[1]);
    bands_[2].setPeaking(sampleRate_, 1000.0, 1.1, gains_[2]);
    bands_[3].setPeaking(sampleRate_, 3200.0, 1.1, gains_[3]);
    bands_[4].setHighShelf(sampleRate_, 6500.0, gains_[4]);
  }

  std::array<float, 5> gains_{0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
  float levelDb_ = 0.0f;
  SmoothedParam levelSm_;
  std::array<StereoBiquad, 5> bands_;
};

}  // namespace vttrig::dsp
