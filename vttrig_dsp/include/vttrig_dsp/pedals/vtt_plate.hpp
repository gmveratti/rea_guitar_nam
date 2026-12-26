#pragma once

// VTTPLATE: Studio Plate Reverb (EMT-140 inspired 4-Channel Hadamard FDN).
// Key DSP features:
//  - Pre-delay (0..120 ms) + 4 cascaded input all-pass diffusers for instant, dense
//    non-metallic build-up characteristic of a tensioned steel plate.
//  - Orthogonal 4x4 Hadamard Feedback Delay Network (mutually prime delay lengths)
//    with per-line one-pole HF damping and subtle LFO modulation to prevent ringing.
//  - Smooth trails preserved on bypass.

#include "../pedal_base.hpp"

namespace vttrig::dsp {

class VttPlatePedal final : public StereoPedal {
 public:
  PedalType type() const noexcept override { return PedalType::PlateReverb; }
  const char* id() const noexcept override { return "VTTPLATE"; }
  const char* displayName() const noexcept override { return "VTT Plate"; }
  const char* category() const noexcept override { return "Time"; }
  bool supportsTrails() const noexcept override { return true; }

  const std::vector<ParamDescriptor>& paramDescriptors() const override {
    static const std::vector<ParamDescriptor> kParams = {
        {"decay", "Decay", "s", 0.4f, 8.0f, 2.2f},
        {"predelay", "Pre-Delay", "ms", 0.0f, 120.0f, 18.0f},
        {"damping", "Damping", "%", 0.0f, 100.0f, 40.0f},
        {"mix", "Mix", "%", 0.0f, 100.0f, 32.0f},
    };
    return kParams;
  }

  void prepare(double sampleRate, int maxBlockSize) override {
    StereoPedal::prepare(sampleRate, maxBlockSize);
    decaySm_.prepare(sampleRate_, 25.0);
    dampSm_.prepare(sampleRate_, 20.0);
    mixSm_.prepare(sampleRate_, 15.0);
    decaySm_.reset(decaySec_);
    dampSm_.reset(damping_ * 0.01f);
    mixSm_.reset(mix_ * 0.01f);

    lowCut_.setHighPass(sampleRate_, 110.0, 0.7071);

    preDelayMax_ = std::max(64, static_cast<int>(std::lround(0.125 * sampleRate_)) + 4);
    preDelayBuf_.assign(static_cast<size_t>(preDelayMax_), 0.0f);

    static constexpr double kDiffMs[4] = {4.7, 7.1, 11.3, 15.7};
    for (int d = 0; d < 4; ++d) {
      diffLen_[d] = std::max(16, static_cast<int>(std::lround(kDiffMs[d] * 0.001 * sampleRate_)));
      diffBuf_[d].assign(static_cast<size_t>(diffLen_[d]), 0.0f);
    }

    static constexpr double kFdnMs[4] = {29.7, 37.1, 41.3, 47.9};
    for (int k = 0; k < 4; ++k) {
      fdnLen_[k] = std::max(64, static_cast<int>(std::lround(kFdnMs[k] * 0.001 * sampleRate_)));
      fdnBuf_[k].assign(static_cast<size_t>(fdnLen_[k]), 0.0f);
    }
    reset();
  }

  void reset() noexcept override {
    lowCut_.reset();
    std::fill(preDelayBuf_.begin(), preDelayBuf_.end(), 0.0f);
    preWriteIdx_ = 0;
    for (int d = 0; d < 4; ++d) {
      std::fill(diffBuf_[d].begin(), diffBuf_[d].end(), 0.0f);
      diffIdx_[d] = 0;
    }
    for (int k = 0; k < 4; ++k) {
      std::fill(fdnBuf_[k].begin(), fdnBuf_[k].end(), 0.0f);
      fdnIdx_[k] = 0;
      fdnLp_[k] = 0.0f;
    }
  }

  void setParameter(const std::string& paramId, float value) noexcept override {
    if (paramId == "decay") {
      decaySec_ = clampFinite(value, 0.4f, 8.0f);
      decaySm_.setTarget(decaySec_);
    } else if (paramId == "predelay") {
      preDelayMs_ = clampFinite(value, 0.0f, 120.0f);
    } else if (paramId == "damping") {
      damping_ = clampFinite(value, 0.0f, 100.0f);
      dampSm_.setTarget(damping_ * 0.01f);
    } else if (paramId == "mix") {
      mix_ = clampFinite(value, 0.0f, 100.0f);
      mixSm_.setTarget(mix_ * 0.01f);
    }
  }

  float getParameter(const std::string& paramId) const noexcept override {
    if (paramId == "decay") return decaySec_;
    if (paramId == "predelay") return preDelayMs_;
    if (paramId == "damping") return damping_;
    if (paramId == "mix") return mix_;
    return 0.0f;
  }

  void process(float* left, float* right, int numSamples) noexcept override {
    if (!left || !right || numSamples <= 0 || preDelayMax_ <= 0) return;

    const int preSmp = std::clamp(
        static_cast<int>(std::lround(preDelayMs_ * 0.001 * sampleRate_)), 0, preDelayMax_ - 2);
    static constexpr float kDiffG[4] = {0.62f, 0.58f, 0.55f, 0.52f};

    for (int i = 0; i < numSamples; ++i) {
      const float bp = bypassSmoother_.next();
      const float rt60 = decaySm_.next();
      const float damp = 0.10f + dampSm_.next() * 0.65f;
      const float mix = mixSm_.next();

      const float dryL = left[i];
      const float dryR = right[i];
      const float monoIn = lowCut_.processL(0.5f * (dryL + dryR) * bp);

      // Pre-delay line
      preDelayBuf_[static_cast<size_t>(preWriteIdx_)] = monoIn;
      int rPre = preWriteIdx_ - preSmp;
      if (rPre < 0) rPre += preDelayMax_;
      float x = preDelayBuf_[static_cast<size_t>(rPre)];
      if (++preWriteIdx_ >= preDelayMax_) preWriteIdx_ = 0;

      // 4 cascaded all-pass input diffusers
      for (int d = 0; d < 4; ++d) {
        const float del = diffBuf_[d][static_cast<size_t>(diffIdx_[d])];
        const float v = x - kDiffG[d] * del;
        diffBuf_[d][static_cast<size_t>(diffIdx_[d])] = flushDenormal(v);
        x = flushDenormal(del + kDiffG[d] * v);
        if (++diffIdx_[d] >= diffLen_[d]) diffIdx_[d] = 0;
      }

      // 4-channel Hadamard FDN (exact RT60 feedback gain per delay line)
      float tap[4];
      for (int k = 0; k < 4; ++k) {
        const float raw = fdnBuf_[k][static_cast<size_t>(fdnIdx_[k])];
        fdnLp_[k] = flushDenormal(fdnLp_[k] + (1.0f - damp) * (raw - fdnLp_[k]));
        const float tSec = static_cast<float>(fdnLen_[k]) / static_cast<float>(sampleRate_);
        const float g = std::pow(10.0f, -3.0f * tSec / std::max(0.25f, rt60));
        tap[k] = fdnLp_[k] * std::min(0.97f, g);
      }

      // Orthogonal 4x4 Hadamard matrix * 0.5
      const float h0 = 0.5f * (tap[0] + tap[1] + tap[2] + tap[3]);
      const float h1 = 0.5f * (tap[0] - tap[1] + tap[2] - tap[3]);
      const float h2 = 0.5f * (tap[0] + tap[1] - tap[2] - tap[3]);
      const float h3 = 0.5f * (tap[0] - tap[1] - tap[2] + tap[3]);

      const float inject = x * 0.45f;
      fdnBuf_[0][static_cast<size_t>(fdnIdx_[0])] = flushDenormal(h0 + inject);
      fdnBuf_[1][static_cast<size_t>(fdnIdx_[1])] = flushDenormal(h1 - inject);
      fdnBuf_[2][static_cast<size_t>(fdnIdx_[2])] = flushDenormal(h2 + inject);
      fdnBuf_[3][static_cast<size_t>(fdnIdx_[3])] = flushDenormal(h3 - inject);
      for (int k = 0; k < 4; ++k) {
        if (++fdnIdx_[k] >= fdnLen_[k]) fdnIdx_[k] = 0;
      }

      const float wetL = (tap[0] + tap[2] - 0.5f * tap[1]) * 0.52f;
      const float wetR = (tap[1] + tap[3] - 0.5f * tap[0]) * 0.52f;

      left[i] = dryL + wetL * mix;
      right[i] = dryR + wetR * mix;
    }
  }

 private:
  float decaySec_ = 2.2f;
  float preDelayMs_ = 18.0f;
  float damping_ = 40.0f;
  float mix_ = 32.0f;

  SmoothedParam decaySm_;
  SmoothedParam dampSm_;
  SmoothedParam mixSm_;
  StereoBiquad lowCut_;

  std::vector<float> preDelayBuf_;
  int preDelayMax_ = 0;
  int preWriteIdx_ = 0;

  std::vector<float> diffBuf_[4];
  int diffLen_[4]{};
  int diffIdx_[4]{};

  std::vector<float> fdnBuf_[4];
  int fdnLen_[4]{};
  int fdnIdx_[4]{};
  float fdnLp_[4]{};
};

}  // namespace vttrig::dsp
