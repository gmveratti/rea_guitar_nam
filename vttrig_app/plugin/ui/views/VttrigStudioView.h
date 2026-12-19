#pragma once

// VTTRIG Phase III Structural Studio View
// Replaces the TONE3000 tile-gallery with a genuine guitar rig studio layout:
//  - Left: Searchable Gear Library Sidebar (15 VTTRIG DSP pedals by category,
//    Local .NAM/.WAV loader, and on-demand TONE3000 Cloud browser button)
//  - Center: Wide Physical Equipment Stage (distinct physical aspect ratios for
//    Amp Head 2.3:1, Combo 1.42:1, Cabinet 1.08:1, and Stompbox 0.68:1, with
//    live interactive rotary knobs and clickable 3D footswitch)
//  - Bottom: Compact Always-Visible Signal Chain Bar (IN -> gear -> OUT)

#include <juce_gui_basics/juce_gui_basics.h>
#include <vttrig_dsp/pedal_factory.hpp>

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "block/VttrigGearArtwork.h"
#include "core/Theme.h"
#include "services/ChainStore.h"
#include "services/LocalFiles.h"
#include "services/Services.h"

namespace t3k::ui {

class VttrigStudioView : public juce::Component,
                         public juce::DragAndDropContainer,
                         private ChainStore::Listener,
                         private MeterStore::Listener {
 public:
  explicit VttrigStudioView(Services& services) : services_(services) {
    setupSidebar();
    setupCentralStage();
    setupChainBar();
    services_.chain.addListener(this);
    syncFromChain();
  }

  ~VttrigStudioView() override {
    if (gainDiagEnabled_) services_.meters.removeListener(this);
    services_.chain.removeListener(this);
    for (auto& k : stageKnobs_) k->setLookAndFeel(nullptr);
    libraryViewport_.setViewedComponent(nullptr, false);
    chainViewport_.setViewedComponent(nullptr, false);
  }

  void setGainDiagEnabled(bool enabled) {
    if (gainDiagEnabled_ == enabled) return;
    gainDiagEnabled_ = enabled;
    if (gainDiagEnabled_)
      services_.meters.addListener(this);
    else
      services_.meters.removeListener(this);
    gainDiagBtn_.setColour(juce::TextButton::buttonColourId,
                           gainDiagEnabled_ ? juce::Colour(0xff92400e) : juce::Colour(0xff171e29));
    gainDiagBtn_.setColour(juce::TextButton::textColourOffId,
                           gainDiagEnabled_ ? juce::Colour(0xfffef08a) : juce::Colour(0xff94a3b8));
    rebuildChainBar();
    repaint();
  }

  // Callbacks wired to ChainScreen
  std::function<void(ChainSide side, const std::string& targetBlockId)> onOpenTone3000Browser;
  std::function<void(const std::string& blockId)> onOpenFullInspector;

  void selectBlock(const std::string& blockId) {
    selectedBlockId_ = blockId;
    services_.chain.refresh(true);
    rebuildCentralControls();
    rebuildChainBar();
    repaint();
  }

  void refreshNow() {
    services_.chain.refresh(true);
    syncFromChain();
  }

  void paint(juce::Graphics& g) override {
    g.fillAll(juce::Colour(0xff0b0e13));

    // Sidebar background
    g.setColour(juce::Colour(0xff11161f));
    g.fillRect(sidebarBounds_);
    g.setColour(juce::Colour(0xff232c3b));
    g.drawVerticalLine(sidebarBounds_.getRight() - 1, 0.0f, static_cast<float>(getHeight()));

    // Central stage studio backdrop with subtle radial spotlight
    {
      juce::ColourGradient spot(juce::Colour(0xff1a2230), stageBounds_.getCentre().toFloat(),
                                juce::Colour(0xff0b0e13), stageBounds_.getBottomRight().toFloat(), true);
      g.setGradientFill(spot);
      g.fillRect(stageBounds_);
    }

    // Bottom signal chain bar background
    g.setColour(juce::Colour(0xff0f131b));
    g.fillRect(chainBarBounds_);
    g.setColour(juce::Colour(0xfff59e0b).withAlpha(0.32f));
    g.drawHorizontalLine(chainBarBounds_.getY(), static_cast<float>(chainBarBounds_.getX()),
                         static_cast<float>(chainBarBounds_.getRight()));

    // Sidebar header label
    g.setColour(juce::Colour(0xfff59e0b));
    g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
    g.drawText("VTTRIG GEAR LIBRARY", sidebarBounds_.getX() + 12, sidebarBounds_.getY() + 8,
               sidebarBounds_.getWidth() - 24, 18, juce::Justification::centredLeft);

    // Draw selected equipment on the Central Stage
    paintCentralStage(g);

    // Signal chain IN / OUT labels
    g.setColour(juce::Colour(0xff94a3b8));
    g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    g.drawText("IN", chainBarBounds_.getX() + 6, chainBarBounds_.getY() + 6, 26,
               chainBarBounds_.getHeight() - 12, juce::Justification::centred);
    g.drawText("OUT", chainBarBounds_.getRight() - 34, chainBarBounds_.getY() + 6, 30,
               chainBarBounds_.getHeight() - 34, juce::Justification::centred);
  }

  void resized() override {
    auto r = getLocalBounds();
    const int sideW = std::clamp(r.getWidth() / 4, 195, 230);
    sidebarBounds_ = r.removeFromLeft(sideW);

    const int chainH = 98;
    chainBarBounds_ = r.removeFromBottom(chainH);
    stageBounds_ = r;

    // Layout sidebar
    auto sb = sidebarBounds_.reduced(10, 8);
    sb.removeFromTop(22);  // title
    auto actionRow = sb.removeFromTop(28);
    const int halfW = (actionRow.getWidth() - 6) / 2;
    loadLocalBtn_.setBounds(actionRow.removeFromLeft(halfW));
    actionRow.removeFromLeft(6);
    tone3000Btn_.setBounds(actionRow);

    sb.removeFromTop(6);
    searchBox_.setBounds(sb.removeFromTop(26));
    sb.removeFromTop(5);
    starterRigBox_.setBounds(sb.removeFromTop(24));
    sb.removeFromTop(5);
    auto pillRow = sb.removeFromTop(22);
    const int nPills = static_cast<int>(categoryPills_.size());
    if (nPills > 0) {
      const int pw = (pillRow.getWidth() - (nPills - 1) * 3) / nPills;
      for (int i = 0; i < nPills; ++i) {
        categoryPills_[static_cast<size_t>(i)]->setBounds(pillRow.removeFromLeft(pw));
        if (i + 1 < nPills) pillRow.removeFromLeft(3);
      }
    }
    sb.removeFromTop(6);
    libraryViewport_.setBounds(sb);
    layoutLibraryList();

    // Layout bottom chain bar
    auto cb = chainBarBounds_.reduced(34, 8);
    auto diagStrip = cb.removeFromRight(68);
    gainDiagBtn_.setBounds(diagStrip.removeFromBottom(24).reduced(2, 0));
    chainViewport_.setBounds(cb);
    layoutChainItems();

    // Layout central stage interactive controls
    layoutCentralControls();
  }

 private:
  // ---- Sidebar Library ----
  void setupSidebar() {
    auto styleBtn = [](juce::TextButton& b, juce::Colour bg, juce::Colour fg) {
      b.setColour(juce::TextButton::buttonColourId, bg);
      b.setColour(juce::TextButton::textColourOffId, fg);
      b.setColour(juce::TextButton::textColourOnId, fg);
    };

    loadLocalBtn_.setButtonText("+ NAM / IR");
    styleBtn(loadLocalBtn_, juce::Colour(0xff1e293b), juce::Colour(0xfff8fafc));
    loadLocalBtn_.onClick = [this] {
      services_.localFiles.pick(firstInsertId(), LocalFiles::Kind::file, *this);
    };
    addAndMakeVisible(loadLocalBtn_);

    tone3000Btn_.setButtonText("TONE3000");
    styleBtn(tone3000Btn_, juce::Colour(0xff2a2010), juce::Colour(0xfff59e0b));
    tone3000Btn_.onClick = [this] {
      if (onOpenTone3000Browser) onOpenTone3000Browser(ChainSide::left, firstInsertId());
    };
    addAndMakeVisible(tone3000Btn_);

    searchBox_.setTextToShowWhenEmpty("Search pedals & gear...", juce::Colour(0xff64748b));
    searchBox_.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff0b0e13));
    searchBox_.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff2b3546));
    searchBox_.setColour(juce::TextEditor::focusedOutlineColourId, juce::Colour(0xfff59e0b));
    searchBox_.setColour(juce::TextEditor::textColourId, juce::Colour(0xfff8fafc));
    searchBox_.onTextChange = [this] { rebuildLibraryList(); };
    addAndMakeVisible(searchBox_);

    // 5 curated factory starter pedal rigs (preserve any loaded NAM/IR blocks)
    starterRigBox_.setTextWhenNothingSelected("Starter Pedal Rigs...");
    starterRigBox_.addItem("Blues Drive + Spring", 1);
    starterRigBox_.addItem("Classic Rock Crunch", 2);
    starterRigBox_.addItem("British Lead Boost", 3);
    starterRigBox_.addItem("Funk Auto-Wah", 4);
    starterRigBox_.addItem("Ambient Swell", 5);
    starterRigBox_.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff171e29));
    starterRigBox_.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff2b3546));
    starterRigBox_.setColour(juce::ComboBox::textColourId, juce::Colour(0xfff59e0b));
    starterRigBox_.onChange = [this] {
      const int sel = starterRigBox_.getSelectedId();
      if (sel >= 1 && sel <= 5) {
        applyFactoryStarterRig(sel);
        starterRigBox_.setSelectedId(0, juce::dontSendNotification);
      }
    };
    addAndMakeVisible(starterRigBox_);

    const std::pair<const char*, const char*> pills[] = {
        {"ALL", ""}, {"DRV", "Drive"}, {"DYN", "Dynamics"}, {"MOD", "Modulation"}, {"TIME", "Time"}};
    for (const auto& [label, cat] : pills) {
      auto b = std::make_unique<juce::TextButton>(label);
      b->setClickingTogglesState(false);
      const juce::String catStr(cat);
      b->onClick = [this, catStr] {
        activeCategoryFilter_ = catStr;
        updateCategoryPillStyles();
        rebuildLibraryList();
      };
      addAndMakeVisible(*b);
      categoryPills_.push_back(std::move(b));
    }
    updateCategoryPillStyles();

    libraryViewport_.setViewedComponent(&libraryContent_, false);
    libraryViewport_.setScrollBarsShown(true, false);
    addAndMakeVisible(libraryViewport_);
    rebuildLibraryList();
  }

  void updateCategoryPillStyles() {
    const char* cats[] = {"", "Drive", "Dynamics", "Modulation", "Time"};
    for (size_t i = 0; i < categoryPills_.size() && i < 5; ++i) {
      const bool active = (activeCategoryFilter_ == cats[i]);
      categoryPills_[i]->setColour(juce::TextButton::buttonColourId,
                                   active ? juce::Colour(0xfff59e0b) : juce::Colour(0xff171e29));
      categoryPills_[i]->setColour(juce::TextButton::textColourOffId,
                                   active ? juce::Colour(0xff0b0e13) : juce::Colour(0xff94a3b8));
    }
  }

  void rebuildLibraryList() {
    libraryRows_.clear();
    libraryHeaders_.clear();
    const juce::String query = searchBox_.getText().trim().toLowerCase();
    const char* categories[] = {"Dynamics", "Drive", "Tone", "Modulation", "Time"};
    const auto& catalog = vttrig::dsp::pedalCatalog();

    for (const char* cat : categories) {
      if (activeCategoryFilter_.isNotEmpty() && activeCategoryFilter_ != cat) continue;
      std::vector<vttrig::dsp::PedalCatalogEntry> matches;
      for (const auto& entry : catalog) {
        if (juce::String(entry.category) != cat) continue;
        if (query.isEmpty() || juce::String(entry.displayName).toLowerCase().contains(query) ||
            juce::String(entry.id).toLowerCase().contains(query) ||
            juce::String(entry.category).toLowerCase().contains(query)) {
          matches.push_back(entry);
        }
      }
      if (matches.empty()) continue;

      auto hdr = std::make_unique<juce::Label>();
      hdr->setText(juce::String(cat).toUpperCase(), juce::dontSendNotification);
      hdr->setColour(juce::Label::textColourId, juce::Colour(0xff94a3b8));
      hdr->setFont(juce::FontOptions(10.0f, juce::Font::bold));
      libraryContent_.addAndMakeVisible(*hdr);
      libraryHeaders_.push_back({std::move(hdr), static_cast<int>(libraryRows_.size())});

      for (const auto& entry : matches) {
        auto btn = std::make_unique<juce::TextButton>("+  " + juce::String(entry.displayName));
        btn->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff171e29));
        btn->setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff232d3f));
        btn->setColour(juce::TextButton::textColourOffId, juce::Colour(0xffe2e8f0));
        const std::string pid = entry.id;
        btn->onClick = [this, pid] {
          const std::string newId = services_.backend.addPedalBlock(pid, firstInsertId());
          if (!newId.empty()) selectedBlockId_ = newId;
          services_.chain.refresh(true);
        };
        libraryContent_.addAndMakeVisible(*btn);
        libraryRows_.push_back(std::move(btn));
      }
    }
    layoutLibraryList();
  }

  void layoutLibraryList() {
    const int w = std::max(120, libraryViewport_.getWidth() - 10);
    int y = 2;
    size_t hdrIdx = 0;
    for (size_t i = 0; i < libraryRows_.size(); ++i) {
      while (hdrIdx < libraryHeaders_.size() && libraryHeaders_[hdrIdx].beforeRow == static_cast<int>(i)) {
        libraryHeaders_[hdrIdx].label->setBounds(2, y, w - 4, 18);
        y += 20;
        ++hdrIdx;
      }
      libraryRows_[i]->setBounds(2, y, w - 4, 26);
      y += 30;
    }
    libraryContent_.setSize(w, std::max(y + 8, libraryViewport_.getHeight()));
  }

  // ---- Central Stage ----
  void setupCentralStage() {
    auto styleAction = [](juce::TextButton& b, juce::Colour bg, juce::Colour fg) {
      b.setColour(juce::TextButton::buttonColourId, bg);
      b.setColour(juce::TextButton::textColourOffId, fg);
    };

    stagePowerBtn_.setButtonText("BYPASS");
    styleAction(stagePowerBtn_, juce::Colour(0xff14532d), juce::Colour(0xff4ade80));
    stagePowerBtn_.onClick = [this] {
      if (const auto* item = findSelectedItem()) {
        services_.chain.setBlockParam(item->blockId, "enabled", !item->params.enabled);
      }
    };
    addChildComponent(stagePowerBtn_);

    stageEqBtn_.setButtonText("EQ / INSPECT");
    styleAction(stageEqBtn_, juce::Colour(0xff1e293b), juce::Colour(0xfff8fafc));
    stageEqBtn_.onClick = [this] {
      if (!selectedBlockId_.empty() && onOpenFullInspector) onOpenFullInspector(selectedBlockId_);
    };
    addChildComponent(stageEqBtn_);

    stageSwapBtn_.setButtonText("SWAP");
    styleAction(stageSwapBtn_, juce::Colour(0xff1e293b), juce::Colour(0xfff59e0b));
    stageSwapBtn_.onClick = [this] {
      if (!selectedBlockId_.empty() && onOpenTone3000Browser)
        onOpenTone3000Browser(ChainSide::left, selectedBlockId_);
    };
    addChildComponent(stageSwapBtn_);

    stageMoveLeftBtn_.setButtonText("<");
    styleAction(stageMoveLeftBtn_, juce::Colour(0xff1e293b), juce::Colour(0xffe2e8f0));
    stageMoveLeftBtn_.onClick = [this] { moveSelectedBlock(-1); };
    addChildComponent(stageMoveLeftBtn_);

    stageMoveRightBtn_.setButtonText(">");
    styleAction(stageMoveRightBtn_, juce::Colour(0xff1e293b), juce::Colour(0xffe2e8f0));
    stageMoveRightBtn_.onClick = [this] { moveSelectedBlock(+1); };
    addChildComponent(stageMoveRightBtn_);

    stageDupBtn_.setButtonText("DUP");
    styleAction(stageDupBtn_, juce::Colour(0xff1e293b), juce::Colour(0xffcbd5e1));
    stageDupBtn_.onClick = [this] {
      if (const auto* item = findSelectedItem()) {
        if (item->tone.isPedal()) {
          const std::string copyId =
              services_.backend.addPedalBlock(item->tone.pedalTypeId.toStdString(), firstInsertId());
          if (!copyId.empty()) selectedBlockId_ = copyId;
          services_.chain.refresh(true);
        } else {
          const int count = static_cast<int>(services_.chain.state().lane(ChainSide::left).size());
          const std::string copyId =
              services_.chain.duplicateBlock(item->blockId, ChainSide::left, count);
          if (!copyId.empty()) selectedBlockId_ = copyId;
        }
      }
    };
    addChildComponent(stageDupBtn_);

    stageRemoveBtn_.setButtonText("REMOVE");
    styleAction(stageRemoveBtn_, juce::Colour(0xff451a1a), juce::Colour(0xfffca5a5));
    stageRemoveBtn_.onClick = [this] {
      if (!selectedBlockId_.empty()) {
        services_.chain.removeBlock(selectedBlockId_);
        selectedBlockId_.clear();
      }
    };
    addChildComponent(stageRemoveBtn_);

    // Empty-stage quick starter buttons
    emptyAddDriveBtn_.setButtonText("+ Add Green Drive");
    styleAction(emptyAddDriveBtn_, juce::Colour(0xff166534), juce::Colour(0xfff8fafc));
    emptyAddDriveBtn_.onClick = [this] {
      selectedBlockId_ = services_.backend.addPedalBlock("VTTDRIVE", firstInsertId());
      services_.chain.refresh(true);
    };
    addChildComponent(emptyAddDriveBtn_);

    emptyLoadNamBtn_.setButtonText("+ Load Local .NAM / .WAV");
    styleAction(emptyLoadNamBtn_, juce::Colour(0xff1e293b), juce::Colour(0xfff8fafc));
    emptyLoadNamBtn_.onClick = [this] { loadLocalBtn_.triggerClick(); };
    addChildComponent(emptyLoadNamBtn_);

    emptyBrowseT3kBtn_.setButtonText("Browse TONE3000");
    styleAction(emptyBrowseT3kBtn_, juce::Colour(0xff2a2010), juce::Colour(0xfff59e0b));
    emptyBrowseT3kBtn_.onClick = [this] { tone3000Btn_.triggerClick(); };
    addChildComponent(emptyBrowseT3kBtn_);

    // Transparent hit button over the stompbox 3D footswitch
    footswitchBtn_.setAlpha(0.0f);
    footswitchBtn_.onClick = [this] { stagePowerBtn_.triggerClick(); };
    addChildComponent(footswitchBtn_);
  }

  void rebuildCentralControls() {
    stageKnobs_.clear();
    stageKnobLabels_.clear();
    const auto* item = findSelectedItem();
    const bool hasItem = (item != nullptr);

    stagePowerBtn_.setVisible(hasItem);
    stageEqBtn_.setVisible(hasItem);
    stageSwapBtn_.setVisible(hasItem && !item->tone.isPedal());
    stageMoveLeftBtn_.setVisible(hasItem);
    stageMoveRightBtn_.setVisible(hasItem);
    stageDupBtn_.setVisible(hasItem);
    stageRemoveBtn_.setVisible(hasItem);

    emptyAddDriveBtn_.setVisible(!hasItem);
    emptyLoadNamBtn_.setVisible(!hasItem);
    emptyBrowseT3kBtn_.setVisible(!hasItem);
    footswitchBtn_.setVisible(hasItem && item->tone.isPedal());

    if (!hasItem) {
      layoutCentralControls();
      return;
    }

    stagePowerBtn_.setButtonText(item->params.enabled ? "ACTIVE" : "BYPASSED");
    stagePowerBtn_.setColour(juce::TextButton::buttonColourId,
                             item->params.enabled ? juce::Colour(0xff14532d) : juce::Colour(0xff27272a));
    stagePowerBtn_.setColour(juce::TextButton::textColourOffId,
                             item->params.enabled ? juce::Colour(0xff4ade80) : juce::Colour(0xff94a3b8));

    auto makeKnob = [this](const juce::String& name, const juce::String& suffix,
                           double lo, double hi, double step, double val,
                           std::function<void(double)> onChange) {
      auto s = std::make_unique<juce::Slider>(juce::Slider::RotaryHorizontalVerticalDrag,
                                              juce::Slider::TextBoxBelow);
      s->setRange(lo, hi, step);
      s->setValue(val, juce::dontSendNotification);
      if (suffix.isNotEmpty()) s->setTextValueSuffix(" " + suffix);
      s->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 16);
      s->setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xfff59e0b));
      s->setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff334155));
      s->setColour(juce::Slider::thumbColourId, juce::Colour(0xfff8fafc));
      s->setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffe2e8f0));
      s->setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
      s->setLookAndFeel(&knobLnf_);
      s->onValueChange = [raw = s.get(), fn = std::move(onChange)] { fn(raw->getValue()); };
      addAndMakeVisible(*s);
      stageKnobs_.push_back(std::move(s));

      auto l = std::make_unique<juce::Label>();
      l->setText(name.toUpperCase(), juce::dontSendNotification);
      l->setJustificationType(juce::Justification::centred);
      l->setColour(juce::Label::textColourId, juce::Colour(0xffcbd5e1));
      l->setFont(juce::FontOptions(10.0f, juce::Font::bold));
      addAndMakeVisible(*l);
      stageKnobLabels_.push_back(std::move(l));
    };

    const std::string bid = item->blockId;
    if (item->tone.isPedal()) {
      auto proto = vttrig::dsp::createPedalById(item->tone.pedalTypeId.toStdString());
      if (proto != nullptr) {
        for (const auto& desc : proto->paramDescriptors()) {
          const float cur = services_.backend.getPedalParameter(bid, desc.id);
          const std::string pid = desc.id;
          makeKnob(desc.name, desc.unit, desc.minValue, desc.maxValue,
                   desc.isChoice ? 1.0 : 0.1, cur,
                   [this, bid, pid](double v) {
                     services_.backend.setPedalParameter(bid, pid, static_cast<float>(v));
                   });
        }
      }
    } else {
      // Real NAM / IR external controls (never faking captured amp EQ!)
      const double inDb = (item->params.inputGain - 0.5) * 48.0;
      const double outDb = (item->params.outputGain - 0.5) * 48.0;
      const double mixPct = item->params.mix * 100.0;
      makeKnob("Input", "dB", -24.0, 24.0, 0.1, inDb, [this, bid](double db) {
        services_.chain.setBlockParam(bid, "inputGain", (db / 48.0) + 0.5);
      });
      makeKnob("Output", "dB", -24.0, 24.0, 0.1, outDb, [this, bid](double db) {
        services_.chain.setBlockParam(bid, "outputGain", (db / 48.0) + 0.5);
      });
      makeKnob("Mix", "%", 0.0, 100.0, 1.0, mixPct, [this, bid](double pct) {
        services_.chain.setBlockParam(bid, "mix", pct * 0.01);
      });
    }
    layoutCentralControls();
  }

  void layoutCentralControls() {
    auto area = stageBounds_.reduced(16, 10);
    const auto* item = findSelectedItem();

    if (item == nullptr) {
      auto row = area.withSizeKeepingCentre(std::min(500, area.getWidth()), 36).translated(0, 42);
      const int bw = (row.getWidth() - 16) / 3;
      emptyAddDriveBtn_.setBounds(row.removeFromLeft(bw));
      row.removeFromLeft(8);
      emptyLoadNamBtn_.setBounds(row.removeFromLeft(bw));
      row.removeFromLeft(8);
      emptyBrowseT3kBtn_.setBounds(row);
      return;
    }

    // Top-right action toolbar
    auto topBar = area.removeFromTop(26);
    stageRemoveBtn_.setBounds(topBar.removeFromRight(66));
    topBar.removeFromRight(5);
    stageDupBtn_.setBounds(topBar.removeFromRight(42));
    topBar.removeFromRight(5);
    stageMoveRightBtn_.setBounds(topBar.removeFromRight(24));
    topBar.removeFromRight(3);
    stageMoveLeftBtn_.setBounds(topBar.removeFromRight(24));
    topBar.removeFromRight(5);
    stageEqBtn_.setBounds(topBar.removeFromRight(88));
    topBar.removeFromRight(5);
    if (stageSwapBtn_.isVisible()) {
      stageSwapBtn_.setBounds(topBar.removeFromRight(52));
      topBar.removeFromRight(5);
    }
    stagePowerBtn_.setBounds(topBar.removeFromRight(72));

    // Bottom interactive knobs row (below physical gear artwork)
    auto knobArea = area.removeFromBottom(100);
    knobHeaderBounds_ = knobArea.removeFromTop(14);
    const int n = static_cast<int>(stageKnobs_.size());
    if (n > 0) {
      const int cellW = std::min(92, knobArea.getWidth() / n);
      const int totalW = cellW * n;
      int x = knobArea.getCentreX() - totalW / 2;
      for (int i = 0; i < n; ++i) {
        stageKnobLabels_[static_cast<size_t>(i)]->setBounds(x, knobArea.getY(), cellW, 14);
        stageKnobs_[static_cast<size_t>(i)]->setBounds(x, knobArea.getY() + 14, cellW, 70);
        x += cellW;
      }
    }

    // Compute physical equipment rect inside remaining central space
    area.removeFromTop(6);
    area.removeFromBottom(6);
    const auto gear = vttrig_art::classifyChainItem(*item);
    gearRect_ = vttrig_art::fitPhysicalRect(area.toFloat(), gear.visualStyle.chassisType);

    if (footswitchBtn_.isVisible()) {
      const float swY = gearRect_.getBottom() - gearRect_.getHeight() * 0.14f;
      footswitchBtn_.setBounds(
          juce::Rectangle<float>(gearRect_.getCentreX() - 22.0f, swY - 22.0f, 44.0f, 44.0f)
              .toNearestInt());
    }
  }

  void paintCentralStage(juce::Graphics& g) {
    const auto* item = findSelectedItem();
    if (item == nullptr) {
      auto c = stageBounds_.reduced(24);
      g.setColour(juce::Colour(0xfff59e0b));
      g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
      g.drawText("VTTRIG GUITAR STUDIO", c.withHeight(30).withCentre(c.getCentre().translated(0, -34)),
                 juce::Justification::centred);
      g.setColour(juce::Colour(0xff94a3b8));
      g.setFont(juce::FontOptions(13.0f));
      g.drawText("Select a pedal from the Gear Library on the left, load a local .NAM / .WAV, or browse TONE3000.",
                 c.withHeight(24).withCentre(c.getCentre().translated(0, -6)),
                 juce::Justification::centred);
      return;
    }

    const auto gear = vttrig_art::classifyChainItem(*item);
    // Top-left gear title & honest classification badge
    auto titleArea = stageBounds_.reduced(16, 10).removeFromTop(26).removeFromLeft(360);
    g.setColour(juce::Colour(0xfff59e0b));
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    const juce::String meta =
        item->tone.isPedal()
            ? ("VTTRIG DSP  |  " + juce::String(gear.visualStyle.badgeText))
            : (juce::String(gear.brand).toUpperCase() + "  |  " +
               juce::String(std::string(vttrig::gear::toString(gear.equipmentType))).toUpperCase() +
               (gear.hasCabinet ? " (INCLUDES CAB)" : (gear.needsExternalCabinet() ? " (PAIR WITH IR)" : "")));
    g.drawText(meta, titleArea.removeFromTop(12), juce::Justification::centredLeft, true);
    g.setColour(theme::kWhite);
    g.setFont(juce::FontOptions(13.5f, juce::Font::bold));
    g.drawText(item->tone.title, titleArea, juce::Justification::centredLeft, true);

    // Draw the physical gear artwork in its authentic aspect ratio
    vttrig_art::drawGearVisual(g, gearRect_, gear, item->tone.title, item->params.enabled,
                               /*heroMode=*/true, /*leaveKnobSpaceForInteractiveControls=*/false);

    // Optional live per-block Gain Staging diagnostic HUD on Central Stage
    if (gainDiagEnabled_) {
      const float inDb = services_.meters.level(MeterStore::blockInId(item->blockId));
      const float outDb = services_.meters.level(MeterStore::blockOutId(item->blockId));
      const bool clip = services_.meters.clipped(MeterStore::blockOutId(item->blockId)) || outDb >= -0.5f;
      const float deltaDb = outDb - inDb;
      auto hud = juce::Rectangle<int>(stageBounds_.getX() + 16, stageBounds_.getY() + 40, 290, 20);
      g.setColour(clip ? juce::Colour(0xff7f1d1d) : juce::Colour(0xff111827));
      g.fillRoundedRectangle(hud.toFloat(), 4.0f);
      g.setColour(clip ? juce::Colour(0xffef4444) : juce::Colour(0xfff59e0b).withAlpha(0.55f));
      g.drawRoundedRectangle(hud.toFloat(), 4.0f, 1.0f);
      g.setColour(clip ? juce::Colour(0xfffecaca) : juce::Colour(0xffe2e8f0));
      g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
      const juce::String txt =
          "GAIN DIAG  |  IN " + juce::String(inDb, 1) + " dB  ->  OUT " + juce::String(outDb, 1) +
          " dB (" + (deltaDb >= 0.0f ? "+" : "") + juce::String(deltaDb, 1) + " dB)" +
          (clip ? "  CLIP!" : "");
      g.drawText(txt, hud.reduced(6, 0), juce::Justification::centredLeft, true);
    }

    // Honest DSP controls caption above interactive knobs
    g.setColour(juce::Colour(0xff64748b));
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    const juce::String caption =
        item->tone.isPedal()
            ? "PEDAL PARAMETERS (LIVE DSP)"
            : "EXTERNAL BLOCK DSP (NAM CAPTURE SNAPSHOT - NOT CAPTURED AMP KNOBS)";
    g.drawText(caption, knobHeaderBounds_, juce::Justification::centred);
  }

  // ---- Bottom Compact Signal Chain Bar (with Drag & Drop Reordering) ----
  class ChainSlotButton : public juce::Component, public juce::DragAndDropTarget {
   public:
    ChainSlotButton(ChainItem item, bool selected, bool showGainDiag, MeterStore& meters,
                    std::function<void()> onSelect,
                    std::function<void()> onToggleBypass,
                    std::function<void(const std::string& draggedId)> onDropBefore)
        : item_(std::move(item)),
          selected_(selected),
          showGainDiag_(showGainDiag),
          meters_(meters),
          onSelect_(std::move(onSelect)),
          onToggleBypass_(std::move(onToggleBypass)),
          onDropBefore_(std::move(onDropBefore)) {
      setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }
    void mouseDown(const juce::MouseEvent& e) override {
      dragStarted_ = false;
      downPos_ = e.getPosition();
    }
    void mouseDrag(const juce::MouseEvent& e) override {
      if (!dragStarted_ && e.getPosition().getDistanceFrom(downPos_) > 6) {
        dragStarted_ = true;
        if (auto* dnd = juce::DragAndDropContainer::findParentDragContainerFor(this)) {
          dnd->startDragging(juce::String("vttrig-block:") + item_.blockId, this);
        }
      }
    }
    void mouseUp(const juce::MouseEvent& e) override {
      if (dragStarted_) return;
      if (e.mods.isRightButtonDown()) {
        if (onToggleBypass_) onToggleBypass_();
      } else {
        if (onSelect_) onSelect_();
      }
    }
    bool isInterestedInDragSource(const SourceDetails& details) override {
      const auto s = details.description.toString();
      return s.startsWith("vttrig-block:") &&
             s.fromFirstOccurrenceOf(":", false, false) != juce::String(item_.blockId);
    }
    void itemDragEnter(const SourceDetails&) override {
      dropHighlight_ = true;
      repaint();
    }
    void itemDragExit(const SourceDetails&) override {
      dropHighlight_ = false;
      repaint();
    }
    void itemDropped(const SourceDetails& details) override {
      dropHighlight_ = false;
      repaint();
      const std::string srcId =
          details.description.toString().fromFirstOccurrenceOf(":", false, false).toStdString();
      if (onDropBefore_ && !srcId.empty()) onDropBefore_(srcId);
    }
    void paint(juce::Graphics& g) override {
      auto b = getLocalBounds().toFloat().reduced(1.5f);
      const auto gear = vttrig_art::classifyChainItem(item_);
      vttrig_art::drawGearVisual(g, b, gear, item_.tone.title, item_.params.enabled, false, false);
      if (selected_) {
        g.setColour(juce::Colour(0xfff59e0b));
        g.drawRoundedRectangle(b, 6.0f, 2.2f);
      }
      if (dropHighlight_) {
        g.setColour(juce::Colour(0xff38bdf8));
        g.fillRect(0.0f, 4.0f, 3.0f, static_cast<float>(getHeight()) - 8.0f);
      }
      if (showGainDiag_) {
        const float inDb = meters_.level(MeterStore::blockInId(item_.blockId));
        const float outDb = meters_.level(MeterStore::blockOutId(item_.blockId));
        const bool clip = meters_.clipped(MeterStore::blockOutId(item_.blockId)) || outDb >= -0.5f;
        // Mini vertical in/out bars on left and right edges
        const float inNorm = std::clamp((inDb + 60.0f) / 60.0f, 0.0f, 1.0f);
        const float outNorm = std::clamp((outDb + 60.0f) / 60.0f, 0.0f, 1.0f);
        const float barH = b.getHeight() - 16.0f;
        g.setColour(juce::Colour(0xff38bdf8).withAlpha(0.85f));
        g.fillRect(b.getX() + 2.0f, b.getBottom() - 4.0f - barH * inNorm, 3.0f, barH * inNorm);
        const juce::Colour outCol = clip ? juce::Colour(0xffef4444)
                                         : (outDb >= -6.0f ? juce::Colour(0xfff59e0b) : juce::Colour(0xff22c55e));
        g.setColour(outCol.withAlpha(0.92f));
        g.fillRect(b.getRight() - 5.0f, b.getBottom() - 4.0f - barH * outNorm, 3.0f, barH * outNorm);

        // Top numeric dB pill
        auto pill = b.withHeight(13.0f).reduced(5.0f, 1.0f);
        g.setColour(clip ? juce::Colour(0xff991b1b) : juce::Colour(0xd90b0e13));
        g.fillRoundedRectangle(pill, 3.0f);
        g.setColour(clip ? juce::Colour(0xfffef2f2) : outCol);
        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        const juce::String lbl = clip ? "CLIP" : (juce::String(static_cast<int>(std::lround(outDb))) + " dB");
        g.drawText(lbl, pill.toNearestInt(), juce::Justification::centred, false);
      }
    }

   private:
    ChainItem item_;
    bool selected_ = false;
    bool showGainDiag_ = false;
    MeterStore& meters_;
    bool dragStarted_ = false;
    bool dropHighlight_ = false;
    juce::Point<int> downPos_;
    std::function<void()> onSelect_;
    std::function<void()> onToggleBypass_;
    std::function<void(const std::string&)> onDropBefore_;
  };

  void setupChainBar() {
    chainViewport_.setViewedComponent(&chainContent_, false);
    chainViewport_.setScrollBarsShown(false, true);
    addAndMakeVisible(chainViewport_);

    chainQuickAddBtn_.setButtonText("+");
    chainQuickAddBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1e293b));
    chainQuickAddBtn_.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff59e0b));
    chainQuickAddBtn_.onClick = [this] {
      if (onOpenTone3000Browser) onOpenTone3000Browser(ChainSide::left, firstInsertId());
    };
    chainContent_.addAndMakeVisible(chainQuickAddBtn_);

    gainDiagBtn_.setButtonText("GAIN DIAG");
    gainDiagBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff171e29));
    gainDiagBtn_.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff94a3b8));
    gainDiagBtn_.onClick = [this] { setGainDiagEnabled(!gainDiagEnabled_); };
    addAndMakeVisible(gainDiagBtn_);
  }

  void meterChanged(const juce::String&) override {
    if (!gainDiagEnabled_) return;
    for (auto& s : chainSlots_) s.comp->repaint();
    repaint(stageBounds_.getX(), stageBounds_.getY(), 330, 72);
  }

  void applyFactoryStarterRig(int rigId) {
    struct PedalSpec {
      const char* id;
      std::vector<std::pair<const char*, float>> params;
    };
    std::vector<PedalSpec> prePedals;
    std::vector<PedalSpec> postPedals;

    if (rigId == 1) {  // Blues Drive + Spring
      prePedals = {{"VTTCOMP", {{"sustain", 45.0f}}},
                   {"VTTDRIVE", {{"drive", 42.0f}, {"tone", 58.0f}, {"level", 0.0f}}}};
      postPedals = {{"VTTSPRING", {{"dwell", 55.0f}, {"decay", 62.0f}, {"mix", 32.0f}}}};
    } else if (rigId == 2) {  // Classic Rock Crunch
      prePedals = {{"VTTGATE", {{"threshold", -52.0f}}},
                   {"VTTKLON", {{"gain", 48.0f}, {"treble", 55.0f}, {"level", 0.0f}}}};
      postPedals = {{"VTTDELAY", {{"time", 340.0f}, {"feedback", 28.0f}, {"mix", 22.0f}}},
                    {"VTTPLATE", {{"decay", 1.9f}, {"mix", 24.0f}}}};
    } else if (rigId == 3) {  // British Lead Boost
      prePedals = {{"VTTGATE", {{"threshold", -50.0f}}},
                   {"VTTTREBLE", {{"boost", 14.0f}, {"range", 72.0f}, {"level", 0.0f}}}};
      postPedals = {{"VTTCHORUS", {{"mix", 28.0f}}},
                    {"VTTDELAY", {{"time", 420.0f}, {"feedback", 34.0f}, {"mix", 28.0f}}},
                    {"VTTPLATE", {{"decay", 2.4f}, {"mix", 30.0f}}}};
    } else if (rigId == 4) {  // Funk Auto-Wah
      prePedals = {{"VTTCOMP", {{"sustain", 60.0f}}},
                   {"VTTAUTOWAH", {{"sensitivity", 72.0f}, {"resonance", 62.0f}, {"range", 74.0f}}},
                   {"VTTEQ", {}}};
      postPedals = {{"VTTSPRING", {{"dwell", 45.0f}, {"mix", 22.0f}}}};
    } else {  // 5: Ambient Swell
      prePedals = {{"VTTCOMP", {{"sustain", 55.0f}}},
                   {"VTTUNIVIBE", {{"speed", 1.4f}, {"intensity", 72.0f}}}};
      postPedals = {{"VTTCHORUS", {{"mix", 42.0f}}},
                    {"VTTDELAY", {{"time", 480.0f}, {"feedback", 45.0f}, {"mix", 35.0f}}},
                    {"VTTPLATE", {{"decay", 4.2f}, {"mix", 45.0f}}}};
    }

    // Preserve any existing NAM / IR blocks while replacing previous pedals
    std::vector<std::string> existingNonPedalIds;
    std::vector<std::string> oldPedalIds;
    for (const auto& item : services_.chain.state().lane(ChainSide::left)) {
      if (item.isInsert) continue;
      if (item.tone.isPedal())
        oldPedalIds.push_back(item.blockId);
      else
        existingNonPedalIds.push_back(item.blockId);
    }
    for (const auto& pid : oldPedalIds) services_.chain.removeBlock(pid);

    std::vector<std::string> orderedIds;
    std::string heroId;
    auto spawnList = [&](const std::vector<PedalSpec>& specs, bool pickHero) {
      for (const auto& spec : specs) {
        const std::string bid = services_.backend.addPedalBlock(spec.id, firstInsertId());
        if (!bid.empty()) {
          for (const auto& [k, v] : spec.params) services_.backend.setPedalParameter(bid, k, v);
          orderedIds.push_back(bid);
          if (pickHero) heroId = bid;
        }
      }
    };

    spawnList(prePedals, true);
    for (const auto& nid : existingNonPedalIds) orderedIds.push_back(nid);
    spawnList(postPedals, false);

    services_.chain.refresh(true);
    if (orderedIds.size() > 1) services_.chain.reorderBlocks(orderedIds);
    if (!heroId.empty()) selectBlock(heroId);
  }

  void rebuildChainBar() {
    chainSlots_.clear();
    const auto& lane = services_.chain.state().lane(ChainSide::left);
    for (const auto& item : lane) {
      if (item.isInsert) continue;
      const bool sel = (item.blockId == selectedBlockId_);
      const std::string bid = item.blockId;
      const bool curEnabled = item.params.enabled;
      auto slot = std::make_unique<ChainSlotButton>(
          item, sel, gainDiagEnabled_, services_.meters,
          [this, bid] { selectBlock(bid); },
          [this, bid, curEnabled] { services_.chain.setBlockParam(bid, "enabled", !curEnabled); },
          [this, bid](const std::string& draggedId) { reorderBlockBefore(draggedId, bid); });
      chainContent_.addAndMakeVisible(*slot);
      chainSlots_.push_back({std::move(slot), vttrig_art::classifyChainItem(item).visualStyle.chassisType});
    }
    layoutChainItems();
  }

  // Sleek metallic rotary knob LookAndFeel matching VTTRIG's faceplate
  class VttrigKnobLookAndFeel : public juce::LookAndFeel_V4 {
   public:
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider&) override {
      const float r = std::min(width, height) * 0.42f;
      const float cx = x + width * 0.5f;
      const float cy = y + height * 0.5f;
      const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

      // Background track arc
      juce::Path bgArc;
      bgArc.addCentredArc(cx, cy, r + 3.5f, r + 3.5f, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
      g.setColour(juce::Colour(0xff27303f));
      g.strokePath(bgArc, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

      // Active amber arc
      juce::Path valArc;
      valArc.addCentredArc(cx, cy, r + 3.5f, r + 3.5f, 0.0f, rotaryStartAngle, angle, true);
      g.setColour(juce::Colour(0xfff59e0b));
      g.strokePath(valArc, juce::PathStrokeType(2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

      // Metallic knob body
      juce::ColourGradient body(juce::Colour(0xff3b4453), cx - r, cy - r,
                                juce::Colour(0xff141922), cx + r, cy + r, false);
      g.setGradientFill(body);
      g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
      g.setColour(juce::Colour(0xff090c10));
      g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 1.2f);

      // Crisp white pointer line
      juce::Path p;
      p.addRoundedRectangle(-1.3f, -r * 0.82f, 2.6f, r * 0.48f, 1.0f);
      p.applyTransform(juce::AffineTransform::rotation(angle).translated(cx, cy));
      g.setColour(juce::Colour(0xfff8fafc));
      g.fillPath(p);
    }
  };

  class ChainStripCanvas : public juce::Component {
   public:
    std::vector<int> connectorXs;
    void paint(juce::Graphics& g) override {
      const float cy = getHeight() * 0.5f;
      g.setColour(juce::Colour(0xfff59e0b).withAlpha(0.55f));
      for (int cx : connectorXs) {
        g.drawLine(static_cast<float>(cx - 5), cy, static_cast<float>(cx + 3), cy, 1.5f);
        juce::Path tri;
        tri.addTriangle(static_cast<float>(cx + 4), cy,
                        static_cast<float>(cx), cy - 3.0f,
                        static_cast<float>(cx), cy + 3.0f);
        g.fillPath(tri);
      }
    }
  };

  void layoutChainItems() {
    const int h = std::max(54, chainViewport_.getHeight() - 8);
    int x = 4;
    chainContent_.connectorXs.clear();
    for (size_t i = 0; i < chainSlots_.size(); ++i) {
      auto& s = chainSlots_[i];
      int w = 74;
      if (s.chassis == vttrig::gear::ChassisType::Head) w = 112;
      else if (s.chassis == vttrig::gear::ChassisType::Combo) w = 90;
      else if (s.chassis == vttrig::gear::ChassisType::Cabinet) w = 74;
      else w = 58;
      s.comp->setBounds(x, 4, w, h);
      x += w;
      if (i + 1 < chainSlots_.size()) {
        chainContent_.connectorXs.push_back(x + 7);
      }
      x += 14;
    }
    chainQuickAddBtn_.setBounds(x, (h - 36) / 2 + 4, 36, 36);
    x += 44;
    chainContent_.setSize(std::max(x, chainViewport_.getWidth()), chainViewport_.getHeight());
    chainContent_.repaint();
  }

  // ---- Chain Synchronization Helpers ----
  void chainChanged(const ChainState&) override { syncFromChain(); }

  void syncFromChain() {
    const auto& state = services_.chain.state();
    // Auto-select first real block if nothing selected or selection vanished
    if (selectedBlockId_.empty() || state.findBlock(selectedBlockId_) == nullptr ||
        state.findBlock(selectedBlockId_)->isInsert) {
      selectedBlockId_.clear();
      for (const auto& item : state.lane(ChainSide::left)) {
        if (!item.isInsert) {
          selectedBlockId_ = item.blockId;
          break;
        }
      }
    }
    rebuildCentralControls();
    rebuildChainBar();
    repaint();
  }

  const ChainItem* findSelectedItem() const {
    if (selectedBlockId_.empty()) return nullptr;
    const auto* item = services_.chain.state().findBlock(selectedBlockId_);
    return (item != nullptr && !item->isInsert) ? item : nullptr;
  }

  std::string firstInsertId() const {
    for (const auto& item : services_.chain.state().lane(ChainSide::left)) {
      if (item.isInsert) return item.blockId;
    }
    return {};
  }

  void reorderBlockBefore(const std::string& draggedId, const std::string& targetId) {
    if (draggedId == targetId) return;
    const auto& lane = services_.chain.state().lane(ChainSide::left);
    std::vector<std::string> ids;
    for (const auto& item : lane) {
      if (item.isInsert) continue;
      if (item.blockId != draggedId) ids.push_back(item.blockId);
    }
    auto it = std::find(ids.begin(), ids.end(), targetId);
    ids.insert(it, draggedId);
    services_.chain.reorderBlocks(ids);
    selectBlock(draggedId);
  }

  void moveSelectedBlock(int delta) {
    if (selectedBlockId_.empty()) return;
    const auto& lane = services_.chain.state().lane(ChainSide::left);
    std::vector<std::string> ids;
    int idx = -1;
    for (const auto& item : lane) {
      if (item.isInsert) continue;
      if (item.blockId == selectedBlockId_) idx = static_cast<int>(ids.size());
      ids.push_back(item.blockId);
    }
    if (idx < 0) return;
    const int next = std::clamp(idx + delta, 0, static_cast<int>(ids.size()) - 1);
    if (next == idx) return;
    std::swap(ids[static_cast<size_t>(idx)], ids[static_cast<size_t>(next)]);
    services_.chain.reorderBlocks(ids);
  }

  struct HeaderEntry {
    std::unique_ptr<juce::Label> label;
    int beforeRow = 0;
  };
  struct ChainSlotEntry {
    std::unique_ptr<ChainSlotButton> comp;
    vttrig::gear::ChassisType chassis = vttrig::gear::ChassisType::Head;
  };

  Services& services_;
  std::string selectedBlockId_;

  juce::Rectangle<int> sidebarBounds_;
  juce::Rectangle<int> stageBounds_;
  juce::Rectangle<int> chainBarBounds_;
  juce::Rectangle<int> knobHeaderBounds_;
  juce::Rectangle<float> gearRect_;

  // Sidebar widgets
  juce::TextButton loadLocalBtn_, tone3000Btn_;
  juce::TextEditor searchBox_;
  juce::ComboBox starterRigBox_;
  juce::String activeCategoryFilter_;
  std::vector<std::unique_ptr<juce::TextButton>> categoryPills_;
  juce::Viewport libraryViewport_;
  juce::Component libraryContent_;
  std::vector<HeaderEntry> libraryHeaders_;
  std::vector<std::unique_ptr<juce::TextButton>> libraryRows_;

  // Central stage controls
  juce::TextButton stagePowerBtn_, stageEqBtn_, stageSwapBtn_;
  juce::TextButton stageMoveLeftBtn_, stageMoveRightBtn_, stageDupBtn_, stageRemoveBtn_;
  juce::TextButton emptyAddDriveBtn_, emptyLoadNamBtn_, emptyBrowseT3kBtn_;
  juce::TextButton footswitchBtn_;
  std::vector<std::unique_ptr<juce::Slider>> stageKnobs_;
  std::vector<std::unique_ptr<juce::Label>> stageKnobLabels_;

  // Bottom chain bar
  VttrigKnobLookAndFeel knobLnf_;
  juce::Viewport chainViewport_;
  ChainStripCanvas chainContent_;
  std::vector<ChainSlotEntry> chainSlots_;
  juce::TextButton chainQuickAddBtn_;
  juce::TextButton gainDiagBtn_;
  bool gainDiagEnabled_ = false;
};

}  // namespace t3k::ui
