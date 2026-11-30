#include <Arduino.h>

#ifdef UNITY_INCLUDE_CONFIG_H
#undef UNITY_INCLUDE_CONFIG_H
#endif
#include <unity.h>

#include "../../src/ControlMapper.h"

namespace {
AudioMixer4 voiceMixer;
Voice voice(1, voiceMixer, 0);
VoiceAllocator voiceAllocator(&voice, 1);
AudioControlSGTL5000 audioControl;
ControlMapper controlMapper(&voice, 1, audioControl, voiceAllocator);
}

void setUp(void) {
  controlMapper.handleControlChange(1, MidiControlMessage::GlideSwitch, 0);
  voice.setGlideRate(0.0f);
  voice.setGlideType(GlideType::LinearConstantTime);
}

void test_glide_cc_selects_constant_rate_or_constant_time(void) {
  controlMapper.handleControlChange(1, MidiControlMessage::GlideSwitch, 127);
  controlMapper.handleControlChange(1, MidiControlMessage::GlideRate, 127);

  controlMapper.handleControlChange(1, MidiControlMessage::GlideTypeControl, 63);
  const float oneOctaveLcr = voice.glideDurationMs(60, 72);
  const float twoOctaveLcr = voice.glideDurationMs(60, 84);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f + 10000.0f * 12.0f / 127.0f, oneOctaveLcr);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f + 10000.0f * 24.0f / 127.0f, twoOctaveLcr);

  controlMapper.handleControlChange(1, MidiControlMessage::GlideTypeControl, 64);
  const float oneOctaveLct = voice.glideDurationMs(60, 72);
  const float twoOctaveLct = voice.glideDurationMs(60, 84);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 10001.0f, oneOctaveLct);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, oneOctaveLct, twoOctaveLct);
}

void test_glide_does_not_ramp_first_note_from_zero(void) {
  controlMapper.handleControlChange(1, MidiControlMessage::GlideSwitch, 127);
  controlMapper.handleControlChange(1, MidiControlMessage::GlideRate, 127);

  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, voice.glideDurationMs(0, 60));
}

void setup(void) {
  delay(2000);
  UNITY_BEGIN();
  RUN_TEST(test_glide_cc_selects_constant_rate_or_constant_time);
  RUN_TEST(test_glide_does_not_ramp_first_note_from_zero);
  UNITY_END();
}

void loop(void) {}
