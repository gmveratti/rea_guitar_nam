#pragma once

// VTTREVERB: Stereo algorithmic reverb with Room (Schroeder) and Cloud (dense
// modulated FDN/allpass diffusion inspired by CloudSeedCore MIT) modes,
// pre-delay, damping, and true bypass trails preservation.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttReverbPedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::Reverb; }
  const char* id() const noexcept override { return "VTTREVERB"; }
  const char* displayName() const noexcept override { return "VTT Reverb"; }
  const char* category() const noexcept override { return "Time"; }
  bool supportsTrails() const noexcept override { return true; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"size", "Size", "%", 0.0f, 100.0f, 65.0f},
        {"decay", "Decay", "s", 0.2f, 15.0f, 3.8f},
        {"damping", "Damping", "%", 0.0f, 100.0f, 40.0f},
        {"predelay", "Pre-Delay", "ms", 0.0f, 120.0f, 15.0f},
        {"mix", "Mix", "%", 0.0f, 100.0f, 26.0f},
        {"mode", "Mode", "", 0.0f, 1.0f, 0.0f, true, {"Room", "Cloud"}},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    mixSm_.prepare(sampleRate_, 15.0);
    mixSm_.reset(mix_ * 0.01f);

    const size_t preLen = static_cast<size_t>(std::ceil(sampleRate_ * 0.13)) + 4;
    preDelayL_.assign(preLen, 0.0f);
    preDelayR_.assign(preLen, 0.0f);

    const double scale = sampleRate_ / 1000.0;
    constexpr std::array<double, 4> kCombMsL{29.7, 37.1, 41.1, 47.3};
    constexpr std::array<double, 4> kCombMsR{31.3, 38.9, 43.7, 50.1};
    for (size_t i = 0; i < 4; ++i) {
      combsL_[i].prepare(static_cast<size_t>(std::ceil(kCombMsL[i] * 1.5 * scale)) + 4, kCombMsL[i] * scale);
      combsR_[i].prepare(static_cast<size_t>(std::ceil(kCombMsR[i] * 1.5 * scale)) + 4, kCombMsR[i] * scale);
    }

    constexpr std::array<double, 4> kApMsL{5.1, 7.7, 11.3, 15.7};
    constexpr std::array<double, 4> kApMsR{5.7, 8.3, 12.1, 16.9};
    for (size_t i = 0; i < 4; ++i) {
      apsL_[i].prepare(static_cast<size_t>(std::ceil(kApMsL[i] * 1.5 * scale)) + 4, kApMsL[i] * scale);
      apsR_[i].prepare(static_cast<size_t>(std::ceil(kApMsR[i] * 1.5 * scale)) + 4, kApMsR[i] * scale);
    }
    reset();
  }

  void reset() noexcept override {
    std::fill(preDelayL_.begin(), preDelayL_.end(), 0.0f);
    std::fill(preDelayR_.begin(), preDelayR_.end(), 0.0f);
    preWrite_ = 0;
    for (auto& c : combsL_) c.reset();
    for (auto& c : combsR_) c.reset();
    for (auto& a : apsL_) a.reset();
    for (auto& a : apsR_) a.reset();
    modPhase_ = 0.0;
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "size") size_ = clampFinite(value, 0.0f, 100.0f);
    else if (paramId == "decay") decaySec_ = clampFinite(value, 0.2f, 15.0f);
    else if (paramId == "damping") damping_ = clampFinite(value, 0.0f, 100.0f);
    else if (paramId == "predelay") preDelayMs_ = clampFinite(value, 0.0f, 120.0f);
    else if (paramId == "mix") {
      mix_ = clampFinite(value, 0.0f, 100.0f);
      mixSm_.setTarget(mix_ * 0.01f);
    } else if (paramId == "mode") {
      mode_ = (value >= 0.5f) ? 1 : 0;
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "size") return size_;
    if (paramId == "decay") return decaySec_;
    if (paramId == "damping") return damping_;
    if (paramId == "predelay") return preDelayMs_;
    if (paramId == "mix") return mix_;
    if (paramId == "mode") return static_cast<float>(mode_);
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0 || preDelayL_.size() < 4) return;
    const float roomScale = 0.65f + 0.70f * (size_ * 0.01f);
    const float dampCoeff = 0.15f + 0.75f * (damping_ * 0.01f);
    const float rt60 = std::max(0.2f, decaySec_ * (mode_ == 1 ? 1.35f : 1.0f));
    const size_t preLen = preDelayL_.size();
    const size_t preOffset = std::clamp<size_t>(
        static_cast<size_t>(std::llround(preDelayMs_ * 0.001 * sampleRate_)), 1, preLen - 2);
    const int activeAllpasses = (mode_ == 1) ? 4 : 2;
    const float apFeedback = (mode_ == 1) ? 0.62f : 0.5f;

    for (int i = 0; i < numSamples; ++i) {
      const float sendGate = bypassSmoother_.next();
      const float mix = mixSm_.next();
      const float dryL = left[i];
      const float dryR = right[i];

      preDelayL_[preWrite_] = dryL * sendGate;
      preDelayR_[preWrite_] = dryR * sendGate;
      const size_t preRead = (preWrite_ + preLen - preOffset) % preLen;
      const float inL = preDelayL_[preRead];
      const float inR = preDelayR_[preRead];
      preWrite_ = (preWrite_ + 1) % preLen;

      float mod = 0.0f;
      if (mode_ == 1) {
        modPhase_ += kTwoPi * 0.55 / sampleRate_;
        if (modPhase_ >= kTwoPi) modPhase_ -= kTwoPi;
        mod = static_cast<float>(std::sin(modPhase_) * 0.0008 * sampleRate_);
      }

      float accL = 0.0f;
      float accR = 0.0f;
      for (size_t c = 0; c < 4; ++c) {
        const double dL = combsL_[c].baseSamples * roomScale + ((c % 2 == 0) ? mod : -mod);
        const double dR = combsR_[c].baseSamples * roomScale - ((c % 2 == 0) ? mod : -mod);
        const float gL = std::pow(10.0f, -3.0f * static_cast<float>(dL) / static_cast<float>(sampleRate_ * rt60));
        const float gR = std::pow(10.0f, -3.0f * static_cast<float>(dR) / static_cast<float>(sampleRate_ * rt60));
        accL += combsL_[c].process(inL, dL, gL, dampCoeff);
        accR += combsR_[c].process(inR, dR, gR, dampCoeff);
      }

      float tailL = accL * 0.25f;
      float tailR = accR * 0.25f;
      for (int a = 0; a < activeAllpasses; ++a) {
        tailL = apsL_[a].process(tailL, apsL_[a].baseSamples * roomScale, apFeedback);
        tailR = apsR_[a].process(tailR, apsR_[a].baseSamples * roomScale, apFeedback);
      }

      // Gentle cross-channel blend in Cloud mode for wider space
      if (mode_ == 1) {
        const float cL = tailL * 0.82f + tailR * 0.18f;
        const float cR = tailR * 0.82f + tailL * 0.18f;
        tailL = cL;
        tailR = cR;
      }

      tailL = std::tanh(tailL);
      tailR = std::tanh(tailR);

      const float dryGain = 1.0f - sendGate * mix * 0.5f;
      left[i] = dryL * dryGain + tailL * mix;
      right[i] = dryR * dryGain + tailR * mix;
    }
  }

 private:
  struct CombLine {
    std::vector<float> buf;
    size_t write = 0;
    double baseSamples = 1000.0;
    float filterState = 0.0f;

    void prepare(size_t maxLen, double base) {
      buf.assign(std::max<size_t>(8, maxLen), 0.0f);
      baseSamples = base;
      reset();
    }
    void reset() noexcept {
      std::fill(buf.begin(), buf.end(), 0.0f);
      write = 0;
      filterState = 0.0f;
    }
    float process(float in, double delaySamples, float gain, float damp) noexcept {
      const size_t len = buf.size();
      const double d = std::clamp(delaySamples, 1.0, static_cast<double>(len - 3));
      const size_t i0 = static_cast<size_t>(d);
      const float frac = static_cast<float>(d - static_cast<double>(i0));
      const size_t p0 = (write + len - i0) % len;
      const size_t p1 = (p0 + len - 1) % len;
      const float delayed = buf[p0] + (buf[p1] - buf[p0]) * frac;
      filterState = flushDenormal((1.0f - damp) * delayed + damp * filterState);
      buf[write] = flushDenormal(in + filterState * std::clamp(gain, 0.0f, 0.995f));
      write = (write + 1) % len;
      return delayed;
    }
  };

  struct AllpassLine {
    std::vector<float> buf;
    size_t write = 0;
    double baseSamples = 250.0;

    void prepare(size_t maxLen, double base) {
      buf.assign(std::max<size_t>(8, maxLen), 0.0f);
      baseSamples = base;
      reset();
    }
    void reset() noexcept {
      std::fill(buf.begin(), buf.end(), 0.0f);
      write = 0;
    }
    float process(float in, double delaySamples, float fb) noexcept {
      const size_t len = buf.size();
      const size_t d = std::clamp<size_t>(static_cast<size_t>(delaySamples), 1, len - 2);
      const size_t readPos = (write + len - d) % len;
      const float stored = buf[readPos];
      const float next = flushDenormal(in + fb * stored);
      const float out = stored - fb * next;
      buf[write] = next;
      write = (write + 1) % len;
      return out;
    }
  };

  float size_ = 65.0f;
  float decaySec_ = 3.8f;
  float damping_ = 40.0f;
  float preDelayMs_ = 15.0f;
  float mix_ = 26.0f;
  int mode_ = 0;

  SmoothedParam mixSm_;
  std::vector<float> preDelayL_;
  std::vector<float> preDelayR_;
  size_t preWrite_ = 0;
  std::array<CombLine, 4> combsL_;
  std::array<CombLine, 4> combsR_;
  std::array<AllpassLine, 4> apsL_;
  std::array<AllpassLine, 4> apsR_;
  double modPhase_ = 0.0;
};

}  // namespace vttrig::dsp
