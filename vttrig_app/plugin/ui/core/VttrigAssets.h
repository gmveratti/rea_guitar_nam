#pragma once

// VTTRIG Photorealistic Asset Cache & Palette (Section 5)
// Decodes embedded master PNGs once on the UI thread into a shared memory-bounded
// cache. Zero disk I/O in paint() and zero access from the audio thread.

#include <juce_gui_basics/juce_gui_basics.h>
#include <VttrigStudioAssets.h>

#include <string>

namespace t3k::ui::vttrig_ui {

namespace palette {
inline constexpr juce::uint32 kBg          = 0xff0c1012;  // #0C1012
inline constexpr juce::uint32 kSurface     = 0xff151b1d;  // #151B1D
inline constexpr juce::uint32 kSurfaceElev = 0xff1b2326;
inline constexpr juce::uint32 kBorder      = 0xff303a3d;  // #303A3D
inline constexpr juce::uint32 kIvory       = 0xfff1e9d8;  // #F1E9D8
inline constexpr juce::uint32 kSecondary   = 0xffa6b2b5;  // #A6B2B5
inline constexpr juce::uint32 kCopper      = 0xffc68455;  // #C68455
inline constexpr juce::uint32 kSelection   = 0xff51c5b5;  // #51C5B5 (petrol-teal)
inline constexpr juce::uint32 kLedAmber    = 0xffffb544;  // #FFB544
inline constexpr juce::uint32 kOverload    = 0xffef4444;  // #EF4444
}  // namespace palette

struct PedalAssetSpec {
  const juce::Image* chassis = nullptr;
  bool isWide = false;
  float aspectRatio = 0.75f;
  juce::Colour silkPrimary{palette::kIvory};
  juce::Colour silkAccent{palette::kCopper};
  const char* shortModel = "PEDAL";
  const char* subtitle = "VTTRIG DSP";
};

class VttrigAssetBank {
 public:
  VttrigAssetBank() {
    logo_ = decode(VttrigAssetsData::vttrig_logo_png, VttrigAssetsData::vttrig_logo_pngSize);
    studioBackdrop_ = decode(VttrigAssetsData::studio_backdrop_png, VttrigAssetsData::studio_backdrop_pngSize);
    ampHeadGraphite_ = decode(VttrigAssetsData::amp_head_graphite_png, VttrigAssetsData::amp_head_graphite_pngSize);
    cab4x12Graphite_ = decode(VttrigAssetsData::cab_4x12_graphite_png, VttrigAssetsData::cab_4x12_graphite_pngSize);
    pedalRodent_ = decode(VttrigAssetsData::pedal_rodent_matte_png, VttrigAssetsData::pedal_rodent_matte_pngSize);
    pedalDrive_ = decode(VttrigAssetsData::pedal_drive_pine_png, VttrigAssetsData::pedal_drive_pine_pngSize);
    pedalGate_ = decode(VttrigAssetsData::pedal_gate_aluminium_png, VttrigAssetsData::pedal_gate_aluminium_pngSize);
    pedalDelay_ = decode(VttrigAssetsData::pedal_delay_petrol_png, VttrigAssetsData::pedal_delay_petrol_pngSize);
    pedalKlon_ = decode(VttrigAssetsData::pedal_klon_brass_png, VttrigAssetsData::pedal_klon_brass_pngSize);
    pedalFuzz_ = decode(VttrigAssetsData::pedal_fuzz_crimson_png, VttrigAssetsData::pedal_fuzz_crimson_pngSize);
  }

  const juce::Image& logo() const noexcept { return logo_; }
  const juce::Image& studioBackdrop() const noexcept { return studioBackdrop_; }
  const juce::Image& ampHeadGraphite() const noexcept { return ampHeadGraphite_; }
  const juce::Image& cab4x12Graphite() const noexcept { return cab4x12Graphite_; }

  PedalAssetSpec specForPedal(const juce::String& pedalId) const noexcept {
    const juce::String id = pedalId.toUpperCase();
    const juce::Colour ivory(palette::kIvory);
    const juce::Colour darkInk(0xff14181a);
    const juce::Colour copper(palette::kCopper);
    const juce::Colour teal(palette::kSelection);

    if (id == "VTTDISTORTION") return {&pedalRodent_, false, 0.78f, ivory, copper, "RODENT", "LM308 DISTORTION"};
    if (id == "VTTDRIVE")      return {&pedalDrive_,  false, 0.75f, ivory, copper, "GREEN DRIVE", "808 OVERDRIVE"};
    if (id == "VTTGATE")       return {&pedalGate_,   false, 0.65f, darkInk, juce::Colour(0xff2c3a40), "NOISE GATE", "HYSTERESIS"};
    if (id == "VTTDELAY")      return {&pedalDelay_,  true,  1.26f, ivory, copper, "PETROL DELAY", "STEREO / TAPE"};
    if (id == "VTTKLON")       return {&pedalKlon_,   true,  1.28f, darkInk, juce::Colour(0xff5c351c), "GOLDEN OD", "GERMANIUM BLEND"};
    if (id == "VTTFUZZ")       return {&pedalFuzz_,   false, 0.80f, ivory, copper, "PI FUZZ", "4-STAGE BJT"};
    if (id == "VTTCOMP")       return {&pedalGate_,   false, 0.65f, darkInk, juce::Colour(0xff784523), "STUDIO COMP", "OPTICAL / FET"};
    if (id == "VTTSUSTAIN")    return {&pedalGate_,   false, 0.65f, darkInk, juce::Colour(0xff784523), "SUSTAINER", "PRESSURE 5"};
    if (id == "VTTBOOST")      return {&pedalDrive_,  false, 0.75f, ivory, copper, "CLEAN BOOST", "TRANSPARENT"};
    if (id == "VTTTREBLE")     return {&pedalRodent_, false, 0.78f, ivory, copper, "RANGE BOOST", "OC44 GERMANIUM"};
    if (id == "VTTBITCRUSH")   return {&pedalDelay_,  true,  1.26f, ivory, teal,   "LOFI BITE", "BIT / RATE"};
    if (id == "VTTEQ")         return {&pedalGate_,   false, 0.65f, darkInk, juce::Colour(0xff1e293b), "5-BAND EQ", "GRAPHIC TONE"};
    if (id == "VTTWAH")        return {&pedalRodent_, false, 0.78f, ivory, copper, "VTT WAH", "RESONANT SWEEP"};
    if (id == "VTTAUTOWAH")    return {&pedalFuzz_,   false, 0.80f, ivory, copper, "AUTO-WAH", "ENVELOPE SVF"};
    if (id == "VTTOCTAVER")    return {&pedalKlon_,   true,  1.28f, darkInk, juce::Colour(0xff5c351c), "OCTAVER", "ANALOG SUB/UP"};
    if (id == "VTTCHORUS")     return {&pedalDelay_,  true,  1.26f, ivory, teal,   "STEREO CHORUS", "ANALOG BBD"};
    if (id == "VTTFLANGER")    return {&pedalFuzz_,   false, 0.80f, ivory, teal,   "JET FLANGER", "MOD DELAY"};
    if (id == "VTTPHASER")     return {&pedalKlon_,   true,  1.28f, darkInk, juce::Colour(0xff7c2d12), "PHASE 90", "4-STAGE ALLPASS"};
    if (id == "VTTUNIVIBE")    return {&pedalDelay_,  true,  1.26f, ivory, copper, "OPTICAL VIBE", "ASYM CHORUS/VIB"};
    if (id == "VTTROTARY")     return {&pedalKlon_,   true,  1.28f, darkInk, juce::Colour(0xff5c351c), "ROTARY 122", "HORN + DRUM"};
    if (id == "VTTTREMOLO")    return {&pedalDrive_,  false, 0.75f, ivory, copper, "BIAS TREM", "AMP TREMOLO"};
    if (id == "VTTREVERB")     return {&pedalDelay_,  true,  1.26f, ivory, teal,   "CLOUD REVERB", "AMBIENT SPACE"};
    if (id == "VTTSPRING")     return {&pedalDelay_,  true,  1.26f, ivory, copper, "SPRING TANK", "DISPERSIVE DRIP"};
    if (id == "VTTPLATE")      return {&pedalGate_,   false, 0.65f, darkInk, juce::Colour(0xff334155), "STUDIO PLATE", "HADAMARD FDN"};
    return {&pedalRodent_, false, 0.78f, ivory, copper, "VTTRIG FX", "MODULAR DSP"};
  }

 private:
  static juce::Image decode(const void* data, int size) {
    return juce::ImageCache::getFromMemory(data, size);
  }

  juce::Image logo_;
  juce::Image studioBackdrop_;
  juce::Image ampHeadGraphite_;
  juce::Image cab4x12Graphite_;
  juce::Image pedalRodent_;
  juce::Image pedalDrive_;
  juce::Image pedalGate_;
  juce::Image pedalDelay_;
  juce::Image pedalKlon_;
  juce::Image pedalFuzz_;
};

}  // namespace t3k::ui::vttrig_ui
