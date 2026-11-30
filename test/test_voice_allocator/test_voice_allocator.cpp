#include <Arduino.h>

#ifdef UNITY_INCLUDE_CONFIG_H
#undef UNITY_INCLUDE_CONFIG_H
#endif
#include <unity.h>

#include "../../src/PolySynth.h"

namespace {
PolySynth synth;
}

void setUp(void) {
  synth.setMode(PolyModes::Poly8, 1);
}

void test_allocate_voice_rejects_invalid_channels(void) {
  TEST_ASSERT_NULL(synth.allocateVoice(0));
  TEST_ASSERT_NULL(synth.allocateVoice(MIDI_CHANNELS + 1));
}

void test_poly_mode_control_change_changes_voice_assignment(void) {
  synth.handleControlChange(1, MidiControlMessage::PolyMode, PolyModes::Mono);
  TEST_ASSERT_TRUE(synth.channelActive(1));
  TEST_ASSERT_FALSE(synth.channelActive(2));

  synth.handleControlChange(1, MidiControlMessage::PolyMode, PolyModes::Poly8);
  TEST_ASSERT_TRUE(synth.channelActive(1));
  TEST_ASSERT_FALSE(synth.channelActive(2));

  synth.handleControlChange(1, MidiControlMessage::PolyMode, PolyModes::Multi8);
  TEST_ASSERT_TRUE(synth.channelActive(1));
  TEST_ASSERT_TRUE(synth.channelActive(2));
  TEST_ASSERT_FALSE(synth.channelActive(5));
}

void test_invalid_poly_mode_control_change_is_ignored(void) {
  synth.setMode(PolyModes::Poly8, 1);
  synth.handleControlChange(1, MidiControlMessage::PolyMode, 3);
  TEST_ASSERT_TRUE(synth.channelActive(1));
  TEST_ASSERT_FALSE(synth.channelActive(2));
}

void setup(void) {
  delay(2000);
  UNITY_BEGIN();
  RUN_TEST(test_allocate_voice_rejects_invalid_channels);
  RUN_TEST(test_poly_mode_control_change_changes_voice_assignment);
  RUN_TEST(test_invalid_poly_mode_control_change_is_ignored);
  UNITY_END();
}

void loop(void) {}
