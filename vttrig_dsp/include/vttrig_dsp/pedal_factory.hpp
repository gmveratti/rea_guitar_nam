#pragma once

#include "pedal_base.hpp"
#include "pedals/vtt_autowah.hpp"
#include "pedals/vtt_bitcrush.hpp"
#include "pedals/vtt_boost.hpp"
#include "pedals/vtt_chorus.hpp"
#include "pedals/vtt_compressor.hpp"
#include "pedals/vtt_delay.hpp"
#include "pedals/vtt_distortion.hpp"
#include "pedals/vtt_drive.hpp"
#include "pedals/vtt_eq.hpp"
#include "pedals/vtt_flanger.hpp"
#include "pedals/vtt_fuzz.hpp"
#include "pedals/vtt_gate.hpp"
#include "pedals/vtt_klon.hpp"
#include "pedals/vtt_octaver.hpp"
#include "pedals/vtt_phaser.hpp"
#include "pedals/vtt_plate.hpp"
#include "pedals/vtt_reverb.hpp"
#include "pedals/vtt_rotary.hpp"
#include "pedals/vtt_spring.hpp"
#include "pedals/vtt_sustain.hpp"
#include "pedals/vtt_treble_boost.hpp"
#include "pedals/vtt_tremolo.hpp"
#include "pedals/vtt_univibe.hpp"
#include "pedals/vtt_wah.hpp"

#include <memory>
#include <string>
#include <vector>

namespace vttrig::dsp {

struct PedalCatalogEntry {
  PedalType type;
  const char* id;
  const char* displayName;
  const char* category;
};

inline const std::vector<PedalCatalogEntry>& pedalCatalog() {
  static const std::vector<PedalCatalogEntry> kCatalog = {
      {PedalType::Gate, "VTTGATE", "VTT Gate", "Dynamics"},
      {PedalType::Compressor, "VTTCOMP", "VTT Comp", "Dynamics"},
      {PedalType::Sustain, "VTTSUSTAIN", "VTT Sustain", "Dynamics"},
      {PedalType::Boost, "VTTBOOST", "VTT Boost", "Drive"},
      {PedalType::TrebleBoost, "VTTTREBLE", "VTT Range Boost", "Drive"},
      {PedalType::Overdrive, "VTTDRIVE", "VTT Green Drive", "Drive"},
      {PedalType::Klon, "VTTKLON", "VTT Golden OD", "Drive"},
      {PedalType::Distortion, "VTTDISTORTION", "VTT Rodent Dist", "Drive"},
      {PedalType::Fuzz, "VTTFUZZ", "VTT Pi Fuzz", "Drive"},
      {PedalType::Bitcrush, "VTTBITCRUSH", "VTT LoFi Bite", "Drive"},
      {PedalType::Eq, "VTTEQ", "VTT EQ", "Tone"},
      {PedalType::Wah, "VTTWAH", "VTT Wah", "Tone"},
      {PedalType::AutoWah, "VTTAUTOWAH", "VTT Auto-Wah", "Tone"},
      {PedalType::Octaver, "VTTOCTAVER", "VTT Octaver", "Tone"},
      {PedalType::Chorus, "VTTCHORUS", "VTT Chorus", "Modulation"},
      {PedalType::Flanger, "VTTFLANGER", "VTT Flanger", "Modulation"},
      {PedalType::Phaser, "VTTPHASER", "VTT Phaser", "Modulation"},
      {PedalType::Univibe, "VTTUNIVIBE", "VTT Optical Vibe", "Modulation"},
      {PedalType::Rotary, "VTTROTARY", "VTT Rotary", "Modulation"},
      {PedalType::Tremolo, "VTTTREMOLO", "VTT Tremolo", "Modulation"},
      {PedalType::Delay, "VTTDELAY", "VTT Delay", "Time"},
      {PedalType::Reverb, "VTTREVERB", "VTT Reverb", "Time"},
      {PedalType::SpringReverb, "VTTSPRING", "VTT Spring", "Time"},
      {PedalType::PlateReverb, "VTTPLATE", "VTT Plate", "Time"},
  };
  return kCatalog;
}

inline std::unique_ptr<StereoPedal> createPedal(PedalType type) {
  switch (type) {
    case PedalType::Gate: return std::make_unique<VttGatePedal>();
    case PedalType::Compressor: return std::make_unique<VttCompressorPedal>();
    case PedalType::Sustain: return std::make_unique<VttSustainPedal>();
    case PedalType::Boost: return std::make_unique<VttBoostPedal>();
    case PedalType::TrebleBoost: return std::make_unique<VttTrebleBoostPedal>();
    case PedalType::Overdrive: return std::make_unique<VttDrivePedal>();
    case PedalType::Klon: return std::make_unique<VttKlonPedal>();
    case PedalType::Distortion: return std::make_unique<VttDistortionPedal>();
    case PedalType::Fuzz: return std::make_unique<VttFuzzPedal>();
    case PedalType::Bitcrush: return std::make_unique<VttBitcrushPedal>();
    case PedalType::Eq: return std::make_unique<VttEqPedal>();
    case PedalType::Wah: return std::make_unique<VttWahPedal>();
    case PedalType::AutoWah: return std::make_unique<VttAutoWahPedal>();
    case PedalType::Octaver: return std::make_unique<VttOctaverPedal>();
    case PedalType::Chorus: return std::make_unique<VttChorusPedal>();
    case PedalType::Flanger: return std::make_unique<VttFlangerPedal>();
    case PedalType::Phaser: return std::make_unique<VttPhaserPedal>();
    case PedalType::Univibe: return std::make_unique<VttUnivibePedal>();
    case PedalType::Rotary: return std::make_unique<VttRotaryPedal>();
    case PedalType::Tremolo: return std::make_unique<VttTremoloPedal>();
    case PedalType::Delay: return std::make_unique<VttDelayPedal>();
    case PedalType::Reverb: return std::make_unique<VttReverbPedal>();
    case PedalType::SpringReverb: return std::make_unique<VttSpringPedal>();
    case PedalType::PlateReverb: return std::make_unique<VttPlatePedal>();
  }
  return nullptr;
}

inline std::unique_ptr<StereoPedal> createPedalById(const std::string& id) {
  for (const auto& entry : pedalCatalog()) {
    if (id == entry.id) return createPedal(entry.type);
  }
  return nullptr;
}

}  // namespace vttrig::dsp
