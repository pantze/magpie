#pragma once

#include <Audio.h>
#include "Globals.h"

class VoiceLfo : public AudioStream {
  private:
    volatile uint32_t phase = 0;
    volatile uint32_t phaseIncrement = 0;
    volatile uint16_t magnitude = 0;
    volatile uint8_t waveform = 0;
    volatile LfoModes mode = LfoModes::Free;

    static int16_t sampleAtPhase(uint32_t samplePhase, LfoModes currentMode, uint8_t currentWaveform) {
      if (currentMode == LfoModes::Up)
        return static_cast<int16_t>(samplePhase >> 16);
      if (currentMode == LfoModes::Down)
        return static_cast<int16_t>(32767 - (samplePhase >> 16));

      switch (currentWaveform) {
        case 0:
          return AudioWaveformSine[samplePhase >> 24];
        case 1: {
          const uint16_t position = samplePhase >> 16;
          return position < 32768
            ? static_cast<int16_t>(-32768 + position * 2)
            : static_cast<int16_t>(98303 - position * 2);
        }
        case 2:
          return samplePhase < 0x80000000UL ? 32767 : -32768;
        default:
          return 0;
      }
    }

  public:
    VoiceLfo()
      : AudioStream(0, NULL) {
    }

    void setMode(LfoModes value) {
      mode = value;
    }

    void setWaveform(uint8_t value) {
      if (value <= 2)
        waveform = value;
    }

    void setFrequency(float value) {
      if (value < 0.0f)
        value = 0.0f;
      else if (value > AUDIO_SAMPLE_RATE_EXACT / 2.0f)
        value = AUDIO_SAMPLE_RATE_EXACT / 2.0f;
      phaseIncrement = value * (4294967296.0f / AUDIO_SAMPLE_RATE_EXACT);
    }

    void setAmplitude(float value) {
      if (value < 0.0f)
        value = 0.0f;
      else if (value > 1.0f)
        value = 1.0f;
      magnitude = value * 32767.0f;
    }

    void resetPhase() {
      phase = 0;
    }

    virtual void update(void) {
      const uint32_t increment = phaseIncrement;
      uint32_t currentPhase = phase;
      const uint16_t currentMagnitude = magnitude;
      if (currentMagnitude == 0) {
        phase = currentPhase + increment * AUDIO_BLOCK_SAMPLES;
        return;
      }

      audio_block_t* block = allocate();
      if (block == NULL) {
        phase = currentPhase + increment * AUDIO_BLOCK_SAMPLES;
        return;
      }

      int16_t* output = block->data;
      const LfoModes currentMode = mode;
      const uint8_t currentWaveform = waveform;
      for (int i = 0; i < AUDIO_BLOCK_SAMPLES; i++) {
        output[i] = (static_cast<int32_t>(
          sampleAtPhase(currentPhase, currentMode, currentWaveform)) *
          currentMagnitude) >> 15;
        currentPhase += increment;
      }
      phase = currentPhase;
      transmit(block, 0);
      release(block);
    }
};
