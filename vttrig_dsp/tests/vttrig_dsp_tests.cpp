#include <vttrig_dsp/starter_rigs.hpp>
#include <vttrig_dsp/pedal_factory.hpp>

#include <cmath>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

using namespace vttrig::dsp;

namespace {

void require(bool cond, const std::string& msg) {
  if (!cond) {
    throw std::runtime_error("TEST FAILED: " + msg);
  }
}

bool allFinite(const std::vector<float>& buf) {
  for (float v : buf) {
    if (!std::isfinite(v)) return false;
  }
  return true;
}

float rms(const std::vector<float>& buf) {
  double sum = 0.0;
  for (float v : buf) sum += static_cast<double>(v) * static_cast<double>(v);
  return static_cast<float>(std::sqrt(sum / std::max<size_t>(1, buf.size())));
}

float maxAbsDiff(const std::vector<float>& a, const std::vector<float>& b) {
  float m = 0.0f;
  for (size_t i = 0; i < a.size(); ++i) m = std::max(m, std::abs(a[i] - b[i]));
  return m;
}

void testStarterRigs() {
  int controls = 0;
  for (int id = 1; id <= 5; ++id) {
    auto rig = starterRig(id);
    require(!rig.pre.empty() && !rig.post.empty(), "Incomplete factory rig " + std::to_string(id));
    for (const auto* group : {&rig.pre, &rig.post}) {
      for (const auto& spec : *group) {
        auto pedal = createPedalById(spec.id);
        require(pedal != nullptr, spec.id);
        pedal->prepare(48000, 128);
        for (const auto& [key, value] : spec.params) {
          bool found = false;
          for (const auto& d : pedal->paramDescriptors())
            if (d.id == key) found = true;
          const auto label = std::string(spec.id) + "." + key;
          require(found, "Unknown control " + label);
          pedal->setParameter(key, value);
          require(std::abs(pedal->getParameter(key) - value) < 1e-4f, "Invalid value " + label);
          ++controls;
        }
      }
    }
  }
  std::cout << "[PASS] Factory rig controls: " << controls << '\n';
}

void testAllPedalsStabilityAndRates() {
  const std::vector<double> rates = {44100.0, 48000.0, 96000.0};
  const std::vector<int> blockSizes = {64, 128, 256};

  std::mt19937 rng(42);
  std::uniform_real_distribution<float> noise(-0.5f, 0.5f);

  for (const auto& entry : pedalCatalog()) {
    for (double sr : rates) {
      for (int bs : blockSizes) {
        auto pedal = createPedalById(entry.id);
        require(pedal != nullptr, std::string("createPedalById failed for ") + entry.id);
        pedal->prepare(sr, bs);

        // 1) Impulse + Sine + Noise + Extreme input
        std::vector<float> L(bs, 0.0f), R(bs, 0.0f);
        L[0] = 1.0f;
        R[0] = 1.0f;
        pedal->process(L.data(), R.data(), bs);
        require(allFinite(L) && allFinite(R), std::string(entry.id) + " non-finite on impulse");

        for (int b = 0; b < 20; ++b) {
          for (int i = 0; i < bs; ++i) {
            const double t = (b * bs + i) / sr;
            L[i] = static_cast<float>(0.35 * std::sin(kTwoPi * 220.0 * t)) + 0.05f * noise(rng);
            R[i] = static_cast<float>(0.35 * std::sin(kTwoPi * 220.0 * t + 0.2)) + 0.05f * noise(rng);
          }
          pedal->process(L.data(), R.data(), bs);
          require(allFinite(L) && allFinite(R), std::string(entry.id) + " non-finite on sine+noise");
        }

        // 2) Parameter sweep across full min..max range during live audio
        for (const auto& desc : pedal->paramDescriptors()) {
          pedal->setParameter(desc.id, desc.minValue);
          pedal->process(L.data(), R.data(), bs);
          require(allFinite(L) && allFinite(R), std::string(entry.id) + " non-finite at min " + desc.id);

          pedal->setParameter(desc.id, desc.maxValue);
          pedal->process(L.data(), R.data(), bs);
          require(allFinite(L) && allFinite(R), std::string(entry.id) + " non-finite at max " + desc.id);

          pedal->setParameter(desc.id, desc.defaultValue);
        }

        // 3) Bypass passthrough verification (after bypass smoother settles)
        pedal->setBypassed(true);
        for (int b = 0; b < 40; ++b) {
          std::fill(L.begin(), L.end(), 0.0f);
          std::fill(R.begin(), R.end(), 0.0f);
          pedal->process(L.data(), R.data(), bs);
        }
        std::vector<float> refL(bs), refR(bs);
        for (int i = 0; i < bs; ++i) {
          refL[i] = L[i] = static_cast<float>(0.3 * std::sin(kTwoPi * 440.0 * i / sr));
          refR[i] = R[i] = static_cast<float>(0.3 * std::cos(kTwoPi * 440.0 * i / sr));
        }
        pedal->process(L.data(), R.data(), bs);
        if (!pedal->supportsTrails()) {
          const float diff = std::max(maxAbsDiff(L, refL), maxAbsDiff(R, refR));
          require(diff < 1e-4f, std::string(entry.id) + " bypass not transparent, diff=" + std::to_string(diff));
        }
      }
    }
    std::cout << "[PASS] " << entry.id << " (44.1/48/96 kHz, 64/128/256 blocks, param sweep, bypass)\n";
  }
}

void testAudibleEffectProcessing() {
  const double sr = 48000.0;
  const int n = 4096;
  std::vector<float> dryL(n), dryR(n);
  for (int i = 0; i < n; ++i) {
    dryL[i] = static_cast<float>(0.25 * std::sin(kTwoPi * 330.0 * i / sr));
    dryR[i] = dryL[i];
  }

  for (const auto& entry : pedalCatalog()) {
    auto pedal = createPedalById(entry.id);
    pedal->prepare(sr, 128);
    if (entry.type == PedalType::Eq) {
      pedal->setParameter("band3", 9.0f);
    } else if (entry.type == PedalType::Gate) {
      // Set threshold above the -12 dB test sine so the gate actively attenuates it
      pedal->setParameter("threshold", -6.0f);
      pedal->setParameter("hold", 0.0f);
      pedal->setParameter("release", 15.0f);
    }
    std::vector<float> L = dryL, R = dryR;
    for (int off = 0; off < n; off += 128) {
      pedal->process(L.data() + off, R.data() + off, 128);
    }
    const float diff = maxAbsDiff(L, dryL);
    require(diff > 1e-3f, std::string(entry.id) + " had no measurable audio effect!");
  }
  std::cout << "[PASS] All " << pedalCatalog().size() << " pedals produce measurable DSP transformation\n";
}

void testDelayAndReverbTrailsOnBypass() {
  const double sr = 48000.0;
  const int bs = 128;

  for (PedalType pt : {PedalType::Delay, PedalType::Reverb, PedalType::SpringReverb, PedalType::PlateReverb}) {
    auto pedal = createPedal(pt);
    require(pedal->supportsTrails(), std::string(pedal->id()) + " must report supportsTrails() == true");
    pedal->prepare(sr, bs);
    if (pt == PedalType::Delay) {
      pedal->setParameter("time", 80.0f);
      pedal->setParameter("feedback", 70.0f);
      pedal->setParameter("mix", 50.0f);
    } else if (pt == PedalType::SpringReverb) {
      pedal->setParameter("dwell", 75.0f);
      pedal->setParameter("decay", 80.0f);
      pedal->setParameter("mix", 50.0f);
    } else {
      pedal->setParameter("decay", 4.0f);
      pedal->setParameter("mix", 50.0f);
    }

    // Feed burst for 50 ms
    std::vector<float> L(bs), R(bs);
    for (int b = 0; b < 20; ++b) {
      for (int i = 0; i < bs; ++i) {
        L[i] = R[i] = static_cast<float>(0.6 * std::sin(kTwoPi * 440.0 * (b * bs + i) / sr));
      }
      pedal->process(L.data(), R.data(), bs);
    }

    // Bypass and feed silence: trails MUST continue ringing!
    pedal->setBypassed(true);
    float tailEnergy = 0.0f;
    for (int b = 0; b < 60; ++b) {
      std::fill(L.begin(), L.end(), 0.0f);
      std::fill(R.begin(), R.end(), 0.0f);
      pedal->process(L.data(), R.data(), bs);
      tailEnergy = std::max(tailEnergy, rms(L));
    }
    require(tailEnergy > 0.005f, std::string(pedal->id()) + " lost trails on bypass!");

    // Let trails decay to near-silence (up to 10 s), then verify dry passthrough without new wet send
    for (int b = 0; b < 3600; ++b) {
      std::fill(L.begin(), L.end(), 0.0f);
      std::fill(R.begin(), R.end(), 0.0f);
      pedal->process(L.data(), R.data(), bs);
    }
    float dryMaxDiff = 0.0f;
    for (int b = 0; b < 16; ++b) {
      std::vector<float> refL(bs);
      for (int i = 0; i < bs; ++i) {
        L[i] = R[i] = refL[i] = static_cast<float>(0.4 * std::sin(kTwoPi * 330.0 * (b * bs + i) / sr));
      }
      pedal->process(L.data(), R.data(), bs);
      for (int i = 0; i < bs; ++i) dryMaxDiff = std::max(dryMaxDiff, std::abs(L[i] - refL[i]));
    }
    require(dryMaxDiff < 0.01f, std::string(pedal->id()) + " leaked new wet send while bypassed, diff=" + std::to_string(dryMaxDiff));

    // Re-enable without spike (output stays finite and bounded)
    pedal->setBypassed(false);
    float reactivatePeak = 0.0f;
    for (int b = 0; b < 10; ++b) {
      for (int i = 0; i < bs; ++i) L[i] = R[i] = static_cast<float>(0.3 * std::sin(kTwoPi * 440.0 * i / sr));
      pedal->process(L.data(), R.data(), bs);
      require(allFinite(L) && allFinite(R), std::string(pedal->id()) + " NaN on reactivate");
      for (float s : L) reactivatePeak = std::max(reactivatePeak, std::abs(s));
    }
    require(reactivatePeak < 1.5f, std::string(pedal->id()) + " spiked on reactivate: " + std::to_string(reactivatePeak));

    std::cout << "[PASS] " << pedal->id() << " trails on bypass + dry isolation + clean reactivate (tail RMS=" << tailEnergy << ")\n";
  }
}

void testLongDurationStress() {
  // 60 seconds of continuous audio at 48 kHz across all catalog pedals in series!
  const double sr = 48000.0;
  const int bs = 128;
  const int blocks = static_cast<int>((60.0 * sr) / bs);

  std::vector<std::unique_ptr<StereoPedal>> chain;
  for (const auto& entry : pedalCatalog()) {
    auto p = createPedal(entry.type);
    p->prepare(sr, bs);
    chain.push_back(std::move(p));
  }

  std::vector<float> L(bs), R(bs);
  for (int b = 0; b < blocks; ++b) {
    for (int i = 0; i < bs; ++i) {
      const double t = (b * bs + i) / sr;
      L[i] = static_cast<float>(0.2 * std::sin(kTwoPi * 196.0 * t));
      R[i] = static_cast<float>(0.2 * std::sin(kTwoPi * 246.94 * t));
    }
    for (auto& p : chain) {
      p->process(L.data(), R.data(), bs);
    }
    require(allFinite(L) && allFinite(R), "Long stress test produced NaN/Inf at block " + std::to_string(b));
  }
  std::cout << "[PASS] 60-second full " << chain.size() << "-pedal serial chain stress test (0 NaN/Inf)\n";
}

}  // namespace

int main() {
  try {
    testStarterRigs();
    testAllPedalsStabilityAndRates();
    testAudibleEffectProcessing();
    testDelayAndReverbTrailsOnBypass();
    testLongDurationStress();
    std::cout << "ALL VTTRIG DSP TESTS PASSED!\n";
    return 0;
  } catch (const std::exception& e) {
    std::cerr << e.what() << "\n";
    return 1;
  }
}
