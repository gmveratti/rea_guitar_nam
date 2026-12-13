#pragma once

// VTTDRIVE: Asymmetric soft-clipping guitar overdrive with 2x oversampling,
// mid-hump pre-emphasis (classic TS-style voicing), tone and level controls.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttDrivePedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Overdrive; }
  const char* id() const noexcept override { return "VTTDRIVE"; }
  const char* displayName() const noexcept override { return "VTT Drive"; }
  const char* category() const noexcept override { return "Drive"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"drive", "Drive", "%", 0.0f, 100.0f, 50.0f},
        {"tone", "Tone", "%", 0.0f, 100.0f, 55.0f},
        {"level", "Level", "dB", -18.0f, 18.0f, 0.0f},
        {"mix", "Mix", "%", 0.0f, 100.0f, 100.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    driveSm_.prepare(sampleRate_, 15.0);
    levelSm_.prepare(sampleRate_, 15.0);
    mixSm_.prepare(sampleRate_, 15.0);
    driveSm_.reset(drive_);
    levelSm_.reset(dbToGain(levelDb_));
    mixSm_.reset(mix_ * 0.01f);
    preHp_.setHighPass(sampleRate_, 220.0, 0.7071);
    preMid_.setPeaking(sampleRate_, 720.0, 0.9, 3.5);
    aaLp_.setLowPass(sampleRate_ * 2.0, std::min(18000.0, sampleRate_ * 0.42), 0.7071);
    updateTone();
    reset();
  }

  void reset() noexcept override {
    preHp_.reset();
    preMid_.reset();
    aaLp_.reset();
    toneLp_.reset();
    dcHp_.reset();
    prevL_ = 0.0f;
    prevR_ = 0.0f;
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "drive") {
      drive_ = clampFinite(value, 0.0f, 100.0f);
      driveSm_.setTarget(drive_);
    } else if (paramId == "tone") {
      tone_ = clampFinite(value, 0.0f, 100.0f);
      updateTone();
    } else if (paramId == "level") {
      levelDb_ = clampFinite(value, -18.0f, 18.0f);
      levelSm_.setTarget(dbToGain(levelDb_));
    } else if (paramId == "mix") {
      mix_ = clampFinite(value, 0.0f, 100.0f);
      mixSm_.setTarget(mix_ * 0.01f);
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "drive") return drive_;
    if (paramId == "tone") return tone_;
    if (paramId == "level") return levelDb_;
    if (paramId == "mix") return mix_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;
    for (int i = 0; i < numSamples; ++i) {
      const float wetMix = mixSm_.next() * bypassSmoother_.next();
      const float d = driveSm_.next() * 0.01f;
      const float gain = 1.5f + d * d * 28.0f;
      const float outGain = levelSm_.next();

      const float dryL = left[i];
      const float dryR = right[i];

      const float shapedL = preMid_.processL(preHp_.processL(dryL));
      const float shapedR = preMid_.processR(preHp_.processR(dryR));

      // 2x oversampled asymmetric soft clipping
      const float midL = 0.5f * (prevL_ + shapedL);
      const float midR = 0.5f * (prevR_ + shapedR);
      prevL_ = shapedL;
      prevR_ = shapedR;

      const float osL0 = aaLp_.processL(softClipAsym(midL * gain));
      const float osL1 = aaLp_.processL(softClipAsym(shapedL * gain));
      const float osR0 = aaLp_.processR(softClipAsym(midR * gain));
      const float osR1 = aaLp_.processR(softClipAsym(shapedR * gain));
      (void)osL0;
      (void)osR0;

      const float procL = dcHp_.processL(toneLp_.processL(osL1)) * outGain;
      const float procR = dcHp_.processR(toneLp_.processR(osR1)) * outGain;

      left[i] = dryL + wetMix * (procL - dryL);
      right[i] = dryR + wetMix * (procR - dryR);
    }
  }

 private:
  static inline float softClipAsym(float x) noexcept {
    // Warm tube/diode asymmetry: positive half clips softer than negative half
    if (x >= 0.0f) {
      return std::tanh(x * 0.9f);
    }
    return std::tanh(x * 1.15f) * 0.88f;
  }

  void updateTone() noexcept {
    const double cutoff = 900.0 + (tone_ * 0.01) * 6500.0;
    toneLp_.setLowPass(sampleRate_, cutoff, 0.7071);
    dcHp_.setHighPass(sampleRate_, 25.0, 0.7071);
  }

  float drive_ = 50.0f;
  float tone_ = 55.0f;
  float levelDb_ = 0.0f;
  float mix_ = 100.0f;
  SmoothedParam driveSm_;
  SmoothedParam levelSm_;
  SmoothedParam mixSm_;

  StereoBiquad preHp_;
  StereoBiquad preMid_;
  StereoBiquad aaLp_;
  StereoBiquad toneLp_;
  StereoBiquad dcHp_;
  float prevL_ = 0.0f;
  float prevR_ = 0.0f;
};

}  // namespace vttrig::dsp
