#pragma once

// VTTDISTORTION: High-gain hard/asymmetric clipping distortion with 2x oversampling
// and 3-band tone stack.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttDistortionPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Distortion; }
  const char* id() const noexcept override { return "VTTDISTORTION"; }
  const char* displayName() const noexcept override { return "VTT Distortion"; }
  const char* category() const noexcept override { return "Drive"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"gain", "Gain", "%", 0.0f, 100.0f, 65.0f},
        {"bass", "Bass", "dB", -12.0f, 12.0f, 0.0f},
        {"mid", "Mid", "dB", -12.0f, 12.0f, 0.0f},
        {"treble", "Treble", "dB", -12.0f, 12.0f, 1.5f},
        {"level", "Level", "dB", -18.0f, 18.0f, -3.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    gainSm_.prepare(sampleRate_, 15.0);
    levelSm_.prepare(sampleRate_, 15.0);
    gainSm_.reset(gain_);
    levelSm_.reset(dbToGain(levelDb_));
    preHp_.setHighPass(sampleRate_, 100.0, 0.7071);
    aaLp_.setLowPass(sampleRate_ * 2.0, std::min(16000.0, sampleRate_ * 0.40), 0.7071);
    postLp_.setLowPass(sampleRate_, 7200.0, 0.7071);
    dcHp_.setHighPass(sampleRate_, 30.0, 0.7071);
    updateToneStack();
    reset();
  }

  void reset() noexcept override {
    preHp_.reset();
    aaLp_.reset();
    bassEq_.reset();
    midEq_.reset();
    trebleEq_.reset();
    postLp_.reset();
    dcHp_.reset();
    prevL_ = 0.0f;
    prevR_ = 0.0f;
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
    for (int i = 0; i < numSamples; ++i) {
      const float wetMix = bypassSmoother_.next();
      const float g = gainSm_.next() * 0.01f;
      const float drive = 4.0f + g * g * 75.0f;
      const float outGain = levelSm_.next();

      const float dryL = left[i];
      const float dryR = right[i];

      const float inL = preHp_.processL(dryL);
      const float inR = preHp_.processR(dryR);
      const float midL = 0.5f * (prevL_ + inL);
      const float midR = 0.5f * (prevR_ + inR);
      prevL_ = inL;
      prevR_ = inR;

      (void)aaLp_.processL(hardClipStage(midL * drive));
      const float osL = aaLp_.processL(hardClipStage(inL * drive));
      (void)aaLp_.processR(hardClipStage(midR * drive));
      const float osR = aaLp_.processR(hardClipStage(inR * drive));

      float procL = trebleEq_.processL(midEq_.processL(bassEq_.processL(osL)));
      float procR = trebleEq_.processR(midEq_.processR(bassEq_.processR(osR)));
      procL = dcHp_.processL(postLp_.processL(procL)) * outGain;
      procR = dcHp_.processR(postLp_.processR(procR)) * outGain;

      left[i] = dryL + wetMix * (procL - dryL);
      right[i] = dryR + wetMix * (procR - dryR);
    }
  }

 private:
  static inline float hardClipStage(float x) noexcept {
    // Two cascaded nonlinear clipping stages (silicon diode + op-amp saturation)
    const float s1 = x / (1.0f + std::abs(x));
    const float s2 = std::clamp(s1 * 2.2f + 0.06f, -0.85f, 0.92f);
    return std::tanh(s2 * 1.4f);
  }

  void updateToneStack() noexcept {
    bassEq_.setLowShelf(sampleRate_, 140.0, bassDb_);
    midEq_.setPeaking(sampleRate_, 850.0, 1.0, midDb_);
    trebleEq_.setHighShelf(sampleRate_, 3200.0, trebleDb_);
  }

  float gain_ = 65.0f;
  float bassDb_ = 0.0f;
  float midDb_ = 0.0f;
  float trebleDb_ = 1.5f;
  float levelDb_ = -3.0f;

  SmoothedParam gainSm_;
  SmoothedParam levelSm_;
  StereoBiquad preHp_;
  StereoBiquad aaLp_;
  StereoBiquad bassEq_;
  StereoBiquad midEq_;
  StereoBiquad trebleEq_;
  StereoBiquad postLp_;
  StereoBiquad dcHp_;
  float prevL_ = 0.0f;
  float prevR_ = 0.0f;
};

}  // namespace vttrig::dsp
