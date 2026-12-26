#pragma once

// VTTCOMP: Stereo Smooth Compressor adapted from Airwindows ButterComp2 (MIT).
// Copyright (c) 2016 Airwindows / Chris Johnson. Attribution in THIRD_PARTY_NOTICES.md.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttCompressorPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Compressor; }
  const char* id() const noexcept override { return "VTTCOMP"; }
  const char* displayName() const noexcept override { return "VTT Comp"; }
  const char* category() const noexcept override { return "Dynamics"; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"compress", "Compress", "%", 0.0f, 100.0f, 35.0f},
        {"output", "Output", "%", 0.0f, 200.0f, 100.0f},
        {"mix", "Mix", "%", 0.0f, 100.0f, 100.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    compressSm_.prepare(sampleRate_, 20.0);
    outputSm_.prepare(sampleRate_, 20.0);
    mixSm_.prepare(sampleRate_, 20.0);
    compressSm_.reset(compress_);
    outputSm_.reset(output_);
    mixSm_.reset(mix_);
    reset();
  }

  void reset() noexcept override {
    chL_ = ChannelState{};
    chR_ = ChannelState{};
    flip_ = false;
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "compress") {
      compress_ = clampFinite(value, 0.0f, 100.0f);
      compressSm_.setTarget(compress_);
    } else if (paramId == "output") {
      output_ = clampFinite(value, 0.0f, 200.0f);
      outputSm_.setTarget(output_);
    } else if (paramId == "mix") {
      mix_ = clampFinite(value, 0.0f, 100.0f);
      mixSm_.setTarget(mix_);
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "compress") return compress_;
    if (paramId == "output") return output_;
    if (paramId == "mix") return mix_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0) return;
    const double overallScale = sampleRate_ / 44100.0;

    for (int i = 0; i < numSamples; ++i) {
      const double compNorm = static_cast<double>(compressSm_.next()) * 0.01;
      const double outTrim = static_cast<double>(outputSm_.next()) * 0.01;
      const double wet = static_cast<double>(mixSm_.next()) * 0.01 * static_cast<double>(bypassSmoother_.next());

      const double inputGain = std::pow(10.0, (compNorm * 14.0) / 20.0);
      const double compFactor = 0.012 * (compNorm / 135.0) / overallScale;
      const double outputGain = (inputGain - 1.0) / 1.5 + 1.0;

      left[i] = static_cast<float>(processSample(chL_, left[i], inputGain, compFactor, outputGain, outTrim, wet, flip_));
      right[i] = static_cast<float>(processSample(chR_, right[i], inputGain, compFactor, outputGain, outTrim, wet, flip_));
      flip_ = !flip_;
    }
  }

 private:
  struct Controls {
    double positive = 1.0;
    double negative = 1.0;
  };
  struct ChannelState {
    double targetPos = 1.0;
    double targetNeg = 1.0;
    Controls a;
    Controls b;
    double lastOutput = 0.0;
  };

  static double processSample(ChannelState& st, double dry, double inputGain,
                              double compFactor, double outputGain, double outTrim,
                              double wet, bool flip) noexcept {
    const double driven = dry * inputGain;
    const double remainder = compFactor / (1.0 + std::abs(st.lastOutput));
    const double divisor = 1.0 - remainder;

    double pos = std::max(driven + 1.0, 0.0);
    const double posMix = std::min(pos * 0.5, 1.0);
    pos *= pos;
    st.targetPos = flushDenormal(st.targetPos * divisor + pos * remainder);
    const double posGain = 1.0 / std::max(1.0e-6, st.targetPos * st.targetPos);

    double neg = std::max(1.0 - driven, 0.0);
    const double negMix = std::min(neg * 0.5, 1.0);
    neg *= neg;
    st.targetNeg = flushDenormal(st.targetNeg * divisor + neg * remainder);
    const double negGain = 1.0 / std::max(1.0e-6, st.targetNeg * st.targetNeg);

    auto& bank = flip ? st.a : st.b;
    if (driven > 0.0) {
      bank.positive = flushDenormal(bank.positive * divisor + posGain * remainder);
    } else {
      bank.negative = flushDenormal(bank.negative * divisor + negGain * remainder);
    }
    const double mult = bank.positive * posMix + bank.negative * negMix;
    const double compressed = (driven * mult / outputGain) * outTrim;
    const double result = compressed * wet + dry * (1.0 - wet);
    st.lastOutput = result;
    return result;
  }

  float compress_ = 35.0f;
  float output_ = 100.0f;
  float mix_ = 100.0f;
  SmoothedParam compressSm_;
  SmoothedParam outputSm_;
  SmoothedParam mixSm_;

  ChannelState chL_;
  ChannelState chR_;
  bool flip_ = false;
};

}  // namespace vttrig::dsp
