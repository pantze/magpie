#pragma once

#include <stdint.h>
#include "PolySynth.h"
#include "Utils.h"

class StepSequencer {
  private:
    static const uint8_t TRACK_COUNT = 4;
    static const uint8_t STEP_COUNT = 16;
    static const uint16_t DEFAULT_BPM = 120;
    static const uint16_t MIN_BPM = 40;
    static const uint16_t MAX_BPM = 240;
    static const uint8_t VELOCITY = 100;

    struct Step {
      uint8_t note;
      uint8_t velocity;
    };

    struct Track {
      uint8_t channel;
      Step steps[STEP_COUNT];
      Voice* activeVoice;
      bool muted;
    };

    PolySynth& synth;
    Track tracks[TRACK_COUNT];
    uint8_t currentStep = 0;
    uint8_t selectedTrack = 0;
    uint8_t selectedStep = 0;
    uint16_t bpm = DEFAULT_BPM;
    uint32_t nextStepMicros = 0;
    bool running = false;
    bool recording = false;

    uint32_t stepDurationMicros() const {
      return 60000000UL / (static_cast<uint32_t>(bpm) * 4UL);
    }

    void releaseActiveVoices() {
      for (uint8_t i = 0; i < TRACK_COUNT; i++) {
        if (tracks[i].activeVoice == NULL)
          continue;

        synth.releaseVoice(tracks[i].activeVoice);
        tracks[i].activeVoice = NULL;
      }
    }

    void playCurrentStep() {
      releaseActiveVoices();

      for (uint8_t i = 0; i < TRACK_COUNT; i++) {
        if (tracks[i].muted)
          continue;

        const Step& step = tracks[i].steps[currentStep];
        if (step.note == 0 || step.velocity == 0)
          continue;

        tracks[i].activeVoice = synth.allocateVoice(tracks[i].channel);
        if (tracks[i].activeVoice == NULL) {
          TRACE2("(Ch:%d) Sequencer could not allocate note %d\n", tracks[i].channel, step.note);
          continue;
        }

        tracks[i].activeVoice->PlayNote(step.note, step.velocity);
      }
    }

    void advanceStep() {
      currentStep = (currentStep + 1) % STEP_COUNT;
      playCurrentStep();
    }

    void setTrackMuted(uint8_t track, bool muted) {
      if (track >= TRACK_COUNT || tracks[track].muted == muted)
        return;

      tracks[track].muted = muted;
      if (muted && tracks[track].activeVoice != NULL) {
        synth.releaseVoice(tracks[track].activeVoice);
        tracks[track].activeVoice = NULL;
      }
    }

  public:
    StepSequencer(PolySynth& polySynth, uint8_t firstChannel)
      : synth(polySynth) {
      static const uint8_t defaultPattern[TRACK_COUNT][STEP_COUNT] = {
        {36, 0, 36, 0, 43, 0, 36, 0, 41, 0, 41, 0, 43, 0, 38, 0},
        {48, 0, 0, 0, 55, 0, 0, 0, 53, 0, 0, 0, 55, 0, 0, 0},
        {60, 64, 67, 64, 60, 64, 67, 64, 57, 60, 65, 60, 57, 60, 65, 60},
        {72, 0, 74, 0, 76, 0, 79, 0, 76, 0, 74, 0, 72, 0, 67, 0}
      };

      for (uint8_t track = 0; track < TRACK_COUNT; track++) {
        tracks[track].channel = firstChannel + track;
        tracks[track].activeVoice = NULL;
        tracks[track].muted = false;
        for (uint8_t step = 0; step < STEP_COUNT; step++) {
          tracks[track].steps[step].note = defaultPattern[track][step];
          tracks[track].steps[step].velocity =
            defaultPattern[track][step] == 0 ? 0 : VELOCITY;
        }
      }
    }

    void start(uint32_t nowMicros) {
      releaseActiveVoices();
      currentStep = 0;
      running = true;
      playCurrentStep();
      nextStepMicros = nowMicros + stepDurationMicros();
    }

    void resume(uint32_t nowMicros) {
      if (running)
        return;

      running = true;
      playCurrentStep();
      nextStepMicros = nowMicros + stepDurationMicros();
    }

    void stop() {
      running = false;
      releaseActiveVoices();
    }

    void update(uint32_t nowMicros) {
      if (!running || static_cast<int32_t>(nowMicros - nextStepMicros) < 0)
        return;

      advanceStep();
      nextStepMicros += stepDurationMicros();
    }

    uint8_t currentStepIndex() const {
      return currentStep;
    }

    bool handleEditorControlChange(uint8_t control, uint8_t value, uint32_t nowMicros = 0) {
      switch (control) {
        case MidiControlMessage::SequencerTempo:
          bpm = MIN_BPM +
            (static_cast<uint32_t>(value) * (MAX_BPM - MIN_BPM) + 63) / 127;
          return true;
        case MidiControlMessage::SequencerStepSkip:
          if (recording && value >= 64) {
            Step& step = tracks[selectedTrack].steps[selectedStep];
            step.note = 0;
            step.velocity = 0;
            selectedStep = (selectedStep + 1) % STEP_COUNT;
          }
          return true;
        case MidiControlMessage::SequencerTrackVolume:
          synth.setChannelVolume(tracks[selectedTrack].channel, value / 127.0f);
          return true;
        case MidiControlMessage::SequencerTrackSelect:
          if (value < TRACK_COUNT)
            selectedTrack = value;
          return true;
        case MidiControlMessage::SequencerStepSelect:
          if (value < STEP_COUNT)
            selectedStep = value;
          return true;
        case MidiControlMessage::SequencerNote:
          tracks[selectedTrack].steps[selectedStep].note = value;
          return true;
        case MidiControlMessage::SequencerVelocity:
          tracks[selectedTrack].steps[selectedStep].velocity = value;
          return true;
        case MidiControlMessage::SequencerRecord:
          recording = value >= 64;
          return true;
        case MidiControlMessage::SequencerPlayStop:
          if (value >= 64)
            resume(nowMicros);
          else
            stop();
          return true;
        case MidiControlMessage::SequencerTrackMute:
          for (uint8_t track = 0; track < TRACK_COUNT; track++)
            setTrackMuted(track, (value & (1 << track)) != 0);
          return true;
        default:
          return false;
      }
    }

    bool recordNote(uint8_t note, uint8_t velocity) {
      if (!recording || note == 0 || velocity == 0)
        return false;

      Step& step = tracks[selectedTrack].steps[selectedStep];
      step.note = note;
      step.velocity = velocity;
      selectedStep = (selectedStep + 1) % STEP_COUNT;
      return true;
    }

    uint8_t selectedTrackIndex() const {
      return selectedTrack;
    }

    uint8_t selectedStepIndex() const {
      return selectedStep;
    }

    bool isRecording() const {
      return recording;
    }

    bool isRunning() const {
      return running;
    }

    bool isTrackMuted(uint8_t track) const {
      return track < TRACK_COUNT && tracks[track].muted;
    }

    uint16_t tempoBpm() const {
      return bpm;
    }

    uint8_t stepNote(uint8_t track, uint8_t step) const {
      if (track >= TRACK_COUNT || step >= STEP_COUNT)
        return 0;
      return tracks[track].steps[step].note;
    }

    uint8_t stepVelocity(uint8_t track, uint8_t step) const {
      if (track >= TRACK_COUNT || step >= STEP_COUNT)
        return 0;
      return tracks[track].steps[step].velocity;
    }

    float midiClockPulseDurationMs() const {
      return 60000.0f / (bpm * 24.0f);
    }
};
