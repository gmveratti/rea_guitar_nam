#include "BlockDetail.h"

#include <algorithm>

#include "core/Help.h"
#include "core/Theme.h"
#include "VttrigGearArtwork.h"
#include <vttrig_dsp/pedal_factory.hpp>

namespace t3k::ui {

namespace {
// A tone block, and whether an enabled, loaded NAM follows it: later in its
// lane, or in a lane its signal runs on into (the processor's namFollows).
// With calibration on, such a block hands off at calibrated output level
// instead of normalizing.
struct Found {
  const ChainItem* item = nullptr;
  bool namDownstream = false;
};

Found find(const ChainState& state, const std::string& blockId) {
  const auto side = state.sideOf(blockId);
  if (!side) return {};
  const auto isLiveNam = [](const ChainItem& b) {
    return b.isTone() && b.tone.isNam() && b.loaded && b.params.enabled;
  };
  const auto& lane = state.lane(*side);
  const auto at = std::find_if(lane.begin(), lane.end(), [&](const ChainItem& b) { return b.blockId == blockId; });
  if (at->isInsert) return {};
  Found found{&*at, std::any_of(at + 1, lane.end(), isLiveNam)};
  // ChainSide is in signal order: every later lane is downstream, except
  // one chain of the other.
  for (const auto next : kChainSides) {
    if (next <= *side || (isChain(*side) && isChain(next))) continue;
    const auto& after = state.lane(next);
    found.namDownstream = found.namDownstream || std::any_of(after.begin(), after.end(), isLiveNam);
  }
  return found;
}
}  // namespace

class BlockDetail::GearHeroStage : public juce::Component {
public:
  explicit GearHeroStage(const ChainItem& item) {
    setSize(BlockCard::kWidth, 168);
    update(item);
  }

  void update(const ChainItem& item) {
    gear_ = vttrig_art::classifyChainItem(item);
    title_ = item.tone.title;
    enabled_ = item.params.enabled;
    isPedal_ = item.tone.isPedal();
    repaint();
  }

  void paint(juce::Graphics& g) override {
    auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff11151c));
    g.fillRoundedRectangle(b, 10.0f);
    g.setColour(juce::Colour(0xfff59e0b).withAlpha(0.35f));
    g.drawRoundedRectangle(b.reduced(0.5f), 10.0f, 1.0f);

    // Left: physical gear artwork (Amp Head / Combo / Cab 4x12 / Stompbox)
    auto artBox = b.reduced(12.0f).removeFromLeft(220.0f);
    vttrig_art::drawGearVisual(g, artBox, gear_, title_, enabled_, /*heroMode=*/true);

    // Right: gear classification metadata & gain-staging guidance
    auto info = b.reduced(12.0f);
    info.removeFromLeft(236.0f);

    g.setColour(juce::Colour(0xfff59e0b));
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    const juce::String brandLine =
        juce::String(gear_.brand.empty() ? "VTTRIG" : gear_.brand).toUpperCase() +
        "  •  " + juce::String(std::string(vttrig::gear::toString(gear_.equipmentType))).toUpperCase();
    g.drawText(brandLine, info.removeFromTop(18.0f).toNearestInt(),
               juce::Justification::centredLeft, true);

    g.setColour(theme::kWhite);
    g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
    g.drawText(title_, info.removeFromTop(26.0f).toNearestInt(),
               juce::Justification::centredLeft, true);

    g.setColour(theme::kGray);
    g.setFont(juce::FontOptions(12.0f));
    const juce::String fam = gear_.displayName.empty()
                                 ? "Custom Equipment"
                                 : juce::String(gear_.displayName);
    const int confPct = static_cast<int>(std::llround(gear_.confidence * 100.0f));
    g.drawText("Family: " + fam + " (" + juce::String(confPct) + "% match)",
               info.removeFromTop(20.0f).toNearestInt(), juce::Justification::centredLeft, true);

    info.removeFromTop(6.0f);
    // Honest cabinet & snapshot guidance
    juce::String note;
    juce::Colour noteCol = theme::kGray;
    if (isPedal_) {
      note = "VTTRIG DSP Stompbox  •  Calibrated for NAM gain staging (0 dB = unity)";
      noteCol = juce::Colour(0xff4ade80);
    } else if (gear_.hasCabinet) {
      note = "Includes Cabinet (Amp+Cab / Full Rig)  •  Extra IR not required";
      noteCol = juce::Colour(0xff38bdf8);
    } else if (gear_.needsExternalCabinet()) {
      note = "Amp Head Snapshot  •  Pair with a Cabinet IR for speaker simulation";
      noteCol = juce::Colour(0xfffbbf24);
    } else if (gear_.isCabinetIR()) {
      note = "Cabinet Impulse Response  •  Zero-latency partitioned convolution";
      noteCol = juce::Colour(0xff38bdf8);
    } else {
      note = "Neural Snapshot Capture  •  Use Input/Output & Block EQ for sculpting";
    }
    g.setColour(noteCol);
    g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
    g.drawFittedText(note, info.removeFromTop(36.0f).toNearestInt(),
                     juce::Justification::topLeft, 2);

    // Status pill
    auto pill = info.removeFromBottom(20.0f).removeFromLeft(110.0f);
    g.setColour(enabled_ ? juce::Colour(0xff14532d) : juce::Colour(0xff27272a));
    g.fillRoundedRectangle(pill, 4.0f);
    g.setColour(enabled_ ? juce::Colour(0xff4ade80) : theme::kGray);
    g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    g.drawText(enabled_ ? "ACTIVE IN CHAIN" : "BYPASSED", pill.toNearestInt(),
               juce::Justification::centred, true);
  }

private:
  vttrig::gear::GearClassification gear_;
  juce::String title_;
  bool enabled_ = true;
  bool isPedal_ = false;
};

class BlockDetail::PedalParamsPanel : public juce::Component {
public:
  PedalParamsPanel(Services& services, std::string blockId, const std::string& pedalTypeId)
      : services_(services), blockId_(std::move(blockId)) {
    auto proto = vttrig::dsp::createPedalById(pedalTypeId);
    if (proto == nullptr) return;
    title_ = juce::String(proto->displayName()) + " Controls";

    for (const auto& desc : proto->paramDescriptors()) {
      auto row = std::make_unique<ParamRow>();
      row->paramId = desc.id;
      row->label.setText(desc.name, juce::dontSendNotification);
      row->label.setColour(juce::Label::textColourId, theme::kWhite);
      row->label.setJustificationType(juce::Justification::centredLeft);
      addAndMakeVisible(row->label);

      row->slider.setSliderStyle(juce::Slider::LinearHorizontal);
      row->slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 72, 24);
      row->slider.setRange(desc.minValue, desc.maxValue, desc.isChoice ? 1.0 : 0.01);
      if (!desc.unit.empty()) row->slider.setTextValueSuffix(" " + juce::String(desc.unit));
      row->slider.setValue(services_.backend.getPedalParameter(blockId_, desc.id),
                           juce::dontSendNotification);
      row->slider.setColour(juce::Slider::thumbColourId, juce::Colour(0xFFF59E0B));
      row->slider.setColour(juce::Slider::trackColourId, juce::Colour(0xFFF59E0B).withAlpha(0.65f));
      row->slider.setColour(juce::Slider::backgroundColourId, juce::Colour(0xFF27272A));
      const std::string pid = desc.id;
      row->slider.onValueChange = [this, pid, s = &row->slider] {
        services_.backend.setPedalParameter(blockId_, pid, static_cast<float>(s->getValue()));
      };
      addAndMakeVisible(row->slider);
      rows_.push_back(std::move(row));
    }

    const int h = 44 + static_cast<int>(rows_.size()) * 36 + 12;
    setSize(BlockCard::kWidth, h);
  }

  void paint(juce::Graphics& g) override {
    auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xFF14161A));
    g.fillRoundedRectangle(b, 10.0f);
    g.setColour(juce::Colour(0xFFF59E0B).withAlpha(0.35f));
    g.drawRoundedRectangle(b.reduced(0.5f), 10.0f, 1.0f);
    g.setColour(juce::Colour(0xFFF59E0B));
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText(title_, 16, 12, getWidth() - 32, 22, juce::Justification::centredLeft);
  }

  void resized() override {
    int y = 42;
    for (auto& row : rows_) {
      row->label.setBounds(16, y, 120, 28);
      row->slider.setBounds(140, y, getWidth() - 156, 28);
      y += 36;
    }
  }

private:
  struct ParamRow {
    std::string paramId;
    juce::Label label;
    juce::Slider slider;
  };
  Services& services_;
  std::string blockId_;
  juce::String title_;
  std::vector<std::unique_ptr<ParamRow>> rows_;
};

BlockDetail::BlockDetail(Services& services, const std::string& blockId)
    : services_(services),
      blockId_(blockId),
      scroller_(std::make_unique<DragScroller>(DragScroller::Axis::vertical)),
      back_(std::make_unique<BackLink>("BLOCK", help::Key::backToChain)) {
  a11y::makeGroup(*this, "Tone editor");
  back_->onClick = [this] {
    if (onBack) onBack();
  };
  column_.addAndMakeVisible(*back_);
  scroller_->setViewedComponent(&column_, false);
  scroller_->setFocusMargin(kBackGap);  // a focused control clears the row above and below it
  addAndMakeVisible(*scroller_);
  services_.chain.addListener(this);
  sync();
}

BlockDetail::~BlockDetail() { services_.chain.removeListener(this); }

void BlockDetail::chainChanged(const ChainState&) { sync(); }

void BlockDetail::componentMovedOrResized(juce::Component&, bool, bool wasResized) {
  if (wasResized) layout();
}

void BlockDetail::sync() {
  const auto found = find(services_.chain.state(), blockId_);
  if (found.item == nullptr) {
    // Drop a block that vanished: left alone it could reopen a dead view.
    if (onBack) onBack();
    return;
  }
  if (!gearHero_) {
    gearHero_ = std::make_unique<GearHeroStage>(*found.item);
    column_.addAndMakeVisible(*gearHero_);
  } else {
    gearHero_->update(*found.item);
  }

  if (!card_) {
    card_ = std::make_unique<BlockCard>(services_, *found.item, found.namDownstream);
    card_->onSwap = [this] {
      if (onSwap) onSwap(blockId_);
    };
    card_->onInfoVisible = [this](bool open) {
      infoOpen_ = open;
      layout();
    };
    card_->addComponentListener(this);
    column_.addAndMakeVisible(*card_);
  } else {
    card_->setBlock(*found.item, found.namDownstream);
  }

  if (found.item->tone.isPedal()) {
    const std::string ptype = found.item->tone.pedalTypeId.toStdString();
    if (!pedalPanel_ || pedalTypeId_ != ptype) {
      pedalTypeId_ = ptype;
      pedalPanel_ = std::make_unique<PedalParamsPanel>(services_, blockId_, pedalTypeId_);
      column_.addAndMakeVisible(*pedalPanel_);
    }
  } else {
    pedalPanel_.reset();
    pedalTypeId_.clear();
  }
  layout();
}

void BlockDetail::resized() { layout(); }

void BlockDetail::layout() {
  if (!card_) return;
  scroller_->setBounds(getLocalBounds());
  const int x = (getWidth() - BlockCard::kWidth) / 2;
  back_->setTopLeftPosition(x, kPadY);
  int y = back_->getBottom() + kBackGap;
  if (gearHero_) {
    gearHero_->setTopLeftPosition(x, y);
    y = gearHero_->getBottom() + 14;
  }
  card_->setTopLeftPosition(x, y);
  int contentBottom = card_->getBottom() + kPadY;
  if (pedalPanel_) {
    pedalPanel_->setTopLeftPosition(x, card_->getBottom() + 16);
    contentBottom = pedalPanel_->getBottom() + kPadY;
  }
  const bool needsScroll = infoOpen_ || (contentBottom > getHeight());
  column_.setSize(getWidth(), std::max(contentBottom, getHeight()));
  if (!needsScroll) scroller_->setViewPosition(0, 0);
}

}  // namespace t3k::ui
