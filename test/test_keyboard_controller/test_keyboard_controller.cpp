#include <Arduino.h>

// Avoid requiring an optional Unity configuration header unless it is explicitly provided.
#ifdef UNITY_INCLUDE_CONFIG_H
#undef UNITY_INCLUDE_CONFIG_H
#endif
#include <unity.h>

#include "../../src/Utils.h"
#include "../../src/KeyboardController.h"
#include "../../src/StepSequencer.h"

namespace {
PolySynth synth;
KeyboardController* keyboard = NULL;

void resetKeyboard(uint8_t channel = 1) {
  synth.setMode(PolyModes::Poly8, channel);
  synth.handleControlChange(channel, MidiControlMessage::GlideSwitch, 0);
  delete keyboard;
  keyboard = new KeyboardController(synth);
}
}

void setUp(void) {
  resetKeyboard();
}

void tearDown(void) {
  if (keyboard != NULL) {
    for (int note = 6; note < 108; ++note) {
      keyboard->handleNoteOff(1, note, 0);
    }
  }
  delete keyboard;
  keyboard = NULL;
}

void test_handle_note_on_plays_valid_note(void) {
  keyboard->handleNoteOn(1, 60, 100);

  Voice* remainingVoice = synth.allocateVoice(1);
  TEST_ASSERT_NOT_NULL_MESSAGE(remainingVoice, "A valid note should allocate one voice");
}

void test_handle_note_off_stops_playing_note(void) {
  keyboard->handleNoteOn(1, 60, 100);
  keyboard->handleNoteOff(1, 60, 0);

  Voice* releasedVoice = synth.allocateVoice(1);
  TEST_ASSERT_NOT_NULL_MESSAGE(releasedVoice, "Note off should release the voice");
}

void test_out_of_range_notes_are_ignored(void) {
  keyboard->handleNoteOn(1, 5, 100);
  keyboard->handleNoteOn(1, 108, 100);

  Voice* availableVoice = synth.allocateVoice(1);
  TEST_ASSERT_NOT_NULL_MESSAGE(availableVoice, "Out-of-range notes must not allocate a voice");
}

void test_allocate_voice_rejects_invalid_channels(void) {
  TEST_ASSERT_NULL(synth.allocateVoice(0));
  TEST_ASSERT_NULL(synth.allocateVoice(MIDI_CHANNELS + 1));
}

void test_mono_mode_replaces_oldest_playing_key(void) {
  resetKeyboard();
  synth.setMode(PolyModes::Mono, 1);
  synth.handleControlChange(1, MidiControlMessage::GlideSwitch, 0);

  keyboard->handleNoteOn(1, 60, 100);
  keyboard->handleNoteOn(1, 62, 100);

  Voice* voice = synth.allocateVoice(1);
  TEST_ASSERT_NULL_MESSAGE(voice, "The newest note should keep the mono voice allocated");

  keyboard->handleNoteOff(1, 62, 0);
  voice = synth.allocateVoice(1);
  TEST_ASSERT_NULL_MESSAGE(voice, "Releasing the newest note should restore the older held key");

  keyboard->handleNoteOff(1, 60, 0);
  voice = synth.allocateVoice(1);
  TEST_ASSERT_NOT_NULL_MESSAGE(voice, "Releasing the older held key should free the voice");
}

void test_sequencer_advances_four_tracks_on_internal_tempo(void) {
  synth.setMode(PolyModes::Multi8, 1);
  StepSequencer sequencer(synth, 1);
  const uint32_t startTime = 1000;

  sequencer.start(startTime);
  TEST_ASSERT_EQUAL_UINT8(0, sequencer.currentStepIndex());
  for (uint8_t channel = 1; channel <= 4; channel++)
    TEST_ASSERT_NULL(synth.allocateVoice(channel));

  sequencer.update(startTime + 124999);
  TEST_ASSERT_EQUAL_UINT8(0, sequencer.currentStepIndex());
  for (uint8_t channel = 1; channel <= 4; channel++)
    TEST_ASSERT_NULL(synth.allocateVoice(channel));

  sequencer.update(startTime + 125000);
  TEST_ASSERT_EQUAL_UINT8(1, sequencer.currentStepIndex());
  for (uint8_t channel = 1; channel <= 4; channel++) {
    Voice* voice = synth.allocateVoice(channel);
    if (channel == 3)
      TEST_ASSERT_NULL(voice);
    else
      TEST_ASSERT_NOT_NULL(voice);
  }

  sequencer.stop();
  for (uint8_t channel = 1; channel <= 4; channel++)
    TEST_ASSERT_NOT_NULL(synth.allocateVoice(channel));
}

void test_sequencer_cc_edits_selected_step(void) {
  synth.setMode(PolyModes::Multi8, 1);
  StepSequencer sequencer(synth, 1);

  TEST_ASSERT_TRUE(sequencer.handleEditorControlChange(MidiControlMessage::SequencerTrackSelect, 2));
  TEST_ASSERT_TRUE(sequencer.handleEditorControlChange(MidiControlMessage::SequencerStepSelect, 7));
  TEST_ASSERT_TRUE(sequencer.handleEditorControlChange(MidiControlMessage::SequencerNote, 65));
  TEST_ASSERT_TRUE(sequencer.handleEditorControlChange(MidiControlMessage::SequencerVelocity, 91));

  TEST_ASSERT_EQUAL_UINT8(2, sequencer.selectedTrackIndex());
  TEST_ASSERT_EQUAL_UINT8(7, sequencer.selectedStepIndex());
  TEST_ASSERT_EQUAL_UINT8(65, sequencer.stepNote(2, 7));
  TEST_ASSERT_EQUAL_UINT8(91, sequencer.stepVelocity(2, 7));

  TEST_ASSERT_TRUE(sequencer.handleEditorControlChange(MidiControlMessage::SequencerNote, 0));
  TEST_ASSERT_EQUAL_UINT8(0, sequencer.stepNote(2, 7));
}

void test_sequencer_track_volume_cc_targets_selected_track(void) {
  synth.setMode(PolyModes::Multi8, 1);
  StepSequencer sequencer(synth, 1);

  sequencer.handleEditorControlChange(MidiControlMessage::SequencerTrackSelect, 2);
  TEST_ASSERT_TRUE(sequencer.handleEditorControlChange(MidiControlMessage::SequencerTrackVolume, 64));

  TEST_ASSERT_FLOAT_WITHIN(0.001f, 64.0f / 127.0f, synth.getChannelVolume(3));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, synth.getChannelVolume(1));
}

void test_sequencer_records_note_at_selected_step_and_advances(void) {
  synth.setMode(PolyModes::Multi8, 1);
  StepSequencer sequencer(synth, 1);
  const uint32_t startTime = 1000;

  sequencer.handleEditorControlChange(MidiControlMessage::SequencerTrackSelect, 1);
  sequencer.handleEditorControlChange(MidiControlMessage::SequencerStepSelect, 5);
  sequencer.handleEditorControlChange(MidiControlMessage::SequencerRecord, 127);
  TEST_ASSERT_TRUE(sequencer.isRecording());
  sequencer.start(startTime);

  TEST_ASSERT_TRUE(sequencer.recordNote(58, 84));
  TEST_ASSERT_EQUAL_UINT8(6, sequencer.selectedStepIndex());
  TEST_ASSERT_EQUAL_UINT8(58, sequencer.stepNote(1, 5));
  TEST_ASSERT_EQUAL_UINT8(84, sequencer.stepVelocity(1, 5));

  sequencer.update(startTime + 125000);
  TEST_ASSERT_EQUAL_UINT8(1, sequencer.currentStepIndex());
  sequencer.handleEditorControlChange(MidiControlMessage::SequencerStepSelect, 15);
  TEST_ASSERT_TRUE(sequencer.recordNote(62, 90));
  TEST_ASSERT_EQUAL_UINT8(0, sequencer.selectedStepIndex());
  TEST_ASSERT_EQUAL_UINT8(62, sequencer.stepNote(1, 15));
  TEST_ASSERT_EQUAL_UINT8(90, sequencer.stepVelocity(1, 15));
  TEST_ASSERT_FALSE(sequencer.recordNote(60, 0));
  TEST_ASSERT_EQUAL_UINT8(0, sequencer.selectedStepIndex());
  TEST_ASSERT_EQUAL_UINT8(58, sequencer.stepNote(1, 5));
  sequencer.stop();
}

void test_sequencer_skip_inserts_rest_and_advances(void) {
  synth.setMode(PolyModes::Multi8, 1);
  StepSequencer sequencer(synth, 1);

  sequencer.handleEditorControlChange(MidiControlMessage::SequencerRecord, 127);
  TEST_ASSERT_TRUE(sequencer.handleEditorControlChange(MidiControlMessage::SequencerStepSkip, 0));
  TEST_ASSERT_EQUAL_UINT8(0, sequencer.selectedStepIndex());
  TEST_ASSERT_EQUAL_UINT8(36, sequencer.stepNote(0, 0));

  TEST_ASSERT_TRUE(sequencer.handleEditorControlChange(MidiControlMessage::SequencerStepSkip, 127));
  TEST_ASSERT_EQUAL_UINT8(1, sequencer.selectedStepIndex());
  TEST_ASSERT_EQUAL_UINT8(0, sequencer.stepNote(0, 0));
  TEST_ASSERT_EQUAL_UINT8(0, sequencer.stepVelocity(0, 0));

  sequencer.handleEditorControlChange(MidiControlMessage::SequencerStepSelect, 2);
  sequencer.handleEditorControlChange(MidiControlMessage::SequencerRecord, 0);
  TEST_ASSERT_TRUE(sequencer.handleEditorControlChange(MidiControlMessage::SequencerStepSkip, 127));
  TEST_ASSERT_EQUAL_UINT8(2, sequencer.selectedStepIndex());
  TEST_ASSERT_EQUAL_UINT8(36, sequencer.stepNote(0, 2));
}

void test_sequencer_tempo_cc_changes_step_duration(void) {
  synth.setMode(PolyModes::Multi8, 1);
  StepSequencer sequencer(synth, 1);
  const uint32_t startTime = 1000;

  TEST_ASSERT_EQUAL_UINT16(120, sequencer.tempoBpm());
  sequencer.start(startTime);
  TEST_ASSERT_TRUE(sequencer.handleEditorControlChange(MidiControlMessage::SequencerTempo, 0));
  TEST_ASSERT_EQUAL_UINT16(40, sequencer.tempoBpm());

  sequencer.update(startTime + 124999);
  TEST_ASSERT_EQUAL_UINT8(0, sequencer.currentStepIndex());
  sequencer.update(startTime + 125000);
  TEST_ASSERT_EQUAL_UINT8(1, sequencer.currentStepIndex());

  TEST_ASSERT_TRUE(sequencer.handleEditorControlChange(MidiControlMessage::SequencerTempo, 127));
  TEST_ASSERT_EQUAL_UINT16(240, sequencer.tempoBpm());
  sequencer.update(startTime + 499999);
  TEST_ASSERT_EQUAL_UINT8(1, sequencer.currentStepIndex());
  sequencer.update(startTime + 500000);
  TEST_ASSERT_EQUAL_UINT8(2, sequencer.currentStepIndex());
  sequencer.update(startTime + 562499);
  TEST_ASSERT_EQUAL_UINT8(2, sequencer.currentStepIndex());
  sequencer.update(startTime + 562500);
  TEST_ASSERT_EQUAL_UINT8(3, sequencer.currentStepIndex());
  sequencer.stop();
}

void setup(void) {
  delay(2000);
  UNITY_BEGIN();
  RUN_TEST(test_handle_note_on_plays_valid_note);
  RUN_TEST(test_handle_note_off_stops_playing_note);
  RUN_TEST(test_out_of_range_notes_are_ignored);
  RUN_TEST(test_allocate_voice_rejects_invalid_channels);
  RUN_TEST(test_mono_mode_replaces_oldest_playing_key);
  RUN_TEST(test_sequencer_advances_four_tracks_on_internal_tempo);
  RUN_TEST(test_sequencer_cc_edits_selected_step);
  RUN_TEST(test_sequencer_track_volume_cc_targets_selected_track);
  RUN_TEST(test_sequencer_records_note_at_selected_step_and_advances);
  RUN_TEST(test_sequencer_skip_inserts_rest_and_advances);
  RUN_TEST(test_sequencer_tempo_cc_changes_step_duration);
  UNITY_END();
}

void loop(void) {}
