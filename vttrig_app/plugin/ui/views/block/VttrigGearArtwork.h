#pragma once

// VTTRIG Physical Guitar Gear Artwork Renderer
// Draws authentic vector representations of Amplifiers (Heads & Combos),
// Cabinets (4x12 / 2x12 / 1x12), and Stompbox Pedals driven directly by
// vttrig::gear::classifyGear() and real audio-engine state (enabled, meters).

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

inline vttrig::gear::GearClassification classifyChainItem(const ChainItem& item) {
  // Native VTTRIG DSP pedals get dedicated stompbox styling directly.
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
    if (pid == "VTTDRIVE")       { c.visualStyle.tolexHex = "#166534"; c.visualStyle.accentHex = "#4ADE80"; c.visualStyle.badgeText = "DRIVE"; }
    else if (pid == "VTTDISTORTION") { c.visualStyle.tolexHex = "#1F242D"; c.visualStyle.accentHex = "#F87171"; c.visualStyle.badgeText = "DIST"; }
    else if (pid == "VTTFUZZ")   { c.visualStyle.tolexHex = "#7F1D1D"; c.visualStyle.accentHex = "#FCA5A5"; c.visualStyle.badgeText = "FUZZ"; }
    else if (pid == "VTTBOOST")  { c.visualStyle.tolexHex = "#92400E"; c.visualStyle.accentHex = "#FCD34D"; c.visualStyle.badgeText = "BOOST"; }
    else if (pid == "VTTGATE")   { c.visualStyle.tolexHex = "#334155"; c.visualStyle.accentHex = "#38BDF8"; c.visualStyle.badgeText = "GATE"; }
    else if (pid == "VTTCOMP")   { c.visualStyle.tolexHex = "#A16207"; c.visualStyle.accentHex = "#FDE047"; c.visualStyle.badgeText = "COMP"; }
    else if (pid == "VTTSUSTAIN"){ c.visualStyle.tolexHex = "#9A3412"; c.visualStyle.accentHex = "#FB923C"; c.visualStyle.badgeText = "SUST"; }
    else if (pid == "VTTEQ")     { c.visualStyle.tolexHex = "#374151"; c.visualStyle.accentHex = "#E2E8F0"; c.visualStyle.badgeText = "EQ"; }
    else if (pid == "VTTWAH")    { c.visualStyle.tolexHex = "#57534E"; c.visualStyle.accentHex = "#F59E0B"; c.visualStyle.badgeText = "WAH"; }
    else if (pid == "VTTCHORUS") { c.visualStyle.tolexHex = "#1D4ED8"; c.visualStyle.accentHex = "#93C5FD"; c.visualStyle.badgeText = "CHORUS"; }
    else if (pid == "VTTFLANGER"){ c.visualStyle.tolexHex = "#6B21A8"; c.visualStyle.accentHex = "#E879F9"; c.visualStyle.badgeText = "FLANGE"; }
    else if (pid == "VTTPHASER") { c.visualStyle.tolexHex = "#C2410C"; c.visualStyle.accentHex = "#FDBA74"; c.visualStyle.badgeText = "PHASE"; }
    else if (pid == "VTTTREMOLO"){ c.visualStyle.tolexHex = "#3F6212"; c.visualStyle.accentHex = "#BEF264"; c.visualStyle.badgeText = "TREM"; }
    else if (pid == "VTTDELAY")  { c.visualStyle.tolexHex = "#0E7490"; c.visualStyle.accentHex = "#67E8F9"; c.visualStyle.badgeText = "DELAY"; }
    else if (pid == "VTTREVERB") { c.visualStyle.tolexHex = "#4C1D95"; c.visualStyle.accentHex = "#C4B5FD"; c.visualStyle.badgeText = "VERB"; }
    else                         { c.visualStyle.tolexHex = "#1E293B"; }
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

inline void drawGrillePattern(juce::Graphics& g, juce::Rectangle<float> area, juce::Colour base) {
  g.setColour(base);
  g.fillRoundedRectangle(area, 4.0f);
  g.setColour(juce::Colours::black.withAlpha(0.28f));
  for (float y = area.getY() + 3.0f; y < area.getBottom(); y += 4.0f) {
    g.drawHorizontalLine(static_cast<int>(y), area.getX() + 2.0f, area.getRight() - 2.0f);
  }
  g.setColour(juce::Colours::white.withAlpha(0.06f));
  for (float x = area.getX() + 3.0f; x < area.getRight(); x += 5.0f) {
    g.drawVerticalLine(static_cast<int>(x), area.getY() + 2.0f, area.getBottom() - 2.0f);
  }
}

inline void drawKnobIcon(juce::Graphics& g, float cx, float cy, float r, juce::Colour body, juce::Colour cap) {
  g.setColour(juce::Colours::black.withAlpha(0.55f));
  g.fillEllipse(cx - r, cy - r + 1.0f, r * 2.0f, r * 2.0f);
  g.setColour(body);
  g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
  g.setColour(cap);
  g.fillEllipse(cx - r * 0.65f, cy - r * 0.65f, r * 1.3f, r * 1.3f);
  g.setColour(juce::Colours::white.withAlpha(0.85f));
  g.drawLine(cx, cy, cx, cy - r * 0.72f, 1.4f);
}

inline void drawLed(juce::Graphics& g, float cx, float cy, float r, bool enabled, juce::Colour onCol) {
  if (enabled) {
    g.setColour(onCol.withAlpha(0.32f));
    g.fillEllipse(cx - r * 2.0f, cy - r * 2.0f, r * 4.0f, r * 4.0f);
    g.setColour(onCol);
  } else {
    g.setColour(juce::Colour(0xff333842));
  }
  g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
  g.setColour(juce::Colours::white.withAlpha(enabled ? 0.65f : 0.15f));
  g.fillEllipse(cx - r * 0.45f, cy - r * 0.55f, r * 0.55f, r * 0.55f);
}

inline void drawGearVisual(juce::Graphics& g, juce::Rectangle<float> bounds,
                           const vttrig::gear::GearClassification& gear,
                           const juce::String& title, bool enabled, bool heroMode) {
  const auto& st = gear.visualStyle;
  const juce::Colour tolex = parseHex(st.tolexHex, juce::Colour(0xff1c1f26));
  const juce::Colour grille = parseHex(st.grilleHex, juce::Colour(0xff272b33));
  const juce::Colour faceplate = parseHex(st.faceplateHex, juce::Colour(0xffd4af37));
  const juce::Colour accent = parseHex(st.accentHex, juce::Colour(0xfff59e0b));
  const juce::Colour label = parseHex(st.labelHex, juce::Colours::white);

  const float alpha = enabled ? 1.0f : 0.48f;
  juce::Graphics::ScopedSaveState state(g);

  if (st.chassisType == vttrig::gear::ChassisType::Stompbox) {
    // Physical stompbox enclosure with side jacks, knobs, LED and 3D footswitch
    auto box = bounds.reduced(heroMode ? 8.0f : 5.0f, heroMode ? 4.0f : 4.0f);
    // Side 1/4" jacks
    g.setColour(juce::Colour(0xff64748b).withAlpha(alpha));
    g.fillRect(box.getX() - 3.0f, box.getCentreY() - 6.0f, 3.0f, 12.0f);
    g.fillRect(box.getRight(), box.getCentreY() - 6.0f, 3.0f, 12.0f);

    // Metallic pedal body gradient
    juce::ColourGradient grad(tolex.brighter(0.18f).withAlpha(alpha), box.getTopLeft(),
                              tolex.darker(0.28f).withAlpha(alpha), box.getBottomRight(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(box, 8.0f);
    g.setColour(accent.withAlpha(enabled ? 0.75f : 0.25f));
    g.drawRoundedRectangle(box.reduced(0.75f), 8.0f, 1.5f);

    // Top knobs row
    const float knobY = box.getY() + box.getHeight() * 0.26f;
    const float knobR = heroMode ? 11.0f : 7.5f;
    for (int k = 0; k < 3; ++k) {
      const float kx = box.getX() + box.getWidth() * (0.24f + k * 0.26f);
      drawKnobIcon(g, kx, knobY, knobR, juce::Colour(0xff111318), juce::Colour(0xff2a2f3a));
    }

    // Center LED
    drawLed(g, box.getCentreX(), box.getY() + box.getHeight() * 0.47f,
            heroMode ? 4.5f : 3.2f, enabled, accent);

    // Pedal name plate
    auto nameArea = juce::Rectangle<float>(box.getX() + 6.0f, box.getY() + box.getHeight() * 0.54f,
                                           box.getWidth() - 12.0f, heroMode ? 24.0f : 18.0f);
    g.setColour(label.withAlpha(enabled ? 0.95f : 0.55f));
    g.setFont(juce::FontOptions(heroMode ? 14.0f : 10.5f, juce::Font::bold));
    g.drawText(title.toUpperCase(), nameArea.toNearestInt(), juce::Justification::centred, true);

    // 3D metallic footswitch at bottom
    const float swY = box.getBottom() - box.getHeight() * 0.17f;
    const float swR = heroMode ? 11.0f : 7.0f;
    g.setColour(juce::Colour(0xff334155));
    g.fillEllipse(box.getCentreX() - swR * 1.25f, swY - swR * 1.25f, swR * 2.5f, swR * 2.5f);
    g.setColour(juce::Colour(0xffcbd5e1));
    g.fillEllipse(box.getCentreX() - swR * 0.85f, swY - swR * 0.85f, swR * 1.7f, swR * 1.7f);
    g.setColour(juce::Colours::white.withAlpha(0.7f));
    g.fillEllipse(box.getCentreX() - swR * 0.45f, swY - swR * 0.55f, swR * 0.6f, swR * 0.6f);
    return;
  }

  if (st.chassisType == vttrig::gear::ChassisType::Cabinet) {
    // Physical Guitar Speaker Cabinet (4x12 / 2x12)
    auto box = bounds.reduced(3.0f);
    g.setColour(tolex.withAlpha(alpha));
    g.fillRoundedRectangle(box, 6.0f);
    g.setColour(juce::Colours::white.withAlpha(0.14f));
    g.drawRoundedRectangle(box.reduced(0.5f), 6.0f, 1.2f);

    auto cloth = box.reduced(heroMode ? 10.0f : 6.0f);
    drawGrillePattern(g, cloth, grille.withAlpha(alpha));

    // 4 speaker cones behind grille cloth
    const float spkR = std::min(cloth.getWidth(), cloth.getHeight()) * 0.21f;
    for (int row = 0; row < 2; ++row) {
      for (int col = 0; col < 2; ++col) {
        const float cx = cloth.getX() + cloth.getWidth() * (col == 0 ? 0.28f : 0.72f);
        const float cy = cloth.getY() + cloth.getHeight() * (row == 0 ? 0.30f : 0.70f);
        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.fillEllipse(cx - spkR, cy - spkR, spkR * 2.0f, spkR * 2.0f);
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.drawEllipse(cx - spkR * 0.9f, cy - spkR * 0.9f, spkR * 1.8f, spkR * 1.8f, 1.0f);
        g.setColour(juce::Colours::black.withAlpha(0.6f));
        g.fillEllipse(cx - spkR * 0.32f, cy - spkR * 0.32f, spkR * 0.64f, spkR * 0.64f);
      }
    }

    // Center cab badge
    auto pill = box.withSizeKeepingCentre(box.getWidth() * 0.76f, heroMode ? 22.0f : 16.0f);
    g.setColour(juce::Colours::black.withAlpha(0.78f));
    g.fillRoundedRectangle(pill, 3.0f);
    g.setColour(accent.withAlpha(alpha));
    g.setFont(juce::FontOptions(heroMode ? 11.5f : 9.0f, juce::Font::bold));
    g.drawText(title, pill.toNearestInt(), juce::Justification::centred, true);
    return;
  }

  // Amp Head or Combo Amp
  const bool isCombo = (st.chassisType == vttrig::gear::ChassisType::Combo);
  auto box = bounds.reduced(3.0f);
  g.setColour(tolex.withAlpha(alpha));
  g.fillRoundedRectangle(box, 6.0f);
  g.setColour(accent.withAlpha(enabled ? 0.45f : 0.18f));
  g.drawRoundedRectangle(box.reduced(0.5f), 6.0f, 1.2f);

  auto inner = box.reduced(heroMode ? 8.0f : 5.0f);
  auto panelRect = isCombo ? inner.removeFromTop(inner.getHeight() * 0.34f)
                           : inner.removeFromBottom(inner.getHeight() * 0.38f);
  auto grilleRect = inner.reduced(0.0f, 2.0f);

  // Textured grille + optional combo speaker cones
  drawGrillePattern(g, grilleRect, grille.withAlpha(alpha));
  if (isCombo) {
    const float spkR = std::min(grilleRect.getWidth() * 0.22f, grilleRect.getHeight() * 0.38f);
    for (int col = 0; col < 2; ++col) {
      const float cx = grilleRect.getX() + grilleRect.getWidth() * (col == 0 ? 0.28f : 0.72f);
      const float cy = grilleRect.getCentreY();
      g.setColour(juce::Colours::black.withAlpha(0.38f));
      g.fillEllipse(cx - spkR, cy - spkR, spkR * 2.0f, spkR * 2.0f);
      g.setColour(juce::Colours::black.withAlpha(0.55f));
      g.fillEllipse(cx - spkR * 0.32f, cy - spkR * 0.32f, spkR * 0.64f, spkR * 0.64f);
    }
  }

  // VTTRIG + family logo plaque on grille
  auto logoPlaque = grilleRect.withSizeKeepingCentre(grilleRect.getWidth() * 0.82f, heroMode ? 26.0f : 18.0f);
  g.setColour(juce::Colours::black.withAlpha(0.72f));
  g.fillRoundedRectangle(logoPlaque, 3.0f);
  g.setColour(accent.withAlpha(alpha));
  g.setFont(juce::FontOptions(heroMode ? 12.5f : 9.5f, juce::Font::bold));
  const juce::String displayTitle =
      gear.displayName.empty() ? title : juce::String(gear.displayName);
  g.drawText(displayTitle.toUpperCase(), logoPlaque.toNearestInt(), juce::Justification::centred, true);

  // Metallic control faceplate with pilot jewel LED and non-deceptive snapshot indicator
  juce::ColourGradient fpGrad(faceplate.brighter(0.15f).withAlpha(alpha), panelRect.getTopLeft(),
                              faceplate.darker(0.25f).withAlpha(alpha), panelRect.getBottomRight(), false);
  g.setGradientFill(fpGrad);
  g.fillRoundedRectangle(panelRect, 3.0f);
  g.setColour(juce::Colours::black.withAlpha(0.45f));
  g.drawRoundedRectangle(panelRect, 3.0f, 1.0f);

  // Pilot jewel LED on left of faceplate
  drawLed(g, panelRect.getX() + (heroMode ? 14.0f : 9.0f), panelRect.getCentreY(),
          heroMode ? 4.2f : 2.8f, enabled, juce::Colour(0xffef4444));

  // Visual amp knobs (represent input/output level trim + vintage faceplate aesthetics)
  const int numKnobs = heroMode ? 5 : 3;
  const float kr = heroMode ? 6.5f : 4.2f;
  for (int k = 0; k < numKnobs; ++k) {
    const float kx = panelRect.getX() + panelRect.getWidth() * (0.28f + k * (0.58f / std::max(1, numKnobs - 1)));
    drawKnobIcon(g, kx, panelRect.getCentreY(), kr, juce::Colour(0xff111318), accent.withAlpha(0.85f));
  }

  // Equipment type badge (top-right corner in hero mode, subtle in tile)
  if (heroMode) {
    auto badge = box.withSizeKeepingCentre(0, 0);
    badge = juce::Rectangle<float>(box.getRight() - 92.0f, box.getY() + 8.0f, 84.0f, 18.0f);
    g.setColour(juce::Colours::black.withAlpha(0.8f));
    g.fillRoundedRectangle(badge, 4.0f);
    g.setColour(accent);
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText(juce::String(std::string(vttrig::gear::toString(gear.equipmentType))).toUpperCase(),
               badge.toNearestInt(), juce::Justification::centred, true);
  }
}

}  // namespace t3k::ui::vttrig_art
