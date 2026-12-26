#include "AddTile.h"

#include "GalleryGeometry.h"
#include "core/Help.h"
#include "core/Icons.h"
#include "core/Paint.h"
#include "core/Theme.h"
#include <vttrig_dsp/pedal_factory.hpp>

namespace t3k::ui {

AddTile::AddTile(Services& services, std::string blockId, int size)
    : GalleryTile(services, std::move(blockId), size) {
  setHelpText(help::text(help::Key::addTile));
  setTitle("Add Tone");
}

void AddTile::setRouting(Routing routing) {
  if (routing_ == routing) return;
  routing_ = routing;
  repaint();
}

void AddTile::setCanPaste(bool canPaste) { canPaste_ = canPaste; }

void AddTile::open() {
  if (onAdd) onAdd(blockId());
}

std::vector<ContextMenu::Item> AddTile::menuItems() {
  std::vector<ContextMenu::Item> items{
      {"Add VTTRIG Pedal...", Icon::AudioLines, help::Key::addTile,
       [this] {
         juce::PopupMenu menu;
         const auto& catalog = vttrig::dsp::pedalCatalog();
         const char* categories[] = {"Dynamics", "Drive", "Tone", "Modulation", "Time"};
         int nextId = 1;
         std::vector<std::string> idByMenuId;
         idByMenuId.emplace_back();  // 1-based
         for (const char* cat : categories) {
           juce::PopupMenu sub;
           for (const auto& entry : catalog) {
             if (juce::String(entry.category) == cat) {
               sub.addItem(nextId++, entry.displayName);
               idByMenuId.emplace_back(entry.id);
             }
           }
           menu.addSubMenu(cat, sub);
         }
         const std::string targetId = blockId();
         auto& backend = services().backend;
         menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                            [&backend, targetId, idByMenuId](int result) {
                              if (result > 0 && static_cast<size_t>(result) < idByMenuId.size()) {
                                backend.addPedalBlock(idByMenuId[static_cast<size_t>(result)], targetId);
                              }
                            });
       },
       /*disabled=*/false},
      {"Paste", Icon::ClipboardPaste, help::Key::pasteBlock,
       [this] { if (onPaste) onPaste(blockId()); }, /*disabled=*/!canPaste_},
  };
  for (auto& item : localLoadItems()) items.push_back(std::move(item));
  return items;
}

void AddTile::paint(juce::Graphics& g) {
  const auto box = getLocalBounds().toFloat();
  const bool armed = dropArmed();
  paint::fill(g, box, gallery::kTileCorner, theme::kSurfaceRaised);
  paint::dashedBorder(g, box, gallery::kTileCorner,
                      armed ? gallery::kFileDropBorder : gallery::kAddTileBorder,
                      gallery::kAddTileBorderWidth);

  if (armed) {
    const float s = gallery::kFileDropGlyphSize;
    Icons::draw(g, Icon::Upload, box.withSizeKeepingCentre(s, s), theme::kGray);
    return;
  }

  const int size = tileSize();
  const int icon = gallery::plusIconSize(size);
  // Routing lines are anchored inside the border (absolute children position
  // against the padding box), so the run to the plus ring is a border-width
  // shorter than measured from the tile's outer edge.
  if (!travelling() && routing_ != Routing::none) {
    const float run = size / 2.0f - icon / 2.0f + gallery::plusCircleInset(icon) -
                      gallery::kAddTileBorderWidth;
    const float y = box.getCentreY() - gallery::kLineWidth / 2;
    g.setColour(theme::kWhite);
    if (routing_ == Routing::left || routing_ == Routing::both)
      g.fillRect(juce::Rectangle<float>(gallery::kAddTileBorderWidth, y, run, gallery::kLineWidth));
    if (routing_ == Routing::right || routing_ == Routing::both)
      g.fillRect(juce::Rectangle<float>(box.getRight() - gallery::kAddTileBorderWidth - run, y, run,
                                        gallery::kLineWidth));
  }
  Icons::draw(g, Icon::PlusCircle, box.withSizeKeepingCentre(icon, icon), theme::kWhite,
              /*strokeWidth=*/1.0f);
}

}  // namespace t3k::ui
