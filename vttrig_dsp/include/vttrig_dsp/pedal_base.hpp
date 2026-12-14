#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace vttrig::dsp {

constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 6.28318530717958647692;

enum class PedalType {
  Gate,
  Compressor,
  Sustain,
  Overdrive,
  Klon,
  TrebleBoost,
  Distortion,
  Fuzz,
  Bitcrush,
  Boost,
  Eq,
  Wah,
  AutoWah,
  Octaver,
  Chorus,
  Flanger,
  Phaser,
  Univibe,
  Rotary,
  Tremolo,
  Delay,
  Reverb,
  SpringReverb,
  PlateReverb
};

struct ParamDescriptor {
  std::string id;
  std::string name;
  std::string unit;
  float minValue = 0.0f;
  float maxValue = 1.0f;
  float defaultValue = 0.0f;
  bool isChoice = false;
  std::vector<std::string> choices;
};

inline float flushDenormal(float x) noexcept {
  return (std::abs(x) < 1.0e-20f) ? 0.0f : x;
}

inline double flushDenormal(double x) noexcept {
  return (std::abs(x) < 1.0e-25) ? 0.0 : x;
}

inline float dbToGain(float db) noexcept {
  return std::pow(10.0f, db * 0.05f);
}

inline float clampFinite(float v, float lo, float hi) noexcept {
  if (!std::isfinite(v)) return lo;
  return std::clamp(v, lo, hi);
}

// Realtime-safe exact linear ramp (zero allocations, click-free, reaches exact target).
class LinearRamp {
 public:
  void prepare(double sampleRate, double rampMs = 10.0) noexcept {
    sampleRate_ = (sampleRate > 1000.0) ? sampleRate : 48000.0;
    rampSamples_ = std::max(1, static_cast<int>(std::llround((rampMs * 0.001) * sampleRate_)));
  }

  void reset(float value) noexcept {
    current_ = value;
    target_ = value;
    step_ = 0.0f;
    remaining_ = 0;
  }

  void setTarget(float value) noexcept {
    if (std::abs(value - target_) < 1.0e-7f) return;
    target_ = value;
    step_ = (target_ - current_) / static_cast<float>(rampSamples_);
    remaining_ = rampSamples_;
  }

  float getCurrent() const noexcept { return current_; }

  float next() noexcept {
    if (remaining_ > 0) {
      current_ += step_;
      --remaining_;
      if (remaining_ == 0) current_ = target_;
    }
    return current_;
  }

 private:
  double sampleRate_ = 48000.0;
  int rampSamples_ = 480;
  float current_ = 0.0f;
  float target_ = 0.0f;
  float step_ = 0.0f;
  int remaining_ = 0;
};

// Realtime-safe one-pole parameter smoother (zero allocations, click-free).
class SmoothedParam {
 public:
  void prepare(double sampleRate, double smoothingMs = 15.0) noexcept {
    sampleRate_ = (sampleRate > 1000.0) ? sampleRate : 48000.0;
    const double tauSamples = std::max(1.0, (smoothingMs * 0.001) * sampleRate_);
    coeff_ = static_cast<float>(1.0 - std::exp(-1.0 / tauSamples));
  }

  void reset(float value) noexcept {
    current_ = value;
    target_ = value;
  }

  void setTarget(float value) noexcept {
    target_ = value;
  }

  float getTarget() const noexcept { return target_; }
  float getCurrent() const noexcept { return current_; }

  float next() noexcept {
    current_ += coeff_ * (target_ - current_);
    if (std::abs(target_ - current_) < 1.0e-7f) current_ = target_;
    return current_;
  }

 private:
  double sampleRate_ = 48000.0;
  float coeff_ = 0.01f;
  float current_ = 0.0f;
  float target_ = 0.0f;
};

// Simple 2-pole RBJ biquad filter (stereo, RT-safe).
class StereoBiquad {
 public:
  void reset() noexcept {
    z1L_ = z2L_ = z1R_ = z2R_ = 0.0f;
  }

  void setLowPass(double sr, double freq, double q = 0.70710678) noexcept {
    const double w0 = kTwoPi * std::clamp(freq, 20.0, sr * 0.45) / sr;
    const double cosw = std::cos(w0);
    const double alpha = std::sin(w0) / (2.0 * std::max(0.1, q));
    const double a0 = 1.0 + alpha;
    b0_ = static_cast<float>(((1.0 - cosw) * 0.5) / a0);
    b1_ = static_cast<float>((1.0 - cosw) / a0);
    b2_ = b0_;
    a1_ = static_cast<float>((-2.0 * cosw) / a0);
    a2_ = static_cast<float>((1.0 - alpha) / a0);
  }

  void setHighPass(double sr, double freq, double q = 0.70710678) noexcept {
    const double w0 = kTwoPi * std::clamp(freq, 20.0, sr * 0.45) / sr;
    const double cosw = std::cos(w0);
    const double alpha = std::sin(w0) / (2.0 * std::max(0.1, q));
    const double a0 = 1.0 + alpha;
    b0_ = static_cast<float>(((1.0 + cosw) * 0.5) / a0);
    b1_ = static_cast<float>((-(1.0 + cosw)) / a0);
    b2_ = b0_;
    a1_ = static_cast<float>((-2.0 * cosw) / a0);
    a2_ = static_cast<float>((1.0 - alpha) / a0);
  }

  void setPeaking(double sr, double freq, double q, double gainDb) noexcept {
    const double A = std::pow(10.0, gainDb / 40.0);
    const double w0 = kTwoPi * std::clamp(freq, 20.0, sr * 0.45) / sr;
    const double cosw = std::cos(w0);
    const double alpha = std::sin(w0) / (2.0 * std::max(0.1, q));
    const double a0 = 1.0 + alpha / A;
    b0_ = static_cast<float>((1.0 + alpha * A) / a0);
    b1_ = static_cast<float>((-2.0 * cosw) / a0);
    b2_ = static_cast<float>((1.0 - alpha * A) / a0);
    a1_ = static_cast<float>((-2.0 * cosw) / a0);
    a2_ = static_cast<float>((1.0 - alpha / A) / a0);
  }

  void setLowShelf(double sr, double freq, double gainDb) noexcept {
    const double A = std::pow(10.0, gainDb / 40.0);
    const double w0 = kTwoPi * std::clamp(freq, 20.0, sr * 0.45) / sr;
    const double cosw = std::cos(w0);
    const double sinw = std::sin(w0);
    const double alpha = sinw * 0.5 * std::sqrt(2.0);
    const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;
    const double a0 = (A + 1.0) + (A - 1.0) * cosw + twoSqrtAAlpha;
    b0_ = static_cast<float>((A * ((A + 1.0) - (A - 1.0) * cosw + twoSqrtAAlpha)) / a0);
    b1_ = static_cast<float>((2.0 * A * ((A - 1.0) - (A + 1.0) * cosw)) / a0);
    b2_ = static_cast<float>((A * ((A + 1.0) - (A - 1.0) * cosw - twoSqrtAAlpha)) / a0);
    a1_ = static_cast<float>((-2.0 * ((A - 1.0) + (A + 1.0) * cosw)) / a0);
    a2_ = static_cast<float>(((A + 1.0) + (A - 1.0) * cosw - twoSqrtAAlpha) / a0);
  }

  void setHighShelf(double sr, double freq, double gainDb) noexcept {
    const double A = std::pow(10.0, gainDb / 40.0);
    const double w0 = kTwoPi * std::clamp(freq, 20.0, sr * 0.45) / sr;
    const double cosw = std::cos(w0);
    const double sinw = std::sin(w0);
    const double alpha = sinw * 0.5 * std::sqrt(2.0);
    const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;
    const double a0 = (A + 1.0) - (A - 1.0) * cosw + twoSqrtAAlpha;
    b0_ = static_cast<float>((A * ((A + 1.0) + (A - 1.0) * cosw + twoSqrtAAlpha)) / a0);
    b1_ = static_cast<float>((-2.0 * A * ((A - 1.0) + (A + 1.0) * cosw)) / a0);
    b2_ = static_cast<float>((A * ((A + 1.0) + (A - 1.0) * cosw - twoSqrtAAlpha)) / a0);
    a1_ = static_cast<float>((2.0 * ((A - 1.0) - (A + 1.0) * cosw)) / a0);
    a2_ = static_cast<float>(((A + 1.0) - (A - 1.0) * cosw - twoSqrtAAlpha) / a0);
  }

  inline float processL(float x) noexcept {
    const float y = b0_ * x + z1L_;
    z1L_ = flushDenormal(b1_ * x - a1_ * y + z2L_);
    z2L_ = flushDenormal(b2_ * x - a2_ * y);
    return y;
  }

  inline float processR(float x) noexcept {
    const float y = b0_ * x + z1R_;
    z1R_ = flushDenormal(b1_ * x - a1_ * y + z2R_);
    z2R_ = flushDenormal(b2_ * x - a2_ * y);
    return y;
  }

 private:
  float b0_ = 1.0f, b1_ = 0.0f, b2_ = 0.0f, a1_ = 0.0f, a2_ = 0.0f;
  float z1L_ = 0.0f, z2L_ = 0.0f;
  float z1R_ = 0.0f, z2R_ = 0.0f;
};

// Base interface for all VTTRIG modular DSP pedals.
// Contract: prepare() runs off the audio thread; process() is strictly RT-safe.
class StereoPedal {
 public:
  virtual ~StereoPedal() = default;

  virtual PedalType type() const noexcept = 0;
  virtual const char* id() const noexcept = 0;
  virtual const char* displayName() const noexcept = 0;
  virtual const char* category() const noexcept = 0;
  virtual const std::vector<ParamDescriptor>& paramDescriptors() const = 0;

  virtual void prepare(double sampleRate, int maxBlockSize) {
    sampleRate_ = (sampleRate > 1000.0) ? sampleRate : 48000.0;
    maxBlockSize_ = std::max(1, maxBlockSize);
    bypassSmoother_.prepare(sampleRate_, 12.0);
    bypassSmoother_.reset(bypassed_ ? 0.0f : 1.0f);
  }

  virtual void reset() noexcept = 0;
  virtual void setParameter(const std::string& paramId, float value) noexcept = 0;
  virtual float getParameter(const std::string& paramId) const noexcept = 0;

  virtual void setBypassed(bool bypassed) noexcept {
    bypassed_ = bypassed;
    bypassSmoother_.setTarget(bypassed_ ? 0.0f : 1.0f);
  }

  virtual bool isBypassed() const noexcept { return bypassed_; }
  virtual bool supportsTrails() const noexcept { return false; }

  // Process stereo in-place. For mono signals, pass left == right or valid L/R.
  virtual void process(float* left, float* right, int numSamples) noexcept = 0;

 protected:
  double sampleRate_ = 48000.0;
  int maxBlockSize_ = 512;
  bool bypassed_ = false;
  LinearRamp bypassSmoother_;
};

}  // namespace vttrig::dsp
