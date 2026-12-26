#include <gtest/gtest.h>
#include "Processor.h"
#include <cmath>
#include <vector>

namespace {

juce::AudioBuffer<float> makeSineBuffer(int channels, int samples, double sr, double freq, float amp = 0.3f) {
  juce::AudioBuffer<float> buf(channels, samples);
  for (int i = 0; i < samples; ++i) {
    const float v = amp * std::sin(static_cast<float>(2.0 * juce::MathConstants<double>::pi * freq * i / sr));
    for (int ch = 0; ch < channels; ++ch) buf.setSample(ch, i, v);
  }
  return buf;
}

bool bufferAllFinite(const juce::AudioBuffer<float>& buf) {
  for (int ch = 0; ch < buf.getNumChannels(); ++ch) {
    const float* p = buf.getReadPointer(ch);
    for (int i = 0; i < buf.getNumSamples(); ++i) {
      if (!std::isfinite(p[i])) return false;
    }
  }
  return true;
}

}  // namespace

TEST(VttrigPedalChainTest, FullPedalChainProcessesAudioAndPersistsState) {
  TONE3000Processor proc;
  proc.setPlayConfigDetails(2, 2, 48000.0, 128);
  proc.prepareToPlay(48000.0, 128);

  const std::string gateId = proc.addPedalBlock("VTTGATE");
  const std::string compId = proc.addPedalBlock("VTTCOMP");
  const std::string driveId = proc.addPedalBlock("VTTDRIVE");
  const std::string chorusId = proc.addPedalBlock("VTTCHORUS");
  const std::string delayId = proc.addPedalBlock("VTTDELAY");
  const std::string reverbId = proc.addPedalBlock("VTTREVERB");

  ASSERT_FALSE(gateId.empty());
  ASSERT_FALSE(compId.empty());
  ASSERT_FALSE(driveId.empty());
  ASSERT_FALSE(chorusId.empty());
  ASSERT_FALSE(delayId.empty());
  ASSERT_FALSE(reverbId.empty());

  EXPECT_TRUE(proc.setPedalParameter(driveId, "drive", 80.0f));
  EXPECT_FLOAT_EQ(proc.getPedalParameter(driveId, "drive"), 80.0f);
  EXPECT_TRUE(proc.setPedalParameter(delayId, "time", 120.0f));
  EXPECT_FLOAT_EQ(proc.getPedalParameter(delayId, "time"), 120.0f);

  juce::MidiBuffer midi;
  float maxDiff = 0.0f;
  for (int b = 0; b < 30; ++b) {
    auto dry = makeSineBuffer(2, 128, 48000.0, 220.0, 0.35f);
    auto wet = dry;
    proc.processBlock(wet, midi);
    for (int ch = 0; ch < wet.getNumChannels(); ++ch) {
      for (int i = 0; i < wet.getNumSamples(); ++i) {
        ASSERT_TRUE(std::isfinite(wet.getSample(ch, i)))
            << "Non-finite at block=" << b << " ch=" << ch << " sample=" << i
            << " val=" << wet.getSample(ch, i);
      }
    }
    for (int i = 0; i < 128; ++i) {
      maxDiff = std::max(maxDiff, std::abs(wet.getSample(0, i) - dry.getSample(0, i)));
    }
  }
  EXPECT_GT(maxDiff, 0.05f);

  // Verify state persistence round-trip preserves pedals and parameters
  juce::MemoryBlock state;
  proc.getStateInformation(state);
  ASSERT_GT(state.getSize(), 0u);

  TONE3000Processor restored;
  restored.setPlayConfigDetails(2, 2, 48000.0, 128);
  restored.prepareToPlay(48000.0, 128);
  restored.setStateInformation(state.getData(), static_cast<int>(state.getSize()));

  EXPECT_FLOAT_EQ(restored.getPedalParameter(driveId, "drive"), 80.0f);
  EXPECT_FLOAT_EQ(restored.getPedalParameter(delayId, "time"), 120.0f);

  // Process audio through restored processor at 44.1 kHz (tests Lanczos resampling boundary + pedals)
  restored.setPlayConfigDetails(2, 2, 44100.0, 128);
  restored.prepareToPlay(44100.0, 128);
  for (int b = 0; b < 10; ++b) {
    auto buf = makeSineBuffer(2, 128, 44100.0, 330.0, 0.25f);
    restored.processBlock(buf, midi);
    ASSERT_TRUE(bufferAllFinite(buf));
  }
}

TEST(VttrigPedalChainTest, DuplicateHasIndependentSettingsWithoutModelLoad) {
  TONE3000Processor proc;
  proc.setPlayConfigDetails(2, 2, 48000.0, 128);
  proc.prepareToPlay(48000.0, 128);
  const auto source = proc.addPedalBlock("VTTDISTORTION");
  ASSERT_FALSE(source.empty());
  ASSERT_TRUE(proc.setPedalParameter(source, "filter", 74.0f));
  const auto copy = proc.duplicateChainBlock(source, "left", 1);
  ASSERT_FALSE(copy.empty());
  ASSERT_NE(source, copy);
  EXPECT_FLOAT_EQ(proc.getPedalParameter(copy, "filter"), 74.0f);
  ASSERT_TRUE(proc.setPedalParameter(copy, "filter", 23.0f));
  EXPECT_FLOAT_EQ(proc.getPedalParameter(source, "filter"), 74.0f);
  juce::MidiBuffer midi;
  auto buf = makeSineBuffer(2, 128, 48000.0, 440.0);
  proc.processBlock(buf, midi);
  EXPECT_TRUE(bufferAllFinite(buf));
}
