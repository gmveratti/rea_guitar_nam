#pragma once

// VTTRIG Photorealistic Studio View (VTTRIG_PROMPT.md Section 5)
// Full-width instrument-first layout:
//  - Top ~44%: Nocturnal studio scene with photorealistic Graphite Amp Head seated
//    physically on top of the 4x12 Cabinet (real contact shadows, honest NAM badge,
//    clickable to swap amp/cab via Library)
//  - Middle ~40%: Hero Interactive Pedalboard on dark rubber/velcro surface with
//    large photorealistic metal stompboxes, LIVE V-notch rotary knobs directly on
//    each pedal, clickable 3D footswitch + Amber LED, PRE/POST markers, '+' insert
//    slots, and drag-and-drop reordering
//  - Bottom ~16%: Copper-accented Signal Rail (DI -> ... -> OUT), live GAIN DIAG
//    per-block metering, and quick selected-block drawer controls
//  - On-demand full-screen VttrigLibraryOverlay (closed by default)

#include <juce_gui_basics/juce_gui_basics.h>
#include <vttrig_dsp/pedal_factory.hpp>
#include <vttrig_dsp/starter_rigs.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "block/VttrigGearArtwork.h"
#include "core/VttrigAssets.h"
#include "services/ChainStore.h"
#include "services/LocalFiles.h"
#include "services/Services.h"
#include "views/VttrigLibraryOverlay.h"
#include "widgets/VttrigKnob.h"

namespace t3k::ui {

class VttrigStudioView : public juce::Component,
                         public juce::DragAndDropContainer,
                         private ChainStore::Listener,
                         private MeterStore::Listener {
 public:
  explicit VttrigStudioView(Services& services) : services_(services) {
    setupTopOverlayControls();
    setupBoardViewport();
    setupSignalRailControls();
    setupLibraryOverlay();

    services_.chain.addListener(this);
    syncFromChain();
  }

  ~VttrigStudioView() override {
    if (gainDiagEnabled_) services_.meters.removeListener(this);
    services_.chain.removeListener(this);
    boardViewport_.setViewedComponent(nullptr, false);
  }

  std::function<void(ChainSide side, const std::string& targetBlockId)> onOpenTone3000Browser;
  std::function<void(const std::string& blockId)> onOpenFullInspector;

  void selectBlock(const std::string& blockId) {
    selectedBlockId_ = blockId;
    int ordinal = 0;
    for (const auto& item : services_.chain.state().lane(ChainSide::left)) {
      if (item.isInsert) continue;
      if (item.blockId == blockId) { railStart_ = std::max(0, ordinal - 2); break; }
      ++ordinal;
    }
    services_.chain.refresh(true);
    rebuildPedalboard();
    updateSelectionToolbar();
    repaint();
  }

  void refreshNow() {
    services_.chain.refresh(true);
    syncFromChain();
  }

  void setGainDiagEnabled(bool enabled) {
    if (gainDiagEnabled_ == enabled) return;
    gainDiagEnabled_ = enabled;
    if (gainDiagEnabled_)
      services_.meters.addListener(this);
    else
      services_.meters.removeListener(this);
    styleBtn(gainDiagBtn_,
             gainDiagEnabled_ ? juce::Colour(0xff4a2d16) : juce::Colour(vttrig_ui::palette::kSurfaceElev),
             gainDiagEnabled_ ? juce::Colour(vttrig_ui::palette::kLedAmber)
                              : juce::Colour(vttrig_ui::palette::kSecondary));
    rebuildPedalboard();
    repaint();
  }

  void openLibrary(VttrigLibraryOverlay::Section sec, std::string anchor = {}, bool before = false) {
    compareSource_.clear();
    insertAnchor_ = std::move(anchor);
    insertBefore_ = before;
    libraryOverlay_->setSection(sec);
    libraryOverlay_->setVisible(true);
    libraryOverlay_->toFront(true);
    resized();
  }

  void closeLibrary() {
    compareSource_.clear();
    if (libraryOverlay_) libraryOverlay_->setVisible(false);
  }

  void paint(juce::Graphics& g) override {
    g.fillAll(juce::Colour(vttrig_ui::palette::kBg));

    // 1. Nocturnal Studio Scene (~44% height)
    paintStudioScene(g);

    // 2. Dark Rubber / Velcro Pedalboard Surface (~40% height)
    paintPedalboardSurface(g);

    // 3. Bottom Copper Signal Rail (~16% height)
    paintSignalRail(g);
  }

  void resized() override {
    auto r = getLocalBounds();
    const int totalH = std::max(300, r.getHeight());
    const int sceneH = std::clamp(static_cast<int>(totalH * 0.44f), 150, 380);
    const int railH = std::clamp(static_cast<int>(totalH * 0.10f), 46, 58);

    sceneBounds_ = r.removeFromTop(sceneH);
    railBounds_ = r.removeFromBottom(railH);
    boardBounds_ = r;

    // Floating studio scene action pills (subtle, non-intrusive)
    auto topStrip = sceneBounds_.reduced(14, 10).removeFromTop(26);
    libraryBtn_.setBounds(topStrip.removeFromLeft(94));
    topStrip.removeFromLeft(6);
    importNamBtn_.setBounds(topStrip.removeFromLeft(80));
    topStrip.removeFromLeft(6);
    tone3000Btn_.setBounds(topStrip.removeFromLeft(84));

    // Right-side selected block controls (including Hybrid DSP <-> NAM swap)
    removeBtn_.setBounds(topStrip.removeFromRight(68));
    topStrip.removeFromRight(6);
    dupBtn_.setBounds(topStrip.removeFromRight(42));
    topStrip.removeFromRight(6);
    hybridModeBtn_.setBounds(topStrip.removeFromRight(88));
    topStrip.removeFromRight(6);
    inspectBtn_.setBounds(topStrip.removeFromRight(70));

    // Compute Amp Head & 4x12 Cab clickable rects inside sceneBounds_
    layoutAmpAndCabRects();

    // Pedalboard viewport
    boardViewport_.setBounds(boardBounds_.reduced(10, 6));
    layoutPedalboardItems();

    // Signal rail right-side controls
    auto railR = railBounds_.reduced(12, 10);
    gainDiagBtn_.setBounds(railR.removeFromRight(84).withHeight(26).withCentre(
        {railR.getRight() + 42, railBounds_.getCentreY()}));
    railR.removeFromRight(8);
    addPedalQuickBtn_.setBounds(railR.removeFromRight(88).withHeight(26).withCentre(
        {railR.getRight() + 44, railBounds_.getCentreY()}));

    if (libraryOverlay_) libraryOverlay_->setBounds(getLocalBounds());
  }

  void mouseUp(const juce::MouseEvent& e) override {
    const auto pt = e.position;
    const bool label = pt.x >= 16 && pt.x < 16 + std::min(246.0f, cabRect_.getX() - 34);
    const float dy = sceneBounds_.getBottom() - pt.y;
    if (ampHeadRect_.contains(pt) || (label && dy >= 57 && dy <= 103)) {
      const auto* amp = findFirstAmpBlock();
      if (amp != nullptr) {
        selectBlock(amp->blockId);
      } else {
        openLibrary(VttrigLibraryOverlay::Section::Amps);
      }
      return;
    }
    if ((sceneBounds_.toFloat().contains(pt) && cabRect_.contains(pt)) || (label && dy >= 8 && dy <= 54)) {
      const auto* cab = findFirstCabBlock();
      if (cab != nullptr) {
        selectBlock(cab->blockId);
      } else {
        openLibrary(VttrigLibraryOverlay::Section::Cabinets);
      }
      return;
    }
    if (prevRail_.contains(pt) || nextRail_.contains(pt)) {
      railStart_ += prevRail_.contains(pt) ? -1 : 1;
      repaint(railBounds_);
      return;
    }
    // Click on signal rail pill selects that block
    for (const auto& hit : railHits_) {
      if (hit.rect.contains(pt)) {
        selectBlock(hit.blockId);
        return;
      }
    }
  }

 private:
  static void styleBtn(juce::TextButton& b, juce::Colour bg, juce::Colour fg) {
    b.setColour(juce::TextButton::buttonColourId, bg);
    b.setColour(juce::TextButton::textColourOffId, fg);
    b.setColour(juce::TextButton::textColourOnId, fg);
  }

  void setupTopOverlayControls() {
    libraryBtn_.setButtonText("BIBLIOTECA");
    styleBtn(libraryBtn_, juce::Colour(vttrig_ui::palette::kSurface).withAlpha(0.92f),
             juce::Colour(vttrig_ui::palette::kSelection));
    libraryBtn_.onClick = [this] { openLibrary(VttrigLibraryOverlay::Section::Pedals); };
    addAndMakeVisible(libraryBtn_);

    importNamBtn_.setButtonText("+ NAM / IR");
    styleBtn(importNamBtn_, juce::Colour(vttrig_ui::palette::kSurface).withAlpha(0.92f),
             juce::Colour(vttrig_ui::palette::kIvory));
    importNamBtn_.onClick = [this] {
      services_.localFiles.pick(firstInsertId(), LocalFiles::Kind::file, *this);
    };
    addAndMakeVisible(importNamBtn_);

    tone3000Btn_.setButtonText("TONE3000");
    styleBtn(tone3000Btn_, juce::Colour(0xe6291c12), juce::Colour(vttrig_ui::palette::kCopper));
    tone3000Btn_.onClick = [this] {
      if (onOpenTone3000Browser) onOpenTone3000Browser(ChainSide::left, firstInsertId());
    };
    addAndMakeVisible(tone3000Btn_);

    inspectBtn_.setButtonText("EDITAR");
    styleBtn(inspectBtn_, juce::Colour(vttrig_ui::palette::kSurface).withAlpha(0.92f),
             juce::Colour(vttrig_ui::palette::kIvory));
    inspectBtn_.onClick = [this] {
      if (!selectedBlockId_.empty() && onOpenFullInspector) onOpenFullInspector(selectedBlockId_);
    };
    addAndMakeVisible(inspectBtn_);

    hybridModeBtn_.setButtonText("DSP -> NAM");
    styleBtn(hybridModeBtn_, juce::Colour(0xe6182628), juce::Colour(vttrig_ui::palette::kSelection));
    hybridModeBtn_.onClick = [this] {
      if (hasPair()) {
        const auto* nam = services_.chain.state().findBlock(namId_);
        if (!services_.backend.selectDriveAB(dspId_, namId_, !nam->params.enabled))
          services_.toast.show("Verifique a captura e a ordem DSP / NAM.");
        services_.chain.refresh(true);
        return;
      }
      const auto* selected = findSelectedItem();
      if (!selected || !selected->tone.isPedal()) return;
      openLibrary(VttrigLibraryOverlay::Section::Amps);
      compareSource_ = selected->blockId;
      services_.toast.show("Escolha uma captura de PEDAL em + Arquivos e use no rig.");
    };
    addAndMakeVisible(hybridModeBtn_);

    dupBtn_.setButtonText("DUP");
    styleBtn(dupBtn_, juce::Colour(vttrig_ui::palette::kSurface).withAlpha(0.92f),
             juce::Colour(vttrig_ui::palette::kSecondary));
    dupBtn_.onClick = [this] {
      int index = 0;
      for (const auto& item : services_.chain.state().lane(ChainSide::left)) {
        ++index;
        if (item.blockId != selectedBlockId_ || !item.tone.isPedal()) continue;
        const auto id = item.blockId;
        const auto copy = services_.chain.duplicateBlock(id, ChainSide::left, index);
        if (!copy.empty()) selectBlock(copy);
        return;
      }
    };
    addAndMakeVisible(dupBtn_);

    removeBtn_.setButtonText("REMOVER");
    styleBtn(removeBtn_, juce::Colour(0xe6451a1a), juce::Colour(0xfffca5a5));
    removeBtn_.onClick = [this] {
      if (!selectedBlockId_.empty()) {
        const auto removed = selectedBlockId_;
        selectedBlockId_.clear();
        services_.chain.removeBlock(removed);
      }
    };
    addAndMakeVisible(removeBtn_);
  }

  void setupBoardViewport() {
    boardViewport_.setViewedComponent(&boardContent_, false);
    boardViewport_.setScrollBarsShown(false, true);
    addAndMakeVisible(boardViewport_);
  }

  void setupSignalRailControls() {
    addPedalQuickBtn_.setButtonText("+ PEDAL");
    styleBtn(addPedalQuickBtn_, juce::Colour(vttrig_ui::palette::kSurfaceElev),
             juce::Colour(vttrig_ui::palette::kSelection));
    addPedalQuickBtn_.onClick = [this] { openLibrary(VttrigLibraryOverlay::Section::Pedals); };
    addAndMakeVisible(addPedalQuickBtn_);

    gainDiagBtn_.setButtonText("GAIN DIAG");
    styleBtn(gainDiagBtn_, juce::Colour(vttrig_ui::palette::kSurfaceElev),
             juce::Colour(vttrig_ui::palette::kSecondary));
    gainDiagBtn_.onClick = [this] { setGainDiagEnabled(!gainDiagEnabled_); };
    addAndMakeVisible(gainDiagBtn_);
  }

  bool hasPair() const {
    if (dspId_.empty() || namId_.empty() ||
        (selectedBlockId_ != dspId_ && selectedBlockId_ != namId_)) return false;
    bool previousIsSource = false;
    for (const auto& item : services_.chain.state().lane(ChainSide::left)) {
      if (item.isInsert) continue;
      if (item.blockId == namId_) return previousIsSource && item.tone.isNam();
      previousIsSource = item.blockId == dspId_ && item.tone.isPedal();
    }
    return false;
  }

  void chooseFile(const juce::File& file) {
    const auto source = compareSource_;
    if (source.empty()) {
      auto error = services_.chain.loadLocalTonePath(file, firstInsertId());
      if (error.isNotEmpty()) services_.toast.show(error);
      else closeLibrary();
      return;
    }
    auto& chain = services_.chain;
    const auto* src = chain.state().findBlock(source);
    if (!src || !src->tone.isPedal() || !file.hasFileExtension(".nam") ||
        chain.state().activeSide != ChainSide::left) {
      services_.toast.show("Selecione um drive e uma captura .nam de pedal.");
      return;
    }
    const auto result = services_.backend.loadLocalTonePath(file, firstInsertId());
    const auto target = result.getProperty("blockId", "").toString().toStdString();
    if (target.empty()) {
      services_.toast.show(result.getProperty("error", "Erro ao carregar NAM").toString());
      return;
    }
    // Keep the original drive active during asynchronous model preparation.
    services_.backend.setBlockParam(target, "enabled", 0.0);
    chain.refresh(true);
    std::vector<std::string> order;
    for (const auto& item : chain.state().lane(ChainSide::left)) {
      if (item.blockId == target) continue;
      order.push_back(item.blockId);
      if (item.blockId == source) order.push_back(target);
    }
    chain.reorderBlocks(order);
    dspId_ = source;
    namId_ = target;
    closeLibrary();
    selectBlock(source);
  }

  void setupLibraryOverlay() {
    libraryOverlay_ = std::make_unique<VttrigLibraryOverlay>(services_, *assets_);
    libraryOverlay_->onChooseFile = [this](const juce::File& f) { chooseFile(f); };
    libraryOverlay_->onClose = [this] { closeLibrary(); };
    libraryOverlay_->onAddPedal = [this](const std::string& pid) {
      const std::string newId = services_.backend.addPedalBlock(pid, firstInsertId());
      if (newId.empty()) return;
      selectedBlockId_ = newId;
      services_.chain.refresh(true);
      if (!insertAnchor_.empty()) {
        std::vector<std::string> ids;
        for (const auto& it : services_.chain.state().lane(ChainSide::left))
          if (it.blockId != newId) ids.push_back(it.blockId);
        auto pos = std::find(ids.begin(), ids.end(), insertAnchor_);
        if (pos != ids.end()) {
          if (!insertBefore_) ++pos;
          ids.insert(pos, newId);
          services_.chain.reorderBlocks(ids);
        }
      }
    };
    libraryOverlay_->onLoadStarterRig = [this](int rigId) { applyFactoryStarterRig(rigId); };
    libraryOverlay_->onImportLocal = [this] {
      if (!compareSource_.empty()) {
        services_.toast.show("Use + Arquivos para adicionar e selecionar a captura do pedal.");
        return;
      }
      closeLibrary();
      services_.localFiles.pick(firstInsertId(), LocalFiles::Kind::file, *this);
    };
    libraryOverlay_->onOpenTone3000 = [this] {
      closeLibrary();
      if (onOpenTone3000Browser) onOpenTone3000Browser(ChainSide::left, firstInsertId());
    };
    addChildComponent(*libraryOverlay_);
  }

  // ---- Photorealistic Nocturnal Studio Scene (Amp Head seated on 4x12 Cab) ----
  void layoutAmpAndCabRects() {
    const auto b = sceneBounds_.toFloat();
    // A close-up of the stack. The board masks the lower speakers.
    const float cabH = std::min(b.getHeight() * 1.20f, b.getWidth() * 0.38f);
    const float cabW = cabH;
    const float headH = std::min(b.getHeight() * 0.43f, b.getWidth() * 0.134f);
    const float headW = headH * 2.25f;
    const float cx = b.getCentreX();
    // Seat the cabinet firmly on the walnut studio floor near bottom of scene
    const float cabBottom = b.getY() + headH + 4.0f + cabH;
    cabRect_ = juce::Rectangle<float>(cx - cabW * 0.5f, cabBottom - cabH, cabW, cabH);
    // Seat the amp head directly on top of the 4x12 cabinet (zero floating!)
    ampHeadRect_ = juce::Rectangle<float>(cx - headW * 0.5f, cabRect_.getY() - headH + 5.0f, headW, headH);
  }

  void paintStudioScene(juce::Graphics& g) {
    const auto b = sceneBounds_.toFloat();
    juce::Graphics::ScopedSaveState sceneClip(g);
    g.reduceClipRegion(sceneBounds_);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    const auto& bg = assets_->studioBackdrop();
    if (bg.isValid()) {
      g.drawImage(bg, b, juce::RectanglePlacement::fillDestination);
      // Subtle nocturnal studio vignette so the amp stack pops cleanly
      juce::ColourGradient vig(juce::Colour(0x220c1012), b.getCentre(),
                               juce::Colour(0x990c1012), b.getTopLeft(), true);
      g.setGradientFill(vig);
      g.fillRect(b);
      juce::ColourGradient bottomFade(juce::Colours::transparentBlack, b.getCentreX(), b.getBottom() - 26.0f,
                                      juce::Colour(vttrig_ui::palette::kBg), b.getCentreX(), b.getBottom(), false);
      g.setGradientFill(bottomFade);
      g.fillRect(b.withTop(b.getBottom() - 28.0f));
    } else {
      g.setColour(juce::Colour(vttrig_ui::palette::kBg));
      g.fillRect(b);
    }

    const auto* ampBlock = findFirstAmpBlock();
    const auto* cabBlock = findFirstCabBlock();
    const bool ampSelected = (ampBlock != nullptr && ampBlock->blockId == selectedBlockId_);
    const bool cabSelected = (cabBlock != nullptr && cabBlock->blockId == selectedBlockId_);

    // Realistic floor contact shadow under 4x12 cabinet
    g.setColour(juce::Colours::black.withAlpha(0.72f));
    g.fillEllipse(cabRect_.getX() - 22.0f, cabRect_.getBottom() - 14.0f,
                  cabRect_.getWidth() + 44.0f, 22.0f);

    // Draw 4x12 Cabinet
    const auto& cabImg = assets_->cab4x12Graphite();
    if (cabImg.isValid()) {
      g.drawImage(cabImg, cabRect_, juce::RectanglePlacement::stretchToFit);
    }
    if (cabSelected) {
      g.setColour(juce::Colour(vttrig_ui::palette::kSelection));
      g.drawRoundedRectangle(cabRect_.reduced(1.0f), 6.0f, 2.0f);
    }

    // Contact shadow cast by Amp Head onto top of 4x12 Cabinet
    g.setColour(juce::Colours::black.withAlpha(0.75f));
    g.fillRoundedRectangle(ampHeadRect_.getX() + 6.0f, cabRect_.getY() - 2.0f,
                           ampHeadRect_.getWidth() - 12.0f, 9.0f, 4.0f);

    // Draw Graphite Amp Head seated on Cabinet
    const auto& headImg = assets_->ampHeadGraphite();
    if (headImg.isValid()) {
      g.drawImage(headImg, ampHeadRect_, juce::RectanglePlacement::stretchToFit);
    }
    if (ampSelected) {
      g.setColour(juce::Colour(vttrig_ui::palette::kSelection));
      g.drawRoundedRectangle(ampHeadRect_.reduced(1.0f), 6.0f, 2.0f);
    }

    // Keep capture names off the grille and controls.
    const auto infoWidth = std::min(246, static_cast<int>(cabRect_.getX()) - 34);
    auto caption = [&](int y, const juce::String& kind, const juce::String& title) {
      if (infoWidth < 80) return;
      auto box = juce::Rectangle<int>(16, y, infoWidth, 46);
      g.setColour(juce::Colour(0xc00c1012));
      g.fillRoundedRectangle(box.toFloat(), 5.0f);
      box.reduce(9, 3);
      g.setColour(juce::Colour(vttrig_ui::palette::kCopper));
      g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
      g.drawText(kind, box.removeFromTop(13), juce::Justification::centredLeft);
      g.setColour(juce::Colour(vttrig_ui::palette::kIvory));
      g.setFont(juce::FontOptions(12.0f));
      g.drawFittedText(title, box, juce::Justification::centredLeft, 2, 0.85f);
    };
    caption(sceneBounds_.getBottom() - 103, "AMP   /   NAM",
            ampBlock ? ampBlock->tone.title : juce::String("Escolher amplificador"));
    caption(sceneBounds_.getBottom() - 54, "CAB   /   IR",
            cabBlock ? cabBlock->tone.title : juce::String("Sem IR externo"));
    // Static hardware artwork: the controls belong to the photographed model.
    if (!ampBlock || !ampBlock->params.enabled) {
      g.setColour(juce::Colour(0xcc161310));
      const float radius = ampHeadRect_.getWidth() * 0.028f;
      g.fillEllipse(ampHeadRect_.getX() + ampHeadRect_.getWidth() * 0.097f - radius,
                    ampHeadRect_.getY() + ampHeadRect_.getHeight() * 0.72f - radius,
                    radius * 2, radius * 2);
    }
    // Optional live Gain Staging HUD on top-right of scene for selected block
    if (gainDiagEnabled_) {
      if (const auto* sel = findSelectedItem()) {
        const float inDb = services_.meters.level(MeterStore::blockInId(sel->blockId));
        const float outDb = services_.meters.level(MeterStore::blockOutId(sel->blockId));
        const bool clip = services_.meters.clipped(MeterStore::blockOutId(sel->blockId)) || outDb >= -0.5f;
        auto hud = juce::Rectangle<int>(sceneBounds_.getRight() - 280, sceneBounds_.getBottom() - 28, 266, 20);
        g.setColour(clip ? juce::Colour(0xcc7f1d1d) : juce::Colour(0xcc0c1012));
        g.fillRoundedRectangle(hud.toFloat(), 4.0f);
        g.setColour(clip ? juce::Colour(vttrig_ui::palette::kOverload)
                         : juce::Colour(vttrig_ui::palette::kCopper));
        g.drawRoundedRectangle(hud.toFloat(), 4.0f, 1.0f);
        g.setColour(juce::Colour(vttrig_ui::palette::kIvory));
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText("GAIN DIAG | IN " + juce::String(inDb, 1) + " -> OUT " + juce::String(outDb, 1) +
                       " dB" + (clip ? " CLIP!" : ""),
                   hud.reduced(6, 0), juce::Justification::centredLeft, true);
      }
    }
  }

  // ---- Hero Photorealistic Interactive Pedalboard ----
  class InteractivePedalWidget : public juce::Component, public juce::DragAndDropTarget {
   public:
    InteractivePedalWidget(Services& services, vttrig_ui::VttrigAssetBank& assets,
                           vttrig_ui::VttrigKnobLookAndFeel& knobLnf, ChainItem item, bool selected,
                           bool isPostAmp, bool showGainDiag,
                           std::function<void()> onSelect,
                           std::function<void(const std::string& draggedId)> onDropBefore)
        : services_(services),
          assets_(assets),
          knobLnf_(knobLnf),
          item_(std::move(item)),
          selected_(selected),
          isPostAmp_(isPostAmp),
          showGainDiag_(showGainDiag),
          onSelect_(std::move(onSelect)),
          onDropBefore_(std::move(onDropBefore)) {
      spec_ = assets_.specForPedal(item_.tone.pedalTypeId);
      buildLiveKnobs();
    }

    ~InteractivePedalWidget() override {
      for (auto& k : knobs_) k->setLookAndFeel(nullptr);
    }

    bool isWide() const noexcept { return spec_.isWide; }
    float aspectRatio() const noexcept { return spec_.aspectRatio; }
    const std::string& blockId() const noexcept { return item_.blockId; }

    void paint(juce::Graphics& g) override {
      auto r = getLocalBounds().toFloat();
      auto badgeRow = r.removeFromTop(14.0f);

      // PRE / POST amp-side tag + subtle copper line
      g.setColour(isPostAmp_ ? juce::Colour(vttrig_ui::palette::kSelection)
                             : juce::Colour(vttrig_ui::palette::kCopper));
      g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
      g.drawText(isPostAmp_ ? "POST" : "PRE", badgeRow.toNearestInt(), juce::Justification::centred);

      auto chassisRect = r.reduced(3.0f, 2.0f);
      // Realistic board contact shadow
      g.setColour(juce::Colours::black.withAlpha(0.68f));
      g.fillRoundedRectangle(chassisRect.translated(2.0f, 4.0f), 9.0f);

      // Photorealistic transparent metal chassis PNG
      if (spec_.chassis != nullptr && spec_.chassis->isValid()) {
        g.drawImage(*spec_.chassis, chassisRect, juce::RectanglePlacement::stretchToFit);
      }

      // Screen-printed linework remains sharp at every host scale.
      const auto& model = item_.tone.pedalTypeId;
      const float cx = chassisRect.getCentreX();
      const float cy = chassisRect.getY() + chassisRect.getHeight() * 0.81f;
      const float span = chassisRect.getWidth() * 0.36f;
      const float left = cx - span, right = cx + span;
      g.setColour(spec_.silkAccent.withAlpha(0.76f));
      if (model == "VTTDISTORTION") {
        g.drawRoundedRectangle(chassisRect.reduced(10.0f, 9.0f), 4.0f, 0.85f);
        for (int j = 0; j < 3; ++j) {
          g.drawLine(left, cy + j * 3, cx - 19, cy + j * 3, 1.0f);
          g.drawLine(cx + 19, cy + j * 3, right, cy + j * 3, 1.0f);
        }
      } else if (model == "VTTDRIVE" || model == "VTTBOOST") {
        const float slope = model == "VTTDRIVE" ? -0.15f : 0.15f;
        for (int j = -1; j <= 1; ++j) {
          g.setColour((j == 0 ? spec_.silkPrimary : spec_.silkAccent).withAlpha(0.78f));
          g.drawLine(left, cy - slope * span + 4 * j, right, cy + slope * span + 4 * j, 2.3f);
        }
      } else if (spec_.isWide) {
        const int waves = model == "VTTDELAY" ? 3 : (model == "VTTCHORUS" ? 6 : 4);
        for (int j = 0; j < waves; ++j) {
          juce::Path wave;
          wave.startNewSubPath(left, cy - 6 + j * 3);
          wave.cubicTo(cx - span * 0.4f, cy - 23 + j * 6,
                       cx + span * 0.4f, cy + 19 - j * 4, right, cy - 6 + j * 3);
          g.strokePath(wave, juce::PathStrokeType(0.85f));
        }
      } else {
        g.drawEllipse(cx - 16, cy - 16, 32, 32, 0.8f);
        g.drawLine(left, cy, cx - 16, cy, 0.85f);
        g.drawLine(cx + 16, cy, right, cy, 0.85f);
      }

      // Dim slightly when bypassed (still clearly readable)
      if (!item_.params.enabled) {
        g.setColour(juce::Colours::black.withAlpha(0.28f));
        g.fillRoundedRectangle(chassisRect.reduced(4.0f), 6.0f);
      }

      // Petrol-teal selection border
      if (selected_) {
        g.setColour(juce::Colour(vttrig_ui::palette::kSelection));
        g.fillRoundedRectangle(chassisRect.getCentreX() - 21, chassisRect.getBottom() - 1, 42, 2, 1);
      }
      if (dropHighlight_) {
        g.setColour(juce::Colour(vttrig_ui::palette::kSelection));
        g.fillRect(0.0f, 16.0f, 3.5f, getHeight() - 20.0f);
      }

      // Crisp vector silk-screen title & subtitle
      const float titleY = chassisRect.getY() + chassisRect.getHeight() * 0.50f;
      auto titleBox = juce::Rectangle<float>(chassisRect.getX() + 10.0f, titleY,
                                             chassisRect.getWidth() - 20.0f, 18.0f);
      g.setColour(spec_.silkPrimary.withAlpha(item_.params.enabled ? 0.96f : 0.62f));
      g.setFont(juce::FontOptions(13.0f, model == "VTTDRIVE" ? juce::Font::bold | juce::Font::italic : juce::Font::bold));
      g.drawFittedText(spec_.shortModel, titleBox.toNearestInt(), juce::Justification::centred, 1, 0.72f);

      auto subBox = titleBox.translated(0.0f, 15.0f).withHeight(11.0f);
      g.setColour(spec_.silkAccent.withAlpha(item_.params.enabled ? 0.90f : 0.55f));
      g.setFont(juce::FontOptions(8.2f, juce::Font::bold));
      g.drawFittedText(spec_.subtitle, subBox.toNearestInt(), juce::Justification::centred, 1, 0.75f);

      // Amber LED + halo
      vttrig_ui::drawBoutiqueLed(g, chassisRect.getCentreX(),
                                 chassisRect.getY() + chassisRect.getHeight() * 0.44f,
                                 4.2f, item_.params.enabled);

      // 3D metallic footswitch at bottom
      const float swY = chassisRect.getY() + chassisRect.getHeight() * 0.81f;
      vttrig_ui::drawBoutiqueFootswitch(g, chassisRect.getCentreX(), swY, 11.5f, footswitchPressed_);

      // Optional live Gain Staging dB badge (placed cleanly at bottom-right away from knobs!)
      if (showGainDiag_) {
        const float outDb = services_.meters.level(MeterStore::blockOutId(item_.blockId));
        const bool clip = services_.meters.clipped(MeterStore::blockOutId(item_.blockId)) || outDb >= -0.5f;
        auto pill = juce::Rectangle<float>(chassisRect.getRight() - 44.0f, chassisRect.getBottom() - 20.0f, 38.0f, 14.0f);
        g.setColour(clip ? juce::Colour(0xff991b1b) : juce::Colour(0xe60c1012));
        g.fillRoundedRectangle(pill, 3.0f);
        g.setColour(clip ? juce::Colour(0xfffef2f2)
                         : (outDb >= -6.0f ? juce::Colour(vttrig_ui::palette::kLedAmber)
                                           : juce::Colour(vttrig_ui::palette::kSelection)));
        g.setFont(juce::FontOptions(8.2f, juce::Font::bold));
        g.drawFittedText(clip ? "CLIP" : (juce::String(static_cast<int>(std::lround(outDb))) + " dB"),
                         pill.toNearestInt(), juce::Justification::centred, 1, 0.75f);
      }
    }

    void resized() override {
      auto r = getLocalBounds();
      r.removeFromTop(14);
      auto chassis = r.reduced(3, 2);

      // Place up to 4 live V-notch rotary knobs directly in the upper control zone of the pedal
      const int n = static_cast<int>(knobs_.size());
      if (n > 0) {
        const int padX = std::max(10, chassis.getWidth() / 11);
        const int usableW = std::max(40, chassis.getWidth() - padX * 2);
        const int cellW = usableW / n;
        const int knobTop = chassis.getY() + static_cast<int>(chassis.getHeight() * 0.11f);
        const int knobSize = std::clamp(std::min(cellW - 2, static_cast<int>(chassis.getHeight() * 0.24f)), 24, 44);
        int x = chassis.getX() + padX;
        for (int i = 0; i < n; ++i) {
          knobLabels_[static_cast<size_t>(i)]->setBounds(x, knobTop - 11, cellW, 11);
          knobs_[static_cast<size_t>(i)]->setBounds(x + (cellW - knobSize) / 2, knobTop, knobSize, knobSize);
          x += cellW;
        }
      }

      // Clickable hitbox over 3D footswitch
      const int swY = chassis.getY() + static_cast<int>(chassis.getHeight() * 0.81f);
      footswitchRect_ = juce::Rectangle<int>(chassis.getCentreX() - 18, swY - 18, 36, 36);
    }

    void mouseDown(const juce::MouseEvent& e) override {
      downPos_ = e.getPosition();
      dragStarted_ = false;
      if (footswitchRect_.contains(e.getPosition())) {
        footswitchPressed_ = true;
        repaint();
      }
    }

    void mouseDrag(const juce::MouseEvent& e) override {
      if (!footswitchPressed_ && !dragStarted_ && e.getPosition().getDistanceFrom(downPos_) > 8) {
        dragStarted_ = true;
        if (auto* dnd = juce::DragAndDropContainer::findParentDragContainerFor(this)) {
          dnd->startDragging(juce::String("vttrig-pedal:") + item_.blockId, this);
        }
      }
    }

    void mouseUp(const juce::MouseEvent& e) override {
      if (footswitchPressed_) {
        footswitchPressed_ = false;
        if (footswitchRect_.contains(e.getPosition())) {
          services_.chain.setBlockParam(item_.blockId, "enabled", !item_.params.enabled);
        }
        repaint();
        return;
      }
      if (!dragStarted_ && onSelect_) {
        auto fn = onSelect_;
        fn();
      }
    }

    bool isInterestedInDragSource(const SourceDetails& d) override {
      const auto s = d.description.toString();
      return s.startsWith("vttrig-pedal:") &&
             s.fromFirstOccurrenceOf(":", false, false) != juce::String(item_.blockId);
    }
    void itemDragEnter(const SourceDetails&) override { dropHighlight_ = true; repaint(); }
    void itemDragExit(const SourceDetails&) override { dropHighlight_ = false; repaint(); }
    void itemDropped(const SourceDetails& d) override {
      dropHighlight_ = false;
      repaint();
      const std::string srcId = d.description.toString().fromFirstOccurrenceOf(":", false, false).toStdString();
      if (onDropBefore_ && !srcId.empty()) {
        auto fn = onDropBefore_;
        fn(srcId);
      }
    }

   private:
    void buildLiveKnobs() {
      auto proto = vttrig::dsp::createPedalById(item_.tone.pedalTypeId.toStdString());
      if (proto == nullptr) return;
      const auto& descs = proto->paramDescriptors();
      const int maxOnFace = spec_.isWide ? 4 : 3;  // Extra params (e.g. Rodent Adv Bass/Mid/Treble) live in EQ/Avancado!
      const int count = std::min(maxOnFace, static_cast<int>(descs.size()));
      const std::string bid = item_.blockId;
      for (int i = 0; i < count; ++i) {
        const auto& desc = descs[static_cast<size_t>(i)];
        const float cur = services_.backend.getPedalParameter(bid, desc.id);
        const std::string pid = desc.id;

        auto s = std::make_unique<juce::Slider>(juce::Slider::RotaryHorizontalVerticalDrag,
                                                juce::Slider::NoTextBox);
        s->setRange(desc.minValue, desc.maxValue, desc.isChoice ? 1.0 : 0.1);
        s->setValue(cur, juce::dontSendNotification);
        s->setDoubleClickReturnValue(true, desc.defaultValue);
        s->setVelocityBasedMode(false);
        s->setTooltip(juce::String(desc.name) + ": " + juce::String(cur, 1) + " " + desc.unit);
        s->setLookAndFeel(&knobLnf_);
        s->onValueChange = [this, raw = s.get(), bid, pid, name = desc.name, unit = desc.unit] {
          const float v = static_cast<float>(raw->getValue());
          services_.backend.setPedalParameter(bid, pid, v);
          raw->setTooltip(juce::String(name) + ": " + juce::String(v, 1) + " " + unit);
        };
        addAndMakeVisible(*s);
        knobs_.push_back(std::move(s));

        auto l = std::make_unique<juce::Label>();
        l->setText(shortKnobLabel(desc.id, desc.name), juce::dontSendNotification);
        l->setJustificationType(juce::Justification::centred);
        l->setColour(juce::Label::textColourId, spec_.silkPrimary.withAlpha(0.90f));
        l->setFont(juce::FontOptions(7.5f, juce::Font::bold));
        l->setMinimumHorizontalScale(0.65f);
        addAndMakeVisible(*l);
        knobLabels_.push_back(std::move(l));
      }
    }

    static juce::String shortKnobLabel(const std::string& pid, const std::string& name) {
      if (pid == "threshold") return "THR";
      if (pid == "release") return "REL";
      if (pid == "attack") return "ATK";
      if (pid == "hold") return "HOLD";
      if (pid == "gain") return "DIST";
      if (pid == "filter") return "FILT";
      if (pid == "level") return "VOL";
      if (pid == "feedback") return "FDBK";
      if (pid == "predelay") return "PRE";
      if (pid == "damping") return "DAMP";
      if (pid == "sensitivity") return "SENS";
      if (pid == "resonance") return "RES";
      if (pid == "intensity") return "INT";
      if (pid == "sustain") return "SUST";
      return juce::String(name).upToFirstOccurrenceOf(" ", false, false).substring(0, 5).toUpperCase();
    }

    Services& services_;
    vttrig_ui::VttrigAssetBank& assets_;
    vttrig_ui::VttrigKnobLookAndFeel& knobLnf_;
    ChainItem item_;
    vttrig_ui::PedalAssetSpec spec_;
    bool selected_ = false;
    bool isPostAmp_ = false;
    bool showGainDiag_ = false;
    bool footswitchPressed_ = false;
    bool dragStarted_ = false;
    bool dropHighlight_ = false;
    juce::Point<int> downPos_;
    juce::Rectangle<int> footswitchRect_;
    std::vector<std::unique_ptr<juce::Slider>> knobs_;
    std::vector<std::unique_ptr<juce::Label>> knobLabels_;
    std::function<void()> onSelect_;
    std::function<void(const std::string&)> onDropBefore_;
  };

  void paintPedalboardSurface(juce::Graphics& g) {
    // Textured dark matte rubber/velcro pedalboard deck
    juce::ColourGradient deck(juce::Colour(0xff101518), boardBounds_.getTopLeft().toFloat(),
                              juce::Colour(0xff090c0e), boardBounds_.getBottomLeft().toFloat(), false);
    g.setGradientFill(deck);
    g.fillRect(boardBounds_);
    g.setColour(juce::Colour(vttrig_ui::palette::kCopper).withAlpha(0.28f));
    g.drawHorizontalLine(boardBounds_.getY(), 0.0f, static_cast<float>(getWidth()));

    if (pedalWidgets_.empty()) {
      g.setColour(juce::Colour(vttrig_ui::palette::kSecondary));
      g.setFont(juce::FontOptions(13.0f));
      g.drawText("Pedalboard vazio — clique em BIBLIOTECA ou + PEDAL para montar sua cadeia.",
                 boardBounds_, juce::Justification::centred);
    }
  }

  void rebuildPedalboard() {
    pedalWidgets_.clear();
    plusBtns_.clear();
    const auto& lane = services_.chain.state().lane(ChainSide::left);

    // Find index of first NAM/Amp block so every pedal clearly shows PRE or POST
    int firstAmpOrder = 9999;
    int ord = 0;
    for (const auto& item : lane) {
      if (item.isInsert) continue;
      if (isAmpItem(item) && firstAmpOrder == 9999) firstAmpOrder = ord;
      ++ord;
    }

    auto makePlus = [this](std::string anchor, bool before) {
      auto b = std::make_unique<juce::TextButton>("+");
      styleBtn(*b, juce::Colour(vttrig_ui::palette::kSurface), juce::Colour(vttrig_ui::palette::kCopper));
      b->onClick = [this, anchor, before] {
        openLibrary(VttrigLibraryOverlay::Section::Pedals, anchor, before);
      };
      boardContent_.addAndMakeVisible(*b);
      plusBtns_.push_back(std::move(b));
    };

    // First gap precedes the first pedal, or the amp in an empty board.
    std::string first;
    for (const auto& item : lane) {
      if (item.isInsert) continue;
      if (first.empty()) first = item.blockId;
      if (item.tone.isPedal()) { first = item.blockId; break; }
    }
    makePlus(first, true);
    ord = 0;
    for (const auto& item : lane) {
      if (item.isInsert) continue;
      const bool isPost = (ord > firstAmpOrder);
      ++ord;
      if (!item.tone.isPedal()) continue;

      const std::string bid = item.blockId;
      const bool sel = (bid == selectedBlockId_);
      auto pw = std::make_unique<InteractivePedalWidget>(
          services_, *assets_, knobLnf_, item, sel, isPost, gainDiagEnabled_,
          [this, bid] { selectBlock(bid); },
          [this, bid](const std::string& draggedId) { reorderBlockBefore(draggedId, bid); });
      boardContent_.addAndMakeVisible(*pw);
      pedalWidgets_.push_back(std::move(pw));
      makePlus(bid, false);
    }
    layoutPedalboardItems();
  }

  void layoutPedalboardItems() {
    const int availH = std::max(145, boardViewport_.getHeight() - 10);
    const int pedalH = std::clamp(availH, 145, 290);
    const int plusW = 24;
    const int gap = 10;

    // Calculate total width to center neatly when <= 5 pedals fit on screen
    int totalW = plusW;
    for (const auto& pw : pedalWidgets_) {
      const int bodyH = pedalH - 16;
      const int pwW = std::clamp(static_cast<int>(bodyH * pw->aspectRatio()), 105, 340);
      totalW += gap + pwW + gap + plusW;
    }
    const int startX = std::max(12, (boardViewport_.getWidth() - totalW) / 2);
    int x = startX;
    const int yTop = std::max(2, (boardViewport_.getHeight() - pedalH) / 2);

    if (!plusBtns_.empty()) {
      plusBtns_[0]->setBounds(x, yTop + pedalH / 2 - 12, plusW, 24);
      x += plusW + gap;
    }
    for (size_t i = 0; i < pedalWidgets_.size(); ++i) {
      const int bodyH = pedalH - 16;
      const int pwW = std::clamp(static_cast<int>(bodyH * pedalWidgets_[i]->aspectRatio()), 105, 340);
      pedalWidgets_[i]->setBounds(x, yTop, pwW, pedalH);
      x += pwW + gap;
      if (i + 1 < plusBtns_.size()) {
        plusBtns_[i + 1]->setBounds(x, yTop + pedalH / 2 - 12, plusW, 24);
        x += plusW + gap;
      }
    }
    boardContent_.setSize(std::max(x + 12, boardViewport_.getWidth()), boardViewport_.getHeight());
  }

  // ---- Bottom Copper-Accented Signal Rail ----
  void paintSignalRail(juce::Graphics& g) {
    railHits_.clear();
    g.setColour(juce::Colour(vttrig_ui::palette::kSurface));
    g.fillRect(railBounds_);
    g.setColour(juce::Colour(vttrig_ui::palette::kBorder));
    g.drawHorizontalLine(railBounds_.getY(), 0.0f, static_cast<float>(getWidth()));

    auto r = railBounds_.reduced(14, 10);
    r.removeFromRight(188);  // space for + PEDAL and GAIN DIAG buttons

    const float cy = r.toFloat().getCentreY();
    std::vector<const ChainItem*> blocks;
    for (const auto& item : services_.chain.state().lane(ChainSide::left))
      if (!item.isInsert) blocks.push_back(&item);
    const int count = static_cast<int>(blocks.size());
    const int capacity = std::max(1, (r.getWidth() - 104) / 81);
    railStart_ = std::clamp(railStart_, 0, std::max(0, count - capacity));
    const int end = std::min(count, railStart_ + capacity);
    const float slot = std::min(118.0f, (r.getWidth() - 104.0f) / std::max(1, end - railStart_) - 17.0f);
    prevRail_ = nextRail_ = {};
    float x = static_cast<float>(r.getX());

    auto drawNode = [&](const juce::String& label, bool isAmpOrCab, bool selected, bool enabled,
                        const std::string& bid) {
      const float w = bid.empty() ? 44.0f : slot;
      auto pill = juce::Rectangle<float>(x, cy - 12.0f, w, 24.0f);
      g.setColour(selected ? juce::Colour(vttrig_ui::palette::kSurfaceElev)
                           : (isAmpOrCab ? juce::Colour(0xff221a14) : juce::Colour(vttrig_ui::palette::kBg)));
      g.fillRoundedRectangle(pill, 4.0f);
      g.setColour(selected ? juce::Colour(vttrig_ui::palette::kSelection)
                           : (isAmpOrCab ? juce::Colour(vttrig_ui::palette::kCopper)
                                         : juce::Colour(vttrig_ui::palette::kBorder)));
      g.drawRoundedRectangle(pill, 4.0f, selected ? 1.5f : 1.0f);

      // Tiny copper/amber active dot
      if (!bid.empty()) {
        g.setColour(enabled ? juce::Colour(vttrig_ui::palette::kLedAmber)
                            : juce::Colour(vttrig_ui::palette::kBorder));
        g.fillEllipse(pill.getX() + 5.0f, cy - 2.5f, 5.0f, 5.0f);
      }

      g.setColour(enabled ? juce::Colour(vttrig_ui::palette::kIvory)
                          : juce::Colour(vttrig_ui::palette::kSecondary).withAlpha(0.55f));
      g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
      g.drawFittedText(label, pill.withTrimmedLeft(bid.empty() ? 4.0f : 12.0f).withTrimmedRight(4.0f).toNearestInt(),
                       juce::Justification::centred, 1, 0.72f);
      if (!bid.empty()) railHits_.push_back({pill, bid});
      x += w + 4.0f;

      // Small copper signal marker connector
      g.setColour(juce::Colour(vttrig_ui::palette::kCopper).withAlpha(0.75f));
      g.drawLine(x, cy, x + 8.0f, cy, 1.4f);
      g.fillEllipse(x + 7.0f, cy - 2.0f, 4.0f, 4.0f);
      x += 13.0f;
    };

    if (railStart_ > 0)
      prevRail_ = juce::Rectangle<float>(x, cy - 12, 44, 24);
    drawNode(railStart_ ? juce::String("< ") + juce::String(railStart_) : juce::String("DI"),
             false, false, true, {});
    for (int i = railStart_; i < end; ++i) {
      const auto& item = *blocks[static_cast<size_t>(i)];
      juce::String label = item.tone.isPedal() ? juce::String(assets_->specForPedal(item.tone.pedalTypeId).shortModel)
                                      : item.tone.title;
      drawNode(label.toUpperCase(), !item.tone.isPedal(), item.blockId == selectedBlockId_,
               item.params.enabled, item.blockId);
    }
    if (end < count) {
      nextRail_ = juce::Rectangle<float>(x, cy - 12, 42, 24);
      g.setColour(juce::Colour(vttrig_ui::palette::kSelection));
      g.drawRoundedRectangle(nextRail_, 4.0f, 1.0f);
      g.drawText(juce::String(count - end) + " >", nextRail_.toNearestInt(), juce::Justification::centred);
      return;
    }

    // Final OUT marker
    auto outPill = juce::Rectangle<float>(x, cy - 11.0f, 36.0f, 22.0f);
    g.setColour(juce::Colour(vttrig_ui::palette::kCopper));
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.drawText("OUT", outPill.toNearestInt(), juce::Justification::centred);
  }

  // ---- Chain Sync & Helpers ----
  void chainChanged(const ChainState&) override { syncFromChain(); }

  void meterChanged(const juce::String&) override {
    if (!gainDiagEnabled_) return;
    for (auto& pw : pedalWidgets_) pw->repaint();
    repaint(sceneBounds_.getRight() - 290, sceneBounds_.getBottom() - 36, 290, 36);
  }

  void syncFromChain() {
    const auto& state = services_.chain.state();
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
    rebuildPedalboard();
    updateSelectionToolbar();
    repaint();
  }

  void updateSelectionToolbar() {
    const auto* sel = findSelectedItem();
    const bool has = (sel != nullptr);
    inspectBtn_.setVisible(has);
    const bool paired = hasPair();
    const bool drive = has && sel->tone.isPedal() &&
        (sel->tone.pedalTypeId == "VTTDISTORTION" || sel->tone.pedalTypeId == "VTTDRIVE" ||
         sel->tone.pedalTypeId == "VTTKLON" || sel->tone.pedalTypeId == "VTTFUZZ");
    hybridModeBtn_.setVisible(drive || paired);
    if (paired) {
      const auto* nam = services_.chain.state().findBlock(namId_);
      hybridModeBtn_.setButtonText(nam->params.enabled ? "USAR DSP" : "USAR NAM");
    } else {
      hybridModeBtn_.setButtonText("A/B + NAM");
    }
    dupBtn_.setVisible(has && sel->tone.isPedal());
    removeBtn_.setVisible(has);
  }

  const ChainItem* findSelectedItem() const {
    if (selectedBlockId_.empty()) return nullptr;
    const auto* item = services_.chain.state().findBlock(selectedBlockId_);
    return (item != nullptr && !item->isInsert) ? item : nullptr;
  }

  static bool isCabinetItem(const ChainItem& item) {
    return item.tone.format.equalsIgnoreCase("ir") || item.tone.gear.equalsIgnoreCase("ir") || item.tone.gear.equalsIgnoreCase("cab") ||
           vttrig_art::classifyChainItem(item).visualStyle.chassisType == vttrig::gear::ChassisType::Cabinet;
  }

  bool isAmpItem(const ChainItem& item) const {
    return item.blockId != namId_ && item.tone.isNam() && !item.tone.gear.containsIgnoreCase("pedal") && !isCabinetItem(item);
  }

  const ChainItem* findFirstAmpBlock() const {
    for (const auto& item : services_.chain.state().lane(ChainSide::left)) {
      if (item.isInsert || item.tone.isPedal()) continue;
      if (isAmpItem(item)) return &item;
    }
    return nullptr;
  }

  const ChainItem* findFirstCabBlock() const {
    for (const auto& item : services_.chain.state().lane(ChainSide::left)) {
      if (item.isInsert || item.tone.isPedal()) continue;
      if (isCabinetItem(item)) return &item;
    }
    return nullptr;
  }

  std::string firstInsertId() const {
    for (const auto& item : services_.chain.state().lane(ChainSide::left)) {
      if (item.isInsert) return item.blockId;
    }
    return {};
  }

  void reorderBlockBefore(const std::string& draggedId, const std::string& targetId) {
    if (draggedId == targetId) return;
    const auto& state = services_.chain.state();
    if (state.sideOf(draggedId) != ChainSide::left || state.sideOf(targetId) != ChainSide::left) return;
    std::vector<std::string> ids, inserts;
    for (const auto& item : services_.chain.state().lane(ChainSide::left)) {
      if (item.isInsert) {
        inserts.push_back(item.blockId);
        continue;
      }
      if (item.blockId != draggedId) ids.push_back(item.blockId);
    }
    auto it = std::find(ids.begin(), ids.end(), targetId);
    if (it == ids.end()) return;
    ids.insert(it, draggedId);
    for (const auto& ins : inserts) ids.push_back(ins);
    services_.chain.reorderBlocks(ids);
    selectBlock(draggedId);
  }

  void applyFactoryStarterRig(int rigId) {
    using vttrig::dsp::PedalSpec;
    const auto [prePedals, postPedals] = vttrig::dsp::starterRig(rigId);
    if (prePedals.empty() && postPedals.empty()) return;

    std::vector<std::string> nonPedals, oldPedals;
    for (const auto& item : services_.chain.state().lane(ChainSide::left)) {
      if (item.isInsert) continue;
      if (item.tone.isPedal()) oldPedals.push_back(item.blockId);
      else nonPedals.push_back(item.blockId);
    }
    for (const auto& pid : oldPedals) services_.chain.removeBlock(pid);

    std::vector<std::string> orderedIds;
    std::string heroId;
    auto spawn = [&](const std::vector<PedalSpec>& specs, bool pickHero) {
      for (const auto& s : specs) {
        const std::string bid = services_.backend.addPedalBlock(s.id, firstInsertId());
        if (!bid.empty()) {
          for (const auto& [k, v] : s.params) services_.backend.setPedalParameter(bid, k, v);
          orderedIds.push_back(bid);
          if (pickHero) heroId = bid;
        }
      }
    };
    spawn(prePedals, true);
    for (const auto& nid : nonPedals) orderedIds.push_back(nid);
    spawn(postPedals, false);

    services_.chain.refresh(true);
    for (const auto& item : services_.chain.state().lane(ChainSide::left)) {
      if (std::find(orderedIds.begin(), orderedIds.end(), item.blockId) == orderedIds.end())
        orderedIds.push_back(item.blockId);
    }
    if (orderedIds.size() > 1) services_.chain.reorderBlocks(orderedIds);
    if (!heroId.empty()) selectBlock(heroId);
  }

  struct RailHit { juce::Rectangle<float> rect; std::string blockId; };

  Services& services_;
  juce::SharedResourcePointer<vttrig_ui::VttrigAssetBank> assets_;
  vttrig_ui::VttrigKnobLookAndFeel knobLnf_;
  std::string selectedBlockId_, insertAnchor_;
  std::string compareSource_, dspId_, namId_;
  bool insertBefore_ = false;
  int railStart_ = 0;
  juce::Rectangle<float> prevRail_, nextRail_;
  bool gainDiagEnabled_ = false;

  juce::Rectangle<int> sceneBounds_, boardBounds_, railBounds_;
  juce::Rectangle<float> ampHeadRect_, cabRect_;
  std::vector<RailHit> railHits_;

  juce::TextButton libraryBtn_, importNamBtn_, tone3000Btn_;
  juce::TextButton inspectBtn_, hybridModeBtn_, dupBtn_, removeBtn_;
  juce::TextButton addPedalQuickBtn_, gainDiagBtn_;

  juce::Viewport boardViewport_;
  juce::Component boardContent_;
  std::vector<std::unique_ptr<InteractivePedalWidget>> pedalWidgets_;
  std::vector<std::unique_ptr<juce::TextButton>> plusBtns_;

  std::unique_ptr<VttrigLibraryOverlay> libraryOverlay_;
};

}  // namespace t3k::ui
