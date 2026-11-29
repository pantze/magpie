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

void setup(void) {
  delay(2000);
  UNITY_BEGIN();
  RUN_TEST(test_allocate_voice_rejects_invalid_channels);
  UNITY_END();
}

void loop(void) {}
