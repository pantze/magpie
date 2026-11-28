#pragma once

#include <stdint.h>
#include "PolySynth.h"
#include "Utils.h"

class StepSequencer {
  private:
    static const uint8_t TRACK_COUNT = 4;
    static const uint8_t STEP_COUNT = 16;
    static const uint16_t BPM = 120;
    static const uint32_t STEP_DURATION_MICROS = 60000000UL / (BPM * 4UL);
    static const uint8_t VELOCITY = 100;

    struct Track {
      uint8_t channel;
      uint8_t notes[STEP_COUNT];
      Voice* activeVoice;
    };

    PolySynth& synth;
    Track tracks[TRACK_COUNT];
    uint8_t currentStep = 0;
    uint32_t nextStepMicros = 0;
    bool running = false;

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
        uint8_t note = tracks[i].notes[currentStep];
        if (note == 0)
          continue;

        tracks[i].activeVoice = synth.allocateVoice(tracks[i].channel);
        if (tracks[i].activeVoice == NULL) {
          TRACE2("(Ch:%d) Sequencer could not allocate note %d\n", tracks[i].channel, note);
          continue;
        }

        tracks[i].activeVoice->PlayNote(note, VELOCITY);
      }
    }

    void advanceStep() {
      currentStep = (currentStep + 1) % STEP_COUNT;
      playCurrentStep();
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
        for (uint8_t step = 0; step < STEP_COUNT; step++)
          tracks[track].notes[step] = defaultPattern[track][step];
      }
    }

    void start(uint32_t nowMicros) {
      releaseActiveVoices();
      currentStep = 0;
      running = true;
      playCurrentStep();
      nextStepMicros = nowMicros + STEP_DURATION_MICROS;
    }

    void resume(uint32_t nowMicros) {
      if (running)
        return;

      running = true;
      playCurrentStep();
      nextStepMicros = nowMicros + STEP_DURATION_MICROS;
    }

    void stop() {
      running = false;
      releaseActiveVoices();
    }

    void update(uint32_t nowMicros) {
      if (!running || static_cast<int32_t>(nowMicros - nextStepMicros) < 0)
        return;

      advanceStep();
      nextStepMicros += STEP_DURATION_MICROS;
    }

    uint8_t currentStepIndex() const {
      return currentStep;
    }

    float midiClockPulseDurationMs() const {
      return 60000.0f / (BPM * 24.0f);
    }
};
