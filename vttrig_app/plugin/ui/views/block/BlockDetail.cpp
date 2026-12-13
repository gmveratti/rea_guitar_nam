#include "BlockDetail.h"

#include <algorithm>

#include "core/Help.h"
#include "core/Theme.h"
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
  const int cardTop = back_->getBottom() + kBackGap;
  const int extraH = pedalPanel_ ? (pedalPanel_->getHeight() + 16) : 0;
  const int room = getHeight() - cardTop - kPadY - card_->getHeight() - extraH;
  card_->setTopLeftPosition(x, cardTop + std::max(0, room) / 2);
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
