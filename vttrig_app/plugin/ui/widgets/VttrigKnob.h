#pragma once

// VTTRIG Boutique Hardware Controls (Section 5):
//  - Fixed upper-left studio specular lighting (never rotates with the knob angle!)
//  - Rotating ivory pointer with VTTRIG's signature V-notch indicator
//  - Copper (#C68455) active arc, Petrol-Teal (#51C5B5) hover/focus ring
//  - Shift fine-drag, double-click reset to default
//  - 3D metallic footswitch (pressed/released states) & Amber LED (#FFB544) with soft halo

#include <juce_gui_basics/juce_gui_basics.h>
#include "core/VttrigAssets.h"

namespace t3k::ui::vttrig_ui {

class VttrigKnobLookAndFeel : public juce::LookAndFeel_V4 {
 public:
  void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                        float sliderPosProportional, float rotaryStartAngle,
                        float rotaryEndAngle, juce::Slider& slider) override {
    const float diam = std::max(14.0f, std::min(static_cast<float>(width), static_cast<float>(height)) - 8.0f);
    const float r = diam * 0.5f;
    const float cx = x + width * 0.5f;
    const float cy = y + height * 0.5f;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // Subtle ground contact shadow under the physical knob
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillEllipse(cx - r + 1.5f, cy - r + 2.5f, diam, diam);

    // Background scale arc
    const float arcR = r + 3.0f;
    juce::Path bgArc;
    bgArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(palette::kBorder).withAlpha(0.85f));
    g.strokePath(bgArc, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active copper arc (petrol-teal when hovered/dragged)
    juce::Path valArc;
    valArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, angle, true);
    const bool hot = slider.isMouseOverOrDragging();
    g.setColour(hot ? juce::Colour(palette::kSelection) : juce::Colour(palette::kCopper));
    g.strokePath(valArc, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Knurled outer skirt (fixed upper-left studio key light, NEVER rotates)
    juce::ColourGradient skirt(juce::Colour(0xff373f44), cx - r * 0.7f, cy - r * 0.7f,
                               juce::Colour(0xff0f1315), cx + r * 0.8f, cy + r * 0.8f, false);
    g.setGradientFill(skirt);
    g.fillEllipse(cx - r, cy - r, diam, diam);
    g.setColour(juce::Colours::black.withAlpha(0.8f));
    g.drawEllipse(cx - r, cy - r, diam, diam, 1.0f);

    // Brushed top cap (fixed lighting)
    const float capR = r * 0.78f;
    juce::ColourGradient cap(juce::Colour(0xff2d3539), cx - capR * 0.6f, cy - capR * 0.6f,
                             juce::Colour(0xff14181b), cx + capR * 0.7f, cy + capR * 0.7f, false);
    g.setGradientFill(cap);
    g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

    // Subtle upper-left specular rim highlight (fixed!)
    juce::Path rim;
    rim.addCentredArc(cx, cy, capR - 0.5f, capR - 0.5f, 0.0f, -2.5f, -0.7f, true);
    g.setColour(juce::Colour(palette::kIvory).withAlpha(0.22f));
    g.strokePath(rim, juce::PathStrokeType(1.0f));

    // Rotating VTTRIG signature V-notch ivory indicator
    juce::Path pointer;
    const float pLen = capR * 0.62f;
    const float pTop = -capR * 0.92f;
    pointer.startNewSubPath(-1.7f, pTop);
    pointer.lineTo(0.0f, pTop + 2.4f);  // signature subtle V-notch at tip
    pointer.lineTo(1.7f, pTop);
    pointer.lineTo(1.1f, pTop + pLen);
    pointer.lineTo(-1.1f, pTop + pLen);
    pointer.closeSubPath();
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(cx, cy));
    g.setColour(juce::Colour(palette::kIvory));
    g.fillPath(pointer);
  }
};

inline void drawBoutiqueLed(juce::Graphics& g, float cx, float cy, float r, bool active,
                            juce::Colour onColour = juce::Colour(palette::kLedAmber)) {
  // Metal bezel ring
  g.setColour(juce::Colour(0xff1e2428));
  g.fillEllipse(cx - r * 1.45f, cy - r * 1.45f, r * 2.9f, r * 2.9f);
  g.setColour(juce::Colour(0xff525e64).withAlpha(0.65f));
  g.drawEllipse(cx - r * 1.45f, cy - r * 1.45f, r * 2.9f, r * 2.9f, 0.9f);

  if (active) {
    // Tight realistic amber halo (no cartoon giant bloom)
    juce::ColourGradient halo(onColour.withAlpha(0.45f), cx, cy,
                              onColour.withAlpha(0.0f), cx + r * 3.0f, cy, true);
    g.setGradientFill(halo);
    g.fillEllipse(cx - r * 3.0f, cy - r * 3.0f, r * 6.0f, r * 6.0f);

    juce::ColourGradient core(juce::Colours::white.interpolatedWith(onColour, 0.35f),
                              cx - r * 0.3f, cy - r * 0.3f, onColour.darker(0.25f), cx + r, cy + r, true);
    g.setGradientFill(core);
    g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
  } else {
    // Unlit dark smoked glass jewel (still visibly physical)
    juce::ColourGradient off(juce::Colour(0xff2c241d), cx - r * 0.3f, cy - r * 0.3f,
                             juce::Colour(0xff0f0d0c), cx + r, cy + r, true);
    g.setGradientFill(off);
    g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
  }
}

inline void drawBoutiqueFootswitch(juce::Graphics& g, float cx, float cy, float r, bool pressed) {
  // Contact shadow
  g.setColour(juce::Colours::black.withAlpha(0.60f));
  g.fillEllipse(cx - r * 1.38f + 1.0f, cy - r * 1.38f + (pressed ? 1.2f : 2.6f), r * 2.76f, r * 2.76f);

  // Hex mounting nut + washer
  g.setColour(juce::Colour(0xff495359));
  g.fillEllipse(cx - r * 1.35f, cy - r * 1.35f, r * 2.70f, r * 2.70f);
  g.setColour(juce::Colour(0xff1b2124));
  g.drawEllipse(cx - r * 1.35f, cy - r * 1.35f, r * 2.70f, r * 2.70f, 1.0f);

  // Six facets and alternating reflections around the threaded collar.
  juce::Path nut;
  nut.addPolygon({cx, cy}, 6, r * 1.24f, juce::MathConstants<float>::pi / 6.0f);
  juce::ColourGradient metal(juce::Colour(0xfffff7e5), cx - r, cy - r,
                            juce::Colour(0xff1a1b1c), cx + r, cy + r, false);
  metal.addColour(0.17, juce::Colour(0xff535355));
  metal.addColour(0.34, juce::Colour(0xffdad3c4));
  metal.addColour(0.59, juce::Colour(0xff333638));
  metal.addColour(0.78, juce::Colour(0xffd2cbbc));
  g.setGradientFill(metal);
  g.fillPath(nut);
  g.setColour(juce::Colour(0xff151719));
  g.fillEllipse(cx - r, cy - r, 2.0f * r, 2.0f * r);

  // Chrome plunger cap (fixed upper-left key light)
  const float capR = pressed ? r * 0.70f : r * 0.81f;
  const float dy = pressed ? 1.0f : 0.0f;
  juce::ColourGradient chrome(juce::Colour(0xffd7dde0), cx - capR * 0.6f, cy - capR * 0.6f + dy,
                              juce::Colour(0xff4c565c), cx + capR * 0.8f, cy + capR * 0.8f + dy, false);
  chrome.addColour(0.22, juce::Colour(0xfff7eddb));
  chrome.addColour(0.42, juce::Colour(0xff989388));
  chrome.addColour(0.74, juce::Colour(0xff52575a));
  chrome.addColour(0.95, juce::Colour(0xffcec6b4));
  g.setGradientFill(chrome);
  g.fillEllipse(cx - capR, cy - capR + dy, capR * 2.0f, capR * 2.0f);
  g.setColour(juce::Colour(0xfff1e9d8).withAlpha(0.45f));
  g.drawEllipse(cx - capR + 1.0f, cy - capR + 1.0f + dy, (capR - 1.0f) * 2.0f, (capR - 1.0f) * 2.0f, 0.9f);
}

}  // namespace t3k::ui::vttrig_ui
