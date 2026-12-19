#include <vttrig_dsp/gear_catalog.hpp>

#include <cctype>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

using namespace vttrig::gear;

namespace {

int gPassedChecks = 0;

void require(bool cond, const std::string& msg) {
  if (!cond) {
    throw std::runtime_error("TEST FAILED: " + msg);
  }
  ++gPassedChecks;
}

bool isValidHexColor(const std::string& hex) {
  if (hex.size() != 7 || hex[0] != '#') return false;
  for (size_t i = 1; i < 7; ++i) {
    if (!std::isxdigit(static_cast<unsigned char>(hex[i]))) return false;
  }
  return true;
}

void testCatalogIntegrity() {
  const auto& catalog = gearCatalog();
  require(catalog.size() >= 40, "Expected at least 40 gear families in catalog");

  std::set<std::string> seenKeys;
  std::set<GearFamilyId> seenIds;

  for (const auto& spec : catalog) {
    require(spec.id != GearFamilyId::Unknown, "Catalog entry must not have Unknown id");
    require(!spec.key.empty(), "Catalog entry key must not be empty");
    require(!spec.brand.empty(), "Catalog entry brand must not be empty");
    require(!spec.displayName.empty(), "Catalog entry displayName must not be empty");
    require(seenKeys.insert(spec.key).second, "Duplicate catalog key: " + spec.key);
    require(seenIds.insert(spec.id).second, "Duplicate catalog GearFamilyId for: " + spec.key);

    auto lookup = findGearFamilyByKey(spec.key);
    require(lookup.has_value() && *lookup == spec.id, "findGearFamilyByKey mismatch for: " + spec.key);
    require(findGearFamily(spec.id).key == spec.key, "findGearFamily mismatch for: " + spec.key);

    require(isValidHexColor(spec.visualStyle.tolexHex), "Invalid tolexHex for " + spec.key);
    require(isValidHexColor(spec.visualStyle.grilleHex), "Invalid grilleHex for " + spec.key);
    require(isValidHexColor(spec.visualStyle.faceplateHex), "Invalid faceplateHex for " + spec.key);
    require(isValidHexColor(spec.visualStyle.accentHex), "Invalid accentHex for " + spec.key);
    require(isValidHexColor(spec.visualStyle.labelHex), "Invalid labelHex for " + spec.key);
    require(!spec.visualStyle.badgeText.empty(), "Empty badgeText for " + spec.key);
  }
}

void testCanonicalFilenameExamples() {
  // 1. Fender Twin Reverb A2.nam (no NAM JSON metadata -> architecture Unknown, never guessed)
  {
    GearHints h;
    h.fileName = "Fender Twin Reverb A2.nam";
    const auto r = classifyGear(h);
    require(r.family == GearFamilyId::FenderTwin, "Fender Twin Reverb A2.nam family");
    require(r.equipmentType == EquipmentType::AmpHead, "Fender Twin Reverb A2.nam equipmentType");
    require(!r.hasCabinet, "Fender Twin Reverb A2.nam hasCabinet should be false");
    require(r.needsExternalCabinet(), "Fender Twin Reverb A2.nam needsExternalCabinet");
    require(r.visualStyle.chassisType == ChassisType::Combo, "Fender Twin visual chassis should be Combo");
    require(r.architecture == NamArchitecture::Unknown, "A2 must not be guessed from filename");
    require(!r.architectureFromMetadata, "architectureFromMetadata should be false");
  }

  // 2. Marshall JCM800 A2.nam
  {
    GearHints h;
    h.fileName = "Marshall JCM800 A2.nam";
    const auto r = classifyGear(h);
    require(r.family == GearFamilyId::MarshallJcm800, "Marshall JCM800 A2.nam family");
    require(r.equipmentType == EquipmentType::AmpHead, "Marshall JCM800 A2.nam equipmentType");
    require(!r.hasCabinet, "Marshall JCM800 A2.nam hasCabinet");
    require(r.visualStyle.chassisType == ChassisType::Head, "Marshall JCM800 chassis Head");
    require(r.visualStyle.knobStyle == KnobStyle::MarshallGold, "Marshall JCM800 knob style");
    require(r.visualStyle.badgeText == "JCM800", "Marshall JCM800 badge");
  }

  // 3. Vox AC30 TB.nam
  {
    GearHints h;
    h.fileName = "Vox AC30 TB.nam";
    const auto r = classifyGear(h);
    require(r.family == GearFamilyId::VoxAc30, "Vox AC30 TB.nam family");
    require(r.equipmentType == EquipmentType::AmpHead, "Vox AC30 TB.nam equipmentType");
    require(r.visualStyle.chassisType == ChassisType::Combo, "Vox AC30 chassis Combo");
    require(r.visualStyle.knobStyle == KnobStyle::ChickenHead, "Vox AC30 chickenhead knobs");
    require(r.brand == "Vox", "Vox AC30 brand");
  }

  // 4. Mesa Dual Rectifier.nam
  {
    GearHints h;
    h.fileName = "Mesa Dual Rectifier.nam";
    const auto r = classifyGear(h);
    require(r.family == GearFamilyId::MesaRectifier, "Mesa Dual Rectifier.nam family");
    require(r.equipmentType == EquipmentType::AmpHead, "Mesa Dual Rectifier.nam equipmentType");
    require(r.visualStyle.chassisType == ChassisType::Head, "Mesa Rectifier chassis Head");
    require(r.visualStyle.knobStyle == KnobStyle::ChromeKnurled, "Mesa Rectifier chrome knobs");
  }

  // 5. Roland JC120.nam
  {
    GearHints h;
    h.fileName = "Roland JC120.nam";
    const auto r = classifyGear(h);
    require(r.family == GearFamilyId::RolandJc120, "Roland JC120.nam family");
    require(r.equipmentType == EquipmentType::AmpHead, "Roland JC120.nam equipmentType");
    require(r.visualStyle.chassisType == ChassisType::Combo, "Roland JC120 chassis Combo");
    require(r.visualStyle.badgeText == "JC-120", "Roland JC120 badge");
  }

  // 6. 5150 Lead.nam
  {
    GearHints h;
    h.fileName = "5150 Lead.nam";
    const auto r = classifyGear(h);
    require(r.family == GearFamilyId::Peavey5150, "5150 Lead.nam family");
    require(r.equipmentType == EquipmentType::AmpHead, "5150 Lead.nam equipmentType");
    require(r.brand == "Peavey", "5150 Lead.nam brand");
  }

  // 7. TS808.nam
  {
    GearHints h;
    h.fileName = "TS808.nam";
    const auto r = classifyGear(h);
    require(r.family == GearFamilyId::PedalTubeScreamer, "TS808.nam family");
    require(r.equipmentType == EquipmentType::PedalCapture, "TS808.nam equipmentType");
    require(r.isPedal(), "TS808.nam isPedal");
    require(!r.hasCabinet, "TS808.nam hasCabinet false");
    require(!r.needsExternalCabinet(), "TS808.nam should not request amp cabinet");
    require(r.visualStyle.chassisType == ChassisType::Stompbox, "TS808.nam Stompbox chassis");
  }

  // 8. RAT Distortion.nam
  {
    GearHints h;
    h.fileName = "RAT Distortion.nam";
    const auto r = classifyGear(h);
    require(r.family == GearFamilyId::PedalRat, "RAT Distortion.nam family");
    require(r.equipmentType == EquipmentType::PedalCapture, "RAT Distortion.nam equipmentType");
    require(r.visualStyle.chassisType == ChassisType::Stompbox, "RAT Stompbox chassis");
  }

  // 9. Big Muff.nam
  {
    GearHints h;
    h.fileName = "Big Muff.nam";
    const auto r = classifyGear(h);
    require(r.family == GearFamilyId::PedalBigMuff, "Big Muff.nam family");
    require(r.equipmentType == EquipmentType::PedalCapture, "Big Muff.nam equipmentType");
    require(r.visualStyle.chassisType == ChassisType::Stompbox, "Big Muff Stompbox chassis");
  }

  // 10. Marshall 1960 4x12.wav
  {
    GearHints h;
    h.fileName = "Marshall 1960 4x12.wav";
    const auto r = classifyGear(h);
    require(r.family == GearFamilyId::CabMarshall4x12, "Marshall 1960 4x12.wav family");
    require(r.equipmentType == EquipmentType::CabinetIR, "Marshall 1960 4x12.wav equipmentType");
    require(r.isCabinetIR(), "Marshall 1960 4x12.wav isCabinetIR");
    require(r.hasCabinet, "Marshall 1960 4x12.wav hasCabinet true");
    require(!r.needsExternalCabinet(), "Marshall 1960 4x12.wav needsExternalCabinet false");
    require(r.visualStyle.chassisType == ChassisType::Cabinet, "Marshall 1960 4x12.wav Cabinet chassis");
  }
}

void testAllRequestedFamilies() {
  struct Case {
    std::string fileName;
    GearFamilyId expectedFamily;
    EquipmentType expectedType;
  };

  const std::vector<Case> cases = {
      // Amps
      {"Fender Deluxe Reverb.nam", GearFamilyId::FenderDeluxe, EquipmentType::AmpHead},
      {"65 Princeton Reverb.nam", GearFamilyId::FenderPrinceton, EquipmentType::AmpHead},
      {"59 Bassman 5F6A.nam", GearFamilyId::FenderBassman, EquipmentType::AmpHead},
      {"Marshall JCM900 SL-X.nam", GearFamilyId::MarshallJcm900, EquipmentType::AmpHead},
      {"Marshall JCM2000 DSL100.nam", GearFamilyId::MarshallJcm2000, EquipmentType::AmpHead},
      {"1959SLP Plexi.nam", GearFamilyId::MarshallPlexi, EquipmentType::AmpHead},
      {"Marshall Silver Jubilee 2555X.nam", GearFamilyId::MarshallJubilee, EquipmentType::AmpHead},
      {"Vox AC15C1.nam", GearFamilyId::VoxAc15, EquipmentType::AmpHead},
      {"Mesa Mark IIC+.nam", GearFamilyId::MesaMark, EquipmentType::AmpHead},
      {"Orange Rockerverb 100.nam", GearFamilyId::Orange, EquipmentType::AmpHead},
      {"Peavey 6505+ Lead.nam", GearFamilyId::Peavey6505, EquipmentType::AmpHead},
      {"EVH 5150 III Stealth.nam", GearFamilyId::Evh5150, EquipmentType::AmpHead},
      {"Soldano SLO-100 Overdrive.nam", GearFamilyId::Soldano, EquipmentType::AmpHead},
      {"Dumble Overdrive Special.nam", GearFamilyId::Dumble, EquipmentType::AmpHead},
      {"Hiwatt DR103.nam", GearFamilyId::Hiwatt, EquipmentType::AmpHead},
      {"Friedman BE-100.nam", GearFamilyId::Friedman, EquipmentType::AmpHead},
      {"Bogner Ecstasy Blue.nam", GearFamilyId::Bogner, EquipmentType::AmpHead},
      {"Diezel VH4 Ch3.nam", GearFamilyId::Diezel, EquipmentType::AmpHead},
      {"Matchless DC-30.nam", GearFamilyId::Matchless, EquipmentType::AmpHead},
      {"Boutique Tube Amp.nam", GearFamilyId::GenericAmpHead, EquipmentType::AmpHead},
      {"Custom Combo Amp.nam", GearFamilyId::GenericAmpCombo, EquipmentType::AmpHead},

      // Pedals
      {"Ibanez TS-9.nam", GearFamilyId::PedalTubeScreamer, EquipmentType::PedalCapture},
      {"Klon Centaur Gold.nam", GearFamilyId::PedalKlon, EquipmentType::PedalCapture},
      {"Boss DS-1.nam", GearFamilyId::PedalBossDs1, EquipmentType::PedalCapture},
      {"Boss SD-1 Super Overdrive.nam", GearFamilyId::PedalBossSd1, EquipmentType::PedalCapture},
      {"Silicon Fuzz Face.nam", GearFamilyId::PedalFuzzFace, EquipmentType::PedalCapture},
      {"Sola Sound Tone Bender.nam", GearFamilyId::PedalToneBender, EquipmentType::PedalCapture},
      {"Marshall Bluesbreaker.nam", GearFamilyId::PedalBluesbreaker, EquipmentType::PedalCapture},
      {"Dallas Rangemaster Treble Booster.nam", GearFamilyId::PedalTrebleBooster, EquipmentType::PedalCapture},
      {"Custom Overdrive Pedal.nam", GearFamilyId::GenericPedal, EquipmentType::PedalCapture},

      // Cabinets
      {"Mesa Oversized 4x12 V30.wav", GearFamilyId::CabMesa4x12, EquipmentType::CabinetIR},
      {"Fender Twin 2x12 Jensen.wav", GearFamilyId::CabFender, EquipmentType::CabinetIR},
      {"Vox AC30 2x12 Alnico Blue.wav", GearFamilyId::CabVox2x12, EquipmentType::CabinetIR},
      {"Orange PPC412 V30.wav", GearFamilyId::CabOrange, EquipmentType::CabinetIR},
      {"Studio 4x12 SM57.wav", GearFamilyId::GenericCabinet, EquipmentType::CabinetIR},
  };

  for (const auto& c : cases) {
    GearHints h;
    h.fileName = c.fileName;
    const auto r = classifyGear(h);
    require(r.family == c.expectedFamily,
            "Family mismatch for '" + c.fileName + "': got " + r.familyKey +
                ", expected " + std::string(toString(c.expectedFamily)));
    require(r.equipmentType == c.expectedType,
            "EquipmentType mismatch for '" + c.fileName + "': got " +
                std::string(toString(r.equipmentType)) + ", expected " +
                std::string(toString(c.expectedType)));
  }
}

void testFullRigVsAmpCabVsAmpHead() {
  // Full Rig from filename
  {
    GearHints h;
    h.fileName = "Marshall JCM800 Full Rig.nam";
    const auto r = classifyGear(h);
    require(r.family == GearFamilyId::MarshallJcm800, "Full Rig JCM800 family");
    require(r.equipmentType == EquipmentType::FullRig, "Full Rig equipmentType");
    require(r.hasCabinet, "Full Rig MUST have hasCabinet = true");
    require(!r.needsExternalCabinet(), "Full Rig MUST NOT need external cabinet");
  }

  // Amp + Cab from mic/cab cues in filename
  {
    GearHints h;
    h.fileName = "Mesa Dual Rectifier + 4x12 SM57.nam";
    const auto r = classifyGear(h);
    require(r.family == GearFamilyId::MesaRectifier, "AmpCab Rectifier family");
    require(r.equipmentType == EquipmentType::AmpCab, "AmpCab equipmentType");
    require(r.hasCabinet, "AmpCab MUST have hasCabinet = true");
    require(!r.needsExternalCabinet(), "AmpCab MUST NOT need external cabinet");
  }

  // Amp Head DI explicitly marked "No Cab"
  {
    GearHints h;
    h.fileName = "Peavey 5150 DI No Cab.nam";
    const auto r = classifyGear(h);
    require(r.family == GearFamilyId::Peavey5150, "DI 5150 family");
    require(r.equipmentType == EquipmentType::AmpHead, "DI 5150 equipmentType");
    require(!r.hasCabinet, "DI 5150 hasCabinet false");
    require(r.needsExternalCabinet(), "DI 5150 needsExternalCabinet true");
  }

  // TONE3000 Full Rig overrides plain filename
  {
    GearHints h;
    h.toneGear = "full-rig";
    h.toneMake = "Vox";
    h.toneTitle = "1964 AC30 Top Boost";
    h.fileName = "capture_01.nam";
    const auto r = classifyGear(h);
    require(r.family == GearFamilyId::VoxAc30, "TONE3000 Full Rig Vox family");
    require(r.equipmentType == EquipmentType::FullRig, "TONE3000 Full Rig equipmentType");
    require(r.hasCabinet, "TONE3000 Full Rig hasCabinet true");
    require(!r.needsExternalCabinet(), "TONE3000 Full Rig needsExternalCabinet false");
    require(r.equipmentSource == ClassificationSource::Tone3000Metadata, "TONE3000 source");
  }
}

void testPriorityHierarchy() {
  // Tier 1 (TONE3000) beats Tier 2 (NAM), Tier 3 (Pack/Folder), Tier 4 (Filename)
  {
    GearHints h;
    h.toneGear = "full-rig";
    h.toneMake = "Soldano";
    h.toneTitle = "SLO-100 Crunch";
    h.namGearType = "amp";
    h.namModelName = "Marshall JCM800";
    h.packName = "Fender Twin Pack";
    h.fileName = "TS808.nam";
    const auto r = classifyGear(h);
    require(r.equipmentType == EquipmentType::FullRig, "Tier 1 equipmentType wins");
    require(r.family == GearFamilyId::Soldano, "Tier 1 family wins");
    require(r.equipmentSource == ClassificationSource::Tone3000Metadata, "Tier 1 eq source");
    require(r.familySource == ClassificationSource::Tone3000Metadata, "Tier 1 family source");
  }

  // Tier 2 (NAM metadata) beats Tier 3 (Pack/Folder) and Tier 4 (Filename)
  {
    GearHints h;
    h.namGearType = "amp_cab";
    h.namModelName = "Friedman BE-100";
    h.packName = "Orange Pack";
    h.fileName = "5150 Lead.nam";
    const auto r = classifyGear(h);
    require(r.equipmentType == EquipmentType::AmpCab, "Tier 2 equipmentType wins");
    require(r.family == GearFamilyId::Friedman, "Tier 2 family wins");
    require(r.hasCabinet, "Tier 2 AmpCab hasCabinet");
    require(r.equipmentSource == ClassificationSource::NamMetadata, "Tier 2 eq source");
    require(r.familySource == ClassificationSource::NamMetadata, "Tier 2 family source");
  }

  // Tier 3 (Pack/Folder) beats Tier 4 (Filename)
  {
    GearHints h;
    h.packName = "Diezel VH4 Full Rig Pack";
    h.fileName = "ch3_high_gain.nam";
    const auto r = classifyGear(h);
    require(r.equipmentType == EquipmentType::FullRig, "Tier 3 equipmentType wins");
    require(r.family == GearFamilyId::Diezel, "Tier 3 family wins");
    require(r.equipmentSource == ClassificationSource::PackOrFolderName, "Tier 3 eq source");
    require(r.familySource == ClassificationSource::PackOrFolderName, "Tier 3 family source");
  }

  // filePath automatically populates folderName and fileName
  {
    GearHints h;
    h.filePath = "C:/Library/NAM/Bogner Ecstasy/blue_channel.nam";
    const auto r = classifyGear(h);
    require(r.family == GearFamilyId::Bogner, "filePath folder extraction");
    require(r.familySource == ClassificationSource::PackOrFolderName, "filePath folder source");
  }
}

void testNamArchitecturePrecedence() {
  // Filename claims "A2", but actual NAM JSON metadata says isA2 = false -> MUST be A1!
  {
    GearHints h;
    h.fileName = "Fender Twin Reverb A2.nam";
    h.isA2 = false;
    h.namArchitecture = "WaveNet";
    h.namChannels = 16;
    const auto r = classifyGear(h);
    require(r.architecture == NamArchitecture::A1,
            "Metadata isA2=false must override 'A2' in filename");
    require(r.architectureFromMetadata, "architectureFromMetadata must be true");
  }

  // Filename has NO "A2", but NAM JSON metadata says isA2 = true, channels = 8 -> A2Lite
  {
    GearHints h;
    h.fileName = "Marshall JCM800.nam";
    h.isA2 = true;
    h.isSlimmable = true;
    h.namArchitecture = "WaveNet";
    h.namChannels = 8;
    const auto r = classifyGear(h);
    require(r.architecture == NamArchitecture::A2Lite,
            "isA2=true with 8 channels must classify as A2Lite");
    require(r.architectureFromMetadata, "architectureFromMetadata must be true");
  }

  // NAM JSON metadata says isA2 = true, channels = 16 -> A2Full
  {
    GearHints h;
    h.fileName = "Marshall JCM800.nam";
    h.isA2 = true;
    h.namChannels = 16;
    const auto r = classifyGear(h);
    require(r.architecture == NamArchitecture::A2Full,
            "isA2=true with 16 channels must classify as A2Full");
    require(r.architectureFromMetadata, "architectureFromMetadata must be true");
  }

  // Explicit architecture strings without isA2 bool
  {
    GearHints h;
    h.fileName = "capture.nam";
    h.namArchitecture = "WaveNetA2Lite";
    const auto r = classifyGear(h);
    require(r.architecture == NamArchitecture::A2Lite, "WaveNetA2Lite string");
    require(r.architectureFromMetadata, "WaveNetA2Lite from metadata");
  }
  {
    GearHints h;
    h.fileName = "capture.nam";
    h.namArchitecture = "WaveNetA2Full";
    const auto r = classifyGear(h);
    require(r.architecture == NamArchitecture::A2Full, "WaveNetA2Full string");
  }
  {
    GearHints h;
    h.fileName = "A2_Full_SuperModel.nam";
    h.namArchitecture = "LSTM";
    const auto r = classifyGear(h);
    require(r.architecture == NamArchitecture::A1, "LSTM metadata must override filename A2");
  }
}

void testManualOverride() {
  GearHints h;
  h.fileName = "mystery_capture_07.nam";
  auto r = classifyGear(h);
  require(r.family == GearFamilyId::Unknown, "Initial mystery capture Unknown");
  require(!r.isManuallyOverridden, "Initially not manually overridden");

  GearManualOverride ov;
  ov.family = GearFamilyId::Dumble;
  ov.equipmentType = EquipmentType::FullRig;
  ov.displayName = "1983 Dumble ODS #102";
  applyManualOverride(r, ov);

  require(r.isManuallyOverridden, "Manual override flag set");
  require(r.family == GearFamilyId::Dumble, "Manual override family");
  require(r.brand == "Dumble", "Manual override brand synced");
  require(r.displayName == "1983 Dumble ODS #102", "Manual override displayName");
  require(r.equipmentType == EquipmentType::FullRig, "Manual override equipmentType");
  require(r.hasCabinet, "Manual override FullRig sets hasCabinet = true");
  require(!r.needsExternalCabinet(), "Manual override FullRig needsExternalCabinet = false");
  require(r.visualStyle.badgeText == "DUMBLE", "Manual override visual style updated");
  require(r.confidence == 1.0f, "Manual override confidence = 1.0");

  // Override hasCabinet explicitly to false on an AmpHead
  GearManualOverride ov2;
  ov2.equipmentType = EquipmentType::AmpHead;
  ov2.hasCabinet = false;
  const auto r2 = withManualOverride(r, ov2);
  require(r2.equipmentType == EquipmentType::AmpHead, "withManualOverride AmpHead");
  require(!r2.hasCabinet, "withManualOverride hasCabinet false");
  require(r2.needsExternalCabinet(), "withManualOverride needsExternalCabinet true");
}

void testFalsePositiveResistance() {
  // "Saturated" contains "rat" as a substring — MUST NOT match ProCo RAT!
  {
    GearHints h;
    h.fileName = "Saturated Tube Amp.nam";
    const auto r = classifyGear(h);
    require(r.family != GearFamilyId::PedalRat, "'Saturated' must not falsely match RAT");
    require(r.family == GearFamilyId::GenericAmpHead, "'Saturated Tube Amp.nam' -> GenericAmpHead");
  }

  // "First Dirty Amp.nam" contains "ir" — MUST NOT match CabinetIR!
  {
    GearHints h;
    h.fileName = "First Dirty Amp.nam";
    const auto r = classifyGear(h);
    require(r.equipmentType != EquipmentType::CabinetIR, "'First/Dirty' must not match IR");
  }

  // "Diezel VH4 Full Rig.nam" contains "di" in "diezel" — MUST NOT be downgraded to AmpHead!
  {
    GearHints h;
    h.fileName = "Diezel VH4 Full Rig.nam";
    const auto r = classifyGear(h);
    require(r.family == GearFamilyId::Diezel, "Diezel VH4 Full Rig family");
    require(r.equipmentType == EquipmentType::FullRig, "Diezel VH4 Full Rig equipmentType");
    require(r.hasCabinet, "Diezel VH4 Full Rig hasCabinet");
  }
}

}  // namespace

int main() {
  try {
    testCatalogIntegrity();
    testCanonicalFilenameExamples();
    testAllRequestedFamilies();
    testFullRigVsAmpCabVsAmpHead();
    testPriorityHierarchy();
    testNamArchitecturePrecedence();
    testManualOverride();
    testFalsePositiveResistance();
    std::cout << "ALL GEAR CATALOG TESTS PASSED (" << gPassedChecks << " checks)\n";
    return 0;
  } catch (const std::exception& ex) {
    std::cerr << ex.what() << "\n";
    return 1;
  }
}
