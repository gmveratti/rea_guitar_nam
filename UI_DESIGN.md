# VTTRIG — UI Design & Visual Validation (Phase III)

## 1. Structural Architecture (AmpliTube / TONEX Inspired, Independent Identity)

In Phase III, the TONE3000 tile gallery was structurally replaced as the primary view by `VttrigStudioView` (`vttrig_app/plugin/ui/views/VttrigStudioView.h`), hosted inside `ChainScreen`:

1. **Left — Searchable Gear Library Sidebar (`VTTRIG GEAR LIBRARY`)**
   - Quick buttons for `+ NAM / IR` (local file picker) and `TONE3000` (on-demand cloud browser — no longer dominates the interface).
   - Live text search + category filter pills (`ALL`, `DRV`, `DYN`, `MOD`, `TIME`).
   - Categorized catalog of all 15 VTTRIG modular DSP pedals (`Dynamics`, `Drive`, `Tone`, `Modulation`, `Time`).
2. **Center — Wide Physical Equipment Stage**
   - Displays the currently selected equipment in **authentic physical aspect ratios** (`fitPhysicalRect` in `VttrigGearArtwork.h`):
     - **Amp Head:** `2.30:1` (Marshall JCM800/Plexi gold faceplate + piping, Mesa diamond-plate, Peavey 5150 stripe, Orange tolex, Hiwatt panel, carry handle, corner protectors).
     - **Combo Amp:** `1.42:1` (Fender Twin/Deluxe/Bassman, Vox AC30 diamond cloth, Roland JC-120 twin silver dust-cap speakers).
     - **Cabinet:** `1.08:1` (4x12 and 2x12 woven grille + speaker cones + corner protectors).
     - **Stompbox:** `0.68:1` (individual enclosure colors per pedal, side 1/4" jacks, chassis screws, LED jewel, clickable 3D metallic footswitch).
   - **Live Interactive Controls:** Custom `VttrigKnobLookAndFeel` brushed metallic rotary knobs with amber value arcs matching the faceplate.
   - **Honest NAM Controls:** Native DSP pedals show `PEDAL PARAMETERS (LIVE DSP)`. NAM/IR captures explicitly show `EXTERNAL BLOCK DSP (NAM CAPTURE SNAPSHOT - NOT CAPTURED AMP KNOBS)` with real Input, Output, and Mix controls (never faking captured amp EQ).
   - **Stage Toolbar:** `ACTIVE/BYPASSED`, `SWAP` (for NAM/IR), `EQ / INSPECT` (opens full parametric BlockDetail), `<` / `>` reorder, `DUP` duplicate, and `REMOVE`.
3. **Bottom — Always-Visible Compact Signal Chain Bar (`IN -> ... -> OUT`)**
   - Compact equipment thumbnails in proportional widths with amber signal-flow arrows (`─►`), active selection ring, **Drag-and-Drop reordering** (`juce::DragAndDropContainer` / `DragAndDropTarget`), right-click quick bypass, and compact `+` quick-add button (replacing giant empty TONE3000 insert squares).

## 2. Iterative Visual Validation (Real Screenshots from `VTTRIG.exe`)

Screenshots were captured directly from the running `builds/VTTRIG.exe` using the optional `--vttrig-snapshot <dir>` flag in `NativeEditor.cpp` (inactive during normal usage) and inspected across 2 visual iterations:

- **Pass 1 Findings (`00_startup_studio.png`, `01_stage_pedal_drive.png`):**
  - Stompbox silk-screen names truncated (`"VTT DRI..."`, `"VTT CHO..."`).
  - Default JUCE rotary sliders looked generic compared to the metallic faceplate knobs.
  - Native DSP pedals showed `"PEDALCAPTURE"` instead of `"VTTRIG DSP | OVERDRIVE"`.
  - No signal-flow arrows between modules in the bottom chain bar.
- **Pass 2 Fixes & Verification (inspected via `read_file`):**
  - Stripped redundant `"VTT "` prefix on pedal faceplates + switched to `drawFittedText` -> zero text truncation.
  - Implemented `VttrigKnobLookAndFeel` brushed metallic knobs with amber arcs.
  - Added amber signal-flow arrows (`─►`) between all slots in the bottom chain bar.
  - Fixed UTF-8 mojibake (`â€¢` / `â€”`) under MSVC Windows-1252 by switching separators to clean ASCII (`|` and `-`).
- **Verified Pass 2 Real Screenshots (`builds/screenshots/`):**
  - `builds/screenshots/00_startup_studio.png`
  - `builds/screenshots/01_stage_pedal_drive.png`
  - `builds/screenshots/02_stage_amp_head.png`
  - `builds/screenshots/03_stage_cab_4x12.png`
  - `builds/screenshots/04_stage_amp_combo.png`
