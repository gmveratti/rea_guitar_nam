#pragma once

// VTTRIG Photorealistic Asset Cache & Palette (Section 5)
// Decodes embedded master PNGs once on the UI thread into a shared memory-bounded
// cache. Zero disk I/O in paint() and zero access from the audio thread.

#include <juce_gui_basics/juce_gui_basics.h>
#include <VttrigStudioAssets.h>

#include <array>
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
    const auto a = decode(VttrigAssetsData::shells_a_png, VttrigAssetsData::shells_a_pngSize);
    shells_[0] = a.getClippedImage(juce::Rectangle<int>(26, 6, 362, 546));  // VTTCOMP
    shells_[1] = a.getClippedImage(juce::Rectangle<int>(391, 6, 362, 546));  // VTTEQ
    shells_[2] = a.getClippedImage(juce::Rectangle<int>(752, 6, 362, 546));  // VTTBOOST
    shells_[3] = a.getClippedImage(juce::Rectangle<int>(26, 580, 362, 546));  // VTTWAH
    shells_[4] = a.getClippedImage(juce::Rectangle<int>(391, 580, 362, 546));  // VTTFLANGER
    shells_[5] = a.getClippedImage(juce::Rectangle<int>(752, 580, 362, 546));  // VTTTREBLE
    const auto b = decode(VttrigAssetsData::shells_b_png, VttrigAssetsData::shells_b_pngSize);
    shells_[6] = b.getClippedImage(juce::Rectangle<int>(17, 9, 361, 540));  // VTTSUSTAIN
    shells_[7] = b.getClippedImage(juce::Rectangle<int>(390, 9, 361, 540));  // VTTPLATE
    shells_[8] = b.getClippedImage(juce::Rectangle<int>(763, 9, 361, 540));  // VTTAUTOWAH
    shells_[9] = landscape(b.getClippedImage(juce::Rectangle<int>(17, 585, 361, 540)));  // VTTBITCRUSH
    shells_[10] = landscape(b.getClippedImage(juce::Rectangle<int>(390, 585, 361, 540)));  // VTTUNIVIBE
    shells_[11] = b.getClippedImage(juce::Rectangle<int>(763, 585, 361, 540));  // VTTTREMOLO
    const auto c = decode(VttrigAssetsData::shells_c_png, VttrigAssetsData::shells_c_pngSize);
    shells_[12] = c.getClippedImage(juce::Rectangle<int>(5, 24, 564, 340));  // VTTCHORUS
    shells_[13] = c.getClippedImage(juce::Rectangle<int>(571, 24, 564, 340));  // VTTROTARY
    shells_[14] = c.getClippedImage(juce::Rectangle<int>(5, 399, 564, 340));  // VTTPHASER
    shells_[15] = c.getClippedImage(juce::Rectangle<int>(571, 399, 564, 340));  // VTTOCTAVER
    shells_[16] = c.getClippedImage(juce::Rectangle<int>(5, 776, 564, 340));  // VTTSPRING
    shells_[17] = c.getClippedImage(juce::Rectangle<int>(571, 776, 564, 340));  // VTTREVERB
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
    if (id == "VTTCOMP")       return {&shells_[0], false, 0.69f, darkInk, juce::Colour(0xff392820), "STUDIO COMP", "OPTICAL / FET"};
    if (id == "VTTSUSTAIN")    return {&shells_[6], false, 0.69f, darkInk, juce::Colour(0xff392820), "SUSTAINER", "PRESSURE 5"};
    if (id == "VTTBOOST")      return {&shells_[2], false, 0.69f, ivory, juce::Colour(0xffffd1a1), "CLEAN BOOST", "TRANSPARENT"};
    if (id == "VTTTREBLE")     return {&shells_[5], false, 0.69f, ivory, juce::Colour(0xffffd1a1), "RANGE BOOST", "OC44 GERMANIUM"};
    if (id == "VTTBITCRUSH")   return {&shells_[9], true, 1.39f, ivory, teal, "LOFI BITE", "BIT / RATE"};
    if (id == "VTTEQ")         return {&shells_[1], false, 0.69f, darkInk, juce::Colour(0xff392820), "5-BAND EQ", "GRAPHIC TONE"};
    if (id == "VTTWAH")        return {&shells_[3], false, 0.69f, ivory, juce::Colour(0xffffd1a1), "VTT WAH", "RESONANT SWEEP"};
    if (id == "VTTAUTOWAH")    return {&shells_[8], false, 0.69f, ivory, teal, "AUTO-WAH", "ENVELOPE SVF"};
    if (id == "VTTOCTAVER")    return {&shells_[15], true, 1.39f, ivory, juce::Colour(0xffffd1a1), "OCTAVER", "ANALOG SUB/UP"};
    if (id == "VTTCHORUS")     return {&shells_[12], true, 1.39f, ivory, teal, "STEREO CHORUS", "ANALOG BBD"};
    if (id == "VTTFLANGER")    return {&shells_[4], false, 0.69f, ivory, teal, "JET FLANGER", "MOD DELAY"};
    if (id == "VTTPHASER")     return {&shells_[14], true, 1.39f, darkInk, juce::Colour(0xff392820), "PHASE 90", "4-STAGE ALLPASS"};
    if (id == "VTTUNIVIBE")    return {&shells_[10], true, 1.39f, ivory, juce::Colour(0xffffd1a1), "OPTICAL VIBE", "ASYM CHORUS/VIB"};
    if (id == "VTTROTARY")     return {&shells_[13], true, 1.39f, darkInk, juce::Colour(0xff392820), "ROTARY 122", "HORN + DRUM"};
    if (id == "VTTTREMOLO")    return {&shells_[11], false, 0.69f, ivory, juce::Colour(0xffffd1a1), "BIAS TREM", "AMP TREMOLO"};
    if (id == "VTTREVERB")     return {&shells_[17], true, 1.39f, ivory, teal, "CLOUD REVERB", "AMBIENT SPACE"};
    if (id == "VTTSPRING")     return {&shells_[16], true, 1.39f, darkInk, juce::Colour(0xff392820), "SPRING TANK", "DISPERSIVE DRIP"};
    if (id == "VTTPLATE")      return {&shells_[7], false, 0.69f, darkInk, juce::Colour(0xff392820), "STUDIO PLATE", "HADAMARD FDN"};
    return {&pedalRodent_, false, 0.78f, ivory, copper, "VTTRIG FX", "MODULAR DSP"};
  }

 private:
  static juce::Image landscape(const juce::Image& source) {
    if (!source.isValid()) return {};
    juce::Image dest(juce::Image::ARGB, source.getHeight(), source.getWidth(), true);
    juce::Graphics graphics(dest);
    graphics.drawImageTransformed(source, juce::AffineTransform(0.0f, -1.0f,
        static_cast<float>(dest.getWidth()), 1.0f, 0.0f, 0.0f));
    return dest;
  }

  static juce::Image decode(const void* data, int size) {
    return juce::ImageCache::getFromMemory(data, size);
  }

  std::array<juce::Image, 18> shells_;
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
