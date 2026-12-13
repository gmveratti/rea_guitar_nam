#pragma once

// VTTFUZZ: Circuit-inspired Pi Fuzz (Big Muff topology).
// Key architectural features:
//  - Two cascaded transistor+diode clipping stages separated by inter-stage
//    coupling/bandwidth limiting for thick, sustaining fuzz without harsh aliasing.
//  - Authentic passive Big Muff mid-scoop tone stack (blending 420 Hz low-pass
//    and 1.65 kHz high-pass branches).
//  - Voltage sag / bias starving control for vintage velcro textures.
//  - 4x oversampling + calibrated output gain staging (~unity to +2 dB at Level=0 dB).

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttFuzzPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Fuzz; }
  const char* id() const noexcept override { return "VTTFUZZ"; }
  const char* displayName() const noexcept override { return "VTT Pi Fuzz"; }
  const char* category() const noexcept override { return "Drive"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"fuzz", "Sustain", "%", 0.0f, 100.0f, 65.0f},
        {"bias", "Bias / Sag", "%", 0.0f, 100.0f, 20.0f},
        {"tone", "Tone", "%", 0.0f, 100.0f, 50.0f},
        {"level", "Level", "dB", -18.0f, 18.0f, 0.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    fuzzSm_.prepare(sampleRate_, 15.0);
    biasSm_.prepare(sampleRate_, 15.0);
    toneSm_.prepare(sampleRate_, 15.0);
    levelSm_.prepare(sampleRate_, 15.0);
    fuzzSm_.reset(fuzz_);
    biasSm_.reset(bias_);
    toneSm_.reset(tone_ * 0.01f);
    levelSm_.reset(dbToGain(levelDb_));

    inHp_.setHighPass(sampleRate_, 45.0, 0.7071);
    interLp_.setLowPass(sampleRate_ * 4.0, 3200.0, 0.7071);
    aaLp1_.setLowPass(sampleRate_ * 4.0, std::min(17000.0, sampleRate_ * 0.41), 0.7071);
    aaLp2_.setLowPass(sampleRate_ * 4.0, std::min(17000.0, sampleRate_ * 0.41), 0.7071);
    // Authentic Big Muff tone stack branches (mid scoop around ~950 Hz at 50%)
    toneLp_.setLowPass(sampleRate_, 420.0, 0.65);
    toneHp_.setHighPass(sampleRate_, 1650.0, 0.65);
    outLp_.setLowPass(sampleRate_, 6800.0, 0.7071);
    dcHp_.setHighPass(sampleRate_, 30.0, 0.7071);
    sagCoeff_ = static_cast<float>(1.0 - std::exp(-1.0 / std::max(1.0, 0.020 * sampleRate_)));
    reset();
  }

  void reset() noexcept override {
    inHp_.reset();
    interLp_.reset();
    aaLp1_.reset();
    aaLp2_.reset();
    toneLp_.reset();
    toneHp_.reset();
    outLp_.reset();
    dcHp_.reset();
    sagEnvL_ = sagEnvR_ = 0.0f;
    prevL_ = prevR_ = 0.0f;
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "fuzz") {
      fuzz_ = clampFinite(value, 0.0f, 100.0f);
      fuzzSm_.setTarget(fuzz_);
    } else if (paramId == "bias") {
      bias_ = clampFinite(value, 0.0f, 100.0f);
      biasSm_.setTarget(bias_);
    } else if (paramId == "tone") {
      tone_ = clampFinite(value, 0.0f, 100.0f);
      toneSm_.setTarget(tone_ * 0.01f);
    } else if (paramId == "level") {
      levelDb_ = clampFinite(value, -18.0f, 18.0f);
      levelSm_.setTarget(dbToGain(levelDb_));
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "fuzz") return fuzz_;
    if (paramId == "bias") return bias_;
    if (paramId == "tone") return tone_;
    if (paramId == "level") return levelDb_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;
    // Calibrated so Level=0 dB delivers ~-11 dBFS peak / ~-19 dBFS RMS (zero digital clips)
    constexpr float kCalibratedTrim = 0.34f;

    for (int i = 0; i < numSamples; ++i) {
      const float wetMix = bypassSmoother_.next();
      const float f = fuzzSm_.next() * 0.01f;
      const float b = biasSm_.next() * 0.01f;
      const float tone = toneSm_.next();
      const float stage1Gain = 4.0f + f * 18.0f;
      const float stage2Gain = 3.0f + f * 14.0f;
      const float outGain = levelSm_.next() * kCalibratedTrim;

      const float dryL = left[i];
      const float dryR = right[i];
      const float inL = inHp_.processL(dryL);
      const float inR = inHp_.processR(dryR);

      sagEnvL_ = flushDenormal(sagEnvL_ + sagCoeff_ * (std::abs(inL) - sagEnvL_));
      sagEnvR_ = flushDenormal(sagEnvR_ + sagCoeff_ * (std::abs(inR) - sagEnvR_));
      const float biasL = b * 0.28f + sagEnvL_ * b * 0.55f;
      const float biasR = b * 0.28f + sagEnvR_ * b * 0.55f;

      float osL = 0.0f;
      float osR = 0.0f;
      for (int k = 1; k <= 4; ++k) {
        const float frac = static_cast<float>(k) * 0.25f;
        const float xL = prevL_ + (inL - prevL_) * frac;
        const float xR = prevR_ + (inR - prevR_) * frac;

        // Stage 1: transistor/diode feedback clipping
        const float s1L = muffClip(xL * stage1Gain, biasL);
        const float s1R = muffClip(xR * stage1Gain, biasR);

        // Inter-stage bandwidth limit (smooths fuzz texture before stage 2)
        const float midL = interLp_.processL(s1L);
        const float midR = interLp_.processR(s1R);

        // Stage 2: second cascaded clipping stage
        const float s2L = muffClip(midL * stage2Gain, biasL * 0.5f);
        const float s2R = muffClip(midR * stage2Gain, biasR * 0.5f);

        osL = aaLp2_.processL(aaLp1_.processL(s2L));
        osR = aaLp2_.processR(aaLp1_.processR(s2R));
      }
      prevL_ = inL;
      prevR_ = inR;

      // Passive Big Muff tone stack (blend LP and HP branches; natural mid-scoop at 50%)
      const float lpL = toneLp_.processL(osL);
      const float hpL = toneHp_.processL(osL);
      const float lpR = toneLp_.processR(osR);
      const float hpR = toneHp_.processR(osR);

      // Makeup 1.6x compensates passive tone-stack insertion loss
      const float stackedL = (lpL * (1.0f - tone) + hpL * tone) * 1.6f;
      const float stackedR = (lpR * (1.0f - tone) + hpR * tone) * 1.6f;

      const float procL = dcHp_.processL(outLp_.processL(stackedL)) * outGain;
      const float procR = dcHp_.processR(outLp_.processR(stackedR)) * outGain;

      left[i] = dryL + wetMix * (procL - dryL);
      right[i] = dryR + wetMix * (procR - dryR);
    }
  }

 private:
  static inline float muffClip(float x, float biasOffset) noexcept {
    const float y = std::tanh(x + biasOffset) - std::tanh(biasOffset);
    return y * 0.82f;
  }

  float fuzz_ = 65.0f;
  float bias_ = 20.0f;
  float tone_ = 50.0f;
  float levelDb_ = 0.0f;

  SmoothedParam fuzzSm_;
  SmoothedParam biasSm_;
  SmoothedParam toneSm_;
  SmoothedParam levelSm_;
  StereoBiquad inHp_;
  StereoBiquad interLp_;
  StereoBiquad aaLp1_;
  StereoBiquad aaLp2_;
  StereoBiquad toneLp_;
  StereoBiquad toneHp_;
  StereoBiquad outLp_;
  StereoBiquad dcHp_;
  float sagCoeff_ = 0.002f;
  float sagEnvL_ = 0.0f;
  float sagEnvR_ = 0.0f;
  float prevL_ = 0.0f;
  float prevR_ = 0.0f;
};

}  // namespace vttrig::dsp
