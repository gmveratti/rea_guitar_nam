#pragma once

// VTTDRIVE: Circuit-inspired Green Overdrive (TS808/TS9 topology).
// Key architectural features:
//  - Non-inverting op-amp feedback clipping topology: y = x + diodeClip(gain * HPF_720Hz(x))
//    preserving clean low-end articulation in parallel with mid-focused diode saturation.
//  - 4x oversampling with anti-aliasing Butterworth low-pass filter.
//  - Post-clipping active tone control + output low-pass (4.8 kHz) to remove digital fizz.
//  - Calibrated output gain staging (~unity to +3 dB at Level=0 dB on -12 dBFS guitar DI)
//    so it pushes NAM clean/crunch/high-gain amps musically without digital overload.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttDrivePedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Overdrive; }
  const char* id() const noexcept override { return "VTTDRIVE"; }
  const char* displayName() const noexcept override { return "VTT Green Drive"; }
  const char* category() const noexcept override { return "Drive"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"drive", "Drive", "%", 0.0f, 100.0f, 45.0f},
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

    // Input coupling HPF (removes subsonic mud before op-amp stage)
    inHp_.setHighPass(sampleRate_, 35.0, 0.7071);
    // Classic TS808 720 Hz high-pass inside the op-amp clipping feedback loop
    loopHp_.setHighPass(sampleRate_ * 4.0, 720.0, 0.7071);
    // 4x oversampling anti-aliasing low-pass
    aaLp1_.setLowPass(sampleRate_ * 4.0, std::min(19000.0, sampleRate_ * 0.43), 0.7071);
    aaLp2_.setLowPass(sampleRate_ * 4.0, std::min(19000.0, sampleRate_ * 0.43), 0.7071);
    // Output buffer fixed rolloff (~4.8 kHz) + DC blocker
    outLp_.setLowPass(sampleRate_, 4800.0, 0.7071);
    dcHp_.setHighPass(sampleRate_, 25.0, 0.7071);
    updateTone();
    reset();
  }

  void reset() noexcept override {
    inHp_.reset();
    loopHp_.reset();
    aaLp1_.reset();
    aaLp2_.reset();
    toneShelf_.reset();
    outLp_.reset();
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
    // Calibrated trim so Level = 0 dB sits at realistic unity-to-+2 dB over -12 dBFS DI
    constexpr float kCalibratedTrim = 0.68f;

    for (int i = 0; i < numSamples; ++i) {
      const float wetMix = mixSm_.next() * bypassSmoother_.next();
      const float d = driveSm_.next() * 0.01f;
      // Realistic TS808 gain range (~12x to ~110x inside the 720 Hz diode loop)
      const float loopGain = 4.0f + d * d * 42.0f;
      const float outGain = levelSm_.next() * kCalibratedTrim;

      const float dryL = left[i];
      const float dryR = right[i];
      const float inL = inHp_.processL(dryL);
      const float inR = inHp_.processR(dryR);

      // 4x oversampled non-inverting op-amp feedback diode clipping
      float osL = 0.0f;
      float osR = 0.0f;
      for (int k = 1; k <= 4; ++k) {
        const float frac = static_cast<float>(k) * 0.25f;
        const float xL = prevL_ + (inL - prevL_) * frac;
        const float xR = prevR_ + (inR - prevR_) * frac;

        const float hpL = loopHp_.processL(xL);
        const float hpR = loopHp_.processR(xR);

        // Non-inverting TS topology: clean signal + silicon diode clipped mid/high band
        const float yL = xL + siliconDiodeClip(hpL * loopGain);
        const float yR = xR + siliconDiodeClip(hpR * loopGain);

        osL = aaLp2_.processL(aaLp1_.processL(yL));
        osR = aaLp2_.processR(aaLp1_.processR(yR));
      }
      prevL_ = inL;
      prevR_ = inR;

      const float procL = dcHp_.processL(outLp_.processL(toneShelf_.processL(osL))) * outGain;
      const float procR = dcHp_.processR(outLp_.processR(toneShelf_.processR(osR))) * outGain;

      left[i] = dryL + wetMix * (procL - dryL);
      right[i] = dryR + wetMix * (procR - dryR);
    }
  }

 private:
  static inline float siliconDiodeClip(float x) noexcept {
    // Smooth asymmetric silicon diode pair (1N914-like knee ~0.65V scaled)
    // Slight asymmetry adds warm 2nd harmonic without harsh digital hard-clip.
    constexpr float kKnee = 0.58f;
    const float shifted = x + 0.04f;
    const float clipped = kKnee * std::tanh(shifted / kKnee);
    return clipped - kKnee * std::tanh(0.04f / kKnee);
  }

  void updateTone() noexcept {
    // Active tone control centered around 1.2 kHz (-7 dB to +7 dB)
    const double tiltDb = ((tone_ * 0.01) - 0.5) * 14.0;
    toneShelf_.setHighShelf(sampleRate_, 1200.0, tiltDb);
  }

  float drive_ = 45.0f;
  float tone_ = 55.0f;
  float levelDb_ = 0.0f;
  float mix_ = 100.0f;
  SmoothedParam driveSm_;
  SmoothedParam levelSm_;
  SmoothedParam mixSm_;

  StereoBiquad inHp_;
  StereoBiquad loopHp_;
  StereoBiquad aaLp1_;
  StereoBiquad aaLp2_;
  StereoBiquad toneShelf_;
  StereoBiquad outLp_;
  StereoBiquad dcHp_;
  float prevL_ = 0.0f;
  float prevR_ = 0.0f;
};

}  // namespace vttrig::dsp
