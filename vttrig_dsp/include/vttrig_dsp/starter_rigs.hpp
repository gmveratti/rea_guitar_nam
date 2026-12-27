#pragma once
#include <utility>
#include <vector>

namespace vttrig::dsp {
struct PedalSpec {
  const char* id;
  std::vector<std::pair<const char*, float>> params;
};
struct StarterRig {
  std::vector<PedalSpec> pre, post;
};

inline StarterRig starterRig(int rigId) {
  std::vector<PedalSpec> prePedals, postPedals;
  if (rigId == 1) {
    prePedals = {{"VTTCOMP", {{"compress", 45.0f}}},
                 {"VTTDRIVE", {{"drive", 42.0f}, {"tone", 58.0f}, {"level", 0.0f}}}};
    postPedals = {{"VTTSPRING", {{"dwell", 55.0f}, {"decay", 62.0f}, {"mix", 32.0f}}}};
  } else if (rigId == 2) {
    prePedals = {{"VTTGATE", {{"threshold", -52.0f}}},
                 {"VTTKLON", {{"gain", 48.0f}, {"treble", 55.0f}, {"level", 0.0f}}}};
    postPedals = {{"VTTDELAY", {{"time", 340.0f}, {"feedback", 28.0f}, {"mix", 22.0f}}},
                  {"VTTPLATE", {{"decay", 1.9f}, {"mix", 24.0f}}}};
  } else if (rigId == 3) {
    prePedals = {{"VTTGATE", {{"threshold", -50.0f}}},
                 {"VTTTREBLE", {{"boost", 14.0f}, {"range", 72.0f}, {"level", 0.0f}}}};
    postPedals = {{"VTTCHORUS", {{"mix", 28.0f}}},
                  {"VTTDELAY", {{"time", 420.0f}, {"feedback", 34.0f}, {"mix", 28.0f}}},
                  {"VTTPLATE", {{"decay", 2.4f}, {"mix", 30.0f}}}};
  } else if (rigId == 4) {
    prePedals = {{"VTTCOMP", {{"compress", 60.0f}}},
                 {"VTTAUTOWAH", {{"sensitivity", 72.0f}, {"resonance", 62.0f}, {"range", 74.0f}}},
                 {"VTTEQ", {}}};
    postPedals = {{"VTTSPRING", {{"dwell", 45.0f}, {"mix", 22.0f}}}};
  } else if (rigId == 5) {
    prePedals = {{"VTTCOMP", {{"compress", 55.0f}}},
                 {"VTTUNIVIBE", {{"speed", 1.4f}, {"intensity", 72.0f}}}};
    postPedals = {{"VTTCHORUS", {{"mix", 42.0f}}},
                  {"VTTDELAY", {{"time", 480.0f}, {"feedback", 45.0f}, {"mix", 35.0f}}},
                  {"VTTPLATE", {{"decay", 4.2f}, {"mix", 45.0f}}}};
  }

  return {std::move(prePedals), std::move(postPedals)};
}
}  // namespace vttrig::dsp
