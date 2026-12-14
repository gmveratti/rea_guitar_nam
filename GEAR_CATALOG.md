# VTTRIG Gear Catalog & NAM Classification (`vttrig::gear`)

Header-only, zero-dependency C++20 library for classifying guitar amplifiers, NAM pedal captures, full rigs, and speaker cabinet IRs, attaching authentic physical visual styling without scattered UI conditionals.

- **Header**: `vttrig_dsp/include/vttrig_dsp/gear_catalog.hpp`
- **Unit Tests**: `vttrig_dsp/tests/gear_catalog_tests.cpp`
- **Namespace**: `vttrig::gear`
- **Dependencies**: Standard C++20 only (zero JUCE dependency).

---

## Classification Priority Hierarchy

`classifyGear(const GearHints& hints)` resolves both `EquipmentType` and `GearFamilyId` strictly in the following order of authority:

1. **Structured TONE3000 Metadata** (`toneGear`, `toneTitle`, `toneMake`, `toneTags`)
2. **Internal NAM JSON Metadata** (`namGearType`, `namArchitecture`, `namChannels`, `isA2`, `isSlimmable`, `namModelName`)
3. **Pack / Folder Name** (`packName`, `folderName`, or parent directory extracted from `filePath`)
4. **File Extension & File Name** (`fileName` / `filePath`) matched against the centralized alias + regex dictionary
5. **Manual Override** (`applyManualOverride` / `withManualOverride`), which always wins (`confidence = 1.0`, `isManuallyOverridden = true`) and keeps `hasCabinet`, `brand`, `displayName`, and `visualStyle` synchronized.

---

## NAM Architecture Detection (`A1` vs `A2Lite` vs `A2Full`)

`detectNamArchitecture(const GearHints& hints, bool* fromMetadata)` inspects **only actual internal NAM model metadata** (`isA2`, `namArchitecture`, `namChannels`, `isSlimmable`):

- **Never guessed from filenames**: A file named `Fender Twin Reverb A2.nam` with `isA2 = false` (or `namArchitecture = "WaveNet"` / `"LSTM"`) classifies strictly as `NamArchitecture::A1` (`architectureFromMetadata = true`).
- **Without NAM metadata**: Returns `NamArchitecture::Unknown` (`architectureFromMetadata = false`) rather than speculating from filename tokens.
- **A2 Lite vs A2 Full**:
  - Explicit architecture tokens (`lite`, `feather`, `nano`, `small` vs `full`, `standard`, `large`) take precedence.
  - Otherwise, when `isA2 == true` (or `isSlimmable == true` / architecture mentions `a2`), `namChannels <= 12` resolves to `NamArchitecture::A2Lite` and `namChannels > 12` (or unspecified) resolves to `NamArchitecture::A2Full`.

---

## Equipment Types & Automatic Cabinet Safety

| `EquipmentType` | `hasCabinet` | `needsExternalCabinet()` | Description |
| :--- | :---: | :---: | :--- |
| `AmpHead` | `false` | `true` | Amp-only / DI capture; safe to pair with an external IR cabinet. |
| `AmpCab` | `true` | `false` | Amp + cabinet capture (e.g. mic'd cab); **never** receives an automatic extra cabinet. |
| `FullRig` | `true` | `false` | Complete rig capture (pedals + amp + cab/mic); **never** receives an automatic extra cabinet. |
| `PedalCapture` | `false` | `false` | NAM overdrive/distortion/fuzz/boost stompbox capture. |
| `CabinetIR` | `true` | `false` | Impulse response audio file (`.wav`, `.ir`, `.aif`, `.aiff`, `.flac`). |
| `Unknown` | `false` | `false` | Unclassified file. |

---

## Visual Styling System (`GearVisualStyle`)

Every catalog family carries an authentic `GearVisualStyle` descriptor so UI layers can render physical equipment directly from classification data:

- `chassisType`: `ChassisType::Head`, `Combo`, `Cabinet`, or `Stompbox`
- `tolexHex`: Outer cabinet tolex or pedal enclosure hex color (`#RRGGBB`)
- `grilleHex`: Speaker grille cloth or front vent hex color
- `faceplateHex`: Control panel faceplate hex color
- `accentHex`: Piping, stripe, or LED accent hex color
- `labelHex`: Panel lettering / silkscreen hex color
- `knobStyle`: `MarshallGold`, `SkirtedAmp`, `ChickenHead`, `ChromeKnurled`, `Pointer`, `FlutedPedal`, `Davies1900`, `SpeedKnob`
- `badgeText`: Short chassis nameplate text (e.g. `"JCM800"`, `"TWIN"`, `"AC30"`, `"RECTO"`, `"TS808"`, `"1960 4x12"`)

---

## Centralized Gear Family Catalog

### Amplifiers (29 families)

| Brand | Families (`GearFamilyId`) | Default Chassis |
| :--- | :--- | :--- |
| **Fender** | `FenderTwin`, `FenderDeluxe`, `FenderPrinceton`, `FenderBassman`, `FenderAmp` | Combo |
| **Marshall** | `MarshallJcm800`, `MarshallJcm900`, `MarshallJcm2000`, `MarshallPlexi`, `MarshallJubilee`, `MarshallAmp` | Head |
| **Vox** | `VoxAc15`, `VoxAc30` | Combo |
| **Mesa/Boogie** | `MesaMark`, `MesaRectifier` | Head |
| **Orange** | `Orange` | Head |
| **Peavey** | `Peavey5150`, `Peavey6505` | Head |
| **EVH** | `Evh5150` | Head |
| **Soldano** | `Soldano` | Head |
| **Dumble** | `Dumble` | Head |
| **Roland** | `RolandJc120` | Combo |
| **Hiwatt** | `Hiwatt` | Head |
| **Friedman** | `Friedman` | Head |
| **Bogner** | `Bogner` | Head |
| **Diezel** | `Diezel` | Head |
| **Matchless** | `Matchless` | Combo |
| **Generic** | `GenericAmpHead`, `GenericAmpCombo` | Head / Combo |

### Pedals — NAM Pedal Captures (11 families)

`PedalTubeScreamer`, `PedalRat`, `PedalBigMuff`, `PedalKlon`, `PedalBossDs1`, `PedalBossSd1`, `PedalFuzzFace`, `PedalToneBender`, `PedalBluesbreaker`, `PedalTrebleBooster`, `GenericPedal` (all `ChassisType::Stompbox`).

### Cabinets — IR WAVs (6 families)

`CabMarshall4x12`, `CabMesa4x12`, `CabFender`, `CabVox2x12`, `CabOrange`, `GenericCabinet` (all `ChassisType::Cabinet`).

---

## Usage Example

```cpp
#include <vttrig_dsp/gear_catalog.hpp>

vttrig::gear::GearHints hints;
hints.toneGear = "amp";
hints.toneMake = "Marshall";
hints.toneTitle = "1982 JCM800 2203";
hints.isA2 = true;
hints.namChannels = 8;
hints.fileName = "Marshall JCM800 A2.nam";

auto gear = vttrig::gear::classifyGear(hints);
// gear.family == GearFamilyId::MarshallJcm800
// gear.equipmentType == EquipmentType::AmpHead
// gear.needsExternalCabinet() == true
// gear.architecture == NamArchitecture::A2Lite
// gear.visualStyle.badgeText == "JCM800"

// Optional user override
vttrig::gear::GearManualOverride overrideData;
overrideData.equipmentType = vttrig::gear::EquipmentType::FullRig;
vttrig::gear::applyManualOverride(gear, overrideData);
// gear.hasCabinet == true, gear.needsExternalCabinet() == false
```

---

## Extending the Catalog

To add a new amplifier, pedal, or cabinet family:

1. Add a new enumerator to `GearFamilyId`.
2. Append a `GearFamilySpec` entry to `gearCatalog()` with its unique `key`, `brand`, `displayName`, `category`, `defaultEquipmentType`, `GearVisualStyle`, normalized word/phrase `aliases`, optional `regexPatterns`, and `specificity` (use `30-36` for specific models, `10-15` for brand fallbacks, `5-6` for generic fallbacks).
3. Add a verification test case in `vttrig_dsp/tests/gear_catalog_tests.cpp`.
