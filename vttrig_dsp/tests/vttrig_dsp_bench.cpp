#include <vttrig_dsp/pedal_factory.hpp>
#include <algorithm>

#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>

using namespace vttrig::dsp;

int main() {
  constexpr double kSampleRate = 48000.0;
  constexpr int kBlockSize = 128;
  constexpr int kIterations = 4000;  // ~10.67 seconds of audio per pedal
  constexpr double kBlockBudgetUs = (static_cast<double>(kBlockSize) / kSampleRate) * 1.0e6;  // 2666.67 us

  std::vector<float> L(kBlockSize), R(kBlockSize);
  for (int i = 0; i < kBlockSize; ++i) {
    L[i] = static_cast<float>(0.25 * std::sin(kTwoPi * 220.0 * i / kSampleRate));
    R[i] = static_cast<float>(0.25 * std::cos(kTwoPi * 220.0 * i / kSampleRate));
  }

  std::cout << "VTTRIG DSP CPU Benchmark (48 kHz, 128 samples/block, budget="
            << std::fixed << std::setprecision(2) << kBlockBudgetUs << " us)\n";
  std::cout << "-------------------------------------------------------------------\n";
  std::cout << std::left << std::setw(18) << "Pedal"
            << std::right << std::setw(14) << "Avg us/block"
            << std::setw(14) << "RT CPU %" << "\n";
  std::cout << "-------------------------------------------------------------------\n";

  double totalUs = 0.0;
  for (const auto& entry : pedalCatalog()) {
    auto pedal = createPedal(entry.type);
    pedal->prepare(kSampleRate, kBlockSize);

    const auto dryL = L, dryR = R;
    // Warmup
    for (int i = 0; i < 100; ++i) pedal->process(L.data(), R.data(), kBlockSize);

    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < kIterations; ++i) {
      std::copy(dryL.begin(), dryL.end(), L.begin());
      std::copy(dryR.begin(), dryR.end(), R.begin());
      pedal->process(L.data(), R.data(), kBlockSize);
    }
    L = dryL; R = dryR;
    const auto t1 = std::chrono::steady_clock::now();
    const double elapsedUs = std::chrono::duration<double, std::micro>(t1 - t0).count();
    const double avgUs = elapsedUs / kIterations;
    const double cpuPct = (avgUs / kBlockBudgetUs) * 100.0;
    totalUs += avgUs;

    std::cout << std::left << std::setw(18) << entry.id
              << std::right << std::setw(14) << std::setprecision(2) << avgUs
              << std::setw(13) << std::setprecision(3) << cpuPct << "%\n";
  }

  std::cout << "-------------------------------------------------------------------\n";
  std::cout << std::left << std::setw(18) << ("SUM OF " + std::to_string(pedalCatalog().size()))
            << std::right << std::setw(14) << std::setprecision(2) << totalUs
            << std::setw(13) << std::setprecision(3) << (totalUs / kBlockBudgetUs) * 100.0 << "%\n";
  return 0;
}
