#pragma once

// VTTOCTAVER: Analog Sub-Octave Divider + Octave-Up Rectifier (Boss OC-2 + Octavia inspired).
// Key circuit features:
//  - Input low-pass tracking filter isolates the fundamental for stable flip-flop division.
//  - Sub -1 Octave & Sub -2 Octave CMOS flip-flop dividers modulated by the guitar's natural
//    amplitude envelope and smoothed by a warm 2-pole sub low-pass filter.
//  - Octave +1 via full-wave precision rectifier + 850 Hz bandpass voicing (Octavia grit).
//  - Independent Dry, Sub -1, Sub -2, and Oct +1 mix controls.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttOctaverPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Octaver; }
  const char* id() const noexcept override { return "VTTOCTAVER"; }
  const char* displayName() const noexcept override { return "VTT Octaver"; }
  const char* category() const noexcept override { return "Tone"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"dry", "Direct", "%", 0.0f, 100.0f, 80.0f},
        {"sub1", "Sub -1 Oct", "%", 0.0f, 100.0f, 65.0f},
        {"sub2", "Sub -2 Oct", "%", 0.0f, 100.0f, 25.0f},
        {"octup", "Oct +1 Up", "%", 0.0f, 100.0f, 0.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    drySm_.prepare(sampleRate_, 15.0);
    sub1Sm_.prepare(sampleRate_, 15.0);
    sub2Sm_.prepare(sampleRate_, 15.0);
    upSm_.prepare(sampleRate_, 15.0);
    drySm_.reset(dry_ * 0.01f);
    sub1Sm_.reset(sub1_ * 0.01f);
    sub2Sm_.reset(sub2_ * 0.01f);
    upSm_.reset(octUp_ * 0.01f);

    // Tracking LPF isolates guitar fundamental for clean zero-crossing division
    trackLp_.setLowPass(sampleRate_, 340.0, 0.7071);
    // Warm analog sub-octave shaping filters
    sub1Lp_.setLowPass(sampleRate_, 280.0, 0.85);
    sub2Lp_.setLowPass(sampleRate_, 160.0, 0.85);
    // Octave-up rectifier voicing
    upHp_.setHighPass(sampleRate_, 420.0, 0.7071);
    upLp_.setLowPass(sampleRate_, 4200.0, 0.7071);
    dcHp_.setHighPass(sampleRate_, 25.0, 0.7071);

    envAtk_ = static_cast<float>(1.0 - std::exp(-1.0 / std::max(1.0, 0.005 * sampleRate_)));
    envRel_ = static_cast<float>(1.0 - std::exp(-1.0 / std::max(1.0, 0.060 * sampleRate_)));
    reset();
  }

  void reset() noexcept override {
    trackLp_.reset();
    sub1Lp_.reset();
    sub2Lp_.reset();
    upHp_.reset();
    upLp_.reset();
    dcHp_.reset();
    prevTrack_ = 0.0f;
    env_ = 0.0f;
    ff1_ = 1.0f;
    ff2_ = 1.0f;
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "dry") {
      dry_ = clampFinite(value, 0.0f, 100.0f);
      drySm_.setTarget(dry_ * 0.01f);
    } else if (paramId == "sub1") {
      sub1_ = clampFinite(value, 0.0f, 100.0f);
      sub1Sm_.setTarget(sub1_ * 0.01f);
    } else if (paramId == "sub2") {
      sub2_ = clampFinite(value, 0.0f, 100.0f);
      sub2Sm_.setTarget(sub2_ * 0.01f);
    } else if (paramId == "octup") {
      octUp_ = clampFinite(value, 0.0f, 100.0f);
      upSm_.setTarget(octUp_ * 0.01f);
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "dry") return dry_;
    if (paramId == "sub1") return sub1_;
    if (paramId == "sub2") return sub2_;
    if (paramId == "octup") return octUp_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;

    for (int i = 0; i < numSamples; ++i) {
      const float bp = bypassSmoother_.next();
      const float gDry = drySm_.next();
      const float gSub1 = sub1Sm_.next();
      const float gSub2 = sub2Sm_.next();
      const float gUp = upSm_.next();

      const float dryL = left[i];
      const float dryR = right[i];
      const float mono = 0.5f * (dryL + dryR);

      // Envelope tracker for natural dynamic articulation
      const float a = std::abs(mono);
      env_ = flushDenormal(env_ + ((a > env_) ? envAtk_ : envRel_) * (a - env_));

      // Fundamental tracker + Schmitt-style rising zero-crossing flip-flop dividers
      const float trk = trackLp_.processL(mono);
      if (prevTrack_ <= 0.0005f && trk > 0.0005f) {
        ff1_ = -ff1_;
        if (ff1_ > 0.0f) ff2_ = -ff2_;
      }
      prevTrack_ = trk;

      // Smooth warm analog sub-octaves tracked to envelope
      const float sub1 = sub1Lp_.processL(ff1_ * env_ * 1.15f);
      const float sub2 = sub2Lp_.processL(ff2_ * env_ * 1.15f);

      // Full-wave precision rectifier for +1 octave up
      const float rect = std::abs(mono) * 1.45f;
      const float octUp = upLp_.processL(upHp_.processL(rect));

      const float synth = dcHp_.processL(sub1 * gSub1 + sub2 * gSub2 + octUp * gUp);
      const float outL = std::tanh((dryL * gDry + synth) * 0.85f);
      const float outR = std::tanh((dryR * gDry + synth) * 0.85f);

      left[i] = dryL + bp * (outL - dryL);
      right[i] = dryR + bp * (outR - dryR);
    }
  }

 private:
  float dry_ = 80.0f;
  float sub1_ = 65.0f;
  float sub2_ = 25.0f;
  float octUp_ = 0.0f;

  SmoothedParam drySm_;
  SmoothedParam sub1Sm_;
  SmoothedParam sub2Sm_;
  SmoothedParam upSm_;

  StereoBiquad trackLp_;
  StereoBiquad sub1Lp_;
  StereoBiquad sub2Lp_;
  StereoBiquad upHp_;
  StereoBiquad upLp_;
  StereoBiquad dcHp_;

  float envAtk_ = 0.004f;
  float envRel_ = 0.0003f;
  float env_ = 0.0f;
  float prevTrack_ = 0.0f;
  float ff1_ = 1.0f;
  float ff2_ = 1.0f;
};

}  // namespace vttrig::dsp
