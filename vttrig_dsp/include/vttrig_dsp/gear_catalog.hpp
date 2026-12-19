#pragma once

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <optional>
#include <regex>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace vttrig::gear {

// ---------------------------------------------------------------------------
// Core Enums
// ---------------------------------------------------------------------------

enum class EquipmentType {
  Unknown,
  AmpHead,
  AmpCab,
  FullRig,
  PedalCapture,
  CabinetIR
};

enum class GearCategory {
  Unknown,
  Amp,
  Pedal,
  Cabinet
};

enum class NamArchitecture {
  Unknown,
  A1,
  A2Lite,
  A2Full
};

enum class ClassificationSource {
  Unknown,
  Tone3000Metadata,
  NamMetadata,
  PackOrFolderName,
  FileName,
  ManualOverride
};

enum class ChassisType {
  Head,
  Combo,
  Cabinet,
  Stompbox
};

enum class KnobStyle {
  MarshallGold,
  SkirtedAmp,
  ChickenHead,
  ChromeKnurled,
  Pointer,
  FlutedPedal,
  Davies1900,
  SpeedKnob
};

enum class GearFamilyId {
  Unknown,

  // Amplifiers
  FenderTwin,
  FenderDeluxe,
  FenderPrinceton,
  FenderBassman,
  FenderAmp,
  MarshallJcm800,
  MarshallJcm900,
  MarshallJcm2000,
  MarshallPlexi,
  MarshallJubilee,
  MarshallAmp,
  VoxAc15,
  VoxAc30,
  MesaMark,
  MesaRectifier,
  Orange,
  Peavey5150,
  Peavey6505,
  Evh5150,
  Soldano,
  Dumble,
  RolandJc120,
  Hiwatt,
  Friedman,
  Bogner,
  Diezel,
  Matchless,
  GenericAmpHead,
  GenericAmpCombo,

  // Pedals (NAM pedal captures)
  PedalTubeScreamer,
  PedalRat,
  PedalBigMuff,
  PedalKlon,
  PedalBossDs1,
  PedalBossSd1,
  PedalFuzzFace,
  PedalToneBender,
  PedalBluesbreaker,
  PedalTrebleBooster,
  GenericPedal,

  // Cabinets (IR WAVs)
  CabMarshall4x12,
  CabMesa4x12,
  CabFender,
  CabVox2x12,
  CabOrange,
  GenericCabinet
};

// ---------------------------------------------------------------------------
// Data Structures
// ---------------------------------------------------------------------------

struct GearVisualStyle {
  ChassisType chassisType = ChassisType::Head;
  std::string tolexHex = "#1E1E22";
  std::string grilleHex = "#2A2A2E";
  std::string faceplateHex = "#18181B";
  std::string accentHex = "#C8A24A";
  std::string labelHex = "#F0EDE6";
  KnobStyle knobStyle = KnobStyle::Pointer;
  std::string badgeText = "AMP";
};

struct GearFamilySpec {
  GearFamilyId id = GearFamilyId::Unknown;
  std::string key;
  std::string brand;
  std::string displayName;
  GearCategory category = GearCategory::Unknown;
  EquipmentType defaultEquipmentType = EquipmentType::Unknown;
  GearVisualStyle visualStyle;
  std::vector<std::string> aliases;
  std::vector<std::string> regexPatterns;
  int specificity = 10;
};

struct GearHints {
  // Priority 1: Structured TONE3000 metadata
  std::string toneGear;
  std::string toneTitle;
  std::string toneMake;
  std::vector<std::string> toneTags;

  // Priority 2: Internal NAM JSON metadata
  std::string namGearType;
  std::string namArchitecture;
  std::optional<int> namChannels;
  std::optional<bool> isA2;
  std::optional<bool> isSlimmable;
  std::string namModelName;

  // Priority 3: Pack / folder name
  std::string packName;
  std::string folderName;

  // Priority 4: File name / path
  std::string fileName;
  std::string filePath;
};

struct GearManualOverride {
  std::optional<EquipmentType> equipmentType;
  std::optional<GearFamilyId> family;
  std::optional<bool> hasCabinet;
  std::optional<NamArchitecture> architecture;
  std::optional<std::string> displayName;
  std::optional<ChassisType> chassisType;
};

struct GearClassification {
  EquipmentType equipmentType = EquipmentType::Unknown;
  GearCategory category = GearCategory::Unknown;
  GearFamilyId family = GearFamilyId::Unknown;
  std::string familyKey = "unknown";
  std::string brand = "Generic";
  std::string displayName = "Unknown Gear";

  bool hasCabinet = false;
  NamArchitecture architecture = NamArchitecture::Unknown;
  bool architectureFromMetadata = false;

  ClassificationSource equipmentSource = ClassificationSource::Unknown;
  ClassificationSource familySource = ClassificationSource::Unknown;
  float confidence = 0.0f;
  bool isManuallyOverridden = false;

  GearVisualStyle visualStyle;

  [[nodiscard]] bool needsExternalCabinet() const noexcept {
    return equipmentType == EquipmentType::AmpHead && !hasCabinet;
  }

  [[nodiscard]] bool isAmp() const noexcept {
    return equipmentType == EquipmentType::AmpHead ||
           equipmentType == EquipmentType::AmpCab ||
           equipmentType == EquipmentType::FullRig;
  }

  [[nodiscard]] bool isPedal() const noexcept {
    return equipmentType == EquipmentType::PedalCapture;
  }

  [[nodiscard]] bool isCabinetIR() const noexcept {
    return equipmentType == EquipmentType::CabinetIR;
  }
};

// ---------------------------------------------------------------------------
// Enum-to-String Helpers
// ---------------------------------------------------------------------------

[[nodiscard]] inline std::string_view toString(EquipmentType type) noexcept {
  switch (type) {
    case EquipmentType::AmpHead: return "AmpHead";
    case EquipmentType::AmpCab: return "AmpCab";
    case EquipmentType::FullRig: return "FullRig";
    case EquipmentType::PedalCapture: return "PedalCapture";
    case EquipmentType::CabinetIR: return "CabinetIR";
    case EquipmentType::Unknown: return "Unknown";
  }
  return "Unknown";
}

[[nodiscard]] inline std::string_view toString(GearCategory cat) noexcept {
  switch (cat) {
    case GearCategory::Amp: return "Amp";
    case GearCategory::Pedal: return "Pedal";
    case GearCategory::Cabinet: return "Cabinet";
    case GearCategory::Unknown: return "Unknown";
  }
  return "Unknown";
}

[[nodiscard]] inline std::string_view toString(NamArchitecture arch) noexcept {
  switch (arch) {
    case NamArchitecture::A1: return "A1";
    case NamArchitecture::A2Lite: return "A2Lite";
    case NamArchitecture::A2Full: return "A2Full";
    case NamArchitecture::Unknown: return "Unknown";
  }
  return "Unknown";
}

[[nodiscard]] inline std::string_view toString(ClassificationSource src) noexcept {
  switch (src) {
    case ClassificationSource::Tone3000Metadata: return "Tone3000Metadata";
    case ClassificationSource::NamMetadata: return "NamMetadata";
    case ClassificationSource::PackOrFolderName: return "PackOrFolderName";
    case ClassificationSource::FileName: return "FileName";
    case ClassificationSource::ManualOverride: return "ManualOverride";
    case ClassificationSource::Unknown: return "Unknown";
  }
  return "Unknown";
}

[[nodiscard]] inline std::string_view toString(ChassisType chassis) noexcept {
  switch (chassis) {
    case ChassisType::Head: return "Head";
    case ChassisType::Combo: return "Combo";
    case ChassisType::Cabinet: return "Cabinet";
    case ChassisType::Stompbox: return "Stompbox";
  }
  return "Head";
}

[[nodiscard]] inline std::string_view toString(KnobStyle style) noexcept {
  switch (style) {
    case KnobStyle::MarshallGold: return "MarshallGold";
    case KnobStyle::SkirtedAmp: return "SkirtedAmp";
    case KnobStyle::ChickenHead: return "ChickenHead";
    case KnobStyle::ChromeKnurled: return "ChromeKnurled";
    case KnobStyle::Pointer: return "Pointer";
    case KnobStyle::FlutedPedal: return "FlutedPedal";
    case KnobStyle::Davies1900: return "Davies1900";
    case KnobStyle::SpeedKnob: return "SpeedKnob";
  }
  return "Pointer";
}

// ---------------------------------------------------------------------------
// Internal Text Normalization & Pattern Matching Utilities
// ---------------------------------------------------------------------------

namespace detail {

[[nodiscard]] inline std::string toLowerAscii(std::string_view input) {
  std::string out;
  out.reserve(input.size());
  for (char ch : input) {
    out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
  }
  return out;
}

// Normalizes separators to single spaces and trims ends.
[[nodiscard]] inline std::string normalizeText(std::string_view input) {
  std::string out;
  out.reserve(input.size() + 2);
  bool lastWasSpace = true;
  for (char ch : input) {
    const unsigned char uch = static_cast<unsigned char>(ch);
    if (std::isalnum(uch)) {
      out.push_back(static_cast<char>(std::tolower(uch)));
      lastWasSpace = false;
    } else if (!lastWasSpace) {
      out.push_back(' ');
      lastWasSpace = true;
    }
  }
  if (!out.empty() && out.back() == ' ') {
    out.pop_back();
  }
  return out;
}

// Pads normalized text with spaces so word-boundary phrase lookups are exact.
[[nodiscard]] inline std::string padNormalized(std::string_view normalized) {
  if (normalized.empty()) return {};
  std::string padded;
  padded.reserve(normalized.size() + 2);
  padded.push_back(' ');
  padded.append(normalized);
  padded.push_back(' ');
  return padded;
}

[[nodiscard]] inline bool containsWordPhrase(const std::string& paddedNormalized,
                                             std::string_view rawPhrase) {
  if (paddedNormalized.empty() || rawPhrase.empty()) return false;
  const std::string normPhrase = normalizeText(rawPhrase);
  if (normPhrase.empty()) return false;
  const std::string needle = padNormalized(normPhrase);
  return paddedNormalized.find(needle) != std::string::npos;
}

[[nodiscard]] inline std::string extractBaseName(std::string_view path) {
  if (path.empty()) return {};
  const size_t slashPos = path.find_last_of("/\\");
  return std::string(slashPos == std::string_view::npos ? path : path.substr(slashPos + 1));
}

[[nodiscard]] inline std::string extractParentFolder(std::string_view path) {
  if (path.empty()) return {};
  const size_t lastSlash = path.find_last_of("/\\");
  if (lastSlash == std::string_view::npos || lastSlash == 0) return {};
  const std::string_view dir = path.substr(0, lastSlash);
  const size_t prevSlash = dir.find_last_of("/\\");
  return std::string(prevSlash == std::string_view::npos ? dir : dir.substr(prevSlash + 1));
}

[[nodiscard]] inline std::string extractExtensionLower(std::string_view fileName) {
  const size_t dot = fileName.find_last_of('.');
  if (dot == std::string_view::npos || dot + 1 >= fileName.size()) return {};
  return toLowerAscii(fileName.substr(dot));
}

[[nodiscard]] inline std::string stripExtension(std::string_view fileName) {
  const size_t dot = fileName.find_last_of('.');
  if (dot == std::string_view::npos) return std::string(fileName);
  return std::string(fileName.substr(0, dot));
}

[[nodiscard]] inline bool isIrAudioExtension(std::string_view extLower) noexcept {
  return extLower == ".wav" || extLower == ".ir" || extLower == ".aif" ||
         extLower == ".aiff" || extLower == ".flac";
}

[[nodiscard]] inline std::string joinNonEmpty(const std::vector<std::string>& parts) {
  std::string result;
  for (const auto& p : parts) {
    if (p.empty()) continue;
    if (!result.empty()) result.push_back(' ');
    result.append(p);
  }
  return result;
}

[[nodiscard]] inline bool hasBakedInCabinet(EquipmentType type) noexcept {
  return type == EquipmentType::AmpCab ||
         type == EquipmentType::FullRig ||
         type == EquipmentType::CabinetIR;
}

[[nodiscard]] inline GearCategory categoryForEquipment(EquipmentType type) noexcept {
  switch (type) {
    case EquipmentType::AmpHead:
    case EquipmentType::AmpCab:
    case EquipmentType::FullRig:
      return GearCategory::Amp;
    case EquipmentType::PedalCapture:
      return GearCategory::Pedal;
    case EquipmentType::CabinetIR:
      return GearCategory::Cabinet;
    case EquipmentType::Unknown:
      return GearCategory::Unknown;
  }
  return GearCategory::Unknown;
}

struct CompiledFamilyMatchers {
  std::vector<std::string> paddedAliases;
  std::vector<std::regex> compiledRegexes;
};

}  // namespace detail

// ---------------------------------------------------------------------------
// Centralized Extensible Gear Catalog
// ---------------------------------------------------------------------------

[[nodiscard]] inline const std::vector<GearFamilySpec>& gearCatalog() {
  static const std::vector<GearFamilySpec> kCatalog = {
      // ============================ AMPLIFIERS =============================

      // --- Fender ---
      {GearFamilyId::FenderTwin,
       "fender_twin",
       "Fender",
       "Fender Twin Reverb",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Combo, "#18181A", "#B9C2CC", "#121214", "#D8DEE6", "#F4F6F8",
        KnobStyle::SkirtedAmp, "TWIN"},
       {"fender twin", "twin reverb", "65 twin", "68 twin", "silverface twin",
        "blackface twin", "dual showman", "showman", "twin"},
       {R"(\btwin\s*reverb\b)", R"(\b6[58]\s*twin\b)"},
       32},

      {GearFamilyId::FenderDeluxe,
       "fender_deluxe",
       "Fender",
       "Fender Deluxe Reverb",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Combo, "#1A1918", "#B4BCC4", "#121214", "#C8B898", "#F4F4F0",
        KnobStyle::SkirtedAmp, "DELUXE"},
       {"fender deluxe", "deluxe reverb", "tweed deluxe", "5e3", "65 deluxe",
        "68 deluxe", "hot rod deluxe", "blues deluxe", "vibrolux", "super reverb"},
       {R"(\bdeluxe\s*reverb\b)", R"(\b5e3\b)"},
       32},

      {GearFamilyId::FenderPrinceton,
       "fender_princeton",
       "Fender",
       "Fender Princeton Reverb",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Combo, "#18181A", "#B2BAC2", "#121214", "#CBD2D9", "#F4F6F8",
        KnobStyle::SkirtedAmp, "PRINCETON"},
       {"fender princeton", "princeton reverb", "princeton", "65 princeton", "68 princeton"},
       {R"(\bprinceton(\s*reverb)?\b)"},
       32},

      {GearFamilyId::FenderBassman,
       "fender_bassman",
       "Fender",
       "Fender Bassman",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Combo, "#C6A468", "#7A5B36", "#C8CDD2", "#8E6B3E", "#1A1816",
        KnobStyle::ChickenHead, "BASSMAN"},
       {"fender bassman", "bassman", "59 bassman", "5f6a", "5f6 a", "tweed bassman"},
       {R"(\bbassman\b)", R"(\b5f6-?a\b)"},
       32},

      {GearFamilyId::FenderAmp,
       "fender_amp",
       "Fender",
       "Fender Amp",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Combo, "#19191B", "#B5BDC6", "#121214", "#D0D7DE", "#F4F6F8",
        KnobStyle::SkirtedAmp, "FENDER"},
       {"fender", "blackface", "silverface", "tweed champ", "champ", "pro reverb", "blues junior"},
       {},
       14},

      // --- Marshall ---
      {GearFamilyId::MarshallJcm800,
       "marshall_jcm800",
       "Marshall",
       "Marshall JCM800",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Head, "#161618", "#2B2622", "#C9A24B", "#E2C16B", "#141210",
        KnobStyle::MarshallGold, "JCM800"},
       {"marshall jcm800", "marshall jcm 800", "jcm800", "jcm 800", "2203", "2204",
        "2203x", "2204x", "800"},
       {R"(\bjcm\s*-?\s*800\b)", R"(\bmarshall\s*220[34]x?\b)"},
       34},

      {GearFamilyId::MarshallJcm900,
       "marshall_jcm900",
       "Marshall",
       "Marshall JCM900",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Head, "#161618", "#272421", "#C69F48", "#DFBE68", "#141210",
        KnobStyle::MarshallGold, "JCM900"},
       {"marshall jcm900", "marshall jcm 900", "jcm900", "jcm 900", "4100", "sl x", "slx"},
       {R"(\bjcm\s*-?\s*900\b)", R"(\bsl-?x\b)"},
       34},

      {GearFamilyId::MarshallJcm2000,
       "marshall_jcm2000",
       "Marshall",
       "Marshall JCM2000",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Head, "#161618", "#262422", "#C59E47", "#E0BF69", "#141210",
        KnobStyle::MarshallGold, "JCM2000"},
       {"marshall jcm2000", "marshall jcm 2000", "jcm2000", "jcm 2000", "dsl100",
        "dsl 100", "dsl40", "dsl 40", "dsl50", "tsl100", "tsl 100", "marshall dsl"},
       {R"(\bjcm\s*-?\s*2000\b)", R"(\b[dt]sl\s*-?\s*(40|50|60|100)\b)"},
       34},

      {GearFamilyId::MarshallPlexi,
       "marshall_plexi",
       "Marshall",
       "Marshall Plexi",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Head, "#171719", "#3B3229", "#D4AF54", "#EAD07F", "#16130F",
        KnobStyle::MarshallGold, "PLEXI"},
       {"marshall plexi", "plexi", "1959slp", "1959 slp", "1959", "super lead",
        "superlead", "1987x", "jtm45", "jtm 45", "jmp", "jmp50", "jmp100"},
       {R"(\bplexi\b)", R"(\bjtm\s*-?\s*45\b)", R"(\b1959\s*slp\b)"},
       32},

      {GearFamilyId::MarshallJubilee,
       "marshall_jubilee",
       "Marshall",
       "Marshall Silver Jubilee",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Head, "#8D9299", "#242428", "#C8CDD4", "#E5E8EC", "#141618",
        KnobStyle::MarshallGold, "JUBILEE"},
       {"silver jubilee", "marshall jubilee", "jubilee", "2555", "2555x", "2525", "2525h"},
       {R"(\b(silver\s*)?jubilee\b)", R"(\b2555x?\b)"},
       34},

      {GearFamilyId::MarshallAmp,
       "marshall_amp",
       "Marshall",
       "Marshall Amp",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Head, "#161618", "#2B2622", "#C9A24B", "#E2C16B", "#141210",
        KnobStyle::MarshallGold, "MARSHALL"},
       {"marshall", "jvm", "jvm410", "jvm 410", "sv20", "sc20"},
       {},
       14},

      // --- Vox ---
      {GearFamilyId::VoxAc15,
       "vox_ac15",
       "Vox",
       "Vox AC15",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Combo, "#1C1A19", "#5C3A24", "#6A1E24", "#D4A853", "#F4EBD9",
        KnobStyle::ChickenHead, "AC15"},
       {"vox ac15", "vox ac 15", "ac15", "ac 15", "ac15c1", "ac15hw"},
       {R"(\bac\s*-?\s*15[a-z0-9]*\b)"},
       34},

      {GearFamilyId::VoxAc30,
       "vox_ac30",
       "Vox",
       "Vox AC30",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Combo, "#1C1A19", "#5C3A24", "#6A1E24", "#D4A853", "#F4EBD9",
        KnobStyle::ChickenHead, "AC30"},
       {"vox ac30", "vox ac 30", "ac30", "ac 30", "ac30 tb", "ac30tb", "ac30c2",
        "ac30hw", "top boost", "vox"},
       {R"(\bac\s*-?\s*30[a-z0-9]*\b)"},
       32},

      // --- Mesa Boogie ---
      {GearFamilyId::MesaMark,
       "mesa_mark",
       "Mesa/Boogie",
       "Mesa/Boogie Mark",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Head, "#161618", "#252529", "#1B1C20", "#C89D46", "#ECEEF2",
        KnobStyle::Pointer, "MARK"},
       {"mesa mark", "boogie mark", "mark i", "mark ii", "mark iic", "mark iic+",
        "mark 2c", "mark iii", "mark 3", "mark iv", "mark 4", "mark v", "mark 5",
        "mark vii", "mark 7", "jp2c", "jp 2c", "triaxis"},
       {R"(\bmark\s*(i{1,3}|iv|v|vii|2c\+?|[23457])\b)", R"(\bjp-?2c\b)"},
       34},

      {GearFamilyId::MesaRectifier,
       "mesa_rectifier",
       "Mesa/Boogie",
       "Mesa/Boogie Rectifier",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Head, "#151517", "#222226", "#AEB4BC", "#E12D39", "#141618",
        KnobStyle::ChromeKnurled, "RECTO"},
       {"mesa rectifier", "dual rectifier", "triple rectifier", "single rectifier",
        "rectifier", "recto", "dual recto", "triple recto", "badlander", "mesa boogie", "mesa"},
       {R"(\b(dual|triple|single)?\s*rect(ifier|o)\b)"},
       30},

      // --- Orange ---
      {GearFamilyId::Orange,
       "orange_amp",
       "Orange",
       "Orange Amp",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Head, "#E06A1B", "#C8A97E", "#F2EFE9", "#1A1816", "#181614",
        KnobStyle::Pointer, "ORANGE"},
       {"orange", "rockerverb", "thunderverb", "or15", "or50", "or100", "or120",
        "tiny terror", "dark terror", "dual dark", "ad30", "super crush"},
       {R"(\bor-?(15|50|100|120)\b)", R"(\b(rocker|thunder)verb\b)"},
       28},

      // --- Peavey 5150 / 6505 ---
      {GearFamilyId::Peavey5150,
       "peavey_5150",
       "Peavey",
       "Peavey 5150",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Head, "#151517", "#202124", "#32363C", "#D92626", "#F2F4F7",
        KnobStyle::ChickenHead, "5150"},
       {"peavey 5150", "5150", "5150 ii", "5150ii", "5150 block", "block letter", "5150 lead"},
       {R"(\b5150(\s*ii)?\b)"},
       32},

      {GearFamilyId::Peavey6505,
       "peavey_6505",
       "Peavey",
       "Peavey 6505",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Head, "#151517", "#202124", "#2A2D32", "#C92A2A", "#F2F4F7",
        KnobStyle::ChickenHead, "6505"},
       {"peavey 6505", "6505", "6505 plus", "6505+", "6505mh", "6534", "invective"},
       {R"(\b6505(\+|plus|mh)?\b)"},
       32},

      // --- EVH ---
      {GearFamilyId::Evh5150,
       "evh_5150",
       "EVH",
       "EVH 5150 III",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Head, "#1A1A1D", "#222226", "#E8E6E1", "#D72626", "#161618",
        KnobStyle::ChickenHead, "EVH 5150"},
       {"evh", "evh 5150", "5150 iii", "5150iii", "5150 3", "5153", "evh stealth",
        "5150 stealth", "evh iconic", "5150 iconic", "evh el34"},
       {R"(\b5150\s*(iii|3)\b)", R"(\b5153\b)", R"(\bevh\b)"},
       36},

      // --- Soldano ---
      {GearFamilyId::Soldano,
       "soldano",
       "Soldano",
       "Soldano SLO-100",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Head, "#18181B", "#26262B", "#C9CDD2", "#7C3AED", "#141618",
        KnobStyle::Pointer, "SLO-100"},
       {"soldano", "slo100", "slo 100", "slo30", "slo 30", "slo", "decatone", "avenger"},
       {R"(\bslo\s*-?\s*(30|100)?\b)"},
       30},

      // --- Dumble ---
      {GearFamilyId::Dumble,
       "dumble",
       "Dumble",
       "Dumble ODS",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Head, "#2B2623", "#4A433C", "#1B1918", "#D4AF37", "#F2EFE9",
        KnobStyle::SkirtedAmp, "DUMBLE"},
       {"dumble", "overdrive special", "ods", "steel string singer", "sss", "two rock", "tworock"},
       {R"(\bdumble\b)", R"(\boverdrive\s*special\b)"},
       30},

      // --- Roland Jazz Chorus ---
      {GearFamilyId::RolandJc120,
       "roland_jc120",
       "Roland",
       "Roland JC-120",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Combo, "#17181B", "#7A818A", "#22262C", "#3B82F6", "#F0F4F8",
        KnobStyle::SkirtedAmp, "JC-120"},
       {"roland jc120", "roland jc 120", "jc120", "jc 120", "jc40", "jc 40",
        "jazz chorus", "roland jazz"},
       {R"(\bjc\s*-?\s*(22|40|55|77|120)\b)", R"(\bjazz\s*chorus\b)"},
       34},

      // --- Hiwatt ---
      {GearFamilyId::Hiwatt,
       "hiwatt",
       "Hiwatt",
       "Hiwatt DR103",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Head, "#19191B", "#343438", "#161618", "#E6E6E6", "#F4F4F4",
        KnobStyle::Pointer, "HIWATT"},
       {"hiwatt", "dr103", "dr 103", "dr504", "dr 504", "custom 100", "hi tone"},
       {R"(\bhiwatt\b)", R"(\bdr\s*-?\s*(103|504)\b)"},
       32},

      // --- Friedman ---
      {GearFamilyId::Friedman,
       "friedman",
       "Friedman",
       "Friedman BE-100",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Head, "#161618", "#262422", "#B89342", "#D8B45A", "#141210",
        KnobStyle::MarshallGold, "FRIEDMAN"},
       {"friedman", "be100", "be 100", "be50", "be 50", "dirty shirley", "smallbox",
        "twin sister", "hbe", "jj100", "jj jr"},
       {R"(\bfriedman\b)", R"(\bbe\s*-?\s*(50|100)\b)"},
       32},

      // --- Bogner ---
      {GearFamilyId::Bogner,
       "bogner",
       "Bogner",
       "Bogner Ecstasy",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Head, "#171719", "#3B3732", "#1E1F24", "#C8A96A", "#F2EFE9",
        KnobStyle::ChickenHead, "BOGNER"},
       {"bogner", "ecstasy", "xtc", "uberschall", "shiva", "helios", "atma"},
       {R"(\bbogner\b)", R"(\buberschall\b)"},
       32},

      // --- Diezel ---
      {GearFamilyId::Diezel,
       "diezel",
       "Diezel",
       "Diezel VH4",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Head, "#151619", "#24262B", "#C5CBD3", "#2563EB", "#141618",
        KnobStyle::ChromeKnurled, "DIEZEL"},
       {"diezel", "vh4", "vh 4", "herbert", "hagen", "d moll", "dmoll", "einstein"},
       {R"(\bdiezel\b)", R"(\bvh\s*-?\s*4\b)"},
       32},

      // --- Matchless ---
      {GearFamilyId::Matchless,
       "matchless",
       "Matchless",
       "Matchless DC-30",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Combo, "#2A2927", "#7D766B", "#D8D2C5", "#E5B94E", "#1A1918",
        KnobStyle::ChickenHead, "MATCHLESS"},
       {"matchless", "dc30", "dc 30", "hc30", "hc 30", "c30", "chieftain", "clubman"},
       {R"(\bmatchless\b)", R"(\b[dh]?c\s*-?\s*30\b)"},
       32},

      // --- Generic Amps ---
      {GearFamilyId::GenericAmpHead,
       "generic_amp_head",
       "Generic",
       "Amp Head",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Head, "#1E1E22", "#2C2C32", "#18181B", "#C8A24A", "#F0EDE6",
        KnobStyle::Pointer, "AMP HEAD"},
       {"amp head", "guitar amp", "tube amp", "amplifier"},
       {},
       5},

      {GearFamilyId::GenericAmpCombo,
       "generic_amp_combo",
       "Generic",
       "Amp Combo",
       GearCategory::Amp,
       EquipmentType::AmpHead,
       {ChassisType::Combo, "#1F1E1C", "#3A3733", "#18181A", "#C8A24A", "#F0EDE6",
        KnobStyle::SkirtedAmp, "COMBO"},
       {"amp combo", "combo amp", "combo"},
       {},
       6},

      // ============================= PEDALS ================================

      {GearFamilyId::PedalTubeScreamer,
       "pedal_tube_screamer",
       "Ibanez",
       "Tube Screamer",
       GearCategory::Pedal,
       EquipmentType::PedalCapture,
       {ChassisType::Stompbox, "#2B9358", "#1F6E41", "#227A48", "#86EFAC", "#F4FFF8",
        KnobStyle::FlutedPedal, "TS808"},
       {"tube screamer", "tubescreamer", "ts808", "ts 808", "ts9", "ts 9", "ts10",
        "ts 10", "od808", "od 808", "od9", "maxon od808", "ibanez ts", "green screamer", "plumes"},
       {R"(\bts\s*-?\s*(808|9|10|7)\b)", R"(\bod\s*-?\s*808\b)"},
       36},

      {GearFamilyId::PedalRat,
       "pedal_rat",
       "ProCo",
       "ProCo RAT",
       GearCategory::Pedal,
       EquipmentType::PedalCapture,
       {ChassisType::Stompbox, "#1A1A1D", "#26262A", "#141416", "#EF4444", "#F4F4F6",
        KnobStyle::Pointer, "RAT"},
       {"proco rat", "rat", "rat2", "rat 2", "turbo rat", "fat rat", "packrat", "rat distortion"},
       {R"(\brat\s*2?\b)"},
       34},

      {GearFamilyId::PedalBigMuff,
       "pedal_big_muff",
       "Electro-Harmonix",
       "Big Muff",
       GearCategory::Pedal,
       EquipmentType::PedalCapture,
       {ChassisType::Stompbox, "#C6CBD0", "#222428", "#B8BEC5", "#D62828", "#141618",
        KnobStyle::Pointer, "BIG MUFF"},
       {"big muff", "bigmuff", "muff pi", "green russian", "russian muff",
        "rams head", "ram s head", "op amp muff", "triangle muff", "nyc muff", "muff"},
       {R"(\bbig\s*muff\b)"},
       36},

      {GearFamilyId::PedalKlon,
       "pedal_klon",
       "Klon",
       "Klon Centaur",
       GearCategory::Pedal,
       EquipmentType::PedalCapture,
       {ChassisType::Stompbox, "#C8A44E", "#8A6D2F", "#B8943E", "#7C2D12", "#1A140E",
        KnobStyle::Pointer, "KLON"},
       {"klon", "centaur", "klon centaur", "klone", "ktr", "tumnus", "archer", "soul food"},
       {R"(\bklon(e)?\b)", R"(\bcentaur\b)"},
       34},

      {GearFamilyId::PedalBossDs1,
       "pedal_boss_ds1",
       "Boss",
       "Boss DS-1",
       GearCategory::Pedal,
       EquipmentType::PedalCapture,
       {ChassisType::Stompbox, "#E86A17", "#202022", "#D95D0E", "#18181A", "#141414",
        KnobStyle::FlutedPedal, "DS-1"},
       {"boss ds1", "boss ds 1", "ds1", "ds 1", "ds1x", "ds 1x", "ds1w", "ds 1w"},
       {R"(\bds\s*-?\s*1[xw]?\b)"},
       36},

      {GearFamilyId::PedalBossSd1,
       "pedal_boss_sd1",
       "Boss",
       "Boss SD-1",
       GearCategory::Pedal,
       EquipmentType::PedalCapture,
       {ChassisType::Stompbox, "#EAB308", "#202022", "#D9A306", "#18181A", "#141414",
        KnobStyle::FlutedPedal, "SD-1"},
       {"boss sd1", "boss sd 1", "sd1", "sd 1", "sd1w", "sd 1w", "super overdrive"},
       {R"(\bsd\s*-?\s*1w?\b)"},
       36},

      {GearFamilyId::PedalFuzzFace,
       "pedal_fuzz_face",
       "Dunlop",
       "Fuzz Face",
       GearCategory::Pedal,
       EquipmentType::PedalCapture,
       {ChassisType::Stompbox, "#B91C1C", "#242428", "#991B1B", "#E5E7EB", "#F9FAFB",
        KnobStyle::Pointer, "FUZZ FACE"},
       {"fuzz face", "fuzzface", "dallas arbiter", "jhf1", "ffm1", "ffm2", "ffm3"},
       {R"(\bfuzz\s*face\b)"},
       36},

      {GearFamilyId::PedalToneBender,
       "pedal_tone_bender",
       "Sola Sound",
       "Tone Bender",
       GearCategory::Pedal,
       EquipmentType::PedalCapture,
       {ChassisType::Stompbox, "#3F434A", "#222428", "#2F3238", "#D4AF37", "#F2F4F7",
        KnobStyle::Davies1900, "TONE BENDER"},
       {"tone bender", "tonebender", "sola sound", "mkii fuzz", "mk2 fuzz"},
       {R"(\btone\s*bender\b)"},
       36},

      {GearFamilyId::PedalBluesbreaker,
       "pedal_bluesbreaker",
       "Marshall",
       "Bluesbreaker",
       GearCategory::Pedal,
       EquipmentType::PedalCapture,
       {ChassisType::Stompbox, "#1A1B1E", "#26282C", "#141518", "#C8A24A", "#F4F4F6",
        KnobStyle::Davies1900, "BLUESBREAKER"},
       {"bluesbreaker", "blues breaker", "king of tone", "prince of tone", "morning glory", "pantheon"},
       {R"(\bblues\s*breaker\b)"},
       36},

      {GearFamilyId::PedalTrebleBooster,
       "pedal_treble_booster",
       "Dallas",
       "Treble Booster",
       GearCategory::Pedal,
       EquipmentType::PedalCapture,
       {ChassisType::Stompbox, "#374151", "#1F2937", "#2B3442", "#F59E0B", "#F9FAFB",
        KnobStyle::ChickenHead, "TREBLE BOOST"},
       {"treble booster", "treble boost", "rangemaster", "dallas rangemaster",
        "beano boost", "naga viper"},
       {R"(\btreble\s*boost(er)?\b)", R"(\brangemaster\b)"},
       36},

      {GearFamilyId::GenericPedal,
       "generic_pedal",
       "Generic",
       "Pedal Capture",
       GearCategory::Pedal,
       EquipmentType::PedalCapture,
       {ChassisType::Stompbox, "#2B303A", "#1E222A", "#22262E", "#38BDF8", "#F1F5F9",
        KnobStyle::Davies1900, "PEDAL"},
       {"pedal", "stompbox", "overdrive", "distortion", "fuzz", "boost", "booster", "od"},
       {},
       5},

      // ============================ CABINETS ===============================

      {GearFamilyId::CabMarshall4x12,
       "cab_marshall_4x12",
       "Marshall",
       "Marshall 4x12",
       GearCategory::Cabinet,
       EquipmentType::CabinetIR,
       {ChassisType::Cabinet, "#161618", "#3A342E", "#18181A", "#C8A24A", "#F2EFE9",
        KnobStyle::MarshallGold, "1960 4x12"},
       {"marshall 4x12", "marshall 1960", "1960", "1960a", "1960b", "1960av",
        "1960bv", "1960tv", "marshall cab", "greenback 4x12", "g12m 4x12", "g12t75"},
       {R"(\b1960[abtv]*\b)", R"(\bmarshall\b.*\b4x12\b)"},
       34},

      {GearFamilyId::CabMesa4x12,
       "cab_mesa_4x12",
       "Mesa/Boogie",
       "Mesa 4x12",
       GearCategory::Cabinet,
       EquipmentType::CabinetIR,
       {ChassisType::Cabinet, "#141416", "#232327", "#18181B", "#C0C6CE", "#F2F4F7",
        KnobStyle::ChromeKnurled, "MESA 4x12"},
       {"mesa 4x12", "mesa recto", "recto 4x12", "rectifier 4x12", "oversized 4x12",
        "mesa os", "mesa cab", "boogie 4x12", "mesa traditional"},
       {R"(\b(mesa|recto|rectifier)\b.*\b4x12\b)", R"(\bmesa\s*os\b)"},
       34},

      {GearFamilyId::CabFender,
       "cab_fender",
       "Fender",
       "Fender 2x12 / 1x12",
       GearCategory::Cabinet,
       EquipmentType::CabinetIR,
       {ChassisType::Cabinet, "#18181A", "#B5BDC6", "#141416", "#D4DCE4", "#F4F6F8",
        KnobStyle::SkirtedAmp, "FENDER CAB"},
       {"fender 2x12", "fender 1x12", "fender cab", "twin 2x12", "deluxe 1x12",
        "princeton 1x10", "bassman 4x10", "jensen 2x12", "jensen 1x12"},
       {R"(\bfender\b.*\b[124]x(10|12)\b)"},
       32},

      {GearFamilyId::CabVox2x12,
       "cab_vox_2x12",
       "Vox",
       "Vox 2x12",
       GearCategory::Cabinet,
       EquipmentType::CabinetIR,
       {ChassisType::Cabinet, "#1C1A19", "#5C3A24", "#181615", "#D4A853", "#F4EBD9",
        KnobStyle::ChickenHead, "VOX 2x12"},
       {"vox 2x12", "vox 1x12", "vox cab", "ac30 2x12", "alnico blue", "celestion blue"},
       {R"(\bvox\b.*\b[12]x12\b)", R"(\balnico\s*blue\b)"},
       32},

      {GearFamilyId::CabOrange,
       "cab_orange",
       "Orange",
       "Orange 4x12 / 2x12",
       GearCategory::Cabinet,
       EquipmentType::CabinetIR,
       {ChassisType::Cabinet, "#E06A1B", "#C8A97E", "#1A1816", "#181614", "#F4F2EE",
        KnobStyle::Pointer, "ORANGE CAB"},
       {"orange 4x12", "orange 2x12", "orange 1x12", "orange cab", "ppc412", "ppc 412",
        "ppc212", "ppc 212", "ppc112", "ppc 112"},
       {R"(\bppc\s*-?\s*[124]12\b)", R"(\borange\b.*\b[124]x12\b)"},
       34},

      {GearFamilyId::GenericCabinet,
       "generic_cabinet",
       "Generic",
       "Speaker Cabinet",
       GearCategory::Cabinet,
       EquipmentType::CabinetIR,
       {ChassisType::Cabinet, "#1C1C20", "#323238", "#161618", "#94A3B8", "#F1F5F9",
        KnobStyle::Pointer, "CAB IR"},
       {"cabinet", "cab", "4x12", "2x12", "1x12", "4x10", "1x15", "impulse response", "ir"},
       {},
       5},
  };
  return kCatalog;
}

[[nodiscard]] inline const GearFamilySpec& unknownGearSpec() {
  static const GearFamilySpec kUnknown{
      GearFamilyId::Unknown,
      "unknown",
      "Generic",
      "Unknown Gear",
      GearCategory::Unknown,
      EquipmentType::Unknown,
      {ChassisType::Head, "#1E1E22", "#2A2A2E", "#18181B", "#94A3B8", "#F0EDE6",
       KnobStyle::Pointer, "GEAR"},
      {},
      {},
      0};
  return kUnknown;
}

[[nodiscard]] inline const GearFamilySpec& findGearFamily(GearFamilyId id) {
  for (const auto& spec : gearCatalog()) {
    if (spec.id == id) return spec;
  }
  return unknownGearSpec();
}

[[nodiscard]] inline std::optional<GearFamilyId> findGearFamilyByKey(std::string_view key) {
  const std::string lowerKey = detail::toLowerAscii(key);
  for (const auto& spec : gearCatalog()) {
    if (spec.key == lowerKey) return spec.id;
  }
  return std::nullopt;
}

[[nodiscard]] inline std::string_view toString(GearFamilyId id) noexcept {
  return findGearFamily(id).key;
}

// ---------------------------------------------------------------------------
// Internal Compiled Matcher Cache & Classification Helpers
// ---------------------------------------------------------------------------

namespace detail {

[[nodiscard]] inline const std::vector<CompiledFamilyMatchers>& compiledMatchers() {
  static const std::vector<CompiledFamilyMatchers> kMatchers = []() {
    const auto& catalog = gearCatalog();
    std::vector<CompiledFamilyMatchers> out;
    out.reserve(catalog.size());
    for (const auto& spec : catalog) {
      CompiledFamilyMatchers m;
      m.paddedAliases.reserve(spec.aliases.size());
      for (const auto& alias : spec.aliases) {
        const std::string norm = normalizeText(alias);
        if (!norm.empty()) {
          m.paddedAliases.push_back(padNormalized(norm));
        }
      }
      m.compiledRegexes.reserve(spec.regexPatterns.size());
      for (const auto& pat : spec.regexPatterns) {
        m.compiledRegexes.emplace_back(
            pat, std::regex_constants::ECMAScript | std::regex_constants::icase);
      }
      out.push_back(std::move(m));
    }
    return out;
  }();
  return kMatchers;
}

struct FamilyMatch {
  GearFamilyId id = GearFamilyId::Unknown;
  int score = 0;
};

[[nodiscard]] inline FamilyMatch matchFamilyInText(
    std::string_view rawText,
    std::optional<GearCategory> requiredCategory = std::nullopt) {
  const std::string norm = normalizeText(rawText);
  if (norm.empty()) return {};
  const std::string padded = padNormalized(norm);
  const std::string lowerRaw = toLowerAscii(rawText);

  const auto& catalog = gearCatalog();
  const auto& matchers = compiledMatchers();

  FamilyMatch best;
  for (size_t i = 0; i < catalog.size(); ++i) {
    const auto& spec = catalog[i];
    if (requiredCategory.has_value() && spec.category != *requiredCategory) {
      continue;
    }

    int localBest = 0;
    for (const auto& paddedAlias : matchers[i].paddedAliases) {
      if (padded.find(paddedAlias) != std::string::npos) {
        const int candidateScore =
            spec.specificity * 100 + static_cast<int>(paddedAlias.size());
        if (candidateScore > localBest) localBest = candidateScore;
      }
    }
    for (const auto& rx : matchers[i].compiledRegexes) {
      if (std::regex_search(lowerRaw, rx)) {
        const int candidateScore = spec.specificity * 100 + 25;
        if (candidateScore > localBest) localBest = candidateScore;
      }
    }

    if (localBest > best.score) {
      best.id = spec.id;
      best.score = localBest;
    }
  }
  return best;
}

[[nodiscard]] inline EquipmentType parseStructuredGearToken(std::string_view token) {
  const std::string norm = normalizeText(token);
  if (norm.empty()) return EquipmentType::Unknown;
  const std::string padded = padNormalized(norm);

  if (norm == "full rig" || norm == "fullrig" || norm == "pedal full rig" ||
      containsWordPhrase(padded, "full rig") || containsWordPhrase(padded, "fullrig")) {
    return EquipmentType::FullRig;
  }
  if (norm == "amp cab" || norm == "ampcab" || norm == "amp and cab" ||
      containsWordPhrase(padded, "amp cab") || containsWordPhrase(padded, "ampcab") ||
      containsWordPhrase(padded, "with cab")) {
    return EquipmentType::AmpCab;
  }
  if (norm == "ir" || norm == "cab" || norm == "cabinet" || norm == "impulse response" ||
      containsWordPhrase(padded, "cabinet") || containsWordPhrase(padded, "impulse response")) {
    return EquipmentType::CabinetIR;
  }
  if (norm == "pedal" || norm == "stompbox" || norm == "overdrive" ||
      norm == "distortion" || norm == "fuzz" || norm == "boost") {
    return EquipmentType::PedalCapture;
  }
  if (norm == "amp" || norm == "amp head" || norm == "head" || norm == "preamp" ||
      norm == "pedal amp" || norm == "combo") {
    return EquipmentType::AmpHead;
  }
  return EquipmentType::Unknown;
}

[[nodiscard]] inline EquipmentType detectEquipmentCueInText(std::string_view rawText,
                                                          bool allowLooseCabMicCues) {
  const std::string norm = normalizeText(rawText);
  if (norm.empty()) return EquipmentType::Unknown;
  const std::string padded = padNormalized(norm);

  // Explicit Full Rig markers always win
  if (containsWordPhrase(padded, "full rig") || containsWordPhrase(padded, "fullrig") ||
      containsWordPhrase(padded, "complete rig") || containsWordPhrase(padded, "merged rig")) {
    return EquipmentType::FullRig;
  }

  // Explicit Amp + Cab markers
  if (containsWordPhrase(padded, "amp cab") || containsWordPhrase(padded, "ampcab") ||
      containsWordPhrase(padded, "amp and cab") || containsWordPhrase(padded, "with cab") ||
      containsWordPhrase(padded, "w cab") || containsWordPhrase(padded, "miced") ||
      containsWordPhrase(padded, "mic d") || containsWordPhrase(padded, "micd")) {
    return EquipmentType::AmpCab;
  }

  // Explicit Amp-only / DI markers (prevents false AmpCab classification)
  if (containsWordPhrase(padded, "no cab") || containsWordPhrase(padded, "nocab") ||
      containsWordPhrase(padded, "amp only") || containsWordPhrase(padded, "head only") ||
      containsWordPhrase(padded, "direct") || containsWordPhrase(padded, "di")) {
    return EquipmentType::AmpHead;
  }

  // Loose mic/speaker cues (e.g. "+ 1960 4x12 SM57" inside a .nam amp capture)
  if (allowLooseCabMicCues) {
    const bool hasMicCue = containsWordPhrase(padded, "sm57") ||
                           containsWordPhrase(padded, "r121") ||
                           containsWordPhrase(padded, "md421") ||
                           containsWordPhrase(padded, "u87") ||
                           containsWordPhrase(padded, "c414") ||
                           containsWordPhrase(padded, "e906");
    const bool hasCabSizeCue = containsWordPhrase(padded, "4x12") ||
                               containsWordPhrase(padded, "2x12") ||
                               containsWordPhrase(padded, "1x12") ||
                               containsWordPhrase(padded, "4x10");
    if (hasMicCue || (hasCabSizeCue && rawText.find('+') != std::string_view::npos)) {
      return EquipmentType::AmpCab;
    }
  }

  // Explicit IR / Cabinet markers
  if (containsWordPhrase(padded, "impulse response") || containsWordPhrase(padded, "cab ir") ||
      containsWordPhrase(padded, "cabinet ir") || containsWordPhrase(padded, "ir") ||
      containsWordPhrase(padded, "irs")) {
    return EquipmentType::CabinetIR;
  }

  // Explicit Pedal markers
  if (containsWordPhrase(padded, "pedal") || containsWordPhrase(padded, "pedals") ||
      containsWordPhrase(padded, "stompbox") || containsWordPhrase(padded, "stomp")) {
    return EquipmentType::PedalCapture;
  }

  return EquipmentType::Unknown;
}

[[nodiscard]] inline bool textSuggestsCombo(std::string_view rawText) {
  const std::string padded = padNormalized(normalizeText(rawText));
  return containsWordPhrase(padded, "combo");
}

}  // namespace detail

// ---------------------------------------------------------------------------
// NAM Architecture Detection (Metadata-Only, Never Guessed From Filename)
// ---------------------------------------------------------------------------

[[nodiscard]] inline NamArchitecture detectNamArchitecture(
    const GearHints& hints, bool* fromMetadata = nullptr) {
  const bool hasAnyMetadata = hints.isA2.has_value() ||
                              !hints.namArchitecture.empty() ||
                              hints.namChannels.has_value() ||
                              hints.isSlimmable.has_value();

  if (fromMetadata != nullptr) {
    *fromMetadata = hasAnyMetadata;
  }
  if (!hasAnyMetadata) {
    return NamArchitecture::Unknown;
  }

  const std::string archLower = detail::toLowerAscii(hints.namArchitecture);
  const std::string archNorm = detail::normalizeText(hints.namArchitecture);
  const std::string archPadded = detail::padNormalized(archNorm);

  // Explicit A2 flag takes top precedence within model metadata
  if (hints.isA2.has_value()) {
    if (!(*hints.isA2)) {
      return NamArchitecture::A1;
    }
    // Model is A2: distinguish A2Lite vs A2Full
    if (archLower.find("lite") != std::string::npos ||
        archLower.find("feather") != std::string::npos ||
        archLower.find("nano") != std::string::npos ||
        archLower.find("small") != std::string::npos) {
      return NamArchitecture::A2Lite;
    }
    if (archLower.find("full") != std::string::npos ||
        archLower.find("standard") != std::string::npos ||
        archLower.find("large") != std::string::npos) {
      return NamArchitecture::A2Full;
    }
    if (hints.namChannels.has_value()) {
      return (*hints.namChannels <= 12) ? NamArchitecture::A2Lite : NamArchitecture::A2Full;
    }
    return NamArchitecture::A2Full;
  }

  // No explicit isA2 bool: inspect namArchitecture string and isSlimmable
  const bool archSaysA2 = archLower.find("a2") != std::string::npos ||
                          archLower.find("slimmable") != std::string::npos ||
                          (hints.isSlimmable.has_value() && *hints.isSlimmable);
  if (archSaysA2) {
    if (archLower.find("lite") != std::string::npos ||
        archLower.find("feather") != std::string::npos ||
        archLower.find("nano") != std::string::npos) {
      return NamArchitecture::A2Lite;
    }
    if (archLower.find("full") != std::string::npos ||
        archLower.find("standard") != std::string::npos) {
      return NamArchitecture::A2Full;
    }
    if (hints.namChannels.has_value()) {
      return (*hints.namChannels <= 12) ? NamArchitecture::A2Lite : NamArchitecture::A2Full;
    }
    return NamArchitecture::A2Full;
  }

  // Known A1 architectures (WaveNet, LSTM, ConvNet, Linear, A1)
  if (detail::containsWordPhrase(archPadded, "a1") ||
      archLower.find("wavenet") != std::string::npos ||
      archLower.find("lstm") != std::string::npos ||
      archLower.find("convnet") != std::string::npos ||
      archLower.find("linear") != std::string::npos) {
    return NamArchitecture::A1;
  }

  // If only isSlimmable == false or channel count is present without A2 markers
  if (hints.isSlimmable.has_value() && !(*hints.isSlimmable)) {
    return NamArchitecture::A1;
  }

  return NamArchitecture::Unknown;
}

// ---------------------------------------------------------------------------
// Main Classification Entry Point
// ---------------------------------------------------------------------------

[[nodiscard]] inline GearClassification classifyGear(const GearHints& hints) {
  GearClassification result;

  // Derive filename and folder fallbacks from filePath if needed
  const std::string effectiveFileName =
      !hints.fileName.empty() ? hints.fileName : detail::extractBaseName(hints.filePath);
  const std::string effectiveFolder =
      !hints.folderName.empty() ? hints.folderName : detail::extractParentFolder(hints.filePath);
  const std::string extLower = detail::extractExtensionLower(effectiveFileName);
  const std::string stem = detail::stripExtension(effectiveFileName);
  const bool isIrFile = detail::isIrAudioExtension(extLower);

  // Build tier text blobs
  const std::string toneTagsText = detail::joinNonEmpty(hints.toneTags);
  const std::string toneCombined = detail::joinNonEmpty(
      {hints.toneMake, hints.toneTitle, toneTagsText});
  const std::string packFolderCombined = detail::joinNonEmpty(
      {hints.packName, effectiveFolder});

  // -------------------------------------------------------------------------
  // Step 1: Detect NAM Architecture strictly from internal NAM metadata
  // -------------------------------------------------------------------------
  result.architecture = detectNamArchitecture(hints, &result.architectureFromMetadata);

  // -------------------------------------------------------------------------
  // Step 2: Resolve EquipmentType following strict priority hierarchy
  //   1) TONE3000 metadata
  //   2) Internal NAM JSON metadata
  //   3) Pack / folder name
  //   4) File extension + File name
  // -------------------------------------------------------------------------
  EquipmentType eqType = EquipmentType::Unknown;
  ClassificationSource eqSource = ClassificationSource::Unknown;

  // Tier 1: TONE3000 metadata
  if (!hints.toneGear.empty()) {
    eqType = detail::parseStructuredGearToken(hints.toneGear);
    if (eqType != EquipmentType::Unknown) {
      eqSource = ClassificationSource::Tone3000Metadata;
    }
  }
  if (eqType == EquipmentType::Unknown && !toneCombined.empty()) {
    eqType = detail::detectEquipmentCueInText(toneCombined, !isIrFile);
    if (eqType != EquipmentType::Unknown) {
      eqSource = ClassificationSource::Tone3000Metadata;
    }
  }

  // Tier 2: Internal NAM JSON metadata
  if (eqType == EquipmentType::Unknown && !hints.namGearType.empty()) {
    eqType = detail::parseStructuredGearToken(hints.namGearType);
    if (eqType != EquipmentType::Unknown) {
      eqSource = ClassificationSource::NamMetadata;
    }
  }
  if (eqType == EquipmentType::Unknown && !hints.namModelName.empty()) {
    eqType = detail::detectEquipmentCueInText(hints.namModelName, !isIrFile);
    if (eqType != EquipmentType::Unknown) {
      eqSource = ClassificationSource::NamMetadata;
    }
  }

  // Tier 3: Pack / folder name
  if (eqType == EquipmentType::Unknown && !packFolderCombined.empty()) {
    eqType = detail::detectEquipmentCueInText(packFolderCombined, !isIrFile);
    if (eqType != EquipmentType::Unknown) {
      eqSource = ClassificationSource::PackOrFolderName;
    }
  }

  // Tier 4: File extension + File name
  if (eqType == EquipmentType::Unknown && isIrFile) {
    eqType = EquipmentType::CabinetIR;
    eqSource = ClassificationSource::FileName;
  }
  if (eqType == EquipmentType::Unknown && !stem.empty()) {
    eqType = detail::detectEquipmentCueInText(stem, !isIrFile);
    if (eqType != EquipmentType::Unknown) {
      eqSource = ClassificationSource::FileName;
    }
  }

  // -------------------------------------------------------------------------
  // Step 3: Resolve GearFamilyId following the same strict priority hierarchy
  // -------------------------------------------------------------------------
  const std::optional<GearCategory> preferredCategory =
      (eqType != EquipmentType::Unknown)
          ? std::optional<GearCategory>(detail::categoryForEquipment(eqType))
          : std::nullopt;

  auto tryMatchTier = [&](std::string_view text) -> GearFamilyId {
    if (text.empty()) return GearFamilyId::Unknown;
    if (preferredCategory.has_value()) {
      const auto catMatch = detail::matchFamilyInText(text, preferredCategory);
      if (catMatch.id != GearFamilyId::Unknown) return catMatch.id;
      return GearFamilyId::Unknown;
    }
    // When EquipmentType is not yet known:
    // For non-IR files (e.g. .nam), prefer Amp and Pedal matches first so amp
    // captures mentioning a cab don't accidentally classify as CabinetIR.
    const auto ampMatch = detail::matchFamilyInText(text, GearCategory::Amp);
    const auto pedalMatch = detail::matchFamilyInText(text, GearCategory::Pedal);
    if (ampMatch.score > 0 || pedalMatch.score > 0) {
      return (pedalMatch.score > ampMatch.score) ? pedalMatch.id : ampMatch.id;
    }
    const auto cabMatch = detail::matchFamilyInText(text, GearCategory::Cabinet);
    return cabMatch.id;
  };

  GearFamilyId familyId = GearFamilyId::Unknown;
  ClassificationSource familySource = ClassificationSource::Unknown;

  // Tier 1: TONE3000 metadata
  if (familyId == GearFamilyId::Unknown && !toneCombined.empty()) {
    familyId = tryMatchTier(toneCombined);
    if (familyId != GearFamilyId::Unknown) {
      familySource = ClassificationSource::Tone3000Metadata;
    }
  }

  // Tier 2: Internal NAM JSON metadata
  if (familyId == GearFamilyId::Unknown && !hints.namModelName.empty()) {
    familyId = tryMatchTier(hints.namModelName);
    if (familyId != GearFamilyId::Unknown) {
      familySource = ClassificationSource::NamMetadata;
    }
  }

  // Tier 3: Pack / folder name
  if (familyId == GearFamilyId::Unknown && !packFolderCombined.empty()) {
    familyId = tryMatchTier(packFolderCombined);
    if (familyId != GearFamilyId::Unknown) {
      familySource = ClassificationSource::PackOrFolderName;
    }
  }

  // Tier 4: File name
  if (familyId == GearFamilyId::Unknown && !stem.empty()) {
    familyId = tryMatchTier(stem);
    if (familyId != GearFamilyId::Unknown) {
      familySource = ClassificationSource::FileName;
    }
  }

  // If EquipmentType was unknown, infer it from the matched family's default
  if (eqType == EquipmentType::Unknown && familyId != GearFamilyId::Unknown) {
    eqType = findGearFamily(familyId).defaultEquipmentType;
    eqSource = familySource;
  }

  // If EquipmentType is known but no specific family matched, assign the generic family
  if (familyId == GearFamilyId::Unknown && eqType != EquipmentType::Unknown) {
    switch (eqType) {
      case EquipmentType::AmpHead:
      case EquipmentType::AmpCab:
      case EquipmentType::FullRig: {
        const std::string allText =
            detail::joinNonEmpty({toneCombined, hints.namModelName, packFolderCombined, stem});
        familyId = detail::textSuggestsCombo(allText) ? GearFamilyId::GenericAmpCombo
                                                      : GearFamilyId::GenericAmpHead;
        break;
      }
      case EquipmentType::PedalCapture:
        familyId = GearFamilyId::GenericPedal;
        break;
      case EquipmentType::CabinetIR:
        familyId = GearFamilyId::GenericCabinet;
        break;
      case EquipmentType::Unknown:
        break;
    }
    familySource = eqSource;
  }

  // -------------------------------------------------------------------------
  // Step 4: Populate GearClassification & Visual Styling
  // -------------------------------------------------------------------------
  const GearFamilySpec& spec = findGearFamily(familyId);

  result.equipmentType = eqType;
  result.category = (spec.category != GearCategory::Unknown)
                        ? spec.category
                        : detail::categoryForEquipment(eqType);
  result.family = spec.id;
  result.familyKey = spec.key;
  result.brand = spec.brand;
  result.displayName = spec.displayName;
  result.hasCabinet = detail::hasBakedInCabinet(eqType);
  result.equipmentSource = eqSource;
  result.familySource = familySource;
  result.visualStyle = spec.visualStyle;

  // Ensure visual chassis matches equipment category when a generic/override mismatch occurs
  if (eqType == EquipmentType::CabinetIR) {
    result.visualStyle.chassisType = ChassisType::Cabinet;
  } else if (eqType == EquipmentType::PedalCapture) {
    result.visualStyle.chassisType = ChassisType::Stompbox;
  }

  // Compute deterministic confidence score based on source tier and specificity
  auto tierWeight = [](ClassificationSource src) noexcept -> float {
    switch (src) {
      case ClassificationSource::ManualOverride: return 1.00f;
      case ClassificationSource::Tone3000Metadata: return 0.96f;
      case ClassificationSource::NamMetadata: return 0.90f;
      case ClassificationSource::PackOrFolderName: return 0.78f;
      case ClassificationSource::FileName: return 0.72f;
      case ClassificationSource::Unknown: return 0.00f;
    }
    return 0.00f;
  };

  if (result.family != GearFamilyId::Unknown) {
    const float base = std::max(tierWeight(eqSource), tierWeight(familySource));
    const bool isGeneric = (result.family == GearFamilyId::GenericAmpHead ||
                            result.family == GearFamilyId::GenericAmpCombo ||
                            result.family == GearFamilyId::GenericPedal ||
                            result.family == GearFamilyId::GenericCabinet);
    result.confidence = isGeneric ? std::max(0.40f, base - 0.25f) : base;
  } else {
    result.confidence = 0.0f;
  }

  return result;
}

// ---------------------------------------------------------------------------
// Priority 5: Manual Override Support
// ---------------------------------------------------------------------------

inline void applyManualOverride(GearClassification& classification,
                                const GearManualOverride& overrideData) {
  bool modified = false;

  if (overrideData.family.has_value()) {
    const GearFamilySpec& spec = findGearFamily(*overrideData.family);
    classification.family = spec.id;
    classification.familyKey = spec.key;
    classification.brand = spec.brand;
    classification.displayName = spec.displayName;
    classification.category = spec.category;
    classification.visualStyle = spec.visualStyle;
    classification.familySource = ClassificationSource::ManualOverride;
    if (!overrideData.equipmentType.has_value() &&
        classification.equipmentType == EquipmentType::Unknown) {
      classification.equipmentType = spec.defaultEquipmentType;
      classification.hasCabinet = detail::hasBakedInCabinet(classification.equipmentType);
      classification.equipmentSource = ClassificationSource::ManualOverride;
    }
    modified = true;
  }

  if (overrideData.equipmentType.has_value()) {
    classification.equipmentType = *overrideData.equipmentType;
    classification.category = detail::categoryForEquipment(*overrideData.equipmentType);
    classification.hasCabinet = detail::hasBakedInCabinet(*overrideData.equipmentType);
    classification.equipmentSource = ClassificationSource::ManualOverride;
    if (*overrideData.equipmentType == EquipmentType::CabinetIR) {
      classification.visualStyle.chassisType = ChassisType::Cabinet;
    } else if (*overrideData.equipmentType == EquipmentType::PedalCapture) {
      classification.visualStyle.chassisType = ChassisType::Stompbox;
    }
    modified = true;
  }

  if (overrideData.hasCabinet.has_value()) {
    classification.hasCabinet = *overrideData.hasCabinet;
    modified = true;
  }

  if (overrideData.architecture.has_value()) {
    classification.architecture = *overrideData.architecture;
    classification.architectureFromMetadata = false;
    modified = true;
  }

  if (overrideData.displayName.has_value() && !overrideData.displayName->empty()) {
    classification.displayName = *overrideData.displayName;
    modified = true;
  }

  if (overrideData.chassisType.has_value()) {
    classification.visualStyle.chassisType = *overrideData.chassisType;
    modified = true;
  }

  if (modified) {
    classification.isManuallyOverridden = true;
    classification.confidence = 1.0f;
  }
}

[[nodiscard]] inline GearClassification withManualOverride(
    GearClassification classification,
    const GearManualOverride& overrideData) {
  applyManualOverride(classification, overrideData);
  return classification;
}

}  // namespace vttrig::gear
