#pragma once

// VTTSUSTAIN: Stereo dynamic sustainer adapted from Airwindows Pressure5 (MIT).
// Copyright (c) 2021 Airwindows / Chris Johnson. Attribution in THIRD_PARTY_NOTICES.md.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttSustainPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Sustain; }
  const char* id() const noexcept override { return "VTTSUSTAIN"; }
  const char* displayName() const noexcept override { return "VTT Sustain"; }
  const char* category() const noexcept override { return "Dynamics"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"sustain", "Sustain", "%", 0.0f, 100.0f, 45.0f},
        {"speed", "Speed", "%", 0.0f, 100.0f, 25.0f},
        {"level", "Level", "dB", -18.0f, 18.0f, 0.0f},
        {"mix", "Mix", "%", 0.0f, 100.0f, 100.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    sustainSm_.prepare(sampleRate_, 20.0);
    speedSm_.prepare(sampleRate_, 20.0);
    levelSm_.prepare(sampleRate_, 20.0);
    mixSm_.prepare(sampleRate_, 20.0);
    sustainSm_.reset(sustain_);
    speedSm_.reset(speed_);
    levelSm_.reset(levelDb_);
    mixSm_.reset(mix_);
    reset();
  }

  void reset() noexcept override {
    chL_ = ChannelState{};
    chR_ = ChannelState{};
    flip_ = false;
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "sustain") {
      sustain_ = clampFinite(value, 0.0f, 100.0f);
      sustainSm_.setTarget(sustain_);
    } else if (paramId == "speed") {
      speed_ = clampFinite(value, 0.0f, 100.0f);
      speedSm_.setTarget(speed_);
    } else if (paramId == "level") {
      levelDb_ = clampFinite(value, -18.0f, 18.0f);
      levelSm_.setTarget(levelDb_);
    } else if (paramId == "mix") {
      mix_ = clampFinite(value, 0.0f, 100.0f);
      mixSm_.setTarget(mix_);
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "sustain") return sustain_;
    if (paramId == "speed") return speed_;
    if (paramId == "level") return levelDb_;
    if (paramId == "mix") return mix_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;
    const double overallScale = sampleRate_ / 44100.0;

    for (int i = 0; i < numSamples; ++i) {
      const double a = static_cast<double>(sustainSm_.next()) * 0.01;
      const double b = static_cast<double>(speedSm_.next()) * 0.01;
      const double levelGain = static_cast<double>(dbToGain(levelSm_.next()));
      const double wet = static_cast<double>(mixSm_.next()) * 0.01 * static_cast<double>(bypassSmoother_.next());

      const double threshold = 1.0 - (a * 0.95);
      const double muMakeupGain = 1.0 / std::max(0.05, threshold);
      const double releaseSpeed = std::pow(1.28 - b, 5.0) * 32768.0 * overallScale;
      const double fastest = std::sqrt(releaseSpeed);

      left[i] = static_cast<float>(processSample(chL_, left[i], threshold, muMakeupGain, releaseSpeed, fastest, levelGain, wet, flip_));
      right[i] = static_cast<float>(processSample(chR_, right[i], threshold, muMakeupGain, releaseSpeed, fastest, levelGain, wet, flip_));
      flip_ = !flip_;
    }
  }

 private:
  struct ChannelState {
    double muVary = 1.0;
    double muAttack = 1.0;
    double muNewSpeed = 1000.0;
    double muSpeedA = 1000.0;
    double muSpeedB = 1000.0;
    double muCoeffA = 1.0;
    double muCoeffB = 1.0;
    double lastCoefficientA = 1.0;
    double lastCoefficientB = 1.0;
    double mergedCoefficients = 1.0;
  };

  static double processSample(ChannelState& st, double dry, double threshold,
                              double muMakeupGain, double releaseSpeed,
                              double fastest, double levelGain, double wet,
                              bool flip) noexcept {
    double s = dry * muMakeupGain;
    double inputSense = std::abs(s);

    if (flip) {
      if (inputSense > threshold) {
        st.muVary = threshold / std::max(1.0e-9, inputSense);
        st.muAttack = std::sqrt(std::abs(st.muSpeedA));
        st.muCoeffA = st.muCoeffA * (st.muAttack - 1.0);
        if (st.muVary < threshold) {
          st.muCoeffA += threshold;
        } else {
          st.muCoeffA += st.muVary;
        }
        st.muCoeffA /= std::max(1.0, st.muAttack);
      } else {
        st.muCoeffA = st.muCoeffA * ((st.muSpeedA * st.muSpeedA) - 1.0);
        st.muCoeffA += 1.0;
        st.muCoeffA /= std::max(1.0, st.muSpeedA * st.muSpeedA);
      }
      st.muNewSpeed = st.muSpeedA * (st.muSpeedA - 1.0);
      st.muNewSpeed += std::abs(s * releaseSpeed) + fastest;
      st.muSpeedA = std::clamp(st.muNewSpeed / std::max(1.0, st.muSpeedA), fastest, releaseSpeed * 2.0);
      st.lastCoefficientA = std::clamp(st.muCoeffA, 0.01, 1.0);
    } else {
      if (inputSense > threshold) {
        st.muVary = threshold / std::max(1.0e-9, inputSense);
        st.muAttack = std::sqrt(std::abs(st.muSpeedB));
        st.muCoeffB = st.muCoeffB * (st.muAttack - 1.0);
        if (st.muVary < threshold) {
          st.muCoeffB += threshold;
        } else {
          st.muCoeffB += st.muVary;
        }
        st.muCoeffB /= std::max(1.0, st.muAttack);
      } else {
        st.muCoeffB = st.muCoeffB * ((st.muSpeedB * st.muSpeedB) - 1.0);
        st.muCoeffB += 1.0;
        st.muCoeffB /= std::max(1.0, st.muSpeedB * st.muSpeedB);
      }
      st.muNewSpeed = st.muSpeedB * (st.muSpeedB - 1.0);
      st.muNewSpeed += std::abs(s * releaseSpeed) + fastest;
      st.muSpeedB = std::clamp(st.muNewSpeed / std::max(1.0, st.muSpeedB), fastest, releaseSpeed * 2.0);
      st.lastCoefficientB = std::clamp(st.muCoeffB, 0.01, 1.0);
    }

    st.mergedCoefficients = (st.lastCoefficientA + st.lastCoefficientB) * 0.5;
    s *= st.mergedCoefficients * levelGain;
    // Soft peak ceiling without lookahead delay
    s = std::tanh(s * 0.85) / 0.85;
    return dry * (1.0 - wet) + s * wet;
  }

  float sustain_ = 45.0f;
  float speed_ = 25.0f;
  float levelDb_ = 0.0f;
  float mix_ = 100.0f;
  SmoothedParam sustainSm_;
  SmoothedParam speedSm_;
  SmoothedParam levelSm_;
  SmoothedParam mixSm_;

  ChannelState chL_;
  ChannelState chR_;
  bool flip_ = false;
};

}  // namespace vttrig::dsp
