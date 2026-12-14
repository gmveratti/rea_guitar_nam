#pragma once

// VTTRIG Physical Guitar Gear Artwork Renderer (Phase III)
// Renders distinct physical proportions and family-specific construction details:
//  - Amp Heads (~2.35:1): Marshall JCM800/Plexi (gold brushed faceplate + piping),
//    Mesa Dual Rectifier (industrial diamond-plate), Peavey 5150 (striped grille),
//    Orange Rockerverb (vibrant orange tolex + cream frame), Hiwatt DR103 (crisp
//    British panel), Soldano/Friedman/Diezel/Generic Head.
//  - Combos (~1.42:1): Fender Twin/Deluxe/Bassman (blackface/tweed + silver sparkle
//    grille + twin cones), Vox AC30 (diamond brown/gold cloth + top panel),
//    Roland JC120 (twin silver-cap speakers + brushed silver strip).
//  - Cabinets (~1.08:1): 4x12, 2x12, 1x12 with realistic speaker cones, corner
//    protectors, side handles and woven cloth.
//  - Stompboxes (~0.68:1): Individual metallic enclosures per pedal, side 1/4" jacks,
//    screws, LED jewel and 3D metallic footswitch.

#include <juce_gui_basics/juce_gui_basics.h>
#include <vttrig_dsp/gear_catalog.hpp>
#include "model/ChainState.h"

namespace t3k::ui::vttrig_art {

inline juce::Colour parseHex(const std::string& hex, juce::Colour fallback = juce::Colour(0xff1e242e)) {
  if (hex.size() == 7 && hex[0] == '#') {
    const auto rgb = static_cast<juce::uint32>(std::strtoul(hex.c_str() + 1, nullptr, 16));
    return juce::Colour(0xff000000u | rgb);
  }
  return fallback;
}

// Physical aspect ratio (width / height) for each chassis type
inline float aspectRatioFor(vttrig::gear::ChassisType chassis) noexcept {
  switch (chassis) {
    case vttrig::gear::ChassisType::Head: return 2.30f;
    case vttrig::gear::ChassisType::Combo: return 1.42f;
    case vttrig::gear::ChassisType::Cabinet: return 1.08f;
    case vttrig::gear::ChassisType::Stompbox: return 0.68f;
  }
  return 1.5f;
}

// Fit a physical chassis rectangle inside `container` preserving authentic proportions.
inline juce::Rectangle<float> fitPhysicalRect(juce::Rectangle<float> container,
                                              vttrig::gear::ChassisType chassis) noexcept {
  const float aspect = aspectRatioFor(chassis);
  float w = container.getWidth();
  float h = w / aspect;
  if (h > container.getHeight()) {
    h = container.getHeight();
    w = h * aspect;
  }
  return container.withSizeKeepingCentre(w, h);
}

inline vttrig::gear::GearClassification classifyChainItem(const ChainItem& item) {
  if (item.tone.isPedal()) {
    vttrig::gear::GearClassification c;
    c.brand = "VTTRIG";
    c.displayName = item.tone.title.toStdString();
    c.category = vttrig::gear::GearCategory::Pedal;
    c.equipmentType = vttrig::gear::EquipmentType::PedalCapture;
    c.confidence = 1.0f;
    c.visualStyle.chassisType = vttrig::gear::ChassisType::Stompbox;
    c.visualStyle.faceplateHex = "#111418";
    c.visualStyle.labelHex = "#F8FAFC";
    c.visualStyle.accentHex = "#F59E0B";
    c.visualStyle.badgeText = "PEDAL";

    const juce::String pid = item.tone.pedalTypeId.toUpperCase();
    if (pid == "VTTDRIVE")            { c.visualStyle.tolexHex = "#15803D"; c.visualStyle.accentHex = "#4ADE80"; c.visualStyle.badgeText = "OVERDRIVE"; }
    else if (pid == "VTTKLON")        { c.visualStyle.tolexHex = "#CA8A04"; c.visualStyle.accentHex = "#FEF08A"; c.visualStyle.badgeText = "GOLDEN OD"; }
    else if (pid == "VTTTREBLE")      { c.visualStyle.tolexHex = "#44403C"; c.visualStyle.accentHex = "#F59E0B"; c.visualStyle.badgeText = "TREBLE BOOST"; }
    else if (pid == "VTTDISTORTION")  { c.visualStyle.tolexHex = "#1E222A"; c.visualStyle.accentHex = "#F87171"; c.visualStyle.badgeText = "DISTORTION"; }
    else if (pid == "VTTFUZZ")        { c.visualStyle.tolexHex = "#881337"; c.visualStyle.accentHex = "#FDA4AF"; c.visualStyle.badgeText = "PI FUZZ"; }
    else if (pid == "VTTBITCRUSH")    { c.visualStyle.tolexHex = "#0F766E"; c.visualStyle.accentHex = "#5EEAD4"; c.visualStyle.badgeText = "LOFI BITE"; }
    else if (pid == "VTTBOOST")       { c.visualStyle.tolexHex = "#B45309"; c.visualStyle.accentHex = "#FDE68A"; c.visualStyle.badgeText = "BOOST"; }
    else if (pid == "VTTGATE")        { c.visualStyle.tolexHex = "#334155"; c.visualStyle.accentHex = "#38BDF8"; c.visualStyle.badgeText = "GATE"; }
    else if (pid == "VTTCOMP")        { c.visualStyle.tolexHex = "#A16207"; c.visualStyle.accentHex = "#FEF08A"; c.visualStyle.badgeText = "COMP"; }
    else if (pid == "VTTSUSTAIN")     { c.visualStyle.tolexHex = "#9A3412"; c.visualStyle.accentHex = "#FDBA74"; c.visualStyle.badgeText = "SUSTAIN"; }
    else if (pid == "VTTEQ")          { c.visualStyle.tolexHex = "#374151"; c.visualStyle.accentHex = "#E2E8F0"; c.visualStyle.badgeText = "5-BAND EQ"; }
    else if (pid == "VTTWAH")         { c.visualStyle.tolexHex = "#57534E"; c.visualStyle.accentHex = "#F59E0B"; c.visualStyle.badgeText = "WAH"; }
    else if (pid == "VTTAUTOWAH")     { c.visualStyle.tolexHex = "#9333EA"; c.visualStyle.accentHex = "#FDE047"; c.visualStyle.badgeText = "AUTO-WAH"; }
    else if (pid == "VTTOCTAVER")     { c.visualStyle.tolexHex = "#78350F"; c.visualStyle.accentHex = "#FCD34D"; c.visualStyle.badgeText = "OCTAVER"; }
    else if (pid == "VTTCHORUS")      { c.visualStyle.tolexHex = "#1D4ED8"; c.visualStyle.accentHex = "#93C5FD"; c.visualStyle.badgeText = "CHORUS"; }
    else if (pid == "VTTFLANGER")     { c.visualStyle.tolexHex = "#6B21A8"; c.visualStyle.accentHex = "#E879F9"; c.visualStyle.badgeText = "FLANGER"; }
    else if (pid == "VTTPHASER")      { c.visualStyle.tolexHex = "#C2410C"; c.visualStyle.accentHex = "#FDBA74"; c.visualStyle.badgeText = "PHASER"; }
    else if (pid == "VTTUNIVIBE")     { c.visualStyle.tolexHex = "#1E1B4B"; c.visualStyle.accentHex = "#A5B4FC"; c.visualStyle.badgeText = "UNI-VIBE"; }
    else if (pid == "VTTROTARY")      { c.visualStyle.tolexHex = "#7C2D12"; c.visualStyle.accentHex = "#FDBA74"; c.visualStyle.badgeText = "ROTARY"; }
    else if (pid == "VTTTREMOLO")     { c.visualStyle.tolexHex = "#3F6212"; c.visualStyle.accentHex = "#BEF264"; c.visualStyle.badgeText = "TREMOLO"; }
    else if (pid == "VTTDELAY")       { c.visualStyle.tolexHex = "#0E7490"; c.visualStyle.accentHex = "#67E8F9"; c.visualStyle.badgeText = "DELAY"; }
    else if (pid == "VTTREVERB")      { c.visualStyle.tolexHex = "#4C1D95"; c.visualStyle.accentHex = "#C4B5FD"; c.visualStyle.badgeText = "REVERB"; }
    else if (pid == "VTTSPRING")      { c.visualStyle.tolexHex = "#0369A1"; c.visualStyle.accentHex = "#7DD3FC"; c.visualStyle.badgeText = "SPRING"; }
    else if (pid == "VTTPLATE")       { c.visualStyle.tolexHex = "#334155"; c.visualStyle.accentHex = "#F1F5F9"; c.visualStyle.badgeText = "PLATE"; }
    else                              { c.visualStyle.tolexHex = "#1E293B"; }
    return c;
  }

  vttrig::gear::GearHints hints;
  hints.toneGear = item.tone.gear.toStdString();
  hints.toneTitle = item.tone.title.toStdString();
  hints.fileName = item.tone.title.toStdString();
  if (!item.tone.isNam()) {
    hints.fileName += ".wav";
  }
  return vttrig::gear::classifyGear(hints);
}

inline void drawCornerProtectors(juce::Graphics& g, juce::Rectangle<float> box, float s, float alpha) {
  g.setColour(juce::Colour(0xff0b0d11).withAlpha(alpha));
  const float r = 3.0f;
  g.fillRoundedRectangle(box.getX(), box.getY(), s, s, r);
  g.fillRoundedRectangle(box.getRight() - s, box.getY(), s, s, r);
  g.fillRoundedRectangle(box.getX(), box.getBottom() - s, s, s, r);
  g.fillRoundedRectangle(box.getRight() - s, box.getBottom() - s, s, s, r);
  g.setColour(juce::Colours::white.withAlpha(0.18f * alpha));
  const float rivet = std::max(1.5f, s * 0.22f);
  g.fillEllipse(box.getX() + s * 0.4f, box.getY() + s * 0.4f, rivet, rivet);
  g.fillEllipse(box.getRight() - s * 0.6f, box.getY() + s * 0.4f, rivet, rivet);
  g.fillEllipse(box.getX() + s * 0.4f, box.getBottom() - s * 0.6f, rivet, rivet);
  g.fillEllipse(box.getRight() - s * 0.6f, box.getBottom() - s * 0.6f, rivet, rivet);
}

inline void drawGrilleCloth(juce::Graphics& g, juce::Rectangle<float> area, juce::Colour base,
                            vttrig::gear::GearFamilyId fam, float alpha) {
  g.setColour(base.withAlpha(alpha));
  g.fillRoundedRectangle(area, 4.0f);

  // Family-specific grille textures
  if (fam == vttrig::gear::GearFamilyId::MesaRectifier) {
    // Industrial diamond treadplate texture
    g.setColour(juce::Colours::white.withAlpha(0.12f * alpha));
    for (float y = area.getY() + 6.0f; y < area.getBottom() - 4.0f; y += 10.0f) {
      for (float x = area.getX() + 6.0f; x < area.getRight() - 6.0f; x += 14.0f) {
        g.drawLine(x, y, x + 5.0f, y + 3.0f, 1.4f);
        g.drawLine(x + 7.0f, y + 3.0f, x + 12.0f, y, 1.4f);
      }
    }
  } else if (fam == vttrig::gear::GearFamilyId::VoxAc30 || fam == vttrig::gear::GearFamilyId::VoxAc15) {
    // Classic brown/gold diamond weave
    g.setColour(juce::Colour(0xffd97706).withAlpha(0.28f * alpha));
    for (float x = area.getX(); x < area.getRight(); x += 12.0f) {
      g.drawLine(x, area.getY(), std::min(area.getRight(), x + area.getHeight()), area.getBottom(), 1.0f);
      g.drawLine(x, area.getBottom(), std::min(area.getRight(), x + area.getHeight()), area.getY(), 1.0f);
    }
  } else if (fam == vttrig::gear::GearFamilyId::Peavey5150 || fam == vttrig::gear::GearFamilyId::Peavey6505 ||
             fam == vttrig::gear::GearFamilyId::Evh5150) {
    // Perforated steel grille + iconic horizontal stripe
    g.setColour(juce::Colours::black.withAlpha(0.35f * alpha));
    for (float y = area.getY() + 3.0f; y < area.getBottom(); y += 4.0f) {
      g.drawHorizontalLine(static_cast<int>(y), area.getX() + 2.0f, area.getRight() - 2.0f);
    }
    g.setColour(juce::Colours::white.withAlpha(0.75f * alpha));
    g.fillRect(area.getX() + 4.0f, area.getCentreY() - 2.0f, area.getWidth() - 8.0f, 4.0f);
  } else {
    // Standard woven speaker cloth
    g.setColour(juce::Colours::black.withAlpha(0.28f * alpha));
    for (float y = area.getY() + 3.0f; y < area.getBottom(); y += 4.0f) {
      g.drawHorizontalLine(static_cast<int>(y), area.getX() + 2.0f, area.getRight() - 2.0f);
    }
    g.setColour(juce::Colours::white.withAlpha(0.06f * alpha));
    for (float x = area.getX() + 3.0f; x < area.getRight(); x += 5.0f) {
      g.drawVerticalLine(static_cast<int>(x), area.getY() + 2.0f, area.getBottom() - 2.0f);
    }
  }
}

inline void drawSpeakerCone(juce::Graphics& g, float cx, float cy, float r, bool silverDustCap, float alpha) {
  g.setColour(juce::Colours::black.withAlpha(0.48f * alpha));
  g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
  g.setColour(juce::Colours::white.withAlpha(0.09f * alpha));
  g.drawEllipse(cx - r * 0.92f, cy - r * 0.92f, r * 1.84f, r * 1.84f, 1.2f);
  g.drawEllipse(cx - r * 0.68f, cy - r * 0.68f, r * 1.36f, r * 1.36f, 0.8f);
  if (silverDustCap) {
    // Iconic Roland JC-120 bright aluminum dust cap
    g.setColour(juce::Colour(0xffcbd5e1).withAlpha(0.85f * alpha));
  } else {
    g.setColour(juce::Colours::black.withAlpha(0.65f * alpha));
  }
  g.fillEllipse(cx - r * 0.30f, cy - r * 0.30f, r * 0.60f, r * 0.60f);
}

inline void drawKnobIcon(juce::Graphics& g, float cx, float cy, float r, juce::Colour body, juce::Colour cap) {
  g.setColour(juce::Colours::black.withAlpha(0.55f));
  g.fillEllipse(cx - r, cy - r + 1.2f, r * 2.0f, r * 2.0f);
  g.setColour(body);
  g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
  g.setColour(cap);
  g.fillEllipse(cx - r * 0.64f, cy - r * 0.64f, r * 1.28f, r * 1.28f);
  g.setColour(juce::Colours::white.withAlpha(0.88f));
  g.drawLine(cx, cy, cx, cy - r * 0.72f, 1.5f);
}

inline void drawLed(juce::Graphics& g, float cx, float cy, float r, bool enabled, juce::Colour onCol) {
  if (enabled) {
    g.setColour(onCol.withAlpha(0.36f));
    g.fillEllipse(cx - r * 2.3f, cy - r * 2.3f, r * 4.6f, r * 4.6f);
    g.setColour(onCol);
  } else {
    g.setColour(juce::Colour(0xff2c313b));
  }
  g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
  g.setColour(juce::Colours::white.withAlpha(enabled ? 0.7f : 0.14f));
  g.fillEllipse(cx - r * 0.42f, cy - r * 0.52f, r * 0.52f, r * 0.52f);
}

// Draw physical gear chassis. When `leaveKnobSpaceForInteractiveControls` is true
// (used on the Central Stage for stompboxes), top decorative knobs are omitted so
// real interactive JUCE rotary knobs sit directly on the pedal faceplate!
inline void drawGearVisual(juce::Graphics& g, juce::Rectangle<float> bounds,
                           const vttrig::gear::GearClassification& gear,
                           const juce::String& title, bool enabled, bool heroMode,
                           bool leaveKnobSpaceForInteractiveControls = false) {
  const auto& st = gear.visualStyle;
  const juce::Colour tolex = parseHex(st.tolexHex, juce::Colour(0xff1c1f26));
  const juce::Colour grille = parseHex(st.grilleHex, juce::Colour(0xff272b33));
  const juce::Colour faceplate = parseHex(st.faceplateHex, juce::Colour(0xffd4af37));
  const juce::Colour accent = parseHex(st.accentHex, juce::Colour(0xfff59e0b));
  const juce::Colour label = parseHex(st.labelHex, juce::Colours::white);

  const float alpha = enabled ? 1.0f : 0.48f;
  juce::Graphics::ScopedSaveState state(g);

  if (st.chassisType == vttrig::gear::ChassisType::Stompbox) {
    auto box = bounds.reduced(heroMode ? 8.0f : 4.0f, heroMode ? 4.0f : 3.0f);
    // Drop shadow
    g.setColour(juce::Colours::black.withAlpha(0.45f));
    g.fillRoundedRectangle(box.translated(0.0f, 3.0f), 10.0f);

    // 1/4" side input/output jacks
    g.setColour(juce::Colour(0xff94a3b8).withAlpha(alpha));
    g.fillRoundedRectangle(box.getX() - 4.0f, box.getCentreY() - 8.0f, 4.0f, 16.0f, 1.5f);
    g.fillRoundedRectangle(box.getRight(), box.getCentreY() - 8.0f, 4.0f, 16.0f, 1.5f);

    // Brushed metallic enclosure gradient
    juce::ColourGradient grad(tolex.brighter(0.22f).withAlpha(alpha), box.getTopLeft(),
                              tolex.darker(0.32f).withAlpha(alpha), box.getBottomRight(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(box, 10.0f);
    g.setColour(accent.withAlpha(enabled ? 0.80f : 0.25f));
    g.drawRoundedRectangle(box.reduced(0.8f), 10.0f, heroMode ? 1.8f : 1.2f);

    // Corner enclosure screws
    if (heroMode) {
      g.setColour(juce::Colour(0xffcbd5e1).withAlpha(0.55f * alpha));
      const float sr = 2.6f;
      g.fillEllipse(box.getX() + 8.0f, box.getY() + 8.0f, sr * 2, sr * 2);
      g.fillEllipse(box.getRight() - 13.2f, box.getY() + 8.0f, sr * 2, sr * 2);
      g.fillEllipse(box.getX() + 8.0f, box.getBottom() - 13.2f, sr * 2, sr * 2);
      g.fillEllipse(box.getRight() - 13.2f, box.getBottom() - 13.2f, sr * 2, sr * 2);
    }

    if (!leaveKnobSpaceForInteractiveControls) {
      const float knobY = box.getY() + box.getHeight() * 0.25f;
      const float knobR = heroMode ? 13.0f : 6.0f;
      for (int k = 0; k < 3; ++k) {
        const float kx = box.getX() + box.getWidth() * (0.24f + k * 0.26f);
        drawKnobIcon(g, kx, knobY, knobR, juce::Colour(0xff0f1217), juce::Colour(0xff2c3340));
      }
    }

    // Center LED jewel
    drawLed(g, box.getCentreX(), box.getY() + box.getHeight() * (leaveKnobSpaceForInteractiveControls ? 0.56f : 0.47f),
            heroMode ? 5.2f : 3.0f, enabled, accent);

    // Pedal nameplate (strip redundant "VTT " prefix so silk-screen never truncates)
    juce::String silkTitle = title.trim();
    if (silkTitle.startsWithIgnoreCase("VTT ")) silkTitle = silkTitle.substring(4).trim();
    const float nameY = box.getY() + box.getHeight() * (leaveKnobSpaceForInteractiveControls ? 0.63f : 0.55f);
    auto nameArea = juce::Rectangle<float>(box.getX() + 5.0f, nameY,
                                           box.getWidth() - 10.0f, heroMode ? 22.0f : 14.0f);
    g.setColour(label.withAlpha(enabled ? 0.96f : 0.55f));
    g.setFont(juce::FontOptions(heroMode ? 12.5f : 7.8f, juce::Font::bold));
    g.drawFittedText(silkTitle.toUpperCase(), nameArea.toNearestInt(), juce::Justification::centred, 1, 0.72f);

    if (heroMode) {
      auto sub = nameArea.translated(0.0f, 16.0f).withHeight(13.0f);
      g.setColour(accent.withAlpha(0.88f * alpha));
      g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
      g.drawFittedText(juce::String(st.badgeText), sub.toNearestInt(), juce::Justification::centred, 1, 0.75f);
    }

    // 3D metallic footswitch at bottom
    const float swY = box.getBottom() - box.getHeight() * 0.14f;
    const float swR = heroMode ? 13.0f : 6.0f;
    g.setColour(juce::Colour(0xff1e293b));
    g.fillEllipse(box.getCentreX() - swR * 1.35f, swY - swR * 1.35f, swR * 2.7f, swR * 2.7f);
    g.setColour(juce::Colour(0xff94a3b8));
    g.fillEllipse(box.getCentreX() - swR * 1.05f, swY - swR * 1.05f, swR * 2.1f, swR * 2.1f);
    g.setColour(juce::Colour(0xffe2e8f0));
    g.fillEllipse(box.getCentreX() - swR * 0.72f, swY - swR * 0.72f, swR * 1.44f, swR * 1.44f);
    return;
  }

  if (st.chassisType == vttrig::gear::ChassisType::Cabinet) {
    auto box = bounds.reduced(3.0f);
    g.setColour(juce::Colours::black.withAlpha(0.45f));
    g.fillRoundedRectangle(box.translated(0.0f, 3.0f), 7.0f);

    g.setColour(tolex.withAlpha(alpha));
    g.fillRoundedRectangle(box, 7.0f);
    drawCornerProtectors(g, box, heroMode ? 14.0f : 7.0f, alpha);

    auto cloth = box.reduced(heroMode ? 12.0f : 5.0f);
    drawGrilleCloth(g, cloth, grille, gear.family, alpha);

    // 4x12 by default (or 2x12 for Fender/Vox cabs)
    const bool isTwoTwelve = (gear.family == vttrig::gear::GearFamilyId::CabFender ||
                              gear.family == vttrig::gear::GearFamilyId::CabVox2x12);
    if (isTwoTwelve) {
      const float spkR = std::min(cloth.getWidth() * 0.22f, cloth.getHeight() * 0.36f);
      drawSpeakerCone(g, cloth.getX() + cloth.getWidth() * 0.28f, cloth.getCentreY(), spkR, false, alpha);
      drawSpeakerCone(g, cloth.getX() + cloth.getWidth() * 0.72f, cloth.getCentreY(), spkR, false, alpha);
    } else {
      const float spkR = std::min(cloth.getWidth(), cloth.getHeight()) * 0.21f;
      for (int row = 0; row < 2; ++row)
        for (int col = 0; col < 2; ++col)
          drawSpeakerCone(g, cloth.getX() + cloth.getWidth() * (col == 0 ? 0.28f : 0.72f),
                          cloth.getY() + cloth.getHeight() * (row == 0 ? 0.28f : 0.72f),
                          spkR, false, alpha);
    }

    auto pill = box.withSizeKeepingCentre(box.getWidth() * 0.78f, heroMode ? 24.0f : 15.0f);
    g.setColour(juce::Colours::black.withAlpha(0.82f));
    g.fillRoundedRectangle(pill, 4.0f);
    g.setColour(accent.withAlpha(alpha));
    g.setFont(juce::FontOptions(heroMode ? 12.0f : 8.5f, juce::Font::bold));
    g.drawText(title.toUpperCase(), pill.toNearestInt(), juce::Justification::centred, true);
    return;
  }

  // Amp Head or Combo Amp
  const bool isCombo = (st.chassisType == vttrig::gear::ChassisType::Combo);
  const bool isJc120 = (gear.family == vttrig::gear::GearFamilyId::RolandJc120);
  auto box = bounds.reduced(3.0f);

  // Top leather carry handle in hero mode
  if (heroMode) {
    auto handle = juce::Rectangle<float>(box.getCentreX() - 34.0f, box.getY() - 5.0f, 68.0f, 7.0f);
    g.setColour(juce::Colour(0xff0b0d11).withAlpha(alpha));
    g.fillRoundedRectangle(handle, 3.0f);
  }

  // Drop shadow
  g.setColour(juce::Colours::black.withAlpha(0.45f));
  g.fillRoundedRectangle(box.translated(0.0f, 3.0f), 7.0f);

  // Tolex outer cabinet
  g.setColour(tolex.withAlpha(alpha));
  g.fillRoundedRectangle(box, 7.0f);
  drawCornerProtectors(g, box, heroMode ? 13.0f : 6.0f, alpha);

  // White/gold piping trim (characteristic of Marshall / Orange / Vox)
  auto inner = box.reduced(heroMode ? 10.0f : 4.5f);
  g.setColour(accent.withAlpha(0.55f * alpha));
  g.drawRoundedRectangle(inner.expanded(1.5f), 4.0f, heroMode ? 1.5f : 1.0f);

  auto panelRect = isCombo ? inner.removeFromTop(inner.getHeight() * 0.28f)
                           : inner.removeFromBottom(inner.getHeight() * 0.36f);
  auto grilleRect = inner.reduced(0.0f, 2.0f);

  drawGrilleCloth(g, grilleRect, grille, gear.family, alpha);
  if (isCombo) {
    const float spkR = std::min(grilleRect.getWidth() * 0.21f, grilleRect.getHeight() * 0.40f);
    drawSpeakerCone(g, grilleRect.getX() + grilleRect.getWidth() * 0.28f, grilleRect.getCentreY(), spkR, isJc120, alpha);
    drawSpeakerCone(g, grilleRect.getX() + grilleRect.getWidth() * 0.72f, grilleRect.getCentreY(), spkR, isJc120, alpha);
  }

  // Center amp badge / logo plaque
  auto logoPlaque = grilleRect.withSizeKeepingCentre(grilleRect.getWidth() * 0.76f, heroMode ? 28.0f : 15.0f);
  g.setColour(juce::Colours::black.withAlpha(0.76f));
  g.fillRoundedRectangle(logoPlaque, 4.0f);
  g.setColour(accent.withAlpha(alpha));
  g.drawRoundedRectangle(logoPlaque, 4.0f, 1.0f);
  g.setFont(juce::FontOptions(heroMode ? 13.0f : 7.8f, juce::Font::bold));
  const juce::String displayTitle =
      gear.displayName.empty() ? title : juce::String(gear.displayName);
  g.drawFittedText(displayTitle.toUpperCase(), logoPlaque.reduced(4.0f, 0.0f).toNearestInt(),
                   juce::Justification::centred, 1, 0.72f);

  // Metallic control faceplate
  juce::ColourGradient fpGrad(faceplate.brighter(0.18f).withAlpha(alpha), panelRect.getTopLeft(),
                              faceplate.darker(0.24f).withAlpha(alpha), panelRect.getBottomRight(), false);
  g.setGradientFill(fpGrad);
  g.fillRoundedRectangle(panelRect, 3.0f);
  g.setColour(juce::Colours::black.withAlpha(0.55f));
  g.drawRoundedRectangle(panelRect, 3.0f, 1.0f);

  // Pilot jewel LED + standby/power toggle visual on left of faceplate
  drawLed(g, panelRect.getX() + (heroMode ? 18.0f : 8.0f), panelRect.getCentreY(),
          heroMode ? 5.0f : 2.5f, enabled, juce::Colour(0xffef4444));

  // Decorative faceplate knobs (honestly labeled as Snapshot — never fake amp EQ!)
  if (!leaveKnobSpaceForInteractiveControls) {
    const int numKnobs = heroMode ? 6 : 3;
    const float kr = heroMode ? 8.5f : 3.6f;
    for (int k = 0; k < numKnobs; ++k) {
      const float kx = panelRect.getX() + panelRect.getWidth() * (0.24f + k * (0.62f / std::max(1, numKnobs - 1)));
      drawKnobIcon(g, kx, panelRect.getCentreY(), kr, juce::Colour(0xff111318), accent.withAlpha(0.9f));
    }
  } else {
    g.setColour(juce::Colours::black.withAlpha(0.75f));
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.drawText("NEURAL SNAPSHOT  |  USE INPUT / OUTPUT / BLOCK EQ BELOW",
               panelRect.reduced(34.0f, 0.0f).toNearestInt(), juce::Justification::centred, true);
  }
}

}  // namespace t3k::ui::vttrig_art
