#pragma once

// VTTRIG Library Overlay (Section 5: Biblioteca)
// Full-width modal studio library with collapsible left navigation (Presets,
// Pedais, Amps, Gabinetes), large photorealistic thumbnail grid/list in the
// center, and detailed inspector + action panel on the right.

#include <juce_gui_basics/juce_gui_basics.h>
#include <vttrig_dsp/pedal_factory.hpp>

#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <map>
#include "widgets/VttrigKnob.h"

#include "core/VttrigAssets.h"
#include "services/Services.h"

namespace t3k::ui {

class VttrigLibraryOverlay : public juce::Component {
 public:
  enum class Section { Presets, Pedals, Amps, Cabinets };

  explicit VttrigLibraryOverlay(Services& services, vttrig_ui::VttrigAssetBank& assets)
      : services_(services), assets_(assets) {
    setOpaque(true);

    closeBtn_.setButtonText("X");
    styleBtn(closeBtn_, juce::Colour(vttrig_ui::palette::kSurfaceElev), juce::Colour(vttrig_ui::palette::kIvory));
    closeBtn_.onClick = [this] {
      if (onClose) onClose();
    };
    addAndMakeVisible(closeBtn_);

    const std::pair<const char*, Section> navs[] = {
        {"Presets", Section::Presets},
        {"Pedais", Section::Pedals},
        {"Capturas NAM", Section::Amps},
        {"Gabinetes (IR)", Section::Cabinets},
    };
    for (const auto& [label, sec] : navs) {
      auto b = std::make_unique<juce::TextButton>(label);
      b->onClick = [this, sec] { setSection(sec); };
      addAndMakeVisible(*b);
      navBtns_.push_back({std::move(b), sec});
    }

    searchBox_.setTextToShowWhenEmpty("Buscar pedais, rigs ou capturas...",
                                      juce::Colour(vttrig_ui::palette::kSecondary).withAlpha(0.6f));
    searchBox_.setColour(juce::TextEditor::backgroundColourId, juce::Colour(vttrig_ui::palette::kBg));
    searchBox_.setColour(juce::TextEditor::outlineColourId, juce::Colour(vttrig_ui::palette::kBorder));
    searchBox_.setColour(juce::TextEditor::focusedOutlineColourId, juce::Colour(vttrig_ui::palette::kSelection));
    searchBox_.setColour(juce::TextEditor::textColourId, juce::Colour(vttrig_ui::palette::kIvory));
    searchBox_.onTextChange = [this] { rebuildGrid(); };
    addAndMakeVisible(searchBox_);

    const std::pair<const char*, const char*> cats[] = {
        {"Todos", ""}, {"Drive", "Drive"}, {"Dinamica", "Dynamics"},
        {"Tom", "Tone"}, {"Modulacao", "Modulation"}, {"Tempo", "Time"}};
    for (const auto& [lbl, cat] : cats) {
      auto b = std::make_unique<juce::TextButton>(lbl);
      const juce::String cStr(cat);
      b->onClick = [this, cStr] {
        catFilter_ = cStr;
        updateCategoryPills();
        rebuildGrid();
      };
      addAndMakeVisible(*b);
      catBtns_.push_back({std::move(b), cStr});
    }

    gridViewport_.setViewedComponent(&gridContent_, false);
    gridViewport_.setScrollBarsShown(true, false);
    addAndMakeVisible(gridViewport_);

    primaryActionBtn_.setButtonText("+ Adicionar ao Pedalboard");
    styleBtn(primaryActionBtn_, juce::Colour(vttrig_ui::palette::kSelection), juce::Colour(vttrig_ui::palette::kBg));
    primaryActionBtn_.onClick = [this] { triggerPrimaryAction(); };
    addAndMakeVisible(primaryActionBtn_);

    importLocalBtn_.setButtonText("Importar .NAM / .WAV");
    styleBtn(importLocalBtn_, juce::Colour(vttrig_ui::palette::kSurfaceElev), juce::Colour(vttrig_ui::palette::kIvory));
    importLocalBtn_.onClick = [this] {
      if (onImportLocal) onImportLocal();
    };
    addAndMakeVisible(importLocalBtn_);

    tone3000Btn_.setButtonText("Explorar TONE3000");
    styleBtn(tone3000Btn_, juce::Colour(0xff2a1e14), juce::Colour(vttrig_ui::palette::kCopper));
    tone3000Btn_.onClick = [this] {
      if (onOpenTone3000) onOpenTone3000();
    };
    addAndMakeVisible(tone3000Btn_);

    favourites_.setButtonText("Favoritos");
    favourites_.setClickingTogglesState(true);
    favourites_.onClick = [this] { rebuildGrid(); };
    addAndMakeVisible(favourites_);
    mark_.onClick = [this] {
      auto key = selectedKey();
      if (key.isEmpty()) return;
      auto items = saved("favorites");
      if (items.contains(key)) items.removeString(key); else items.add(key);
      save("favorites", items);
      rebuildGrid();
    };
    addAndMakeVisible(mark_);
    collect_.setButtonText("+ Arquivos");
    collect_.onClick = [this] { addFiles(); };
    addAndMakeVisible(collect_);
    forget_.setButtonText("Desvincular");
    forget_.onClick = [this] {
      auto items = saved("files");
      items.removeString(selectedFile_);
      save("files", items);
      auto fav = saved("favorites");
      fav.removeString(selectedFile_);
      save("favorites", fav);
      selectedFile_.clear();
      rebuildGrid();
    };
    addAndMakeVisible(forget_);
    setSection(Section::Pedals);
  }

  ~VttrigLibraryOverlay() override { gridViewport_.setViewedComponent(nullptr, false); }

  std::function<void()> onClose;
  std::function<void(const std::string& pedalId)> onAddPedal;
  std::function<void(int starterRigId)> onLoadStarterRig;
  std::function<void()> onImportLocal;
  std::function<void(const juce::File&)> onChooseFile;
  std::function<void()> onOpenTone3000;

  void setSection(Section sec) {
    section_ = sec;
    searchBox_.setText({}, false);
    selectedFile_.clear();
    gridViewport_.setViewPosition(0, 0);
    const bool files = sec == Section::Amps || sec == Section::Cabinets;
    collect_.setVisible(files);
    forget_.setVisible(files);
    for (auto& n : navBtns_) {
      const bool active = (n.sec == section_);
      styleBtn(*n.btn,
               active ? juce::Colour(vttrig_ui::palette::kSurfaceElev) : juce::Colours::transparentBlack,
               active ? juce::Colour(vttrig_ui::palette::kSelection) : juce::Colour(vttrig_ui::palette::kSecondary));
    }
    const bool showCats = (section_ == Section::Pedals);
    for (auto& c : catBtns_) c.btn->setVisible(showCats);
    updateCategoryPills();

    if (section_ == Section::Pedals) {
      selectedPedalId_ = "VTTDISTORTION";
      primaryActionBtn_.setButtonText("+ Adicionar ao Pedalboard");
    } else if (section_ == Section::Presets) {
      selectedPresetIdx_ = 1;
      primaryActionBtn_.setButtonText("Carregar Rig no Estudio");
    } else if (section_ == Section::Amps) {
      primaryActionBtn_.setButtonText("Importar Captura .NAM");
    } else {
      primaryActionBtn_.setButtonText("Importar Gabinete .WAV (IR)");
    }
    rebuildGrid();
    resized();
    repaint();
  }

  void paint(juce::Graphics& g) override {
    g.fillAll(juce::Colour(vttrig_ui::palette::kBg));

    // Top bar
    auto topBar = getLocalBounds().removeFromTop(48);
    g.setColour(juce::Colour(vttrig_ui::palette::kSurface));
    g.fillRect(topBar);
    g.setColour(juce::Colour(vttrig_ui::palette::kBorder));
    g.drawHorizontalLine(topBar.getBottom() - 1, 0.0f, static_cast<float>(getWidth()));

    g.setColour(juce::Colour(vttrig_ui::palette::kIvory));
    g.setFont(juce::FontOptions(16.0f, juce::Font::bold));
    g.drawText("Biblioteca de equipamentos", 18, 14, 300, 20, juce::Justification::centredLeft);

    // Left nav surface
    g.setColour(juce::Colour(vttrig_ui::palette::kSurface));
    g.fillRect(navBounds_);
    g.setColour(juce::Colour(vttrig_ui::palette::kBorder));
    g.drawVerticalLine(navBounds_.getRight() - 1, static_cast<float>(navBounds_.getY()),
                       static_cast<float>(navBounds_.getBottom()));

    // Right inspector panel
    g.setColour(juce::Colour(vttrig_ui::palette::kSurface));
    g.fillRect(inspectorBounds_);
    g.setColour(juce::Colour(vttrig_ui::palette::kBorder));
    g.drawVerticalLine(inspectorBounds_.getX(), static_cast<float>(inspectorBounds_.getY()),
                       static_cast<float>(inspectorBounds_.getBottom()));

    // Section heading in center
    auto hdr = centerBounds_.withHeight(28).reduced(14, 0);
    g.setColour(juce::Colour(vttrig_ui::palette::kIvory));
    g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
    const char* heading = (section_ == Section::Pedals)   ? "Pedais VTTRIG DSP"
                          : (section_ == Section::Presets) ? "Rigs Iniciais de Fabrica (5)"
                          : (section_ == Section::Amps)    ? "Amplificadores e pedais NAM"
                                                           : "Gabinetes (Respostas ao Impulso IR)";
    g.drawText(heading, hdr, juce::Justification::centredLeft);
    if (cards_.empty()) {
      g.setFont(juce::FontOptions(13.0f));
      g.drawText("Nenhum resultado", gridViewport_.getBounds(), juce::Justification::centred);
    }

    paintInspector(g);
  }

  void resized() override {
    auto r = getLocalBounds();
    auto topBar = r.removeFromTop(48);
    closeBtn_.setBounds(topBar.removeFromRight(42).reduced(6, 9));

    const int navW = std::clamp(r.getWidth() / 6, 155, 195);
    const int inspW = std::clamp(r.getWidth() / 4, 230, 290);
    navBounds_ = r.removeFromLeft(navW);
    inspectorBounds_ = r.removeFromRight(inspW);
    centerBounds_ = r;

    // Left nav buttons
    auto nb = navBounds_.reduced(10, 12);
    for (auto& n : navBtns_) {
      n.btn->setBounds(nb.removeFromTop(32));
      nb.removeFromTop(6);
    }
    nb.removeFromTop(10);
    importLocalBtn_.setBounds(nb.removeFromBottom(30));
    nb.removeFromBottom(6);
    tone3000Btn_.setBounds(nb.removeFromBottom(30));

    // Center search + category pills + grid
    auto cb = centerBounds_.reduced(14, 8);
    cb.removeFromTop(26);  // heading
    auto search = cb.removeFromTop(28);
    favourites_.setBounds(search.removeFromRight(88));
    search.removeFromRight(6);
    if (collect_.isVisible()) {
      collect_.setBounds(search.removeFromRight(94));
      search.removeFromRight(6);
    }
    searchBox_.setBounds(search);
    cb.removeFromTop(8);
    if (section_ == Section::Pedals) {
      auto pillRow = cb.removeFromTop(24);
      const int n = static_cast<int>(catBtns_.size());
      const int pw = std::min(92, (pillRow.getWidth() - (n - 1) * 6) / std::max(1, n));
      for (int i = 0; i < n; ++i) {
        catBtns_[static_cast<size_t>(i)].btn->setBounds(pillRow.removeFromLeft(pw));
        pillRow.removeFromLeft(6);
      }
      cb.removeFromTop(8);
    }
    gridViewport_.setBounds(cb);
    layoutGrid();

    // Inspector action button at bottom
    auto ib = inspectorBounds_.reduced(14, 14);
    primaryActionBtn_.setBounds(ib.removeFromBottom(32));
    ib.removeFromBottom(4);
    auto buttons = ib.removeFromBottom(24);
    if (forget_.isVisible()) forget_.setBounds(buttons.removeFromRight(90));
    mark_.setBounds(buttons);
  }

 private:
  static void styleBtn(juce::TextButton& b, juce::Colour bg, juce::Colour fg) {
    b.setColour(juce::TextButton::buttonColourId, bg);
    b.setColour(juce::TextButton::textColourOffId, fg);
    b.setColour(juce::TextButton::textColourOnId, fg);
  }

  class GridCard : public juce::Component {
   public:
    GridCard(juce::String title, juce::String sub, const juce::Image* img, bool selected,
             std::function<void()> onClick, std::function<void()> onDoubleClick)
        : title_(std::move(title)),
          sub_(std::move(sub)),
          img_(img),
          selected_(selected),
          onClick_(std::move(onClick)),
          onDoubleClick_(std::move(onDoubleClick)) {
      setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }
    void mouseUp(const juce::MouseEvent& e) override {
      if (e.getNumberOfClicks() == 1 && onClick_) {
        auto fn = onClick_;
        fn();
      }
    }
    void mouseDoubleClick(const juce::MouseEvent&) override {
      auto fn = onDoubleClick_;
      if (fn) fn();
    }
    void paint(juce::Graphics& g) override {
      auto b = getLocalBounds().toFloat().reduced(2.0f);
      g.setColour(juce::Colour(selected_ ? vttrig_ui::palette::kSurfaceElev : vttrig_ui::palette::kSurface));
      g.fillRoundedRectangle(b, 8.0f);
      g.setColour(juce::Colour(selected_ ? vttrig_ui::palette::kSelection : vttrig_ui::palette::kBorder));
      g.drawRoundedRectangle(b, 8.0f, selected_ ? 1.8f : 1.0f);

      auto imgBox = b.reduced(10.0f).removeFromTop(b.getHeight() - 48.0f);
      if (img_ != nullptr && img_->isValid()) {
        g.drawImage(*img_, imgBox, juce::RectanglePlacement::centred);
      }
      auto txtBox = b.reduced(8.0f, 6.0f).removeFromBottom(32.0f);
      g.setColour(juce::Colour(vttrig_ui::palette::kIvory));
      g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
      g.drawFittedText(title_, txtBox.removeFromTop(16.0f).toNearestInt(), juce::Justification::centred, 1);
      g.setColour(juce::Colour(vttrig_ui::palette::kSecondary));
      g.setFont(juce::FontOptions(9.5f));
      g.drawFittedText(sub_, txtBox.toNearestInt(), juce::Justification::centred, 1);
    }

   private:
    juce::String title_, sub_;
    const juce::Image* img_ = nullptr;
    bool selected_ = false;
    std::function<void()> onClick_;
    std::function<void()> onDoubleClick_;
  };

  void updateCategoryPills() {
    for (auto& c : catBtns_) {
      const bool active = (catFilter_ == c.cat);
      styleBtn(*c.btn,
               active ? juce::Colour(vttrig_ui::palette::kSelection) : juce::Colour(vttrig_ui::palette::kSurfaceElev),
               active ? juce::Colour(vttrig_ui::palette::kBg) : juce::Colour(vttrig_ui::palette::kSecondary));
    }
  }

  juce::StringArray saved(const juce::String& name) const {
    juce::StringArray list;
    auto data = services_.prefs.getJson("vttrig.library." + name);
    if (auto* a = data.getArray())
      for (const auto& entry : *a)
        if (entry.isString()) list.addIfNotAlreadyThere(entry.toString());
    return list;
  }

  void save(const juce::String& name, const juce::StringArray& items) {
    juce::Array<juce::var> list;
    for (const auto& item : items) list.add(juce::var(item));
    services_.prefs.setJson("vttrig.library." + name, juce::var(list));
  }

  juce::String selectedKey() const {
    if (section_ == Section::Pedals) return juce::String(selectedPedalId_);
    if (section_ == Section::Presets) return "rig-" + juce::String(selectedPresetIdx_);
    return selectedFile_;
  }

  void addFiles() {
#if JUCE_IOS
    if (onImportLocal) onImportLocal();
#else
    if (picker_) return;
    const bool nam = section_ == Section::Amps;
    picker_ = std::make_unique<juce::FileChooser>("Adicionar arquivos", juce::File{}, nam ? "*.nam" : "*.wav");
    juce::Component::SafePointer<VttrigLibraryOverlay> weak(this);
    picker_->launchAsync(juce::FileBrowserComponent::openMode |
                          juce::FileBrowserComponent::canSelectFiles |
                          juce::FileBrowserComponent::canSelectMultipleItems,
        [weak, nam](const juce::FileChooser& chooser) {
          const auto files = chooser.getResults();
          juce::MessageManager::callAsync([weak, nam, files] {
            if (!weak) return;
            weak->picker_.reset();
            auto paths = weak->saved("files");
            for (const auto& f : files)
              if (f.hasFileExtension(nam ? ".nam" : ".wav"))
                paths.addIfNotAlreadyThere(f.getFullPathName());
            weak->save("files", paths);
            weak->rebuildGrid();
          });
        });
#endif
  }

  // Stable image addresses for GridCard. Render once per model on the UI
  // thread, using the factory defaults without inserting a live chain block.
  std::map<std::string, juce::Image> previews_;
  vttrig_ui::VttrigKnobLookAndFeel previewKnobs_;
  const juce::Image* pedalPreview(const std::string& id) {
    const auto spec = assets_.specForPedal(id);
    if (!spec.chassis || !spec.chassis->isValid()) return spec.chassis;
    auto& image = previews_[id];
    if (image.isValid()) return &image;
    const auto pedal = vttrig::dsp::createPedalById(id);
    if (!pedal) return spec.chassis;
    const auto& params = pedal->paramDescriptors();
    const int n = std::min(spec.isWide ? 4 : 3, static_cast<int>(params.size()));
    constexpr int h = 320;
    const int w = juce::roundToInt(h * spec.aspectRatio);
    image = juce::Image(juce::Image::ARGB, w, h, true);
    juce::Graphics g(image);
    g.drawImage(*spec.chassis, image.getBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
    juce::Slider dial;
    const float centre = w * 0.5f;
    const int pitch = std::min(90, (w * 4 / 5) / std::max(1, n));
    const int size = std::min(70, pitch - 5);
    for (int i = 0; i < n; ++i) {
      const auto& param = params[static_cast<size_t>(i)];
      const int cx = juce::roundToInt(centre + (i - (n - 1) * 0.5f) * pitch);
      const float value = param.maxValue > param.minValue ?
          (param.defaultValue - param.minValue) / (param.maxValue - param.minValue) : 0.0f;
      previewKnobs_.drawRotarySlider(g, cx - size / 2, 42, size, size, value,
          3.93f, 8.64f, dial);
      g.setColour(spec.silkPrimary);
      g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
      g.drawFittedText(juce::String(param.name).toUpperCase(), cx - pitch / 2, 23,
                       pitch - 2, 17, juce::Justification::centred, 1);
    }
    vttrig_ui::drawBoutiqueLed(g, centre, 137, 7, true);
    g.setColour(spec.silkPrimary);
    g.setFont(juce::FontOptions(23.0f, juce::Font::bold));
    g.drawFittedText(spec.shortModel, 20, 155, w - 40, 31, juce::Justification::centred, 1);
    g.setColour(spec.silkAccent);
    g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    g.drawFittedText(spec.subtitle, 20, 187, w - 40, 20, juce::Justification::centred, 1);
    for (int j = -1; j <= 1; ++j)
      g.drawLine(centre - w * 0.34f, 259.0f + 5 * j, centre + w * 0.34f, 259.0f + 5 * j, 1.6f);
    vttrig_ui::drawBoutiqueFootswitch(g, centre, 259, 22, false);
    return &image;
  }

  void rebuildGrid() {
    cards_.clear();
    auto fav = saved("favorites");
    bool only = favourites_.getToggleState();
    bool matches = false;
    juce::String first;
    const auto accept = [&](const juce::String& key) {
      if (only && !fav.contains(key)) return false;
      if (first.isEmpty()) first = key;
      if (key == selectedKey()) matches = true;
      return true;
    };
    const juce::String q = searchBox_.getText().trim().toLowerCase();

    if (section_ == Section::Pedals) {
      for (const auto& entry : vttrig::dsp::pedalCatalog()) {
        if (catFilter_.isNotEmpty() && juce::String(entry.category) != catFilter_) continue;
        const auto spec = assets_.specForPedal(entry.id);
        if (q.isNotEmpty() && !juce::String(spec.shortModel).containsIgnoreCase(q) &&
            !juce::String(spec.subtitle).containsIgnoreCase(q) && !juce::String(entry.displayName).toLowerCase().contains(q) &&
            !juce::String(entry.id).toLowerCase().contains(q))
          continue;
        if (!accept(entry.id)) continue;
        const std::string pid = entry.id;
        auto card = std::make_unique<GridCard>(
            spec.shortModel, entry.category, pedalPreview(pid), selectedPedalId_ == pid,
            [this, pid] {
              selectedPedalId_ = pid;
              rebuildGrid();
              repaint();
            },
            [this, pid] {
              if (onAddPedal) onAddPedal(pid);
              if (onClose) onClose();
            });
        gridContent_.addAndMakeVisible(*card);
        cards_.push_back(std::move(card));
      }
    } else if (section_ == Section::Presets) {
      struct RigDef { int id; const char* name; const char* sub; const char* heroPedal; };
      const RigDef rigs[] = {
          {1, "Blues Drive + Spring", "Comp -> Green Drive -> Spring", "VTTDRIVE"},
          {2, "Classic Rock Crunch", "Gate -> Golden OD -> Delay -> Plate", "VTTKLON"},
          {3, "British Lead Boost", "Gate -> Range Boost -> Chorus -> Delay", "VTTTREBLE"},
          {4, "Funk Auto-Wah", "Comp -> Auto-Wah -> EQ -> Spring", "VTTAUTOWAH"},
          {5, "Ambient Swell", "Comp -> Optical Vibe -> Delay -> Plate", "VTTDELAY"},
      };
      for (const auto& r : rigs) {
        if (q.isNotEmpty() && !juce::String(r.name).toLowerCase().contains(q)) continue;
        const int rid = r.id;
        if (!accept("rig-" + juce::String(rid))) continue;
        auto card = std::make_unique<GridCard>(
            r.name, r.sub, pedalPreview(r.heroPedal), selectedPresetIdx_ == rid,
            [this, rid] {
              selectedPresetIdx_ = rid;
              rebuildGrid();
              repaint();
            },
            [this, rid] {
              if (onLoadStarterRig) onLoadStarterRig(rid);
              if (onClose) onClose();
            });
        gridContent_.addAndMakeVisible(*card);
        cards_.push_back(std::move(card));
      }
    } else {
      const bool nam = section_ == Section::Amps;
      const auto* img = nam ? &assets_.ampHeadGraphite() : &assets_.cab4x12Graphite();
      for (const auto& path : saved("files")) {
        if (!juce::File::isAbsolutePath(path)) continue;
        const juce::File file(path);
        if (!file.hasFileExtension(nam ? ".nam" : ".wav")) continue;
        if (q.isNotEmpty() && !path.containsIgnoreCase(q)) continue;
        if (!accept(path)) continue;
        auto card = std::make_unique<GridCard>(
            file.getFileNameWithoutExtension(), file.getParentDirectory().getFileName(),
            img, selectedFile_ == path,
            [this, path] { selectedFile_ = path; rebuildGrid(); },
            [this, file] { if (onChooseFile) onChooseFile(file); });
        gridContent_.addAndMakeVisible(*card);
        cards_.push_back(std::move(card));
      }
      primaryActionBtn_.setButtonText(first.isEmpty() ? "Importar arquivo" : "Usar no rig");
    }
    if (!matches && first.isNotEmpty()) {
      if (section_ == Section::Pedals) selectedPedalId_ = first.toStdString();
      else if (section_ == Section::Presets) selectedPresetIdx_ = first.getTrailingIntValue();
      else selectedFile_ = first;
      rebuildGrid();
      return;
    }
    if (first.isEmpty()) selectedFile_.clear();
    primaryActionBtn_.setEnabled(first.isNotEmpty() || collect_.isVisible());
    mark_.setEnabled(first.isNotEmpty());
    mark_.setButtonText(first.isNotEmpty() && fav.contains(selectedKey()) ? "Desfavoritar" : "Favoritar");
    forget_.setEnabled(selectedFile_.isNotEmpty());
    repaint();
    layoutGrid();
  }

  void layoutGrid() {
    const int availW = std::max(240, gridViewport_.getWidth() - 12);
    const int cols = std::max(2, availW / 148);
    const int gap = 10;
    const int cardW = (availW - (cols - 1) * gap) / cols;
    const int cardH = 148;
    int x = 0, y = 0, col = 0;
    for (auto& c : cards_) {
      c->setBounds(x, y, cardW, cardH);
      if (++col >= cols) {
        col = 0;
        x = 0;
        y += cardH + gap;
      } else {
        x += cardW + gap;
      }
    }
    const int totalH = (col == 0 ? y : y + cardH + gap) + 8;
    gridContent_.setSize(availW, std::max(totalH, gridViewport_.getHeight()));
  }

  void paintInspector(juce::Graphics& g) {
    auto b = inspectorBounds_.reduced(14, 16);
    b.removeFromBottom(66);  // primary action button
    if (cards_.empty() && !collect_.isVisible()) return;
    auto preview = b.removeFromTop(std::clamp(b.getHeight() - 108, 70, 185));
    g.setColour(juce::Colour(vttrig_ui::palette::kBg));
    g.fillRoundedRectangle(preview.toFloat(), 8.0f);
    g.setColour(juce::Colour(vttrig_ui::palette::kBorder));
    g.drawRoundedRectangle(preview.toFloat(), 8.0f, 1.0f);

    juce::String title, badge, desc;
    const juce::Image* img = nullptr;
    if (section_ == Section::Pedals) {
      const auto spec = assets_.specForPedal(selectedPedalId_);
      const auto found = previews_.find(selectedPedalId_);
      img = found != previews_.end() ? &found->second : spec.chassis;
      title = spec.shortModel;
      badge = spec.subtitle;
      desc = "Modulo DSP nativo VTTRIG em tempo real (zero alocacoes, 44.1/48/96 kHz). "
             "Duplo clique ou clique abaixo para inserir na cadeia de sinal.";
    } else if (section_ == Section::Presets) {
      img = &assets_.ampHeadGraphite();
      title = "Starter Rig #" + juce::String(selectedPresetIdx_);
      badge = "PRESET DE FABRICA VTTRIG";
      desc = "Carrega pedais calibrados preservando qualquer captura NAM/IR ja carregada no seu estudio.";
    } else if (section_ == Section::Amps) {
      img = &assets_.ampHeadGraphite();
      title = "Capturas NAM A2";
      badge = "MODO LOCAL OU TONE3000";
      desc = "Carregue arquivos .nam locais sem login ou navegue na biblioteca TONE3000 sob demanda.";
    } else {
      img = &assets_.cab4x12Graphite();
      title = "Gabinetes por IR (.WAV)";
      badge = "RESPOSTA AO IMPULSO";
      desc = "Combine qualquer cabecote NAM com respostas ao impulso 1x12, 2x12 ou 4x12 em mono ou estereo.";
    }

    if (collect_.isVisible() && selectedFile_.isNotEmpty()) {
      const juce::File file(selectedFile_);
      title = file.getFileNameWithoutExtension();
      badge = file.getFileExtension().toUpperCase();
      desc = selectedFile_;
    } else if (collect_.isVisible()) {
      desc = "Use + Arquivos para guardar referencias locais. Desvincular preserva o arquivo no disco.";
    }
    if (img != nullptr && img->isValid()) {
      g.drawImage(*img, preview.reduced(14).toFloat(), juce::RectanglePlacement::centred);
    }

    b.removeFromTop(12);
    g.setColour(juce::Colour(vttrig_ui::palette::kCopper));
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText(badge, b.removeFromTop(16), juce::Justification::centredLeft);

    g.setColour(juce::Colour(vttrig_ui::palette::kIvory));
    g.setFont(juce::FontOptions(16.0f, juce::Font::bold));
    g.drawText(title, b.removeFromTop(24), juce::Justification::centredLeft);

    b.removeFromTop(6);
    g.setColour(juce::Colour(vttrig_ui::palette::kSecondary));
    g.setFont(juce::FontOptions(11.5f));
    g.drawFittedText(desc, b.removeFromTop(90), juce::Justification::topLeft, 5);
  }

  void triggerPrimaryAction() {
    if (section_ == Section::Pedals && !selectedPedalId_.empty()) {
      if (onAddPedal) onAddPedal(selectedPedalId_);
      if (onClose) onClose();
    } else if (section_ == Section::Presets) {
      if (onLoadStarterRig) onLoadStarterRig(selectedPresetIdx_);
      if (onClose) onClose();
    } else if (selectedFile_.isNotEmpty() && onChooseFile) {
      onChooseFile(juce::File(selectedFile_));
    } else {
      if (onImportLocal) onImportLocal();
    }
  }

  struct NavItem { std::unique_ptr<juce::TextButton> btn; Section sec; };
  struct CatItem { std::unique_ptr<juce::TextButton> btn; juce::String cat; };

  Services& services_;
  vttrig_ui::VttrigAssetBank& assets_;
  Section section_ = Section::Pedals;
  juce::String catFilter_;
  std::string selectedPedalId_ = "VTTDISTORTION";
  int selectedPresetIdx_ = 1;

  juce::Rectangle<int> navBounds_, centerBounds_, inspectorBounds_;
  juce::TextButton closeBtn_, primaryActionBtn_, importLocalBtn_, tone3000Btn_;
  juce::TextEditor searchBox_;
  juce::TextButton favourites_, mark_, collect_, forget_;
  juce::String selectedFile_;
  std::unique_ptr<juce::FileChooser> picker_;
  std::vector<NavItem> navBtns_;
  std::vector<CatItem> catBtns_;
  juce::Viewport gridViewport_;
  juce::Component gridContent_;
  std::vector<std::unique_ptr<GridCard>> cards_;
};

}  // namespace t3k::ui
