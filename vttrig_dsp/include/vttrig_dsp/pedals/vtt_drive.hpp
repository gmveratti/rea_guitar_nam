#pragma once

// VTTDRIVE: Circuit-modeled Green Overdrive (TS808/TS9 non-inverting op-amp topology).
// Key circuit features:
//  - Gain-dependent non-inverting op-amp feedback HPF (corner tracks Drive pot from
//    ~320 Hz at low drive up to ~720 Hz at high drive, reproducing authentic TS808
//    mid-hump vs low-drive bass preservation).
//  - Implicit silicon diode feedback clipper (Shockley-inspired soft knee + subtle
//    2nd-harmonic asymmetry) inside a true 4x Polyphase IIR Halfband Oversampler.
//  - Active post-clipping Tone control (220 Hz - 3.2 kHz tilt) + output 4.8 kHz LPF.
//  - Calibrated output staging so Level = 0 dB sits at musical unity-to-+2 dB over DI
//    while allowing up to +18 dB clean/overdriven boost into NAM amps.

#include "../oversampler.hpp"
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

    inHp_.setHighPass(sampleRate_, 35.0, 0.7071);
    updateLoopFilter();
    outLp_.setLowPass(sampleRate_, 4800.0, 0.7071);
    dcHp_.setHighPass(sampleRate_, 25.0, 0.7071);
    updateTone();
    reset();
  }

  void reset() noexcept override {
    inHp_.reset();
    loopHp_.reset();
    os4x_.reset();
    toneShelf_.reset();
    outLp_.reset();
    dcHp_.reset();
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "drive") {
      drive_ = clampFinite(value, 0.0f, 100.0f);
      driveSm_.setTarget(drive_);
      updateLoopFilter();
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
    constexpr float kCalibratedTrim = 0.68f;

    for (int i = 0; i < numSamples; ++i) {
      const float wetMix = mixSm_.next() * bypassSmoother_.next();
      const float d = driveSm_.next() * 0.01f;
      // Non-inverting TS808 feedback gain (~12x..110x scaled to normalized audio domain)
      const float loopGain = 3.5f + d * d * 44.0f;
      const float outGain = levelSm_.next() * kCalibratedTrim;

      const float dryL = left[i];
      const float dryR = right[i];
      const float inL = inHp_.processL(dryL);
      const float inR = inHp_.processR(dryR);

      float osL = 0.0f;
      float osR = 0.0f;
      os4x_.processStereoSample(inL, inR, osL, osR, [&](float& xL, float& xR) noexcept {
        const float hpL = loopHp_.processL(xL);
        const float hpR = loopHp_.processR(xR);
        // Non-inverting op-amp feedback topology: clean low-end + diode-clipped mid/high
        xL = xL + siliconDiodeFeedbackClip(hpL * loopGain);
        xR = xR + siliconDiodeFeedbackClip(hpR * loopGain);
      });

      const float procL = dcHp_.processL(outLp_.processL(toneShelf_.processL(osL))) * outGain;
      const float procR = dcHp_.processR(outLp_.processR(toneShelf_.processR(osR))) * outGain;

      left[i] = dryL + wetMix * (procL - dryL);
      right[i] = dryR + wetMix * (procR - dryR);
    }
  }

 private:
  static inline float siliconDiodeFeedbackClip(float v) noexcept {
    // 1N914 antiparallel silicon diode pair with slight asymmetry (warm 2nd harmonic)
    constexpr float kVf = 0.58f;
    constexpr float kBias = 0.035f;
    const float u = v + kBias;
    // Soft algebraic/tanh hybrid models Shockley exponential knee smoothly
    const float y = kVf * std::tanh(u / kVf);
    return y - kVf * std::tanh(kBias / kVf);
  }

  void updateLoopFilter() noexcept {
    // Gain-dependent feedback HPF: 360 Hz at low drive -> 723 Hz at high drive
    const double d = static_cast<double>(drive_) * 0.01;
    const double fc = 360.0 + d * 363.0;
    loopHp_.setHighPass(sampleRate_ * 4.0, fc, 0.7071);
  }

  void updateTone() noexcept {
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
  StereoOversampler4x os4x_;
  StereoBiquad toneShelf_;
  StereoBiquad outLp_;
  StereoBiquad dcHp_;
};

}  // namespace vttrig::dsp
